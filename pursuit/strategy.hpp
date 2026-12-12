#pragma once
#include <memory>
#define P_BUDGET_MS 15.0
#define P_RAND_MS 30.0
#define P_RAND_ITERS 3800
#define P_TOPK 1550
#define P_ANNEAL_MS 58.0
#define P_ANNEAL_ITERS 7400
#include "bot_sdk.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>
#ifdef DEBUG
#include <iostream>
#endif
// ---------------- tunables ----------------
#ifndef DBG_T0
#define DBG_T0 1
#endif
#ifndef DBG_T1
#define DBG_T1 40
#endif
#ifndef P_MARGIN
#define P_MARGIN 0
#endif
#ifndef P_C0
#define P_C0 38.0
#endif
#ifndef P_KB
#define P_KB 6.0
#endif
#ifndef P_KW
#define P_KW 1.5
#endif
#ifndef P_BUDGET_MS
#define P_BUDGET_MS 6.0
#endif
#ifndef P_RAND_ITERS
#define P_RAND_ITERS 1350
#endif
#ifndef P_RAND_MS
#define P_RAND_MS 18.0
#endif
#ifndef P_TOPK
#define P_TOPK 1000
#endif
#ifndef P_ANNEAL_ITERS
#define P_ANNEAL_ITERS 0
#endif
#ifndef P_ANNEAL_MS
#define P_ANNEAL_MS 90.0
#endif
#define MIRROR_P_BUDGET_MS 20.0
#define MIRROR_P_RAND_MS 55.0
#define MIRROR_P_RAND_ITERS 6500
#define MIRROR_P_TOPK 1700
#define MIRROR_P_ANNEAL_MS 16.0
#define MIRROR_P_ANNEAL_ITERS 0
#include "bot_sdk.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>
#ifdef DEBUG
#include <iostream>
#endif
// ---------------- tunables ----------------
#ifndef MIRROR_DBG_T0
#define MIRROR_DBG_T0 1
#endif
#ifndef MIRROR_DBG_T1
#define MIRROR_DBG_T1 40
#endif
#ifndef MIRROR_P_MARGIN
#define MIRROR_P_MARGIN 0
#endif
#ifndef MIRROR_P_C0
#define MIRROR_P_C0 38.0
#endif
#ifndef MIRROR_P_KB
#define MIRROR_P_KB 6.0
#endif
#ifndef MIRROR_P_KW
#define MIRROR_P_KW 1.5
#endif
#ifndef MIRROR_P_BUDGET_MS
#define MIRROR_P_BUDGET_MS 20.0
#endif
#ifndef MIRROR_P_RAND_ITERS
#define MIRROR_P_RAND_ITERS 1350
#endif
#ifndef MIRROR_P_RAND_MS
#define MIRROR_P_RAND_MS 18.0
#endif
#ifndef MIRROR_P_TOPK
#define MIRROR_P_TOPK 1700
#endif
#ifndef MIRROR_P_ANNEAL_ITERS
#define MIRROR_P_ANNEAL_ITERS 0
#endif
#ifndef MIRROR_P_ANNEAL_MS
#define MIRROR_P_ANNEAL_MS 90.0
#endif
namespace foresight_mirror { namespace strat_detail {
inline constexpr int DX[4] = {0, 0, -1, 1};
inline constexpr int DY[4] = {-1, 1, 0, 0};
inline constexpr char DC[4] = {'U', 'D', 'L', 'R'};
inline int dirIndex(char c) {
       switch (c) {
           case 'U': return 0;
           case 'D': return 1;
           case 'L': return 2;
           case 'R': return 3;
       }
       return 0;
}
inline std::uint64_t hfillFwd(std::uint64_t seed, std::uint64_t freeMask) {
       std::uint64_t g = seed, p = freeMask;
       g |= p & (g << 1); p &= p << 1;
       g |= p & (g << 2); p &= p << 2;
       g |= p & (g << 4); p &= p << 4;
       g |= p & (g << 8); p &= p << 8;
       g |= p & (g << 16); p &= p << 16;
       g |= p & (g << 32);
       return g;
}
inline std::uint64_t hfillRev(std::uint64_t seed, std::uint64_t freeMask) {
       std::uint64_t g = seed, p = freeMask;
       g |= p & (g >> 1); p &= p >> 1;
       g |= p & (g >> 2); p &= p >> 2;
       g |= p & (g >> 4); p &= p >> 4;
       g |= p & (g >> 8); p &= p >> 8;
       g |= p & (g >> 16); p &= p >> 16;
       g |= p & (g >> 32);
       return g;
}
inline int ctz64(std::uint64_t v) {
#if defined(_MSC_VER)
       unsigned long index;
       _BitScanForward64(&index, v);
       return static_cast<int>(index);
#else
       return __builtin_ctzll(v);
#endif
}
}  // namespace strat_detail
enum class Profile { C12, V3, B2, V2, Core, Tempo, Adaptive };

struct Forecast {
    std::array<int, 16> cells{}, ticks{};
    int length = 0, closeTick = 0;
};

template<Profile profile, bool expanded = false, bool exposure = profile == Profile::B2,
         bool longerBudget = expanded, bool rewards = false>
class FinalsPlanner {
public:
       explicit FinalsPlanner(const bot_sdk::InitState& init, bool anneal)
           : useAnneal_(anneal) {
           if (init.finals) params_ = init.finals->params;
           base_.fill(-1);
           W_ = init.map.size();
           H_ = W_;
           tileCount_ = W_ * H_;
           seat_ = init.seat;
           opp_ = 1 - seat_;
           maxTurns_ = init.max_turns;
           const auto& terrain = init.map.terrain();
           for (int y = 0; y < H_; ++y) {
               for (int x = 0; x < W_; ++x) {
                   int k = y * W_ + x;
                   char c = terrain[y][x];
                   terr_[k] = (c == '#') ? T_WALL : ((c == '*') ? T_KEY : T_FREE);
               }
           }
           for (const auto& zone : init.map.boost_zones()) {
               for (const auto& p : zone.cells) {
                   if (inb(p.x, p.y)) boost_[p.y * W_ + p.x] = true;
               }
           }
           const auto& calib = init.map.calib();
           for (int s = 0; s < 2; ++s) {
               calibX_[s] = calib[s].x;
               calibY_[s] = calib[s].y;
               for (int y = calib[s].y - 1; y <= calib[s].y + 1; ++y) {
                   for (int x = calib[s].x - 1; x <= calib[s].x + 1; ++x) {
                       if (inb(x, y)) base_[y * W_ + x] = s;
                   }
               }
           }
           rowFull_ = (W_ >= 64) ? ~0ULL : ((1ULL << W_) - 1);
           edgeMask_ = 1ULL | (1ULL << (W_ - 1));
           visitStamp_ = 0;
           myTrail_.reserve(tileCount_);
           for (int k = 0; k < tileCount_; ++k) {
               for (int d = 0; d < 4; ++d) {
                   const int dx = strat_detail::DX[d], dy = strat_detail::DY[d];
                   const int x = k % W_ + dx, y = k / W_ + dy;
                   auto& move = moves_[k][d];
                   if (!inb(x, y) || terr_[idx(x, y)] == T_WALL) continue;
                   move.first = idx(x, y);
                   auto& fast = doubleMoves_[k][d];
                   fast.first = move.first;
                   if (inb(x + dx, y + dy) && terr_[idx(x + dx, y + dy)] != T_WALL)
                       fast.last = idx(x + dx, y + dy);
                   move.last = boost_[k] ? fast.last : move.first;
               }
           }
       }
       Forecast forecast(int chosen) const {
           Forecast p;
           int cell = idx(meX_, meY_), heading = meDir_;
           bool contour = meTl_ > 0;
           int leg = 0, walked = 0, hold = myHold_;
           for (int turn = 0; turn < 8; ++turn) {
               const int d = leg < planNl_ ? planLegs_[leg].d : chosen;
               if ((turn == 0 && d != chosen) || d == (heading ^ 1)) break;
               if (turn > 0 && leg >= planNl_) break;
               if (availableCore(cell, turn)) hold = std::max(hold, turn + params_.core_hold_turns);
               const auto move = moveAt(cell, d, hold, turn);
               if (move.last < 0) break;
               const int count = 1 + (move.first != move.last);
               for (int step = 0; step < count; ++step) {
                   cell = step ? move.last : move.first;
                   const int tick = 2 * turn + step + 1;
                   const auto end = p.cells.begin() + p.length;
                   if (trl_[cell] == seat_ || (own_[cell] != seat_ &&
                       std::find(p.cells.begin(), end, cell) != end)) return p;
                   p.cells[p.length] = cell;
                   p.ticks[p.length++] = tick;
                   if (availableCore(cell, turn)) hold = std::max(hold, turn + params_.core_hold_turns + 1);
                   if (own_[cell] != seat_) contour = true;
                   else if (contour) { p.closeTick = tick; return p; }
               }
               heading = d;
               walked += count;
               if (leg < planNl_ && planLegs_[leg].len >= 0 && walked >= planLegs_[leg].len) {
                   walked = 0;
                   ++leg;
               }
           }
           return p;
       }
       std::string act(const bot_sdk::TurnState& state) {
           t0_ = std::chrono::steady_clock::now();
           readState(state);
           int d;
           if (!meAlive_) {
               planNl_ = 0;
               committed_ = INF;
               d = meDir_;
           } else {
               d = decide();
               if (!firstMoveSafe_[d]) {
                   int alternative = -1, best = -INF;
                   for (int dir = 0; dir < 4; ++dir) {
                       if (!firstMoveSafe_[dir]) continue;
                       const auto m = moveAt(idx(meX_, meY_), dir, myHold_);
                       const int value = (own_[m.last] == seat_ ? 40 : 0) +
                           std::min(20, de_[m.last]) - std::min(100, hd_[m.last]);
                       if (value > best) { best = value; alternative = dir; }
                   }
                   if (alternative >= 0) { d = alternative; planNl_ = 0; committed_ = INF; }
               }
           }
           return std::string(1, strat_detail::DC[d]);
       }
private:
       // ================= constants =================
       static constexpr int MAXC = 41 * 41;
       static constexpr int MAXP = 42 * 42;
       static constexpr int MAXL = 300;
       static constexpr int INF = 1000000000;
       static constexpr int T_FREE = 0;
       static constexpr int T_WALL = 1;
       static constexpr int T_KEY = 2;
       struct Leg {
           int d;
           int len;  // <0: until capture
       };
       struct Sim {
           int n;
           int turns;
           bool cap;
           bool coreAtClose;
           int nt;
           int tcells[MAXL];
           int drawnTick[MAXL];
           int closeTick;
           int firstDir;
           double riskFactor;
           int minx, maxx, miny, maxy;
       };
       struct Cand {
           double est;
           Leg legs[6];
           int nl;
       };
       // ================= static map =================
       int W_ = 0, H_ = 0, tileCount_ = 0;
       bool useAnneal_;
       std::uint64_t randomState_ = 88172645463325252ULL;
       int seat_ = 0, opp_ = 1;
       int maxTurns_ = 600;
       double loopCost_ = MIRROR_P_C0;
       int calibX_[2]{}, calibY_[2]{};
       std::array<int, MAXC> base_{}, terr_{};
       std::array<bool, MAXC> boost_{};
       std::uint64_t rowFull_ = 0, edgeMask_ = 0;
       // ================= per-turn state =================
       int turnNo_ = 0;
       std::array<int, MAXC> own_{}, trl_{};
       int meX_ = 0, meY_ = 0, meDir_ = 0;
       bool meAlive_ = false;
       int opX_ = 0, opY_ = 0, opDir_ = 0;
       bool opAlive_ = false;
       int opRestart_ = 0;
       double cutOpportunities_ = 0.0;
       double cutAttempts_ = 0.0;
       int meTl_ = 0, opTl_ = 0;
       std::vector<int> myTrail_;
       // ================= derived per turn =================
       std::array<int, MAXC> de_{};        // opponent rounds to reach each cell
       std::array<int, MAXC> deTick_{};
#ifdef MIRROR_P_NEURAL
       std::array<double, MAXC> enemyReachLikelihood_{};
#endif
       std::array<bool, 4> firstMoveSafe_{};
       struct Move { int first = -1, last = -1; };
       struct RouteNode { int cell, heading, turns, firstDir, deadline; };
       std::array<std::array<Move, 4>, MAXC> moves_{}, doubleMoves_{};
       bot_sdk::FinalsParams params_{};
       int myHold_ = 0, enemyHold_ = 0, coreCell_ = -1, spawnDelay_ = 0;
       bool finals_ = false;
       // A source enclosed by old territory only pays out when its component is touched.
       std::array<int, MAXC> pocket_{}, touched_{};
       int claimStamp_ = 0, trailFace_ = 0;
       std::array<RouteNode, MAXC * 4> routes_{};
       std::array<int, MAXC> hd_{};       // distance to my territory in cells
       std::array<int, MAXC> raidDist_{}; // map distance to capturable enemy land
       std::array<int, MAXP> ps_{};
       std::array<std::uint64_t, 48> rOwn_{}, rTrl_{};
       std::array<int, MAXC> visit_{};
       int visitStamp_ = 0;
       int enemyHomeTick_ = INF;
       int invadedTrailValue_ = 0;
       int scoreLead_ = 0;
       bool raiding_ = false;
       std::array<int, MAXC> lostUntil_{};
       double recentLoss_ = 0.0;
       double raidWeight_ = 9.0;
       int minDe_ = INF;
       int minDeTick_ = INF;
       double constGain_ = 0;
       std::array<int, MAXC> qbuf_{};
       // ================= plan =================
       Leg planLegs_[6]{};
       int planNl_ = 0;
       int planX0_ = 0, planY0_ = 0;
       int committed_ = INF;
       std::chrono::steady_clock::time_point t0_{};
       double elapsedMs() const {
           return std::chrono::duration<double, std::milli>(
                      std::chrono::steady_clock::now() - t0_).count();
       }
       // ================= helpers =================
       bool inb(int x, int y) const { return x >= 0 && y >= 0 && x < W_ && y < H_; }
       int idx(int x, int y) const { return y * W_ + x; }
       Move moveAt(int cell, int direction, int hold, int elapsed = 0) const {
           return hold > elapsed ? doubleMoves_[cell][direction] : moves_[cell][direction];
       }
       bool availableCore(int cell, int elapsed) const {
           return cell == coreCell_ && elapsed >= spawnDelay_;
       }
       int face(int k) const { return terr_[k] == T_KEY ? 3 : 1; }
       // Learn from turns where the opponent had an immediate, surviving cut.
       void observeCutChoice(const bot_sdk::TurnState& st) {
           if (st.turn != turnNo_ + 1 || !opAlive_ || meTl_ == 0) return;
           const int start = idx(opX_, opY_);
           const int chosen = strat_detail::dirIndex(st.beams[opp_].dir);
           bool opportunity = false;
           bool attempted = false;
           for (int d = 0; d < 4; ++d) {
               if (d == (opDir_ ^ 1)) continue;
               const auto m = moveAt(start, d, enemyHold_);
               if (m.last < 0 || trl_[m.first] == opp_) continue;
               const bool home = own_[m.first] == opp_;
               if (!home && trl_[m.last] == opp_) continue;
               if (trl_[m.first] != seat_ && trl_[m.last] != seat_) continue;
               opportunity = true;
               attempted |= d == chosen;
           }
           if (!opportunity) return;
           cutOpportunities_ = 0.93 * cutOpportunities_ + 1.0;
           cutAttempts_ = 0.93 * cutAttempts_ + (attempted ? 1.0 : 0.0);
       }
       void readState(const bot_sdk::TurnState& st) {
           if constexpr (exposure) observeCutChoice(st);
           finals_ = st.finals.has_value();
           myHold_ = enemyHold_ = 0;
           coreCell_ = -1;
           spawnDelay_ = 0;
           if (st.finals) {
               const auto& core = st.finals->core;
               if (core.holder == seat_) myHold_ = core.hold_left;
               if (core.holder == opp_) enemyHold_ = core.hold_left;
               if (core.pos && (core.state == "on_ground" || core.state == "forecast")) {
                   coreCell_ = idx(core.pos->x, core.pos->y);
                   spawnDelay_ = core.respawn_in;
               }
           }
           turnNo_ = st.turn;
           if constexpr (profile == Profile::Adaptive) {
               const int remaining = maxTurns_ - turnNo_ + 1;
               loopCost_ = (myHold_ > 0 || remaining <= 35) ? 16.0 : MIRROR_P_C0;
               if (myHold_ > 0 && myHold_ <= 10) loopCost_ = 8.0;
           }
           if constexpr (rewards) {
               // Faster banking when the core window is closing or the game is ending.
               const int remaining = maxTurns_ - turnNo_ + 1;
               if (myHold_ > 0 || remaining <= 35) {
                   const int bankWindow = std::min(remaining, myHold_ > 0 ? myHold_ : remaining);
                   loopCost_ = std::clamp(0.60 * bankWindow, 5.0, 18.0);
               }
           }
           scoreLead_ = st.score[seat_] - st.score[opp_];
           int lostValue = 0;
           int enemyLand = 0;
           for (int y = 0; y < H_; ++y) {
               const std::string& orow = st.owner[y];
               const std::string& crow = st.contour[y];
               for (int x = 0; x < W_; ++x) {
                   int k = y * W_ + x;
                   char o = orow[x];
                   const int previous = own_[k];
                   own_[k] = (o == '.') ? -1 : o - '0';
                   if (base_[k] < 0 && own_[k] == opp_) {
                       ++enemyLand;
                       if (turnNo_ > 1 && previous == seat_) {
                           lostUntil_[k] = turnNo_ + 36;
                           lostValue += terr_[k] == T_KEY ? 3 : 1;
                       }
                   }
                   char c = crow[x];
                   trl_[k] = (c == '.') ? -1 : c - '0';
               }
           }
           recentLoss_ = 0.97 * recentLoss_ + lostValue;
           raiding_ = turnNo_ > 24 || lostValue >= 12;
           // Prefer building toward the frontier until there is enough enemy
           // land to contest. A recent loss temporarily makes recovery pay more.
           raidWeight_ = (enemyLand >= 24 ? 9.0 : 5.0) +
                         std::clamp(recentLoss_ / 18.0, 0.0, 4.0) +
                         std::clamp(-scoreLead_ / 180.0, -2.0, 2.0);
           const auto& me = st.beams[seat_];
           const auto& op = st.beams[opp_];
           meX_ = me.x; meY_ = me.y; meDir_ = strat_detail::dirIndex(me.dir); meAlive_ = me.alive;
           opX_ = op.x; opY_ = op.y; opDir_ = strat_detail::dirIndex(op.dir); opAlive_ = op.alive;
           opRestart_ = op.restart_in;
           meTl_ = 0; opTl_ = 0; invadedTrailValue_ = 0;
           myTrail_.clear();
           for (int k = 0; k < tileCount_; ++k) {
               if (trl_[k] == seat_) { ++meTl_; myTrail_.push_back(k); }
               else if (trl_[k] == opp_) {
                   ++opTl_;
                   if (own_[k] == seat_ && base_[k] < 0)
                       invadedTrailValue_ += terr_[k] == T_KEY ? 3 : 1;
               }
           }
       }
       void buildRows() {
           for (int y = 0; y < H_; ++y) {
               std::uint64_t o = 0, t = 0;
               for (int x = 0; x < W_; ++x) {
                   int k = y * W_ + x;
                   if (own_[k] == seat_) o |= 1ULL << x;
                   if (trl_[k] == seat_) t |= 1ULL << x;
               }
               rOwn_[y] = o;
               rTrl_[y] = t;
           }
           constGain_ = 0;
           trailFace_ = 0;
           for (int k : myTrail_) {
               constGain_ += cellVal(k);
               if (cellVal(k) > 0) trailFace_ += face(k);
           }
           findPockets();
       }
       double cellVal(int k) const {
           if (base_[k] >= 0 || terr_[k] == T_WALL) return 0;
           if (own_[k] == seat_) return 0;
           const double face = terr_[k] == T_KEY ? 3.0 : 1.0;
           if (!raiding_) return face;
           if (own_[k] == opp_) {
               const double recovery = lostUntil_[k] > turnNo_ ? 2.0 : 0.0;
               return (raidWeight_ + recovery) * face;
           }
           // Own a corridor near the opposing frontier so later raids have
           // somewhere to open and close.
           return face * (0.8 + 2.4 / (1.0 + 0.18 * raidDist_[k]));
       }
       void buildRaidDist() {
           raidDist_.fill(INF);
           int head = 0, tail = 0;
           for (int k = 0; k < tileCount_; ++k) {
               if (own_[k] == opp_ && base_[k] < 0) {
                   raidDist_[k] = 0;
                   qbuf_[tail++] = k;
               }
           }
           if (tail == 0) {
               const int spawn = idx(calibX_[opp_], calibY_[opp_]);
               raidDist_[spawn] = 0;
               qbuf_[tail++] = spawn;
           }
           while (head < tail) {
               const int k = qbuf_[head++];
               for (const Move& move : moves_[k]) {
                   const int n = move.first;
                   if (n < 0 || raidDist_[n] != INF) continue;
                   raidDist_[n] = raidDist_[k] + 1;
                   qbuf_[tail++] = n;
               }
           }
       }
       // A graph edge is one whole command. A beam can sweep an intermediate
       // cell even when its second step hits a wall. Only landings enter the queue.
#ifdef MIRROR_P_NEURAL
       std::array<double, 4> predictEnemyCommands(int start, int heading) const {
           std::array<double, 4> logits{}, probability{};
           std::array<bool, 4> valid{};
           double maximum = -1e9;
           const auto distance = [&](int k) {
               return std::abs(k % W_ - meX_) + std::abs(k / W_ - meY_);
           };
           for (int d = 0; d < 4; ++d) {
               if (d == (heading ^ 1)) continue;
               const auto m = moveAt(start, d, enemyHold_);
               if (m.last < 0 || trl_[m.first] == opp_ ||
                   (own_[m.first] != opp_ && trl_[m.last] == opp_)) continue;
               const bool closed = opTl_ > 0 && (own_[m.first] == opp_ || own_[m.last] == opp_);
               int runway = 0, ahead = m.last;
               for (int j = 0; j < 6; ++j) {
                   ahead = moves_[ahead][d].first;
                   if (ahead < 0 || (!closed && trl_[ahead] == opp_)) break;
                   ++runway;
               }
               const double features[] = {
                   double(d == heading), double(own_[m.first] == opp_), double(own_[m.last] == opp_),
                   double(closed), double(trl_[m.first] == seat_ || trl_[m.last] == seat_),
                   std::min(opTl_, 24) / 24.0, std::min(meTl_, 24) / 24.0,
                   std::min(24, distance(m.last)) / 24.0, (distance(start) - distance(m.last)) / 2.0,
                   double(terr_[m.last] == T_KEY), double(boost_[m.last]), runway / 6.0,
               };
               logits[d] = neural_model::score(features);
               valid[d] = true;
               maximum = std::max(maximum, logits[d]);
           }
           double sum = 0.0;
           for (int d = 0; d < 4; ++d) {
               if (valid[d]) sum += probability[d] = std::exp(logits[d] - maximum);
           }
           if (sum > 0.0)
               for (double& p : probability) p /= sum;
           return probability;
       }
#endif
       void buildEnemyReach() {
           const int start = opAlive_ ? idx(opX_, opY_) : idx(calibX_[opp_], calibY_[opp_]);
           const int heading = opAlive_ ? opDir_ : opp_;
           const int delay = opAlive_ ? 0 : opRestart_;
           std::array<bool, MAXC * 4> seen{};
           std::fill(de_.begin(), de_.end(), INF);
           deTick_.fill(INF);
           de_[start] = delay;
#ifdef MIRROR_P_NEURAL
           enemyReachLikelihood_.fill(0.0);
           const auto enemyCommands = opAlive_ ? predictEnemyCommands(start, heading) : std::array<double, 4>{};
           const auto noteArrival = [&](int cell, int tick, int firstDir) {
               const double p = enemyCommands[firstDir];
               if (tick < deTick_[cell]) enemyReachLikelihood_[cell] = p;
               else if (tick == deTick_[cell])
                   enemyReachLikelihood_[cell] = std::max(p, enemyReachLikelihood_[cell]);
           };
#endif
           enemyHomeTick_ = own_[start] == opp_ ? 2 * delay : INF;
           int head = 0, tail = 1;
           routes_[0] = {start, heading, delay, -1, 0};
           seen[4 * start + heading] = true;
           while (head < tail) {
               const auto node = routes_[head++];
               const int turn = node.turns + 1, tick = 2 * turn - 1;
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1)) continue;
                   const auto move = moveAt(node.cell, d, enemyHold_, node.turns);
                   if (move.first < 0 || (trl_[move.first] == opp_ && tick <= enemyHomeTick_)) continue;
                   de_[move.first] = std::min(de_[move.first], turn);
#ifdef MIRROR_P_NEURAL
                   const int firstDir = node.firstDir < 0 ? d : node.firstDir;
                   noteArrival(move.first, tick, firstDir);
#endif
                   deTick_[move.first] = std::min(deTick_[move.first], tick);
                   if (own_[move.first] == opp_) enemyHomeTick_ = std::min(enemyHomeTick_, tick);
                   if (move.last < 0) continue;
                   if (move.last != move.first) {
                       if (trl_[move.last] == opp_ && tick + 1 <= enemyHomeTick_) continue;
                       de_[move.last] = std::min(de_[move.last], turn);
#ifdef MIRROR_P_NEURAL
                       noteArrival(move.last, tick + 1, firstDir);
#endif
                       deTick_[move.last] = std::min(deTick_[move.last], tick + 1);
                       if (own_[move.last] == opp_) enemyHomeTick_ = std::min(enemyHomeTick_, tick + 1);
                   }
                   int state = 4 * move.last + d;
                   if (seen[state]) continue;
                   seen[state] = true;
                   routes_[tail++] = {move.last, d, turn, node.firstDir < 0 ? d : node.firstDir, 0};
               }
           }
       }
       void buildHomeDist() {
           int qh = 0, qt = 0;
           for (int k = 0; k < tileCount_; ++k) {
               hd_[k] = INF;
               if (own_[k] == seat_) { hd_[k] = 0; qbuf_[qt++] = k; }
           }
           while (qh < qt) {
               int k = qbuf_[qh++];
               int x = k % W_, y = k / W_;
               for (int d = 0; d < 4; ++d) {
                   int nx = x + strat_detail::DX[d], ny = y + strat_detail::DY[d];
                   if (!inb(nx, ny)) continue;
                   int nk = ny * W_ + nx;
                   if (terr_[nk] == T_WALL || trl_[nk] == seat_ || hd_[nk] != INF) continue;
                   hd_[nk] = hd_[k] + 1;
                   qbuf_[qt++] = nk;
               }
           }
       }
       // Search for a cut before the opponent can close. Remember when the
       // earliest exposed cell on this route can be reached by the opponent.
       int intercept(int remaining, int& arrival, bool patrol = false) {
           if (!opAlive_ || opTl_ == 0) return -1;
           const int deadline = enemyHomeTick_ + (patrol ? 8 : 0);
           const int horizon = std::min({remaining, (deadline + 1) / 2, minDe_ - 1});
           if (horizon < 1) return -1;
           std::array<bool, MAXC * 4> seen{};
           const int start = idx(meX_, meY_);
           int head = 0, tail = 1;
           routes_[0] = {start, meDir_, 0, -1, horizon};
           seen[4 * start + meDir_] = true;
           while (head < tail) {
               const auto node = routes_[head++];
               const int t = node.turns + 1;
               if (t > node.deadline) continue;
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1)) continue;
                   if (node.turns == 0 && !firstMoveSafe_[d]) continue;
                   const auto move = moveAt(node.cell, d, myHold_, node.turns);
                   if (move.last < 0 || trl_[move.first] == seat_ || trl_[move.last] == seat_) continue;
                   // A speculative approach must stay on friendly ground for the whole turn.
                   if (patrol && (own_[move.first] != seat_ || own_[move.last] != seat_)) continue;
                   const int first = node.turns == 0 ? d : node.firstDir;
                   int safeUntil = node.deadline;
                   for (int step = 0; step < (move.first == move.last ? 1 : 2); ++step) {
                       const int cell = step == 0 ? move.first : move.last;
                       if (trl_[cell] == opp_ && 2 * t - 1 + step <= deadline) {
                           arrival = t;
                           return first;
                       }
                       if (own_[cell] != seat_) safeUntil = std::min(safeUntil, de_[cell] - 1);
                       if (safeUntil < t) break;
                   }
                   int state = 4 * move.last + d;
                   if (t >= safeUntil || seen[state]) continue;
                   seen[state] = true;
                   routes_[tail++] = {move.last, d, t, first, safeUntil};
               }
           }
           return -1;
       }
       struct CutOutcome {
           bool alive;
           int victimTrail;
           int stolenTurns;
       };
       CutOutcome simulateCutRound(int direction, int reply) const {
           int cell[2] = {idx(meX_, meY_), idx(opX_, opY_)};
           const Move orders[2] = {moveAt(cell[0], direction, myHold_), moveAt(cell[1], reply, enemyHold_)};
           const int sides[2] = {seat_, opp_};
           const bool fast[2] = {boost_[cell[0]] || myHold_ > 0, boost_[cell[1]] || enemyHold_ > 0};
           bool alive[2] = {true, true}, cleared[2] = {};
           int marked[2] = {-1, -1};
           int contour[2] = {meTl_, opTl_};
           int holder = enemyHold_ > 0 ? opp_ : (myHold_ > 0 ? seat_ : -1);
           int holding = enemyHold_;
           int victimTrail = 0;
           for (int step = 0; step < 2; ++step) {
               bool moving[2] = {};
               int target[2] = {cell[0], cell[1]};
               for (int s = 0; s < 2; ++s) {
                   moving[s] = alive[s] && (step == 0 || fast[s]);
                   if (!moving[s]) continue;
                   target[s] = step == 0 ? orders[s].first : orders[s].last;
                   if (target[s] < 0) moving[s] = alive[s] = false;
               }
               const bool same = (moving[0] || moving[1]) && alive[0] && alive[1] && target[0] == target[1];
               const bool swap = moving[0] && moving[1] && target[0] == cell[1] && target[1] == cell[0];
               if (same || swap) {
                   for (int s = 0; s < 2; ++s)
                       if (base_[target[s]] != sides[s]) moving[s] = alive[s] = false;
               }
               bool eliminated[2] = {};
               for (int s = 0; s < 2; ++s) {
                   if (!moving[s]) continue;
                   cell[s] = target[s];
                   const int trail = cell[s] == marked[0] ? seat_ :
                       (cell[s] == marked[1] ? opp_ : trl_[cell[s]]);
                   for (int t = 0; t < 2; ++t) {
                       if (!alive[t] || trail != sides[t] || (cleared[t] && cell[s] != marked[t])) continue;
                       eliminated[t] = true;
                       if (s == 0 && t == 1) victimTrail = contour[1];
                   }
               }
               for (int s = 0; s < 2; ++s) alive[s] = alive[s] && !eliminated[s];
               if (!alive[0]) break;
               for (int s = 0; s < 2; ++s) {
                   if (!alive[s] || !moving[s]) continue;
                   if (holder < 0 && availableCore(cell[s], 0)) {
                       holder = sides[s];
                       holding = params_.core_hold_turns + 1;
                   }
                   if (step == 1 || !alive[1]) continue;
                   if (own_[cell[s]] != sides[s]) {
                       marked[s] = cell[s];
                       ++contour[s];
                   } else if (contour[s] > 0) {
                       cleared[s] = true;
                       contour[s] = 0;
                   }
               }
               // A closure that takes a head's tile can create a new contour at that head.
               // Treat that second-step interaction as uncertain for tactical cuts.
               if (step == 0 && alive[1] && cleared[1] && fast[0] && fast[1] &&
                   marked[0] < 0 && base_[cell[0]] < 0 && orders[1].last == cell[0])
                   return {false, 0, 0};
           }
           return {alive[0], victimTrail, victimTrail > 0 && holder == opp_ ? std::max(0, holding - 1) : 0};
       }
       int bounty(int contour) const {
           const int multiplier = scoreLead_ < 0 ? params_.bounty_comeback_mult : 1;
           return std::min(params_.bounty_base_cap, params_.bounty_per_cell * contour) * multiplier;
       }
       double coreValue(int hold, int remaining, int cell) const {
           const int home = hd_[cell];
           const int usable = std::min(hold, remaining) - std::max(3, (home + 1) / 2 + 2);
           if (usable <= 0) return 0;
           int safeExits = 0;
           for (const Move& move : doubleMoves_[cell]) {
               if (move.last >= 0 && trl_[move.first] != seat_ && trl_[move.last] != seat_ &&
                   deTick_[move.last] > 4 && hd_[move.last] <= 6) ++safeExits;
           }
           return (0.80 + 0.18 * safeExits) * usable;
       }
       int rewardIntercept(int remaining, double& bestRate, int& arrival) {
           if (!opAlive_) return -1;
           int bestDir = -1;
           const int start = idx(meX_, meY_);
           const double defense = std::min(40.0, 0.75 * opTl_ + 1.5 * invadedTrailValue_);
           for (int d = 0; d < 4; ++d) {
               if (!firstMoveSafe_[d]) continue;
               const auto move = moveAt(start, d, myHold_);
               if (trl_[move.first] != opp_ && trl_[move.last] != opp_) {
                   if (move.first == move.last || deTick_[move.last] != 1) continue;
               }
               double payoff = 0;
               int replies = 0;
               bool safe = true;
               for (int reply = 0; reply < 4; ++reply) {
                   if (reply == (opDir_ ^ 1)) continue;
                   ++replies;
                   const CutOutcome outcome = simulateCutRound(d, reply);
                   if (!outcome.alive) { safe = false; break; }
                   if (outcome.victimTrail > 0) {
                       payoff += bounty(outcome.victimTrail) + defense +
                           coreValue(outcome.stolenTurns, remaining - 1, move.last);
                   }
               }
               const double rate = payoff / (replies * (remaining <= 8 ? 1.5 : 2.5));
               if (safe && rate > bestRate) {
                   bestRate = rate;
                   bestDir = d;
                   arrival = 1;
               }
           }
           // Later cuts must intercept the known trail strictly before the first
           // possible enemy closure, and account for the complete attacking command.
           if (opTl_ == 0) return bestDir;
           const int horizon = std::min({remaining, 4, enemyHomeTick_ / 2});
           if (horizon < 2) return bestDir;
           std::array<bool, MAXC * 4> seen{};
           int head = 0, tail = 1;
           routes_[0] = {start, meDir_, 0, -1, std::min(horizon, minDe_ - 1)};
           seen[4 * start + meDir_] = true;
           while (head < tail) {
               const auto node = routes_[head++];
               const int turn = node.turns + 1;
               if (turn > node.deadline) continue;
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1) || (turn == 1 && !firstMoveSafe_[d])) continue;
                   const auto move = moveAt(node.cell, d, myHold_, node.turns);
                   if (move.last < 0 || trl_[move.first] == seat_ || trl_[move.last] == seat_) continue;
                   const int first = turn == 1 ? d : node.firstDir;
                   bool hit = false;
                   int deadline = node.deadline;
                   const int steps = move.first == move.last ? 1 : 2;
                   for (int step = 0; step < steps; ++step) {
                       const int cell = step ? move.last : move.first;
                       const int tick = 2 * turn - 1 + step;
                       if (deTick_[cell] <= tick) { deadline = 0; break; }
                       if (trl_[cell] == opp_ && tick < enemyHomeTick_) hit = true;
                       if (own_[cell] != seat_) deadline = std::min(deadline, de_[cell] - 1);
                   }
                   if (turn > deadline) continue;
                   if (hit) {
                       if (turn == 1) continue;
                       const double rate = (bounty(opTl_) + defense +
                           coreValue(enemyHold_ - turn, remaining - turn, move.last)) /
                           (2.0 * turn + 1.5);
                       if (rate > bestRate) {
                           bestRate = rate;
                           bestDir = first;
                           arrival = turn;
                       }
                       continue;
                   }
                   const int key = 4 * move.last + d;
                   if (turn >= deadline || seen[key]) continue;
                   seen[key] = true;
                   routes_[tail++] = {move.last, d, turn, first, deadline};
               }
           }
           return bestDir;
       }
       bool simulate(const Leg* legs, int nl, Sim& s, int start = -1, int heading = -1, int approach = 0) {
           ++visitStamp_;
           int x = start < 0 ? meX_ : start % W_, y = start < 0 ? meY_ : start / W_;
           if (heading < 0) heading = meDir_;
           bool hasTrail = meTl_ > 0;
           s.n = 0; s.nt = 0; s.turns = 0; s.cap = false;
           s.closeTick = 0;
           s.firstDir = nl > 0 ? legs[0].d : heading;
           s.minx = s.maxx = x; s.miny = s.maxy = y;
           int coreUntil = myHold_, elapsed = approach;
           bool picked = false;
           for (int li = 0; li < nl; ++li) {
               int d = legs[li].d;
               int len = legs[li].len;
               int walked = 0;
               if (d == (heading ^ 1)) return false;
               heading = d;
               while (len < 0 || walked < len) {
                   if (s.n >= MAXL) return false;
                   if (!picked && availableCore(idx(x, y), elapsed)) {
                       coreUntil = elapsed + params_.core_hold_turns;
                       picked = true;
                   }
                   const int steps = (boost_[idx(x, y)] || elapsed < coreUntil) ? 2 : 1;
                   for (int st = 0; st < steps; ++st) {
                       x += strat_detail::DX[d]; y += strat_detail::DY[d];
                       if (!inb(x, y)) return false;
                       int k = y * W_ + x;
                       if (terr_[k] == T_WALL || trl_[k] == seat_) return false;
                       if (visit_[k] == visitStamp_) return false;
                       if (s.n >= MAXL) return false;
                       ++s.n;
                       if (!picked && availableCore(k, elapsed)) {
                           coreUntil = elapsed + 1 + params_.core_hold_turns;
                           picked = true;
                       }
                       ++walked;
                       if (x < s.minx) s.minx = x;
                       if (x > s.maxx) s.maxx = x;
                       if (y < s.miny) s.miny = y;
                       if (y > s.maxy) s.maxy = y;
                       if (own_[k] == seat_) {
                           if (hasTrail) {
                               if (st + 1 < steps) {
                                   int nx = x + strat_detail::DX[d], ny = y + strat_detail::DY[d];
                                   if (!inb(nx, ny) || terr_[idx(nx, ny)] == T_WALL) return false;
                               }
                               s.cap = true;
                               s.closeTick = 2 * s.turns + st + 1;
                               ++s.turns;
                               s.coreAtClose = elapsed < coreUntil;
                               return true;
                           }
                       } else {
                           visit_[k] = visitStamp_;
                           s.tcells[s.nt] = k;
                           s.drawnTick[s.nt++] = 2 * s.turns + st + 1;
                           hasTrail = true;
                       }
                   }
                   ++s.turns;
                   ++elapsed;
               }
           }
           return false;
       }
       // Extend a short outbound path with legal turns towards the nearest
       // territory, avoiding both the existing contour and this path's prefix.
       bool completeLoop(const Leg* prefix, int prefixSize, int horizon, Leg* route, int& count,
                         int start = -1, int heading = -1, int approach = 0) {
           int cell = start < 0 ? idx(meX_, meY_) : start, leg = 0, walked = 0;
           if (heading < 0) heading = meDir_;
           bool outside = meTl_ > 0, picked = false;
           int coreUntil = myHold_;
           count = 0;
           ++visitStamp_;
           for (int t = 0; t < std::min(horizon, 80); ++t) {
               const int elapsed = approach + t;
               if (!picked && availableCore(cell, elapsed)) {
                   coreUntil = elapsed + params_.core_hold_turns;
                   picked = true;
               }
               const bool outbound = leg < prefixSize;
               if (!outbound && !outside) return false;
               int best = -1, bestCost = INF;
               for (int d = 0; d < 4; ++d) {
                   if (d == (heading ^ 1) || (outbound && d != prefix[leg].d)) continue;
                   const auto move = moveAt(cell, d, coreUntil, elapsed);
                   if (move.last < 0 || trl_[move.first] == seat_ || visit_[move.first] == visitStamp_) continue;
                   const bool closesFirst = outside && own_[move.first] == seat_;
                   if (!closesFirst && (trl_[move.last] == seat_ || visit_[move.last] == visitStamp_)) continue;
                   const int home = closesFirst ? 0 : hd_[move.last];
                   const int cost = 24 * std::min(1000, home) - std::min(12, de_[move.last]) + (heading != d);
                   if (cost < bestCost) { bestCost = cost; best = d; }
               }
               if (best < 0) return false;
               if (count == 0 || route[count - 1].d != best) {
                   if (count == 6) return false;
                   route[count++] = {best, 0};
               }
               const auto move = moveAt(cell, best, coreUntil, elapsed);
               const int steps = move.first == move.last ? 1 : 2;
               for (int n = 0; n < steps; ++n) {
                   const int next = n == 0 ? move.first : move.last;
                   if (!picked && availableCore(next, elapsed)) {
                       coreUntil = elapsed + 1 + params_.core_hold_turns;
                       picked = true;
                   }
                   if (own_[next] == seat_) {
                       if (outside) { route[count - 1].len = -1; return true; }
                   } else {
                       visit_[next] = visitStamp_;
                       outside = true;
                   }
               }
               route[count - 1].len += steps;
               if (outbound) {
                   walked += steps;
                   if (walked >= prefix[leg].len) { ++leg; walked = 0; }
               }
               cell = move.last;
               heading = best;
           }
           return false;
       }
       // Both commands are fixed for the round. A one-step beam is still on
       // the board during the other beam's second step.
       bool firstMoveSurvives(int dir) const {
           if (dir == (meDir_ ^ 1)) return false;
           const int me = idx(meX_, meY_), enemy = idx(opX_, opY_);
           const auto ours = moveAt(me, dir, myHold_);
           if (ours.last < 0 || trl_[ours.first] == seat_) return false;
           const bool closed = meTl_ > 0 && own_[ours.first] == seat_;
           if (!closed && trl_[ours.last] == seat_) return false;
           if (!opAlive_) return opRestart_ != 1 || ours.last != idx(calibX_[opp_], calibY_[opp_]);
           if (std::abs(meX_ - opX_) + std::abs(meY_ - opY_) > 4 && !meTl_) return true;
           for (int d = 0; d < 4; ++d) {
               if (d == (opDir_ ^ 1)) continue;
               const auto theirs = moveAt(enemy, d, enemyHold_);
               if (theirs.first < 0) continue;
               const bool collision = ours.first == theirs.first || (ours.first == enemy && theirs.first == me);
               if (collision && base_[ours.first] != seat_) return false;
               if (collision || trl_[ours.first] == opp_ || trl_[theirs.first] == opp_) {
                   // Simultaneous cuts are collected before either beam is removed.
                   if (!collision && trl_[theirs.first] == seat_) return false;
                   continue;
               }
               if (trl_[theirs.first] == seat_) return false;
               if (theirs.last < 0) continue;
               const bool weMove = ours.first != ours.last, theyMove = theirs.first != theirs.last;
               if (!weMove && !theyMove) continue;
               const bool secondCollision = ours.last == theirs.last ||
                   (weMove && theyMove && ours.last == theirs.first && theirs.last == ours.first);
               if (secondCollision) {
                   if (base_[ours.last] != seat_) return false;
                   continue;
               }
               if (theyMove && ((!closed && trl_[theirs.last] == seat_) ||
                                (theirs.last == ours.first && own_[ours.first] != seat_))) return false;
           }
           return true;
       }
       bool pathSafe(Sim& s, int approach = 0) const {
           const int close = 2 * (approach + MIRROR_P_MARGIN) + s.closeTick;
           if (approach == 0 && !firstMoveSafe_[s.firstDir]) return false;
           if (meTl_ > 0 && minDeTick_ <= close) return false;
           if constexpr (!exposure) {
               s.riskFactor = 1.0;
               for (int i = 0; i < s.nt; ++i)
                   if (deTick_[s.tcells[i]] <= close) return false;
               return true;
           }
           const double aggression = (2.5 + cutAttempts_) / (4.0 + cutOpportunities_);
           const int allowance = aggression > 0.72 ? 4 : 8;
           int worstWindow = 0, dangerCells = 0;
#ifdef MIRROR_P_NEURAL
           double likelihood = 0.0;
#endif
           for (int i = 0; i < s.nt; ++i) {
               const int arrival = deTick_[s.tcells[i]];
               const int firstCut = 2 * approach + s.drawnTick[i] + 1;
               const int window = close - std::max(arrival, firstCut) + 1;
               if (window <= 0) continue;
               if (arrival <= 4 || window > allowance || ++dangerCells > 10) return false;
               worstWindow = std::max(worstWindow, window);
#ifdef MIRROR_P_NEURAL
               likelihood = std::max(likelihood, enemyReachLikelihood_[s.tcells[i]]);
#endif
           }
           double penalty = (0.028 * worstWindow + 0.015 * dangerCells) * (0.6 + aggression);
#ifdef MIRROR_P_NEURAL
           if (dangerCells && opAlive_ && likelihood > 0.0) {
               penalty *= 0.72 + 0.64 * likelihood;
           }
#endif
           if constexpr (rewards) {
               if (dangerCells > 0) {
                   const int multiplier = scoreLead_ > 0 ? params_.bounty_comeback_mult : 1;
                   const int exposureBounty = std::min(params_.bounty_base_cap,
                       params_.bounty_per_cell * (meTl_ + s.nt)) * multiplier;
                   penalty *= 1.0 + std::min(0.45, exposureBounty / 240.0 + (myHold_ > 1 ? 0.15 : 0.0));
               }
           }
           s.riskFactor = 1.0 - penalty;
           return true;
       }
       int approachCore(int remaining, double& bestRate) {
           const int horizon = std::min({remaining - 4, 14, minDe_ - 1});
           if (coreCell_ < 0 || spawnDelay_ > horizon || horizon < 1) return -1;
           const int start = idx(meX_, meY_);
           std::array<bool, MAXC * 4> seen{};
           seen[4 * start + meDir_] = true;
           routes_[0] = {start, meDir_, 0, -1, horizon + 8};
           int head = 0, tail = 1;
           int best = -1;
           while (head < tail) {
               const auto node = routes_[head++];
               const int arrival = node.turns + 1;
               if (arrival > horizon) continue;
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1) || (node.turns == 0 && !firstMoveSafe_[d])) continue;
                   const auto m = moves_[node.cell][d];
                   if (m.last < 0 || trl_[m.first] == seat_ || trl_[m.last] == seat_) continue;
                   const int first = node.turns ? node.firstDir : d;
                   int deadline = node.deadline;
                   for (int k : {m.first, m.last}) {
                       if (own_[k] != seat_) deadline = std::min(deadline, de_[k] - 1);
                   }
                   // Include a return allowance for any exposed contour.
                   const int home = (hd_[m.last] + 1) / 2;
                   if (home > 4 || arrival + home >= deadline || arrival + home >= minDe_) continue;
                   const bool atSpawn = m.last == coreCell_ && arrival == spawnDelay_;
                   const bool crosses = (m.first == coreCell_ || m.last == coreCell_) && node.turns >= spawnDelay_;
                   if (atSpawn || crosses) {
                       const int usable = std::min(params_.core_hold_turns, remaining - arrival);
                       if constexpr (rewards) {
                           const int pickupTick = atSpawn ? 2 * arrival + 1 :
                               2 * arrival - (m.first == coreCell_ ? 1 : 0);
                           if (opAlive_ && deTick_[coreCell_] <= pickupTick) continue;
                           const double value = coreValue(usable, remaining - arrival, m.last);
                           const double rate = value / (arrival + home + 4.0);
                           if (rate > bestRate) { bestRate = rate; best = first; }
                       } else {
                           const int raceStart = std::max(spawnDelay_, de_[coreCell_]);
                           if (arrival > raceStart + 2) continue;
                           const double rate = (2.0 * usable + 22.0) / (arrival + 2.0 * home + 5.0);
                           if (rate > bestRate) return first;
                       }
                   }
                   const int key = 4 * m.last + d;
                   if (seen[key]) continue;
                   seen[key] = true;
                   routes_[tail++] = {m.last, d, arrival, first, deadline};
               }
           }
           return best;
       }
       // Price the entire trip from the current head, including all commands
       // needed to reach another launch point inside friendly territory.
       int chooseLaunch(int remaining, double& bestRate) {
           struct Launch { int cell, heading, out, distance, first, priority; };
           static constexpr int depth = 20;
           std::vector<Launch> exits;
           std::array<bool, MAXC * 4> seen{}, exitSeen{};
           const int start = idx(meX_, meY_);
           routes_[0] = {start, meDir_, 0, -1, 0};
           seen[4 * start + meDir_] = true;
           int head = 0, tail = 1;
           while (head < tail) {
               const auto node = routes_[head++];
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1)) continue;
                   if (node.turns == 0 && !firstMoveSafe_[d]) continue;
                   const auto m = moveAt(node.cell, d, myHold_, node.turns);
                   if (m.last < 0) continue;
                   if (own_[m.first] == seat_ && own_[m.last] == seat_) {
                       const int state = 4 * m.last + d;
                       if (!seen[state] && node.turns < depth) {
                           seen[state] = true;
                           routes_[tail++] = {m.last, d, node.turns + 1, node.turns ? node.firstDir : d, 0};
                       }
                       continue;
                   }
                   const int edge = 4 * node.cell + d;
                   if (node.cell == start || exitSeen[edge] || node.turns + 3 > remaining) continue;
                   exitSeen[edge] = true;
                   const int slack = de_[m.first] - node.turns;
                   if (slack <= 2) continue;
                   int value = std::min(36, slack) - node.turns;
                   int ahead = node.cell;
                   for (int i = 0; i < 8; ++i) {
                       ahead = moves_[ahead][d].first;
                       if (ahead < 0 || own_[ahead] == seat_) break;
                       value += int(2 * cellVal(ahead));
                   }
                   exits.push_back({node.cell, node.heading, d, node.turns, node.firstDir, value});
               }
           }
           std::stable_sort(exits.begin(), exits.end(), [](const Launch& a, const Launch& b) {
               return a.priority > b.priority;
           });
           // Evaluate spatially distinct exits before refining neighbouring ones.
           // A narrow uncovered edge can otherwise occupy the entire shortlist.
           std::vector<Launch> picked;
           for (const auto& e : exits) {
               bool nearby = false;
               for (const auto& p : picked) {
                   if (e.out == p.out && std::abs(e.cell % W_ - p.cell % W_) +
                       std::abs(e.cell / W_ - p.cell / W_) < 4) { nearby = true; break; }
               }
               if (nearby) continue;
               picked.push_back(e);
               if (picked.size() >= (expanded ? 24u : 12u)) break;
           }
           int approachDir = -1;
           for (const auto& e : picked) {
               if (elapsedMs() >= (longerBudget ? 30.0 : 12.0)) break;
               for (int a : {2, 4, 7, 11, 16}) {
                   for (int b : {2, 5, 9, 15}) {
                       for (int side : {0, 1}) {
                           const Leg prefix[2] = {{e.out, a}, {(e.out < 2 ? 2 : 0) + side, b}};
                           Leg route[6];
                           int count;
                           Sim s;
                           if (!completeLoop(prefix, 2, remaining - e.distance, route, count, e.cell, e.heading, e.distance) ||
                               !simulate(route, count, s, e.cell, e.heading, e.distance) || !pathSafe(s, e.distance)) continue;
                           double rate = exactGain(s) * s.riskFactor / (loopCost_ + s.turns + e.distance) * 0.94;
                           if (rate > bestRate) { bestRate = rate; approachDir = e.first; }
                       }
                   }
               }
           }
           return approachDir;
       }
       double estGain(const Sim& s) const {
           int x0 = s.minx, x1 = s.maxx, y0 = s.miny, y1 = s.maxy;
           int W1 = W_ + 1;
           return (ps_[(y1 + 1) * W1 + x1 + 1] - ps_[y0 * W1 + x1 + 1]
                 - ps_[(y1 + 1) * W1 + x0] + ps_[y0 * W1 + x0]) * 0.25;
       }
       bool consumePlan(const Leg* legs, int nl, int tx, int ty, Leg* out, int& outNl) const {
           // The stored route starts exactly one observed command ago.
           if (nl == 0) return false;
           const int d = legs[0].d;
           const int walked = std::abs(tx - planX0_) + std::abs(ty - planY0_);
           if (walked < 1 || walked > 2 || tx != planX0_ + walked * strat_detail::DX[d] ||
               ty != planY0_ + walked * strat_detail::DY[d]) return false;
           const int left = legs[0].len < 0 ? -1 : std::max(0, legs[0].len - walked);
           outNl = 0;
           if (left != 0) out[outNl++] = {d, left};
           for (int j = 1; j < nl; ++j) out[outNl++] = legs[j];
           return outNl > 0;
       }
       // Reposition inside our territory towards a productive place to start the
       // next loop. Straight-line depth and enemy arrival distinguish boundaries.
       int frontierMove() {
           std::array<bool, MAXC * 4> seen{};
           const int start = idx(meX_, meY_);
           int head = 0, tail = 1, bestDir = -1;
           int bestScore = -INF;
           routes_[0] = {start, meDir_, 0, -1, 0};
           seen[4 * start + meDir_] = true;
           while (head < tail) {
               const auto node = routes_[head++];
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1)) continue;
                   if (node.turns == 0 && !firstMoveSafe_[d]) continue;
                   const auto move = moveAt(node.cell, d, myHold_, node.turns);
                   if (move.last < 0 || trl_[move.first] == seat_ || trl_[move.last] == seat_) continue;
                   if (own_[move.first] == seat_ && own_[move.last] == seat_) {
                       int state = 4 * move.last + d;
                       if (!seen[state] && node.turns < 16) {
                           seen[state] = true;
                           routes_[tail++] = {move.last, d, node.turns + 1, node.turns ? node.firstDir : d, 0};
                       }
                       continue;
                   }
                   if (node.turns == 0 || node.cell == start || maxTurns_ - turnNo_ < node.turns + 3) continue;
                   const int safety = std::min(15, de_[move.last] - node.turns);
                   if (safety < (scoreLead_ > 0 ? 5 : 3)) continue;
                   int score = safety - 3 * node.turns;
                   if (raiding_) score -= 6 * std::min(100, raidDist_[move.first]);
                   int cell = node.cell;
                   for (int i = 0; i < 5; ++i) {
                       cell = moves_[cell][d].first;
                       if (cell < 0 || base_[cell] >= 0 || own_[cell] == seat_) break;
                       score += 3 + (terr_[cell] == T_KEY ? 3 : 0) + (own_[cell] == opp_ ? 1 : 0);
                   }
                   if (score > bestScore) { bestScore = score; bestDir = node.firstDir; }
               }
           }
           return bestDir;
       }
       bool stepSafe(int d) const {
           return firstMoveSafe_[d];
       }
#if MIRROR_P_ANNEAL_ITERS > 0
       void annealLoops(int limit, double& bestRate, int& bestDir, Leg* bestLegs, int& bestNl) {
           if (limit < 3) return;
           constexpr int cycle = 2400;
           std::uint64_t rng = 88172645463325252ULL + 0x9e3779b97f4a7c15ULL *
               (turnNo_ * MAXC + idx(meX_, meY_) + seat_);
           auto random = [&]() {
               rng ^= rng << 13;
               rng ^= rng >> 7;
               rng ^= rng << 17;
               return static_cast<std::uint32_t>(rng >> 32);
           };
           Leg current[6];
           int currentNl = 0;
           double currentRate = 0.0, temperature = 0.0;
           Sim sample;
           for (int i = 0; i < MIRROR_P_ANNEAL_ITERS && elapsedMs() < MIRROR_P_ANNEAL_MS; ++i) {
               if (i % cycle == 0) {
                   currentNl = bestNl;
                   std::copy_n(bestLegs, bestNl, current);
                   currentRate = bestNl > 0 && simulate(current, currentNl, sample) && pathSafe(sample)
                       ? exactGain(sample) * sample.riskFactor / (loopCost_ + sample.turns) : 0.0;
                   temperature = 0.14 * std::max(1.0, currentRate);
               } else {
                   temperature *= 0.9986;
               }

               Leg proposal[6];
               int count = currentNl;
               const unsigned operation = random() % 16;
               const int finite = count > 0 && current[count - 1].len < 0 ? count - 1 : count;
               if (operation < 2 || finite == 0) {
                   count = 3 + random() % 4;
                   int dir = random() % 4;
                   if (dir == (meDir_ ^ 1)) dir = meDir_;
                   for (int j = 0; j < count; ++j) {
                       proposal[j] = {dir, j == count - 1 ? -1 : 1 + int(random() % (j == 0 ? 30 : 19))};
                       dir = (dir < 2 ? 2 : 0) + (random() & 1);
                   }
               } else {
                   std::copy_n(current, count, proposal);
                   const int edge = random() % finite;
                   const int delta = 1 + int(random() % (operation < 6 ? 7 : 3));
                   proposal[edge].len += (random() & 1) ? delta : -delta;
                   if (proposal[edge].len < 1) continue;
                   if (operation == 2) proposal[edge].d ^= 1;
                   if (operation == 3) {
                       Leg repaired[6];
                       if (!completeLoop(proposal, edge + 1, limit, repaired, count)) continue;
                       std::copy_n(repaired, count, proposal);
                   }
               }
               if (!simulate(proposal, count, sample) || !sample.cap || sample.turns > limit || !pathSafe(sample)) continue;
               const double rate = exactGain(sample) * sample.riskFactor / (loopCost_ + sample.turns);
               if (rate > bestRate) {
                   bestRate = rate;
                   bestDir = proposal[0].d;
                   bestNl = count;
                   std::copy_n(proposal, count, bestLegs);
               }
               const double change = rate - currentRate;
               const double draw = double(random()) / 4294967296.0;
               if (change >= 0.0 || draw < std::exp(change / temperature)) {
                   currentRate = rate;
                   currentNl = count;
                   std::copy_n(proposal, count, current);
               }
           }
       }
#endif
       int decide() {
           int remaining = maxTurns_ - turnNo_ + 1;
           if (raiding_) buildRaidDist();
           // Cheap bounding-box score used before evaluating the actual capture.
           int W1 = W_ + 1;
           for (int y = 0; y < H_; ++y) {
               for (int x = 0; x < W_; ++x) {
                   int k = y * W_ + x;
                   ps_[(y + 1) * W1 + x + 1] = ps_[y * W1 + x + 1] + ps_[(y + 1) * W1 + x]
                                          - ps_[y * W1 + x] + int(4 * cellVal(k));
               }
           }
           buildRows();
           buildEnemyReach();
           for (int d = 0; d < 4; ++d) firstMoveSafe_[d] = firstMoveSurvives(d);
           minDe_ = INF;
           minDeTick_ = INF;
           for (int k : myTrail_) {
               minDe_ = std::min(minDe_, de_[k]);
               minDeTick_ = std::min(minDeTick_, deTick_[k]);
           }
           buildHomeDist();
           // commitment: while outside, the plan may never get longer than what is left
           if (!meAlive_ || meTl_ == 0) { committed_ = INF; planNl_ = 0; }
           int limitT = (meTl_ > 0) ? committed_ - 1 : INF;
#ifndef MIRROR_USE_LIMIT
           limitT = INF;
#endif
           if (limitT > remaining) limitT = remaining;
           // ---- loop candidates ----
           std::vector<Cand> cands;
           cands.reserve(4096);
           Sim s;
           const int A = 32, B = 26;
           for (int d1 = 0; d1 < 4; ++d1) {
               if (d1 == (meDir_ ^ 1)) continue;
               for (int a = 1; a <= A; ++a) {
                   for (int si = 0; si < 2; ++si) {
                       int sd = ((d1 < 2) ? 2 : 0) + si;
                       {
                           Cand c; c.nl = 2;
                           c.legs[0] = {d1, a}; c.legs[1] = {sd, -1};
                           if (simulate(c.legs, 2, s) && s.cap && s.turns <= limitT && pathSafe(s)) {
                               c.est = estGain(s) * s.riskFactor / (s.turns + loopCost_);
                               cands.push_back(c);
                           }
                       }
                       for (int b = 1; b <= B; ++b) {
                           Cand c; c.nl = 3;
                           c.legs[0] = {d1, a}; c.legs[1] = {sd, b}; c.legs[2] = {d1 ^ 1, -1};
                           if (simulate(c.legs, 3, s) && s.cap && s.turns <= limitT && pathSafe(s)) {
                               c.est = estGain(s) * s.riskFactor / (s.turns + loopCost_);
                               cands.push_back(c);
                           }
                       }
                   }
               }
           }
           int K = std::min<int>(MIRROR_P_TOPK, (int)cands.size());
           if (K > 0) {
               std::partial_sort(cands.begin(), cands.begin() + K, cands.end(),
                   [](const Cand& a, const Cand& b) { return a.est > b.est; });
           }
           double bestRate = 0;
           int bestDir = -1;
           Leg bestLegs[6]; int bestNl = 0;
           if constexpr (profile == Profile::C12 || expanded) {
               for (int d = 0; d < 4; ++d) {
                   if (!firstMoveSafe_[d]) continue;
                   for (int side : {0, 1}) {
                       const int across = (d < 2 ? 2 : 0) + side;
                       const int stride = expanded ? 2 : 3;
                       for (int a = 3; a <= 30; a += stride)
                           for (int b = 3; b <= 30; b += stride)
                               for (int offset : {-2, 0, 2}) {
                                   Leg loop[] = {{d, a}, {across, b}, {d ^ 1, a + offset}, {across ^ 1, -1}};
                                   if (!simulate(loop, 4, s) || s.turns > limitT || !pathSafe(s)) continue;
                                   const double rate = exactGain(s) * s.riskFactor / (loopCost_ + s.turns);
                                   if (rate <= bestRate) continue;
                                   bestRate = rate; bestDir = d; bestNl = 4;
                                   std::copy_n(loop, 4, bestLegs);
                               }
                   }
               }
           }
           if (planNl_ > 0 && meTl_ > 0) {
               Leg rem[6]; int remNl = 0;
               if (consumePlan(planLegs_, planNl_, meX_, meY_, rem, remNl) && remNl > 0) {
                   if (simulate(rem, remNl, s) && s.cap && s.turns <= limitT && pathSafe(s)) {
                       double g = exactGain(s);
                       double rate = g * s.riskFactor / (s.turns + loopCost_);
                       if (rate * 1.02 > bestRate) {
                           bestRate = rate * 1.02;
                           bestDir = rem[0].d;
                           bestNl = remNl;
                           std::copy_n(rem, remNl, bestLegs);
                       }
                   }
               }
           }
           for (int i = 0; i < K; ++i) {
               if (elapsedMs() > MIRROR_P_BUDGET_MS) break;
               Cand& c = cands[i];
               if (!simulate(c.legs, c.nl, s)) continue;
               if (!s.cap || s.turns > limitT || !pathSafe(s)) continue;
               double g = exactGain(s);
               double rate = g * s.riskFactor / (s.turns + loopCost_);
               if (rate > bestRate) {
                   bestRate = rate; bestDir = c.legs[0].d;
                   bestNl = c.nl; for (int j = 0; j < c.nl; ++j) bestLegs[j] = c.legs[j];
               }
           }
           auto considerReturn = [&](const Leg* prefix, int length) {
               Leg route[6];
               int count = 0;
               if (!completeLoop(prefix, length, limitT, route, count) ||
                   !simulate(route, count, s) || !pathSafe(s)) return;
               const double rate = exactGain(s) * s.riskFactor / (s.turns + loopCost_);
               if (rate > bestRate) {
                   bestRate = rate;
                   bestDir = route[0].d;
                   bestNl = count;
                   std::copy_n(route, count, bestLegs);
               }
           };
           if (meTl_ > 0) considerReturn(nullptr, 0);
           for (int d = 0; d < 4; ++d) {
               if (d == (meDir_ ^ 1)) continue;
               for (int length = 1; length <= 23 && elapsedMs() < (longerBudget ? 24.0 : 10.0); length += 2) {
                   Leg prefix[2] = {{d, length}, {0, 0}};
                   considerReturn(prefix, 1);
                   for (int side : {0, 1}) {
                       for (int lateral : {2, 5, 9, 15}) {
                           prefix[1] = {(d < 2 ? 2 : 0) + side, lateral};
                           considerReturn(prefix, 2);
                       }
                   }
               }
           }
           if (meTl_ == 0 && remaining > 4) {
               const int d = chooseLaunch(remaining, bestRate);
               if (d >= 0) { bestDir = d; bestNl = 0; }
           }
           // random / hill-climbing refinement with the remaining budget
           {
               auto& rs = randomState_;
               auto rnd = [&]() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs >> 11); };
               int iters = 0;
               while (iters < MIRROR_P_RAND_ITERS && elapsedMs() < MIRROR_P_RAND_MS) {
                   ++iters;
                   Leg lg[6]; int nl;
                   if (bestNl > 0 && (rnd() & 1)) {
                       nl = bestNl;
                       for (int j = 0; j < nl; ++j) lg[j] = bestLegs[j];
                       int m = rnd() % nl;
                       if (lg[m].len < 0) m = (nl >= 2) ? nl - 2 : 0;
                       if (lg[m].len < 0) continue;
                       int delta = (int)(rnd() % 7) - 3;
                       if (delta == 0) delta = 1;
                       lg[m].len += delta;
                       if (lg[m].len < 1) continue;
                       if (rnd() % 3 == 0 && nl >= 2) {  // second mutation
                           int m2 = rnd() % nl;
                           if (lg[m2].len > 0) { lg[m2].len += (int)(rnd() % 5) - 2; if (lg[m2].len < 1) continue; }
                       }
                   } else {
                       nl = 3 + rnd() % 3;
                       int d = rnd() % 4;
                       if (d == (meDir_ ^ 1)) d = meDir_;
                       lg[0] = {d, 1 + (int)(rnd() % 22)};
                       for (int j = 1; j < nl; ++j) {
                           int pd = lg[j - 1].d;
                           int nd = ((pd < 2) ? 2 : 0) + (rnd() & 1);
                           lg[j] = {nd, j == nl - 1 ? -1 : 1 + (int)(rnd() % 14)};
                       }
                   }
                   if (!simulate(lg, nl, s) || !s.cap || s.turns > limitT || !pathSafe(s)) continue;
                   double g = exactGain(s);
                   double rate = g * s.riskFactor / (s.turns + loopCost_);
                   if (rate > bestRate) {
                       bestRate = rate; bestDir = lg[0].d;
                       bestNl = nl; for (int j = 0; j < nl; ++j) bestLegs[j] = lg[j];
                   }
               }
           }
#if MIRROR_P_ANNEAL_ITERS > 0
           if (useAnneal_) annealLoops(limitT, bestRate, bestDir, bestLegs, bestNl);
#endif
           int bestL = 0;
           if (bestNl > 0) {
               if (simulate(bestLegs, bestNl, s)) bestL = s.turns; else bestL = INF;
           }
           int arrival = 0;
           if constexpr (rewards) {
               const int coreDir = approachCore(remaining, bestRate);
               if (coreDir >= 0) { bestDir = coreDir; bestNl = 0; bestL = INF; }
               const int attackDir = rewardIntercept(remaining, bestRate, arrival);
               if (attackDir >= 0) { bestDir = attackDir; bestNl = 0; bestL = arrival; }
           } else {
           const bool contested = recentLoss_ >= 15.0 || opTl_ >= 18;
           const bool intrusion = profile != Profile::V2 && invadedTrailValue_ >= 4;
           const int cutHorizon = intrusion ? 10 : (raiding_ ? (contested ? 4 : 1) : remaining);
           int attackDir = intercept(std::min(remaining, cutHorizon), arrival);
           bool patrol = false;
           if (attackDir < 0 && intrusion && meTl_ == 0) {
               attackDir = intercept(std::min(remaining, 8), arrival, true);
               patrol = attackDir >= 0;
           }
           if constexpr (profile == Profile::Core || profile == Profile::Adaptive) {
               const int coreDir = approachCore(remaining, bestRate);
               if (coreDir >= 0) { bestDir = coreDir; bestNl = 0; bestL = INF; }
           }
           if (attackDir >= 0) {
               double disrupted = MIRROR_P_KB + MIRROR_P_KW * opTl_ + 0.12 * std::min(1600, opTl_ * opTl_);
               if constexpr (profile != Profile::V2) disrupted += 3.0 * invadedTrailValue_;
               if (finals_) {
                   const int multiplier = scoreLead_ < 0 ? params_.bounty_comeback_mult : 1;
                   disrupted += std::min(params_.bounty_base_cap, opTl_ * params_.bounty_per_cell) * multiplier;
                   disrupted += 0.8 * enemyHold_;
               }
               if (patrol) disrupted *= 0.55;
               if (raiding_ && contested) disrupted *= 1.0 + std::min(0.60, recentLoss_ / 90.0);
               if (disrupted / (arrival + 2.0) > bestRate) {
                   bestDir = attackDir;
                   bestNl = 0;
                   bestL = arrival;
               }
           }
           }
#ifdef DEBUG
           if (turnNo_ >= MIRROR_DBG_T0 && turnNo_ < MIRROR_DBG_T1) {
               std::cerr << "E" << opX_ << ',' << opY_ << 'd' << opDir_ << " etl" << opTl_
                         << " t" << turnNo_ << " tl" << meTl_ << " pos " << meX_ << ',' << meY_
                         << " best " << bestDir << " rate " << bestRate << " nl " << bestNl
                         << " cands " << cands.size() << " minDe " << minDe_
                         << " limitT " << limitT << " bestL " << bestL << std::endl;
           }
#endif
           if (bestDir >= 0) {
               if (bestNl > 0) {
                   planNl_ = bestNl;
                   for (int j = 0; j < bestNl; ++j) planLegs_[j] = bestLegs[j];
                   planX0_ = meX_; planY0_ = meY_;
               } else {
                   planNl_ = 0;
               }
               committed_ = bestL;
               return bestDir;
           }
           planNl_ = 0;
           // ---- fallbacks ----
#ifdef DEBUG
           static int fbCount = 0;
           ++fbCount;
           if (turnNo_ % 5 == 0 && meTl_ == 0) {
               std::cerr << "FB t" << turnNo_ << " tl " << meTl_ << " pos " << meX_ << ',' << meY_
                         << " cands " << cands.size() << " limitT " << limitT << std::endl;
           }
#endif
           if (meTl_ == 0) {
               int d = frontierMove();
               if (d >= 0) return d;
           }
           {
               int bd = -1, bv = INF;
               for (int d = 0; d < 4; ++d) {
                   if (d == (meDir_ ^ 1)) continue;
                   int nx = meX_ + strat_detail::DX[d], ny = meY_ + strat_detail::DY[d];
                   if (!inb(nx, ny)) continue;
                   int k = ny * W_ + nx;
                   if (terr_[k] == T_WALL || trl_[k] == seat_) continue;
                   if (!stepSafe(d)) continue;
                   const int landing = moveAt(idx(meX_, meY_), d, myHold_).last;
                   int v = hd_[landing];
                   if (v < bv) { bv = v; bd = d; }
               }
               if (bd >= 0) return bd;
           }
           for (int d = 0; d < 4; ++d) {
               if (d == (meDir_ ^ 1)) continue;
               int nx = meX_ + strat_detail::DX[d], ny = meY_ + strat_detail::DY[d];
               if (inb(nx, ny) && terr_[ny * W_ + nx] != T_WALL && stepSafe(d)) return d;
           }
           return meDir_;
       }
       using Rows = std::array<std::uint64_t, 48>;
       Rows exterior(const Rows& wall) const {
           Rows reach{};
           std::uint64_t edge = edgeMask_;
           for (int y = 0; y < H_; ++y) {
               std::uint64_t fr = ~wall[y] & rowFull_;
               reach[y] = (y == 0 || y == H_ - 1) ? fr : (fr & edge);
           }
           bool ch = true;
           while (ch) {
               ch = false;
               for (int y = 0; y < H_; ++y) {
                   std::uint64_t fr = ~wall[y] & rowFull_;
                   std::uint64_t sd = reach[y] | (fr & ((y > 0 ? reach[y - 1] : 0ULL)
                                                     | (y + 1 < H_ ? reach[y + 1] : 0ULL)));
                   std::uint64_t nr = strat_detail::hfillFwd(sd, fr) | strat_detail::hfillRev(sd, fr);
                   if (nr != reach[y]) { reach[y] = nr; ch = true; }
               }
               for (int y = H_ - 1; y >= 0; --y) {
                   std::uint64_t fr = ~wall[y] & rowFull_;
                   std::uint64_t sd = reach[y] | (fr & ((y > 0 ? reach[y - 1] : 0ULL)
                                                     | (y + 1 < H_ ? reach[y + 1] : 0ULL)));
                   std::uint64_t nr = strat_detail::hfillFwd(sd, fr) | strat_detail::hfillRev(sd, fr);
                   if (nr != reach[y]) { reach[y] = nr; ch = true; }
               }
           }
           return reach;
       }
       void findPockets() {
           const auto outer = exterior(rOwn_);
           pocket_.fill(-1);
           for (int y = 0; y < H_; ++y) {
               auto enclosed = rowFull_ & ~(outer[y] | rOwn_[y]);
               while (enclosed) {
                   const int k = y * W_ + strat_detail::ctz64(enclosed);
                   enclosed &= enclosed - 1;
                   if (own_[k] < 0 && terr_[k] != T_WALL && base_[k] < 0) pocket_[k] = -2;
               }
           }
           for (int k = 0; k < tileCount_; ++k) {
               if (pocket_[k] != -2) continue;
               int head = 0, tail = 1;
               qbuf_[0] = k;
               pocket_[k] = k;
               while (head < tail) {
                   const int cell = qbuf_[head++];
                   for (const auto m : moves_[cell]) {
                       if (m.first < 0 || pocket_[m.first] != -2) continue;
                       pocket_[m.first] = k;
                       qbuf_[tail++] = m.first;
                   }
               }
           }
       }
       double exactGain(const Sim& s) {
           ++claimStamp_;
           Rows wall{};
           for (int y = 0; y < H_; ++y) wall[y] = rOwn_[y] | rTrl_[y];
           for (int k : myTrail_)
               if (pocket_[k] >= 0) touched_[pocket_[k]] = claimStamp_;
           double gain = constGain_;
           int rawFace = trailFace_;
           for (int i = 0; i < s.nt; ++i) {
               const int k = s.tcells[i];
               wall[k / W_] |= 1ULL << (k % W_);
               if (pocket_[k] >= 0) touched_[pocket_[k]] = claimStamp_;
               if (base_[k] >= 0) continue;
               gain += cellVal(k);
               rawFace += face(k);
           }
           const auto reach = exterior(wall);
           for (int y = 0; y < H_; ++y) {
               auto cells = ~wall[y] & rowFull_ & ~reach[y];
               while (cells) {
                   const int k = y * W_ + strat_detail::ctz64(cells);
                   cells &= cells - 1;
                   if (base_[k] >= 0 || terr_[k] == T_WALL) continue;
                   if (pocket_[k] >= 0 && touched_[pocket_[k]] != claimStamp_) continue;
                   gain += cellVal(k);
                   rawFace += face(k);
               }
           }
           if (s.coreAtClose) {
               const int rate = int(params_.core_closure_bonus_rate * 1000 + 0.5);
               const int bonus = rawFace * rate / 1000;
               gain += bonus * (rewards ? 1.35 : 1.0);
           }
           return gain;
       }
};

} // namespace foresight_mirror

using MirrorPlanner = foresight_mirror::FinalsPlanner<foresight_mirror::Profile::Adaptive, true, true>;

namespace strat_detail {
inline constexpr int DX[4] = {0, 0, -1, 1};
inline constexpr int DY[4] = {-1, 1, 0, 0};
inline constexpr char DC[4] = {'U', 'D', 'L', 'R'};
inline int dirIndex(char c) {
       switch (c) {
           case 'U': return 0;
           case 'D': return 1;
           case 'L': return 2;
           case 'R': return 3;
       }
       return 0;
}
inline std::uint64_t hfillFwd(std::uint64_t seed, std::uint64_t freeMask) {
       std::uint64_t g = seed, p = freeMask;
       g |= p & (g << 1); p &= p << 1;
       g |= p & (g << 2); p &= p << 2;
       g |= p & (g << 4); p &= p << 4;
       g |= p & (g << 8); p &= p << 8;
       g |= p & (g << 16); p &= p << 16;
       g |= p & (g << 32);
       return g;
}
inline std::uint64_t hfillRev(std::uint64_t seed, std::uint64_t freeMask) {
       std::uint64_t g = seed, p = freeMask;
       g |= p & (g >> 1); p &= p >> 1;
       g |= p & (g >> 2); p &= p >> 2;
       g |= p & (g >> 4); p &= p >> 4;
       g |= p & (g >> 8); p &= p >> 8;
       g |= p & (g >> 16); p &= p >> 16;
       g |= p & (g >> 32);
       return g;
}
inline int ctz64(std::uint64_t v) {
#if defined(_MSC_VER)
       unsigned long index;
       _BitScanForward64(&index, v);
       return static_cast<int>(index);
#else
       return __builtin_ctzll(v);
#endif
}
}  // namespace strat_detail
enum class Profile { C12, V3, B2, V2, Core, Tempo, Adaptive };

template<Profile profile, bool expanded = false, bool exposure = profile == Profile::B2,
         bool longerBudget = expanded, bool rewards = false>
class FinalsPlanner {
public:
       explicit FinalsPlanner(const bot_sdk::InitState& init) {
           auto opponent = init;
           opponent.seat = 1 - init.seat;
           mirror_ = std::make_unique<MirrorPlanner>(opponent, false);
           if (init.finals) params_ = init.finals->params;
           base_.fill(-1);
           W_ = init.map.size();
           H_ = W_;
           tileCount_ = W_ * H_;
           seat_ = init.seat;
           opp_ = 1 - seat_;
           maxTurns_ = init.max_turns;
           const auto& terrain = init.map.terrain();
           for (int y = 0; y < H_; ++y) {
               for (int x = 0; x < W_; ++x) {
                   int k = y * W_ + x;
                   char c = terrain[y][x];
                   terr_[k] = (c == '#') ? T_WALL : ((c == '*') ? T_KEY : T_FREE);
               }
           }
           for (const auto& zone : init.map.boost_zones()) {
               markers_.push_back(idx(zone.marker.x, zone.marker.y));
               for (const auto& p : zone.cells) {
                   if (inb(p.x, p.y)) boost_[p.y * W_ + p.x] = true;
               }
           }
           const auto& calib = init.map.calib();
           for (int s = 0; s < 2; ++s) {
               calibX_[s] = calib[s].x;
               calibY_[s] = calib[s].y;
               for (int y = calib[s].y - 1; y <= calib[s].y + 1; ++y) {
                   for (int x = calib[s].x - 1; x <= calib[s].x + 1; ++x) {
                       if (inb(x, y)) base_[y * W_ + x] = s;
                   }
               }
           }
           rowFull_ = (W_ >= 64) ? ~0ULL : ((1ULL << W_) - 1);
           edgeMask_ = 1ULL | (1ULL << (W_ - 1));
           visitStamp_ = 0;
           myTrail_.reserve(tileCount_);
           for (int k = 0; k < tileCount_; ++k) {
               for (int d = 0; d < 4; ++d) {
                   const int dx = strat_detail::DX[d], dy = strat_detail::DY[d];
                   const int x = k % W_ + dx, y = k / W_ + dy;
                   auto& move = moves_[k][d];
                   if (!inb(x, y) || terr_[idx(x, y)] == T_WALL) continue;
                   move.first = idx(x, y);
                   auto& fast = doubleMoves_[k][d];
                   fast.first = move.first;
                   if (inb(x + dx, y + dy) && terr_[idx(x + dx, y + dy)] != T_WALL)
                       fast.last = idx(x + dx, y + dy);
                   move.last = boost_[k] ? fast.last : move.first;
               }
           }
           std::array<int, MAXC> coreDistance{}, mine{}, theirs{};
           fillMapDistances(markers_, coreDistance);
           markerDistance_.resize(markers_.size());
           for (std::size_t m = 0; m < markers_.size(); ++m)
               fillMapDistances({markers_[m]}, markerDistance_[m]);
           fillMapDistances({idx(calibX_[seat_], calibY_[seat_])}, mine);
           fillMapDistances({idx(calibX_[opp_], calibY_[opp_])}, theirs);
           for (int k = 0; k < tileCount_; ++k) {
               const int balance = std::abs(mine[k] - theirs[k]);
               strategic_[k] = std::max(0.0, 1.0 - coreDistance[k] / 14.0)
                   + 0.45 * std::max(0.0, 1.0 - balance / 19.0);
           }
       }
       std::string act(const bot_sdk::TurnState& state) {
           turnStarted_ = std::chrono::steady_clock::now();
           readState(state);
           followMirror(state);
           t0_ = std::chrono::steady_clock::now();
           if (!meAlive_ || (transit_.kind != TransitKind::None &&
               (expectedLanding_ != idx(meX_, meY_) || expectedHeading_ != meDir_))) transit_ = {};
           if (meAlive_) lastVisit_[idx(meX_, meY_)] = turnNo_;
           int d;
           if (!meAlive_) {
               planNl_ = 0;
               committed_ = INF;
               d = meDir_;
           } else {
               d = decide();
               if (!firstMoveSafe_[d]) {
                   int alternative = -1, best = -INF;
                   for (int dir = 0; dir < 4; ++dir) {
                       if (!firstMoveSafe_[dir]) continue;
                       const auto m = moveAt(idx(meX_, meY_), dir, myHold_);
                       const int value = (own_[m.last] == seat_ ? 40 : 0) +
                           std::min(20, de_[m.last]) - std::min(100, hd_[m.last]);
                       if (value > best) { best = value; alternative = dir; }
                   }
                   if (alternative >= 0) { d = alternative; planNl_ = 0; committed_ = INF; transit_ = {}; }
               }
           }
           return std::string(1, strat_detail::DC[d]);
       }
private:
       // ================= constants =================
       static constexpr int MAXC = 41 * 41;
       static constexpr int MAXP = 42 * 42;
       static constexpr int MAXL = 300;
       static constexpr int INF = 1000000000;
       static constexpr int T_FREE = 0;
       static constexpr int T_WALL = 1;
       static constexpr int T_KEY = 2;
       struct Leg {
           int d;
           int len;  // <0: until capture
       };
       struct Sim {
           int n;
           int turns;
           bool cap;
           bool coreAtClose;
           int pickupCredit;
           int nt;
           int tcells[MAXL];
           int drawnTick[MAXL];
           int closeTick;
           int firstDir;
           double riskFactor;
           int minx, maxx, miny, maxy;
       };
       struct Cand {
           double est;
           Leg legs[6];
           int nl;
       };
       // ================= static map =================
       int W_ = 0, H_ = 0, tileCount_ = 0;
       int seat_ = 0, opp_ = 1;
       int maxTurns_ = 600;
       double loopCost_ = P_C0;
       int calibX_[2]{}, calibY_[2]{};
       std::array<int, MAXC> base_{}, terr_{};
       std::array<bool, MAXC> boost_{};
       std::vector<int> markers_;
       std::vector<std::array<int, MAXC>> markerDistance_;
       const std::array<int, MAXC>* forecastDistance_ = nullptr;
       std::array<double, MAXC> strategic_{}, captureValue_{};
       std::uint64_t rowFull_ = 0, edgeMask_ = 0;
       // ================= per-turn state =================
       int turnNo_ = 0;
       std::array<int, MAXC> own_{}, trl_{};
       int meX_ = 0, meY_ = 0, meDir_ = 0;
       bool meAlive_ = false;
       int opX_ = 0, opY_ = 0, opDir_ = 0;
       bool opAlive_ = false;
       int opRestart_ = 0;
       double cutOpportunities_ = 0.0;
       double cutAttempts_ = 0.0;
       int meTl_ = 0, opTl_ = 0;
       std::vector<int> myTrail_;
       // ================= derived per turn =================
       std::array<int, MAXC> de_{};        // opponent rounds to reach each cell
       std::array<int, MAXC> deTick_{};
#ifdef P_NEURAL
       std::array<double, MAXC> enemyReachLikelihood_{};
#endif
       std::array<bool, 4> firstMoveSafe_{};
       struct Move { int first = -1, last = -1; };
       struct RouteNode { int cell, heading, turns, firstDir, deadline, parent = -1; };
       enum class TransitKind { None, Launch, Frontier, Core, Comet };
       struct Transit {
           TransitKind kind = TransitKind::None;
           std::uint64_t commands = 0;
           int turns = 0, target = -1, exit = -1, loopCount = 0;
           std::array<Leg, 6> loop{};
           int pickupIn = -1;
       };
       Transit transit_{};
       Transit proposal_{};
       int expectedLanding_ = -1, expectedHeading_ = -1;
       std::array<int, MAXC> lastVisit_{};
       std::array<std::array<Move, 4>, MAXC> moves_{}, doubleMoves_{};
       bot_sdk::FinalsParams params_{};
       int myHold_ = 0, enemyHold_ = 0, coreCell_ = -1, spawnDelay_ = 0;
       int watchedCore_ = -1, lastRaceEta_ = INF;
       double enemyTracks_ = 0.5;
       int cometGrace_ = 2;
       bool finals_ = false;
       // A source enclosed by old territory only pays out when its component is touched.
       std::array<int, MAXC> pocket_{}, touched_{};
       int claimStamp_ = 0, trailFace_ = 0;
       std::array<RouteNode, MAXC * 4> routes_{};
       std::array<int, MAXC> hd_{};       // distance to my territory in cells
       std::array<int, MAXC> raidDist_{}; // map distance to capturable enemy land
       std::array<int, MAXP> ps_{};
       std::array<std::uint64_t, 48> rOwn_{}, rTrl_{};
       std::array<int, MAXC> visit_{};
       int visitStamp_ = 0;
       int enemyHomeTick_ = INF;
       int invadedTrailValue_ = 0;
       int scoreLead_ = 0;
       bool raiding_ = false;
       std::array<int, MAXC> lostUntil_{};
       double recentLoss_ = 0.0;
       double raidWeight_ = 9.0;
       int minDe_ = INF;
       int minDeTick_ = INF;
       double constGain_ = 0;
       std::array<int, MAXC> qbuf_{};
       // ================= plan =================
       Leg planLegs_[6]{};
       int planNl_ = 0;
       int planX0_ = 0, planY0_ = 0;
       int committed_ = INF;
       std::unique_ptr<MirrorPlanner> mirror_;
       foresight_mirror::Forecast forecast_{};
       double mirrorHits_ = 1.0, mirrorSamples_ = 2.0;
       int previousGuess_ = -1, previousGuessTurn_ = -1;
       std::chrono::steady_clock::time_point turnStarted_{};
       void followMirror(const bot_sdk::TurnState& state) {
           if (opAlive_ && previousGuessTurn_ == turnNo_ - 1) {
               mirrorHits_ = 0.97 * mirrorHits_ + (previousGuess_ == opDir_ ? 1.0 : 0.0);
               mirrorSamples_ = 0.97 * mirrorSamples_ + 1.0;
           }
           const auto command = mirror_->act(state);
           forecast_ = {};
           if (!opAlive_) return;
           previousGuess_ = strat_detail::dirIndex(command[0]);
           previousGuessTurn_ = turnNo_;
           if (mirrorSamples_ >= 11.0 && mirrorHits_ / mirrorSamples_ >= 0.61)
               forecast_ = mirror_->forecast(previousGuess_);
       }
       std::chrono::steady_clock::time_point t0_{};
       double elapsedMs() const {
           const auto now = std::chrono::steady_clock::now();
           const double own = std::chrono::duration<double, std::milli>(now - t0_).count();
           const double total = std::chrono::duration<double, std::milli>(now - turnStarted_).count();
           return std::max(own, total - 53.0);
       }
       // ================= helpers =================
       bool inb(int x, int y) const { return x >= 0 && y >= 0 && x < W_ && y < H_; }
       int idx(int x, int y) const { return y * W_ + x; }
       Move moveAt(int cell, int direction, int hold, int elapsed = 0) const {
           return hold > elapsed ? doubleMoves_[cell][direction] : moves_[cell][direction];
       }
       bool availableCore(int cell, int elapsed) const {
           return cell == coreCell_ && elapsed >= spawnDelay_;
       }
       int face(int k) const { return terr_[k] == T_KEY ? 3 : 1; }
       void fillMapDistances(const std::vector<int>& starts, std::array<int, MAXC>& distance) {
           distance.fill(INF);
           int head = 0, tail = 0;
           for (int k : starts) {
               distance[k] = 0;
               qbuf_[tail++] = k;
           }
           while (head < tail) {
               const int k = qbuf_[head++];
               for (const auto& move : moves_[k]) {
                   const int next = move.first;
                   if (next < 0 || distance[next] != INF) continue;
                   distance[next] = distance[k] + 1;
                   qbuf_[tail++] = next;
               }
           }
       }
       // Learn from turns where the opponent had an immediate, surviving cut.
       void observeCutChoice(const bot_sdk::TurnState& st) {
           if (st.turn != turnNo_ + 1 || !opAlive_ || meTl_ == 0) return;
           const int start = idx(opX_, opY_);
           const int chosen = strat_detail::dirIndex(st.beams[opp_].dir);
           bool opportunity = false;
           bool attempted = false;
           for (int d = 0; d < 4; ++d) {
               if (d == (opDir_ ^ 1)) continue;
               const auto m = moveAt(start, d, enemyHold_);
               if (m.last < 0 || trl_[m.first] == opp_) continue;
               const bool home = own_[m.first] == opp_;
               if (!home && trl_[m.last] == opp_) continue;
               if (trl_[m.first] != seat_ && trl_[m.last] != seat_) continue;
               opportunity = true;
               attempted |= d == chosen;
           }
           if (!opportunity) return;
           cutOpportunities_ = 0.93 * cutOpportunities_ + 1.0;
           cutAttempts_ = 0.93 * cutAttempts_ + (attempted ? 1.0 : 0.0);
       }
       void readState(const bot_sdk::TurnState& st) {
           if constexpr (exposure) observeCutChoice(st);
           finals_ = st.finals.has_value();
           myHold_ = enemyHold_ = 0;
           coreCell_ = -1;
           spawnDelay_ = 0;
           forecastDistance_ = nullptr;
           if (st.finals) {
               const auto& core = st.finals->core;
               if (core.holder == seat_) myHold_ = core.hold_left;
               if (core.holder == opp_) enemyHold_ = core.hold_left;
               if (core.pos && (core.state == "on_ground" || core.state == "forecast")) {
                   coreCell_ = idx(core.pos->x, core.pos->y);
                   spawnDelay_ = core.respawn_in;
                   for (std::size_t m = 0; m < markers_.size(); ++m)
                       if (markers_[m] == coreCell_) forecastDistance_ = &markerDistance_[m];
               }
           }
           turnNo_ = st.turn;
           if constexpr (profile == Profile::Adaptive) {
               const int remaining = maxTurns_ - turnNo_ + 1;
               loopCost_ = (myHold_ > 0 || remaining <= 35) ? 13.0 : 25.0;
               if (myHold_ > 0) loopCost_ = std::clamp(0.34 * myHold_, 6.0, 15.0);
           }
           if constexpr (rewards) {
               // Faster banking when the core window is closing or the game is ending.
               const int remaining = maxTurns_ - turnNo_ + 1;
               if (myHold_ > 0 || remaining <= 35) {
                   const int bankWindow = std::min(remaining, myHold_ > 0 ? myHold_ : remaining);
                   loopCost_ = std::clamp(0.60 * bankWindow, 5.0, 18.0);
               }
           }
           scoreLead_ = st.score[seat_] - st.score[opp_];
           int lostValue = 0;
           int enemyLand = 0;
           for (int y = 0; y < H_; ++y) {
               const std::string& orow = st.owner[y];
               const std::string& crow = st.contour[y];
               for (int x = 0; x < W_; ++x) {
                   int k = y * W_ + x;
                   char o = orow[x];
                   const int previous = own_[k];
                   own_[k] = (o == '.') ? -1 : o - '0';
                   if (base_[k] < 0 && own_[k] == opp_) {
                       ++enemyLand;
                       if (turnNo_ > 1 && previous == seat_) {
                           lostUntil_[k] = turnNo_ + 36;
                           lostValue += terr_[k] == T_KEY ? 3 : 1;
                       }
                   }
                   char c = crow[x];
                   trl_[k] = (c == '.') ? -1 : c - '0';
               }
           }
           recentLoss_ = 0.97 * recentLoss_ + lostValue;
           raiding_ = turnNo_ > 24 || lostValue >= 12;
           // Prefer building toward the frontier until there is enough enemy
           // land to contest. A recent loss temporarily makes recovery pay more.
           raidWeight_ = (enemyLand >= 24 ? 3.9 : 2.8) +
                         std::clamp(recentLoss_ / 42.0, 0.0, 1.6) +
                         std::clamp(-scoreLead_ / 850.0, -0.45, 0.75);
           const auto& me = st.beams[seat_];
           const auto& op = st.beams[opp_];
           meX_ = me.x; meY_ = me.y; meDir_ = strat_detail::dirIndex(me.dir); meAlive_ = me.alive;
           opX_ = op.x; opY_ = op.y; opDir_ = strat_detail::dirIndex(op.dir); opAlive_ = op.alive;
           opRestart_ = op.restart_in;
           meTl_ = 0; opTl_ = 0; invadedTrailValue_ = 0;
           myTrail_.clear();
           for (int k = 0; k < tileCount_; ++k) {
               if (trl_[k] == seat_) { ++meTl_; myTrail_.push_back(k); }
               else if (trl_[k] == opp_) {
                   ++opTl_;
                   if (own_[k] == seat_ && base_[k] < 0)
                       invadedTrailValue_ += terr_[k] == T_KEY ? 3 : 1;
               }
           }
       }
       void buildRows() {
           for (int y = 0; y < H_; ++y) {
               std::uint64_t o = 0, t = 0;
               for (int x = 0; x < W_; ++x) {
                   int k = y * W_ + x;
                   if (own_[k] == seat_) o |= 1ULL << x;
                   if (trl_[k] == seat_) t |= 1ULL << x;
               }
               rOwn_[y] = o;
               rTrl_[y] = t;
           }
           constGain_ = 0;
           trailFace_ = 0;
           for (int k : myTrail_) {
               constGain_ += cellVal(k);
               if (cellVal(k) > 0) trailFace_ += face(k);
           }
           findPockets();
       }
       double cellVal(int k) const { return captureValue_[k]; }
       void priceTerritory(int remaining) {
           const double future = std::clamp((remaining - 15) / 170.0, 0.0, 1.0);
           const double coreControl = turnNo_ < 130 ? 4.3 : 1.6;
           const double announced = !forecastDistance_ ? 0.0 :
               (own_[coreCell_] == seat_ ? 1.0 : (own_[coreCell_] == opp_ ? 1.9 : 3.6));
           for (int k = 0; k < tileCount_; ++k) {
               double value = 0.0;
               if (base_[k] < 0 && terr_[k] != T_WALL && own_[k] != seat_) {
                   if (own_[k] == opp_) {
                       const double recovery = lostUntil_[k] > turnNo_ ? 0.45 : 0.0;
                       value = face(k) * (2.0 + future * (raidWeight_ + recovery - 2.0));
                   } else {
                       const double frontier = raiding_ ? 0.95 / (1.0 + 0.18 * raidDist_[k]) : 0.0;
                       value = face(k) * (1.0 + future * frontier);
                   }
                   value += future * coreControl * strategic_[k];
                   if (announced > 0.0) {
                       const int distance = (*forecastDistance_)[k];
                       value += future * announced * std::max(0.0, 1.0 - distance / 10.0);
                   }
               }
               captureValue_[k] = value;
           }
       }
       void buildRaidDist() {
           raidDist_.fill(INF);
           int head = 0, tail = 0;
           for (int k = 0; k < tileCount_; ++k) {
               if (own_[k] == opp_ && base_[k] < 0) {
                   raidDist_[k] = 0;
                   qbuf_[tail++] = k;
               }
           }
           if (tail == 0) {
               const int spawn = idx(calibX_[opp_], calibY_[opp_]);
               raidDist_[spawn] = 0;
               qbuf_[tail++] = spawn;
           }
           while (head < tail) {
               const int k = qbuf_[head++];
               for (const Move& move : moves_[k]) {
                   const int n = move.first;
                   if (n < 0 || raidDist_[n] != INF) continue;
                   raidDist_[n] = raidDist_[k] + 1;
                   qbuf_[tail++] = n;
               }
           }
       }
       // A graph edge is one whole command. A beam can sweep an intermediate
       // cell even when its second step hits a wall. Only landings enter the queue.
#ifdef P_NEURAL
       std::array<double, 4> predictEnemyCommands(int start, int heading) const {
           std::array<double, 4> logits{}, probability{};
           std::array<bool, 4> valid{};
           double maximum = -1e9;
           const auto distance = [&](int k) {
               return std::abs(k % W_ - meX_) + std::abs(k / W_ - meY_);
           };
           for (int d = 0; d < 4; ++d) {
               if (d == (heading ^ 1)) continue;
               const auto m = moveAt(start, d, enemyHold_);
               if (m.last < 0 || trl_[m.first] == opp_ ||
                   (own_[m.first] != opp_ && trl_[m.last] == opp_)) continue;
               const bool closed = opTl_ > 0 && (own_[m.first] == opp_ || own_[m.last] == opp_);
               int runway = 0, ahead = m.last;
               for (int j = 0; j < 6; ++j) {
                   ahead = moves_[ahead][d].first;
                   if (ahead < 0 || (!closed && trl_[ahead] == opp_)) break;
                   ++runway;
               }
               const double features[] = {
                   double(d == heading), double(own_[m.first] == opp_), double(own_[m.last] == opp_),
                   double(closed), double(trl_[m.first] == seat_ || trl_[m.last] == seat_),
                   std::min(opTl_, 24) / 24.0, std::min(meTl_, 24) / 24.0,
                   std::min(24, distance(m.last)) / 24.0, (distance(start) - distance(m.last)) / 2.0,
                   double(terr_[m.last] == T_KEY), double(boost_[m.last]), runway / 6.0,
               };
               logits[d] = neural_model::score(features);
               valid[d] = true;
               maximum = std::max(maximum, logits[d]);
           }
           double sum = 0.0;
           for (int d = 0; d < 4; ++d) {
               if (valid[d]) sum += probability[d] = std::exp(logits[d] - maximum);
           }
           if (sum > 0.0)
               for (double& p : probability) p /= sum;
           return probability;
       }
#endif
       void buildEnemyReach() {
           const int start = opAlive_ ? idx(opX_, opY_) : idx(calibX_[opp_], calibY_[opp_]);
           const int heading = opAlive_ ? opDir_ : opp_;
           const int delay = opAlive_ ? 0 : opRestart_;
           std::array<bool, MAXC * 4> seen{};
           std::fill(de_.begin(), de_.end(), INF);
           deTick_.fill(INF);
           de_[start] = delay;
#ifdef P_NEURAL
           enemyReachLikelihood_.fill(0.0);
           const auto enemyCommands = opAlive_ ? predictEnemyCommands(start, heading) : std::array<double, 4>{};
           const auto noteArrival = [&](int cell, int tick, int firstDir) {
               const double p = enemyCommands[firstDir];
               if (tick < deTick_[cell]) enemyReachLikelihood_[cell] = p;
               else if (tick == deTick_[cell])
                   enemyReachLikelihood_[cell] = std::max(p, enemyReachLikelihood_[cell]);
           };
#endif
           enemyHomeTick_ = own_[start] == opp_ ? 2 * delay : INF;
           int head = 0, tail = 1;
           routes_[0] = {start, heading, delay, -1, 0};
           seen[4 * start + heading] = true;
           while (head < tail) {
               const auto node = routes_[head++];
               const int turn = node.turns + 1, tick = 2 * turn - 1;
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1)) continue;
                   const auto move = moveAt(node.cell, d, enemyHold_, node.turns);
                   if (move.first < 0 || (trl_[move.first] == opp_ && tick <= enemyHomeTick_)) continue;
                   de_[move.first] = std::min(de_[move.first], turn);
#ifdef P_NEURAL
                   const int firstDir = node.firstDir < 0 ? d : node.firstDir;
                   noteArrival(move.first, tick, firstDir);
#endif
                   deTick_[move.first] = std::min(deTick_[move.first], tick);
                   if (own_[move.first] == opp_) enemyHomeTick_ = std::min(enemyHomeTick_, tick);
                   if (move.last < 0) continue;
                   if (move.last != move.first) {
                       if (trl_[move.last] == opp_ && tick + 1 <= enemyHomeTick_) continue;
                       de_[move.last] = std::min(de_[move.last], turn);
#ifdef P_NEURAL
                       noteArrival(move.last, tick + 1, firstDir);
#endif
                       deTick_[move.last] = std::min(deTick_[move.last], tick + 1);
                       if (own_[move.last] == opp_) enemyHomeTick_ = std::min(enemyHomeTick_, tick + 1);
                   }
                   int state = 4 * move.last + d;
                   if (seen[state]) continue;
                   seen[state] = true;
                   routes_[tail++] = {move.last, d, turn, node.firstDir < 0 ? d : node.firstDir, 0};
               }
           }
       }
       void buildHomeDist() {
           int qh = 0, qt = 0;
           for (int k = 0; k < tileCount_; ++k) {
               hd_[k] = INF;
               if (own_[k] == seat_) { hd_[k] = 0; qbuf_[qt++] = k; }
           }
           while (qh < qt) {
               int k = qbuf_[qh++];
               int x = k % W_, y = k / W_;
               for (int d = 0; d < 4; ++d) {
                   int nx = x + strat_detail::DX[d], ny = y + strat_detail::DY[d];
                   if (!inb(nx, ny)) continue;
                   int nk = ny * W_ + nx;
                   if (terr_[nk] == T_WALL || trl_[nk] == seat_ || hd_[nk] != INF) continue;
                   hd_[nk] = hd_[k] + 1;
                   qbuf_[qt++] = nk;
               }
           }
       }
       // Search for a cut before the opponent can close. Remember when the
       // earliest exposed cell on this route can be reached by the opponent.
       int intercept(int remaining, int& arrival, bool patrol = false) {
           if (!opAlive_ || opTl_ == 0) return -1;
           const int deadline = enemyHomeTick_ + (patrol ? 8 : 0);
           const int horizon = std::min({remaining, (deadline + 1) / 2, minDe_ - 1});
           if (horizon < 1) return -1;
           std::array<bool, MAXC * 4> seen{};
           const int start = idx(meX_, meY_);
           int head = 0, tail = 1;
           routes_[0] = {start, meDir_, 0, -1, horizon};
           seen[4 * start + meDir_] = true;
           while (head < tail) {
               const auto node = routes_[head++];
               const int t = node.turns + 1;
               if (t > node.deadline) continue;
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1)) continue;
                   if (node.turns == 0 && !firstMoveSafe_[d]) continue;
                   const auto move = moveAt(node.cell, d, myHold_, node.turns);
                   if (move.last < 0 || trl_[move.first] == seat_ || trl_[move.last] == seat_) continue;
                   // A speculative approach must stay on friendly ground for the whole turn.
                   if (patrol && (own_[move.first] != seat_ || own_[move.last] != seat_)) continue;
                   const int first = node.turns == 0 ? d : node.firstDir;
                   int safeUntil = node.deadline;
                   for (int step = 0; step < (move.first == move.last ? 1 : 2); ++step) {
                       const int cell = step == 0 ? move.first : move.last;
                       if (trl_[cell] == opp_ && 2 * t - 1 + step <= deadline) {
                           arrival = t;
                           return first;
                       }
                       if (own_[cell] != seat_) safeUntil = std::min(safeUntil, de_[cell] - 1);
                       if (safeUntil < t) break;
                   }
                   int state = 4 * move.last + d;
                   if (t >= safeUntil || seen[state]) continue;
                   seen[state] = true;
                   routes_[tail++] = {move.last, d, t, first, safeUntil};
               }
           }
           return -1;
       }
       struct CutOutcome {
           bool alive;
           int victimTrail;
           int stolenTurns;
       };
       CutOutcome simulateCutRound(int direction, int reply) const {
           int cell[2] = {idx(meX_, meY_), idx(opX_, opY_)};
           const Move orders[2] = {moveAt(cell[0], direction, myHold_), moveAt(cell[1], reply, enemyHold_)};
           const int sides[2] = {seat_, opp_};
           const bool fast[2] = {boost_[cell[0]] || myHold_ > 0, boost_[cell[1]] || enemyHold_ > 0};
           bool alive[2] = {true, true}, cleared[2] = {};
           int marked[2] = {-1, -1};
           int contour[2] = {meTl_, opTl_};
           int holder = enemyHold_ > 0 ? opp_ : (myHold_ > 0 ? seat_ : -1);
           int holding = enemyHold_;
           int victimTrail = 0;
           for (int step = 0; step < 2; ++step) {
               bool moving[2] = {};
               int target[2] = {cell[0], cell[1]};
               for (int s = 0; s < 2; ++s) {
                   moving[s] = alive[s] && (step == 0 || fast[s]);
                   if (!moving[s]) continue;
                   target[s] = step == 0 ? orders[s].first : orders[s].last;
                   if (target[s] < 0) moving[s] = alive[s] = false;
               }
               const bool same = (moving[0] || moving[1]) && alive[0] && alive[1] && target[0] == target[1];
               const bool swap = moving[0] && moving[1] && target[0] == cell[1] && target[1] == cell[0];
               if (same || swap) {
                   for (int s = 0; s < 2; ++s)
                       if (base_[target[s]] != sides[s]) moving[s] = alive[s] = false;
               }
               bool eliminated[2] = {};
               for (int s = 0; s < 2; ++s) {
                   if (!moving[s]) continue;
                   cell[s] = target[s];
                   const int trail = cell[s] == marked[0] ? seat_ :
                       (cell[s] == marked[1] ? opp_ : trl_[cell[s]]);
                   for (int t = 0; t < 2; ++t) {
                       if (!alive[t] || trail != sides[t] || (cleared[t] && cell[s] != marked[t])) continue;
                       eliminated[t] = true;
                       if (s == 0 && t == 1) victimTrail = contour[1];
                   }
               }
               for (int s = 0; s < 2; ++s) alive[s] = alive[s] && !eliminated[s];
               if (!alive[0]) break;
               for (int s = 0; s < 2; ++s) {
                   if (!alive[s] || !moving[s]) continue;
                   if (holder < 0 && availableCore(cell[s], 0)) {
                       holder = sides[s];
                       holding = params_.core_hold_turns + 1;
                   }
                   if (step == 1 || !alive[1]) continue;
                   if (own_[cell[s]] != sides[s]) {
                       marked[s] = cell[s];
                       ++contour[s];
                   } else if (contour[s] > 0) {
                       cleared[s] = true;
                       contour[s] = 0;
                   }
               }
               // A closure that takes a head's tile can create a new contour at that head.
               // Treat that second-step interaction as uncertain for tactical cuts.
               if (step == 0 && alive[1] && cleared[1] && fast[0] && fast[1] &&
                   marked[0] < 0 && base_[cell[0]] < 0 && orders[1].last == cell[0])
                   return {false, 0, 0};
           }
           return {alive[0], victimTrail, victimTrail > 0 && holder == opp_ ? std::max(0, holding - 1) : 0};
       }
       int bounty(int contour) const {
           const int multiplier = scoreLead_ < 0 ? params_.bounty_comeback_mult : 1;
           return std::min(params_.bounty_base_cap, params_.bounty_per_cell * contour) * multiplier;
       }
       double coreValue(int hold, int remaining, int cell) const {
           const int home = hd_[cell];
           const int usable = std::min(hold, remaining) - std::max(3, (home + 1) / 2 + 2);
           if (usable <= 0) return 0;
           int safeExits = 0;
           for (const Move& move : doubleMoves_[cell]) {
               if (move.last >= 0 && trl_[move.first] != seat_ && trl_[move.last] != seat_ &&
                   deTick_[move.last] > 4 && hd_[move.last] <= 6) ++safeExits;
           }
           return (0.80 + 0.18 * safeExits) * usable;
       }
       int rewardIntercept(int remaining, double& bestRate, int& arrival) {
           if (!opAlive_) return -1;
           int bestDir = -1;
           const int start = idx(meX_, meY_);
           const double defense = std::min(40.0, 0.75 * opTl_ + 1.5 * invadedTrailValue_);
           for (int d = 0; d < 4; ++d) {
               if (!firstMoveSafe_[d]) continue;
               const auto move = moveAt(start, d, myHold_);
               if (trl_[move.first] != opp_ && trl_[move.last] != opp_) {
                   if (move.first == move.last || deTick_[move.last] != 1) continue;
               }
               double payoff = 0;
               int replies = 0;
               bool safe = true;
               for (int reply = 0; reply < 4; ++reply) {
                   if (reply == (opDir_ ^ 1)) continue;
                   ++replies;
                   const CutOutcome outcome = simulateCutRound(d, reply);
                   if (!outcome.alive) { safe = false; break; }
                   if (outcome.victimTrail > 0) {
                       payoff += bounty(outcome.victimTrail) + defense +
                           coreValue(outcome.stolenTurns, remaining - 1, move.last);
                   }
               }
               const double rate = payoff / (replies * (remaining <= 8 ? 1.5 : 2.5));
               if (safe && rate > bestRate) {
                   bestRate = rate;
                   bestDir = d;
                   arrival = 1;
               }
           }
           // Later cuts must intercept the known trail strictly before the first
           // possible enemy closure, and account for the complete attacking command.
           if (opTl_ == 0) return bestDir;
           const int horizon = std::min({remaining, 4, enemyHomeTick_ / 2});
           if (horizon < 2) return bestDir;
           std::array<bool, MAXC * 4> seen{};
           int head = 0, tail = 1;
           routes_[0] = {start, meDir_, 0, -1, std::min(horizon, minDe_ - 1)};
           seen[4 * start + meDir_] = true;
           while (head < tail) {
               const auto node = routes_[head++];
               const int turn = node.turns + 1;
               if (turn > node.deadline) continue;
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1) || (turn == 1 && !firstMoveSafe_[d])) continue;
                   const auto move = moveAt(node.cell, d, myHold_, node.turns);
                   if (move.last < 0 || trl_[move.first] == seat_ || trl_[move.last] == seat_) continue;
                   const int first = turn == 1 ? d : node.firstDir;
                   bool hit = false;
                   int deadline = node.deadline;
                   const int steps = move.first == move.last ? 1 : 2;
                   for (int step = 0; step < steps; ++step) {
                       const int cell = step ? move.last : move.first;
                       const int tick = 2 * turn - 1 + step;
                       if (deTick_[cell] <= tick) { deadline = 0; break; }
                       if (trl_[cell] == opp_ && tick < enemyHomeTick_) hit = true;
                       if (own_[cell] != seat_) deadline = std::min(deadline, de_[cell] - 1);
                   }
                   if (turn > deadline) continue;
                   if (hit) {
                       if (turn == 1) continue;
                       const double rate = (bounty(opTl_) + defense +
                           coreValue(enemyHold_ - turn, remaining - turn, move.last)) /
                           (2.0 * turn + 1.5);
                       if (rate > bestRate) {
                           bestRate = rate;
                           bestDir = first;
                           arrival = turn;
                       }
                       continue;
                   }
                   const int key = 4 * move.last + d;
                   if (turn >= deadline || seen[key]) continue;
                   seen[key] = true;
                   routes_[tail++] = {move.last, d, turn, first, deadline};
               }
           }
           return bestDir;
       }
       bool simulate(const Leg* legs, int nl, Sim& s, int start = -1, int heading = -1, int approach = 0) {
           ++visitStamp_;
           int x = start < 0 ? meX_ : start % W_, y = start < 0 ? meY_ : start / W_;
           if (heading < 0) heading = meDir_;
           bool hasTrail = meTl_ > 0;
           s.n = 0; s.nt = 0; s.turns = 0; s.cap = false;
           s.closeTick = 0;
           s.firstDir = nl > 0 ? legs[0].d : heading;
           s.minx = s.maxx = x; s.miny = s.maxy = y;
           int coreUntil = myHold_, elapsed = approach;
           bool picked = false;
           for (int li = 0; li < nl; ++li) {
               int d = legs[li].d;
               int len = legs[li].len;
               int walked = 0;
               if (d == (heading ^ 1)) return false;
               heading = d;
               while (len < 0 || walked < len) {
                   if (s.n >= MAXL) return false;
                   if (!picked && availableCore(idx(x, y), elapsed)) {
                       coreUntil = elapsed + params_.core_hold_turns;
                       picked = true;
                   }
                   const int steps = (boost_[idx(x, y)] || elapsed < coreUntil) ? 2 : 1;
                   for (int st = 0; st < steps; ++st) {
                       x += strat_detail::DX[d]; y += strat_detail::DY[d];
                       if (!inb(x, y)) return false;
                       int k = y * W_ + x;
                       if (terr_[k] == T_WALL || trl_[k] == seat_) return false;
                       if (visit_[k] == visitStamp_) return false;
                       if (s.n >= MAXL) return false;
                       ++s.n;
                       if (!picked && availableCore(k, elapsed)) {
                           coreUntil = elapsed + 1 + params_.core_hold_turns;
                           picked = true;
                       }
                       ++walked;
                       if (x < s.minx) s.minx = x;
                       if (x > s.maxx) s.maxx = x;
                       if (y < s.miny) s.miny = y;
                       if (y > s.maxy) s.maxy = y;
                       if (own_[k] == seat_) {
                           if (hasTrail) {
                               if (st + 1 < steps) {
                                   int nx = x + strat_detail::DX[d], ny = y + strat_detail::DY[d];
                                   if (!inb(nx, ny) || terr_[idx(nx, ny)] == T_WALL) return false;
                               }
                               s.cap = true;
                               s.closeTick = 2 * s.turns + st + 1;
                               ++s.turns;
                               s.coreAtClose = elapsed < coreUntil;
                               s.pickupCredit = 0;
                               if (picked && coreCell_ >= 0) {
                                   const int pickupTurn = coreUntil - params_.core_hold_turns;
                                   const int race = std::max(spawnDelay_, de_[coreCell_]);
                                   const int usable = std::min(coreUntil - elapsed - 1,
                                       maxTurns_ - turnNo_ - elapsed);
                                   const double probability = 1.0 / (1.0 + 0.42 * std::max(0, pickupTurn - race));
                                   s.pickupCredit = int(std::max(0, usable) * probability * 5.8);
                               }
                               return true;
                           }
                       } else {
                           visit_[k] = visitStamp_;
                           s.tcells[s.nt] = k;
                           s.drawnTick[s.nt++] = 2 * s.turns + st + 1;
                           hasTrail = true;
                       }
                   }
                   ++s.turns;
                   ++elapsed;
               }
           }
           return false;
       }
       // Extend a short outbound path with legal turns towards the nearest
       // territory, avoiding both the existing contour and this path's prefix.
       bool completeLoop(const Leg* prefix, int prefixSize, int horizon, Leg* route, int& count,
                         int start = -1, int heading = -1, int approach = 0) {
           int cell = start < 0 ? idx(meX_, meY_) : start, leg = 0, walked = 0;
           if (heading < 0) heading = meDir_;
           bool outside = meTl_ > 0, picked = false;
           int coreUntil = myHold_;
           count = 0;
           ++visitStamp_;
           for (int t = 0; t < std::min(horizon, 80); ++t) {
               const int elapsed = approach + t;
               if (!picked && availableCore(cell, elapsed)) {
                   coreUntil = elapsed + params_.core_hold_turns;
                   picked = true;
               }
               const bool outbound = leg < prefixSize;
               if (!outbound && !outside) return false;
               int best = -1, bestCost = INF;
               for (int d = 0; d < 4; ++d) {
                   if (d == (heading ^ 1) || (outbound && d != prefix[leg].d)) continue;
                   const auto move = moveAt(cell, d, coreUntil, elapsed);
                   if (move.last < 0 || trl_[move.first] == seat_ || visit_[move.first] == visitStamp_) continue;
                   const bool closesFirst = outside && own_[move.first] == seat_;
                   if (!closesFirst && (trl_[move.last] == seat_ || visit_[move.last] == visitStamp_)) continue;
                   const int home = closesFirst ? 0 : hd_[move.last];
                   const int cost = 24 * std::min(1000, home) - std::min(12, de_[move.last]) + (heading != d);
                   if (cost < bestCost) { bestCost = cost; best = d; }
               }
               if (best < 0) return false;
               if (count == 0 || route[count - 1].d != best) {
                   if (count == 6) return false;
                   route[count++] = {best, 0};
               }
               const auto move = moveAt(cell, best, coreUntil, elapsed);
               const int steps = move.first == move.last ? 1 : 2;
               for (int n = 0; n < steps; ++n) {
                   const int next = n == 0 ? move.first : move.last;
                   if (!picked && availableCore(next, elapsed)) {
                       coreUntil = elapsed + 1 + params_.core_hold_turns;
                       picked = true;
                   }
                   if (own_[next] == seat_) {
                       if (outside) { route[count - 1].len = -1; return true; }
                   } else {
                       visit_[next] = visitStamp_;
                       outside = true;
                   }
               }
               route[count - 1].len += steps;
               if (outbound) {
                   walked += steps;
                   if (walked >= prefix[leg].len) { ++leg; walked = 0; }
               }
               cell = move.last;
               heading = best;
           }
           return false;
       }
       // Both commands are fixed for the round. A one-step beam is still on
       // the board during the other beam's second step.
       bool firstMoveSurvives(int dir) const {
           if (dir == (meDir_ ^ 1)) return false;
           const int me = idx(meX_, meY_), enemy = idx(opX_, opY_);
           const auto ours = moveAt(me, dir, myHold_);
           if (ours.last < 0 || trl_[ours.first] == seat_) return false;
           const bool closed = meTl_ > 0 && own_[ours.first] == seat_;
           if (!closed && trl_[ours.last] == seat_) return false;
           if (!opAlive_) return opRestart_ != 1 || ours.last != idx(calibX_[opp_], calibY_[opp_]);
           if (std::abs(meX_ - opX_) + std::abs(meY_ - opY_) > 4 && !meTl_) return true;
           for (int d = 0; d < 4; ++d) {
               if (d == (opDir_ ^ 1)) continue;
               const auto theirs = moveAt(enemy, d, enemyHold_);
               if (theirs.first < 0) continue;
               const bool collision = ours.first == theirs.first || (ours.first == enemy && theirs.first == me);
               if (collision && base_[ours.first] != seat_) return false;
               if (collision || trl_[ours.first] == opp_ || trl_[theirs.first] == opp_) {
                   // Simultaneous cuts are collected before either beam is removed.
                   if (!collision && trl_[theirs.first] == seat_) return false;
                   continue;
               }
               if (trl_[theirs.first] == seat_) return false;
               if (theirs.last < 0) continue;
               const bool weMove = ours.first != ours.last, theyMove = theirs.first != theirs.last;
               if (!weMove && !theyMove) continue;
               const bool secondCollision = ours.last == theirs.last ||
                   (weMove && theyMove && ours.last == theirs.first && theirs.last == ours.first);
               if (secondCollision) {
                   if (base_[ours.last] != seat_) return false;
                   continue;
               }
               if (theyMove && ((!closed && trl_[theirs.last] == seat_) ||
                                (theirs.last == ours.first && own_[ours.first] != seat_))) return false;
           }
           return true;
       }
       bool pathSafe(Sim& s, int approach = 0) const {
           const int close = 2 * (approach + P_MARGIN) + s.closeTick;
           if (approach == 0 && !firstMoveSafe_[s.firstDir]) return false;
           if (meTl_ > 0 && minDeTick_ <= close) return false;
           if constexpr (!exposure) {
               s.riskFactor = 1.0;
               for (int i = 0; i < s.nt; ++i)
                   if (deTick_[s.tcells[i]] <= close) return false;
               return true;
           }
           const double aggression = (2.5 + cutAttempts_) / (4.0 + cutOpportunities_);
           const int allowance = aggression > 0.72 ? 4 : 8;
           int worstWindow = 0, dangerCells = 0;
#ifdef P_NEURAL
           double likelihood = 0.0;
#endif
           for (int i = 0; i < s.nt; ++i) {
               const int arrival = deTick_[s.tcells[i]];
               const int firstCut = 2 * approach + s.drawnTick[i] + 1;
               const int window = close - std::max(arrival, firstCut) + 1;
               if (window <= 0) continue;
               if (arrival <= 4 || window > allowance || ++dangerCells > 10) return false;
               worstWindow = std::max(worstWindow, window);
#ifdef P_NEURAL
               likelihood = std::max(likelihood, enemyReachLikelihood_[s.tcells[i]]);
#endif
           }
           double penalty = (0.028 * worstWindow + 0.015 * dangerCells) * (0.6 + aggression);
#ifdef P_NEURAL
           if (dangerCells && opAlive_ && likelihood > 0.0) {
               penalty *= 0.72 + 0.64 * likelihood;
           }
#endif
           if constexpr (rewards) {
               if (dangerCells > 0) {
                   const int multiplier = scoreLead_ > 0 ? params_.bounty_comeback_mult : 1;
                   const int exposureBounty = std::min(params_.bounty_base_cap,
                       params_.bounty_per_cell * (meTl_ + s.nt)) * multiplier;
                   penalty *= 1.0 + std::min(0.45, exposureBounty / 240.0 + (myHold_ > 1 ? 0.15 : 0.0));
               }
           }
           s.riskFactor = 1.0 - penalty;
           return true;
       }
       std::uint64_t routeCommands(int node) const {
           std::uint64_t commands = 0;
           while (node >= 0 && routes_[node].turns > 0) {
               const auto& step = routes_[node];
               commands |= std::uint64_t(step.heading) << (2 * (step.turns - 1));
               node = step.parent;
           }
           return commands;
       }
       int revisitPenalty(int cell) const {
           const int previous = lastVisit_[cell];
           return previous ? std::max(0, 18 - (turnNo_ - previous)) : 0;
       }
       int executeTransit(const Transit& proposal) {
           transit_ = proposal;
           const int direction = int(transit_.commands & 3);
           expectedLanding_ = moveAt(idx(meX_, meY_), direction, myHold_).last;
           expectedHeading_ = direction;
           transit_.commands >>= 2;
           --transit_.turns;
           if (transit_.pickupIn > 0) --transit_.pickupIn;
           return direction;
       }
       double transitRate(int remaining, Sim& sim) {
           const auto& trip = transit_;
           if (trip.kind == TransitKind::Comet) return validateComet(remaining, trip);
           if (trip.kind == TransitKind::None || trip.turns + 3 > remaining) return 0.0;
           const bool core = trip.kind == TransitKind::Core;
           if ((core && (trip.target != coreCell_ || myHold_ > 0 || trip.turns == 0)) ||
               (!core && meTl_ > 0)) return 0.0;
           int cell = idx(meX_, meY_), heading = meDir_;
           int deadline = minDeTick_;
           bool oldContour = meTl_ > 0;
           int contour = meTl_;
           std::array<bool, MAXC> added{};
           bool pickup = false;
           for (int t = 0; t < trip.turns; ++t) {
               const int dir = int((trip.commands >> (2 * t)) & 3);
               if (dir == (heading ^ 1) || (t == 0 && !firstMoveSafe_[dir])) return 0.0;
               const auto move = moveAt(cell, dir, myHold_, t);
               if (move.last < 0) return 0.0;
               if (!core) {
                   if (own_[move.first] != seat_ || own_[move.last] != seat_) return 0.0;
               } else {
                   const int steps = 1 + (move.first != move.last);
                   for (int step = 0; step < steps; ++step) {
                       const int k = step ? move.last : move.first;
                       const int tick = 2 * t + step + 1;
                       if (deadline <= tick || (oldContour && trl_[k] == seat_) || added[k])
                           return 0.0;
                       if (k == coreCell_ && t >= spawnDelay_) pickup = true;
                       if (own_[k] == seat_) {
                           if (contour > 0) added.fill(false);
                           contour = 0;
                           oldContour = false;
                           deadline = INF;
                       } else {
                           added[k] = true;
                           ++contour;
                           deadline = std::min(deadline, deTick_[k] + 1);
                       }
                   }
               }
               cell = move.last;
               heading = dir;
           }
           if (core) {
               pickup |= trip.turns == spawnDelay_ && cell == coreCell_;
               const int hold = std::min(params_.core_hold_turns, remaining - trip.turns);
               const int home = (hd_[cell] + 1) / 2;
               const int race = std::max(spawnDelay_, de_[coreCell_]);
               if (!pickup || home > 8 || trip.turns + home > (deadline - 1) / 2 ||
                   trip.turns > race + 5) return 0.0;
               return (7.0 * hold + 20.0) / (trip.turns + 0.85 * home + 6.0);
           }
           if (cell != trip.target) return 0.0;
           if (trip.kind == TransitKind::Frontier) {
               if (trip.turns == 0 || trip.exit == (heading ^ 1)) return 0.0;
               const auto exit = moveAt(cell, trip.exit, myHold_, trip.turns);
               if (exit.last < 0 || (own_[exit.first] == seat_ && own_[exit.last] == seat_) ||
                   de_[exit.last] <= trip.turns + 3) return 0.0;
               return (1.4 + 0.20 * cellVal(exit.last)) / (1.0 + 0.09 * trip.turns);
           }
           if (!simulate(trip.loop.data(), trip.loopCount, sim, cell, heading, trip.turns) ||
               sim.turns + trip.turns > remaining || !pathSafe(sim, trip.turns)) return 0.0;
           return 0.94 * exactGain(sim) * sim.riskFactor / (loopCost_ + sim.turns + trip.turns);
       }
       struct CometPath {
           std::array<std::uint64_t, (MAXC + 63) / 64> trail{};
           std::uint64_t commands = 0;
           int cell, heading, length, deadline, banked = 0;
           bool existing;
       };
       void observeCoreRace() {
           if (coreCell_ < 0) {
               watchedCore_ = -1;
               enemyTracks_ = 0.5;
               cometGrace_ = 3;
               return;
           }
           const int eta = de_[coreCell_];
           if (watchedCore_ == coreCell_ && opAlive_) {
               const double tracking = eta < lastRaceEta_ ? 1.0 : (eta == lastRaceEta_ ? 0.34 : 0.0);
               enemyTracks_ = 0.75 * enemyTracks_ + 0.25 * tracking;
           } else {
               enemyTracks_ = opAlive_ ? 0.5 : 0.0;
           }
           cometGrace_ = opAlive_ && eta <= 3 ? 1 :
               std::clamp(2 + int(5.0 * (1.0 - enemyTracks_)) + (opTl_ >= 8 ? 2 : 0), 2, 8);
           watchedCore_ = coreCell_;
           lastRaceEta_ = eta;
       }
       CometPath cometStart() const {
           const int deadline = minDeTick_ <= 4 ? minDeTick_ : minDeTick_ + cometGrace_;
           return {{}, 0, idx(meX_, meY_), meDir_, meTl_, deadline, 0, meTl_ > 0};
       }
       bool cometStep(CometPath& path, int direction, int t, bool fast, bool& pickup) const {
           if (direction == (path.heading ^ 1) || (t == 0 && !firstMoveSafe_[direction])) return false;
           const auto move = fast ? doubleMoves_[path.cell][direction] : moves_[path.cell][direction];
           if (move.last < 0) return false;
           for (int step = 0; step < 1 + (move.first != move.last); ++step) {
               const int k = step ? move.last : move.first;
               const int tick = 2 * t + step + 1;
               const auto bit = 1ULL << (k % 64);
               if (path.deadline <= tick || (path.trail[k / 64] & bit) ||
                   (path.existing && trl_[k] == seat_)) return false;
               if (k == coreCell_ && t >= spawnDelay_) pickup = true;
               if (own_[k] == seat_) {
                   if (path.length > 0) {
                       path.banked += std::min(18, path.length);
                       path.trail.fill(0);
                       path.length = 0;
                       path.deadline = INF;
                       path.existing = false;
                   }
               } else {
                   path.trail[k / 64] |= bit;
                   ++path.length;
                   const int grace = deTick_[k] <= 4 ? 1 : cometGrace_;
                   path.deadline = std::min(path.deadline, std::max(tick + 1, deTick_[k]) + grace);
               }
           }
           path.heading = direction;
           path.cell = move.last;
           path.commands |= std::uint64_t(direction) << (2 * t);
           return true;
       }
       bool cometReturn(CometPath& picked, int& turns, int limit, double cutoff) {
           if (picked.length == 0) return true;
           std::vector<CometPath> layer{picked}, next;
           next.reserve(135);
           const int stop = std::min({31, limit, turns + 13});
           for (int t = turns; t < stop && elapsedMs() < cutoff; ++t) {
               next.clear();
               for (const auto& node : layer) {
                   for (int d = 0; d < 4; ++d) {
                       auto candidate = node;
                       bool ignored = false;
                       if (!cometStep(candidate, d, t, true, ignored)) continue;
                       if (candidate.length == 0) {
                           picked = candidate;
                           turns = t + 1;
                           return true;
                       }
                       if (hd_[candidate.cell] <= 2 * (stop - t)) next.push_back(candidate);
                   }
               }
               std::stable_sort(next.begin(), next.end(), [&](const CometPath& a, const CometPath& b) {
                   const auto cost = [&](const CometPath& p) {
                       return 7 * hd_[p.cell] + p.length - 2 * std::min(10, p.deadline - 2 * t);
                   };
                   return cost(a) < cost(b);
               });
               std::array<unsigned char, 4 * MAXC> count{};
               layer.clear();
               for (const auto& node : next) {
                   if (count[4 * node.cell + node.heading]++ >= 2) continue;
                   layer.push_back(node);
                   if (layer.size() == 45) break;
               }
               if (layer.empty()) break;
           }
           return false;
       }
       double cometRate(int arrival, int turns, int banked, int remaining) const {
           const int usable = std::min(params_.core_hold_turns, remaining - arrival);
           const int eta = coreCell_ >= 0 ? de_[coreCell_] : INF;
           const int delay = std::max(0, arrival - std::max(spawnDelay_, eta));
           const double chance = std::clamp(1.0 - delay * (0.055 + 0.12 * enemyTracks_), 0.22, 1.0);
           const double value = 8.5 * usable + 4.0 * std::max(0, usable - (turns - arrival)) + 2.2 * banked;
           return chance * value / (6.0 + arrival + 1.25 * (turns - arrival));
       }
       double validateComet(int remaining, const Transit& trip) const {
           if (trip.turns < 1 || trip.turns >= remaining || trip.turns > 31) return 0.0;
           if (trip.pickupIn > 0 && (coreCell_ != trip.target || myHold_ > 0)) return 0.0;
           if (trip.pickupIn <= 0 && myHold_ <= 0) return 0.0;
           if (myHold_ > 0 && myHold_ < trip.turns) return 0.0;
           auto node = cometStart();
           int arrival = myHold_ > 0 ? 0 : -1;
           for (int t = 0; t < trip.turns; ++t) {
               const int d = int((trip.commands >> (2 * t)) & 3);
               bool pickup = false;
               const bool active = arrival >= 0 && (myHold_ <= 0 || t < myHold_);
               if (!cometStep(node, d, t, active, pickup)) return 0.0;
               if (arrival < 0 && (pickup || (t + 1 == spawnDelay_ && node.cell == coreCell_)))
                   arrival = t + 1;
           }
           if (arrival < 0 || node.length > 0) return 0.0;
           if (myHold_ > 0) return (14.0 + 3.5 * node.banked) / (1.0 + 0.75 * trip.turns);
           return cometRate(arrival, trip.turns, node.banked, remaining);
       }
       int planComet(int remaining, double& bestRate) {
           if (!forecastDistance_ || remaining <= 7 || myHold_ > 0) return -1;
           const int rival = std::max(spawnDelay_, de_[coreCell_]);
           const int horizon = std::min({26, remaining - 3, rival + (enemyTracks_ > 0.65 ? 4 : 8)});
           if (spawnDelay_ > horizon || (*forecastDistance_)[idx(meX_, meY_)] > 2 * horizon) return -1;
           const double cutoff = std::min(78.0, elapsedMs() + 11.0);
           std::vector<CometPath> layer{cometStart()}, next;
           next.reserve(330);
           int best = -1, returnAttempts = 0;
           for (int t = 0; t < horizon && elapsedMs() < cutoff; ++t) {
               next.clear();
               std::array<bool, 4 * MAXC> testedArrival{};
               for (const auto& node : layer) {
                   for (int d = 0; d < 4; ++d) {
                       auto candidate = node;
                       bool pickup = false;
                       if (!cometStep(candidate, d, t, false, pickup)) continue;
                       const int arrival = t + 1;
                       pickup |= arrival == spawnDelay_ && candidate.cell == coreCell_;
                       if (pickup) {
                           if (returnAttempts >= 32 || elapsedMs() >= cutoff) continue;
                           const int key = 4 * candidate.cell + d;
                           if (testedArrival[key]) continue;
                           testedArrival[key] = true;
                           ++returnAttempts;
                           int total = arrival;
                           if (!cometReturn(candidate, total, remaining - 1, std::min(cutoff, elapsedMs() + 0.65)))
                               continue;
                           const double rate = cometRate(arrival, total, candidate.banked, remaining);
                           if (rate > bestRate) {
                               bestRate = rate;
                               best = int(candidate.commands & 3);
                               proposal_ = {TransitKind::Comet, candidate.commands, total, coreCell_};
                               proposal_.pickupIn = arrival;
                           }
                           continue;
                       }
                       if ((*forecastDistance_)[candidate.cell] <= 2 * (horizon - arrival))
                           next.push_back(candidate);
                   }
               }
               std::stable_sort(next.begin(), next.end(), [&](const CometPath& a, const CometPath& b) {
                   const auto cost = [&](const CometPath& p) {
                       return 14 * (*forecastDistance_)[p.cell] + 2 * p.length -
                           2 * std::min(14, p.deadline - 2 * t) - 2 * p.banked;
                   };
                   return cost(a) < cost(b);
               });
               std::array<unsigned char, 4 * MAXC> count{};
               layer.clear();
               for (const auto& node : next) {
                   if (count[4 * node.cell + node.heading]++ >= 2) continue;
                   layer.push_back(node);
                   if (layer.size() == 110) break;
               }
               if (layer.empty()) break;
           }
           return best;
       }
       int approachCore(int remaining, double& bestRate) {
           const int direction = planComet(remaining, bestRate);
           return direction >= 0 ? direction : approachCoreRelay(remaining, bestRate);
       }
       int approachCoreRelay(int remaining, double& bestRate) {
           if (!forecastDistance_ || remaining <= 7) return -1;
           const int start = idx(meX_, meY_);
           const auto& distance = *forecastDistance_;
           const int enemyEta = de_[coreCell_];
           const int race = std::max(spawnDelay_, enemyEta);
           const bool controlled = own_[coreCell_] == seat_;
           const int horizon = std::min({27, remaining - 4, race + (controlled ? 9 : 5)});
           if (horizon < 1 || distance[start] > 2 * horizon || spawnDelay_ > horizon) return -1;
           const double cutoff = elapsedMs() + 3.5;
           static constexpr int breadth = 96;
           struct Node {
               std::array<std::uint64_t, (MAXC + 63) / 64> path{};
               int cell, heading, first, deadline, length, banks;
               bool existing;
               double rank;
               std::uint64_t commands = 0;
           };
           std::vector<Node> layer, next;
           std::vector<int> order;
           layer.reserve(breadth);
           next.reserve(3 * breadth);
           order.reserve(3 * breadth);
           layer.push_back({{}, start, meDir_, -1, minDeTick_, meTl_, 0, meTl_ > 0, 0.0});
           int best = -1;
           for (int elapsed = 0; elapsed < horizon && elapsedMs() < cutoff; ++elapsed) {
               const int arrival = elapsed + 1;
               next.clear();
               order.clear();
               for (const auto& node : layer) {
                   for (int d = 0; d < 4; ++d) {
                       if (d == (node.heading ^ 1) || (elapsed == 0 && !firstMoveSafe_[d])) continue;
                       const auto move = moves_[node.cell][d];
                       if (move.last < 0) continue;
                       Node candidate = node;
                       candidate.cell = move.last;
                       candidate.heading = d;
                       candidate.first = elapsed ? node.first : d;
                       candidate.commands |= std::uint64_t(d) << (2 * elapsed);
                       const int steps = 1 + (move.first != move.last);
                       int pickupTick = 0;
                       bool legal = true;
                       for (int step = 0; step < steps; ++step) {
                           const int k = step ? move.last : move.first;
                           const int tick = 2 * elapsed + step + 1;
                           const std::uint64_t bit = 1ULL << (k % 64);
                           if ((candidate.existing && trl_[k] == seat_) ||
                               (candidate.path[k / 64] & bit) || candidate.deadline <= tick) {
                               legal = false;
                               break;
                           }
                           if (k == coreCell_ && elapsed >= spawnDelay_) pickupTick = tick;
                           if (own_[k] == seat_) {
                               if (candidate.length > 0) {
                                   candidate.banks += std::min(16, candidate.length);
                                   candidate.path.fill(0);
                                   candidate.length = 0;
                                   candidate.existing = false;
                                   candidate.deadline = INF;
                               }
                           } else {
                               candidate.path[k / 64] |= bit;
                               ++candidate.length;
                               candidate.deadline = std::min(candidate.deadline, deTick_[k] + 1);
                               if (candidate.deadline <= tick) { legal = false; break; }
                           }
                       }
                       if (!legal) continue;
                       if (arrival == spawnDelay_ && move.last == coreCell_) pickupTick = 2 * arrival;
                       const int home = (hd_[move.last] + 1) / 2;
                       const int slack = (candidate.deadline - 1) / 2 - arrival;
                       if (pickupTick && home <= 8 && home <= slack) {
                           const int usable = std::min(params_.core_hold_turns, remaining - arrival);
                           const double raceChance = arrival <= race ? 1.0 :
                               std::max(0.12, (controlled ? 0.93 : 0.78) - 0.18 * (arrival - race));
                           const double support = 1.0 + (controlled ? 0.18 : 0.0);
                           const double value = raceChance * support * (7.0 * usable + 20.0) +
                               1.5 * candidate.banks;
                           const double rate = value / (arrival + 0.85 * home + 6.0);
                           if (rate > bestRate) {
                               bestRate = rate;
                               best = candidate.first;
                               proposal_ = {TransitKind::Core, candidate.commands, arrival, coreCell_};
                           }
                           continue;
                       }
                       if (arrival >= horizon || distance[move.last] > 2 * (horizon - arrival)) continue;
                       const int toMarker = distance[move.last];
                       const double progression = std::min(toMarker, 4 * std::max(0, spawnDelay_ - arrival));
                       candidate.rank = -3.0 * toMarker + 0.40 * progression +
                           0.55 * std::min(12, slack) + 0.27 * candidate.banks -
                           0.42 * candidate.length + (own_[move.last] == seat_ ? 2.3 : 0.0);
                       order.push_back(static_cast<int>(next.size()));
                       next.push_back(candidate);
                   }
               }
               std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
                   return next[a].rank > next[b].rank;
               });
               layer.clear();
               std::array<bool, 4 * MAXC> represented{};
               for (int index : order) {
                   const auto& node = next[index];
                   const int key = 4 * node.cell + node.heading;
                   if (represented[key]) continue;
                   represented[key] = true;
                   layer.push_back(node);
                   if (layer.size() == breadth) break;
               }
               if (layer.empty()) break;
           }
           return best >= 0 ? best : approachCoreBaseline(remaining, bestRate);
       }
       int approachCoreBaseline(int remaining, double& bestRate) {
           const int horizon = std::min({remaining - 4, 14, minDe_ - 1});
           if (coreCell_ < 0 || spawnDelay_ > horizon || horizon < 1) return -1;
           const int start = idx(meX_, meY_);
           std::array<bool, MAXC * 4> seen{};
           seen[4 * start + meDir_] = true;
           routes_[0] = {start, meDir_, 0, -1, horizon + 8};
           int head = 0, tail = 1;
           int best = -1;
           while (head < tail) {
               const int parent = head++;
               const auto node = routes_[parent];
               const int arrival = node.turns + 1;
               if (arrival > horizon) continue;
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1) || (node.turns == 0 && !firstMoveSafe_[d])) continue;
                   const auto m = moves_[node.cell][d];
                   if (m.last < 0 || trl_[m.first] == seat_ || trl_[m.last] == seat_) continue;
                   const int first = node.turns ? node.firstDir : d;
                   int deadline = node.deadline;
                   for (int k : {m.first, m.last}) {
                       if (own_[k] != seat_) deadline = std::min(deadline, de_[k] - 1);
                   }
                   // Include a return allowance for any exposed contour.
                   const int home = (hd_[m.last] + 1) / 2;
                   if (home > 4 || arrival + home >= deadline || arrival + home >= minDe_) continue;
                   const bool atSpawn = m.last == coreCell_ && arrival == spawnDelay_;
                   const bool crosses = (m.first == coreCell_ || m.last == coreCell_) && node.turns >= spawnDelay_;
                   if (atSpawn || crosses) {
                       const int usable = std::min(params_.core_hold_turns, remaining - arrival);
                       if constexpr (rewards) {
                           const int pickupTick = atSpawn ? 2 * arrival + 1 :
                               2 * arrival - (m.first == coreCell_ ? 1 : 0);
                           if (opAlive_ && deTick_[coreCell_] <= pickupTick) continue;
                           const double value = coreValue(usable, remaining - arrival, m.last);
                           const double rate = value / (arrival + home + 4.0);
                           if (rate > bestRate) {
                               bestRate = rate;
                               best = first;
                               proposal_ = {TransitKind::Core, routeCommands(parent) |
                                   (std::uint64_t(d) << (2 * node.turns)), arrival, coreCell_};
                           }
                       } else {
                           const int raceStart = std::max(spawnDelay_, de_[coreCell_]);
                           if (arrival > raceStart + 2) continue;
                           const double rate = (2.0 * usable + 22.0) / (arrival + 2.0 * home + 5.0);
                           if (rate > bestRate) {
                               bestRate = rate;
                               proposal_ = {TransitKind::Core, routeCommands(parent) |
                                   (std::uint64_t(d) << (2 * node.turns)), arrival, coreCell_};
                               return first;
                           }
                       }
                   }
                   const int key = 4 * m.last + d;
                   if (seen[key]) continue;
                   seen[key] = true;
                   routes_[tail++] = {m.last, d, arrival, first, deadline, parent};
               }
           }
           return best;
       }
       // Price the entire trip from the current head, including all commands
       // needed to reach another launch point inside friendly territory.
       int chooseLaunch(int remaining, double& bestRate) {
           struct Launch { int cell, heading, out, distance, first, priority, routeNode; };
           static constexpr int depth = 20;
           std::vector<Launch> exits;
           std::array<bool, MAXC * 4> seen{}, exitSeen{};
           const int start = idx(meX_, meY_);
           routes_[0] = {start, meDir_, 0, -1, 0};
           seen[4 * start + meDir_] = true;
           int head = 0, tail = 1;
           while (head < tail) {
               const int parent = head++;
               const auto node = routes_[parent];
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1)) continue;
                   if (node.turns == 0 && !firstMoveSafe_[d]) continue;
                   const auto m = moveAt(node.cell, d, myHold_, node.turns);
                   if (m.last < 0) continue;
                   if (own_[m.first] == seat_ && own_[m.last] == seat_) {
                       const int state = 4 * m.last + d;
                       if (!seen[state] && node.turns < depth) {
                           seen[state] = true;
                           routes_[tail++] = {m.last, d, node.turns + 1, node.turns ? node.firstDir : d, 0, parent};
                       }
                       continue;
                   }
                   const int edge = 4 * node.cell + d;
                   if (node.cell == start || exitSeen[edge] || node.turns + 3 > remaining) continue;
                   exitSeen[edge] = true;
                   const int slack = de_[m.first] - node.turns;
                   if (slack <= 2) continue;
                   int value = std::min(36, slack) - node.turns - revisitPenalty(node.cell);
                   int ahead = node.cell;
                   for (int i = 0; i < 8; ++i) {
                       ahead = moves_[ahead][d].first;
                       if (ahead < 0 || own_[ahead] == seat_) break;
                       value += int(2 * cellVal(ahead));
                   }
                   exits.push_back({node.cell, node.heading, d, node.turns, node.firstDir, value, parent});
               }
           }
           std::stable_sort(exits.begin(), exits.end(), [](const Launch& a, const Launch& b) {
               return a.priority > b.priority;
           });
           // Evaluate spatially distinct exits before refining neighbouring ones.
           // A narrow uncovered edge can otherwise occupy the entire shortlist.
           std::vector<Launch> picked;
           for (const auto& e : exits) {
               bool nearby = false;
               for (const auto& p : picked) {
                   if (e.out == p.out && std::abs(e.cell % W_ - p.cell % W_) +
                       std::abs(e.cell / W_ - p.cell / W_) < 4) { nearby = true; break; }
               }
               if (nearby) continue;
               picked.push_back(e);
               if (picked.size() >= (expanded ? 24u : 12u)) break;
           }
           int approachDir = -1;
           for (const auto& e : picked) {
               if (elapsedMs() >= (longerBudget ? 30.0 : 12.0)) break;
               for (int a : {2, 4, 7, 11, 16}) {
                   for (int b : {2, 5, 9, 15}) {
                       for (int side : {0, 1}) {
                           const Leg prefix[2] = {{e.out, a}, {(e.out < 2 ? 2 : 0) + side, b}};
                           Leg route[6];
                           int count;
                           Sim s;
                           if (!completeLoop(prefix, 2, remaining - e.distance, route, count, e.cell, e.heading, e.distance) ||
                               !simulate(route, count, s, e.cell, e.heading, e.distance) || !pathSafe(s, e.distance)) continue;
                           double rate = exactGain(s) * s.riskFactor / (loopCost_ + s.turns + e.distance) * 0.94;
                           if (rate > bestRate) {
                               bestRate = rate;
                               approachDir = e.first;
                               proposal_ = {TransitKind::Launch, routeCommands(e.routeNode),
                                   e.distance, e.cell, e.out, count};
                               std::copy_n(route, count, proposal_.loop.begin());
                           }
                       }
                   }
               }
           }
           return approachDir;
       }
       double estGain(const Sim& s) const {
           int x0 = s.minx, x1 = s.maxx, y0 = s.miny, y1 = s.maxy;
           int W1 = W_ + 1;
           return (ps_[(y1 + 1) * W1 + x1 + 1] - ps_[y0 * W1 + x1 + 1]
                 - ps_[(y1 + 1) * W1 + x0] + ps_[y0 * W1 + x0]) * 0.25;
       }
       bool consumePlan(const Leg* legs, int nl, int tx, int ty, Leg* out, int& outNl) const {
           // The stored route starts exactly one observed command ago.
           if (nl == 0) return false;
           const int d = legs[0].d;
           const int walked = std::abs(tx - planX0_) + std::abs(ty - planY0_);
           if (walked < 1 || walked > 2 || tx != planX0_ + walked * strat_detail::DX[d] ||
               ty != planY0_ + walked * strat_detail::DY[d]) return false;
           const int left = legs[0].len < 0 ? -1 : std::max(0, legs[0].len - walked);
           outNl = 0;
           if (left != 0) out[outNl++] = {d, left};
           for (int j = 1; j < nl; ++j) out[outNl++] = legs[j];
           return outNl > 0;
       }
       // Reposition inside our territory towards a productive place to start the
       // next loop. Straight-line depth and enemy arrival distinguish boundaries.
       int frontierMove() {
           std::array<bool, MAXC * 4> seen{};
           const int start = idx(meX_, meY_);
           int head = 0, tail = 1, bestDir = -1;
           int bestScore = -INF;
           routes_[0] = {start, meDir_, 0, -1, 0};
           seen[4 * start + meDir_] = true;
           while (head < tail) {
               const int parent = head++;
               const auto node = routes_[parent];
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1)) continue;
                   if (node.turns == 0 && !firstMoveSafe_[d]) continue;
                   const auto move = moveAt(node.cell, d, myHold_, node.turns);
                   if (move.last < 0 || trl_[move.first] == seat_ || trl_[move.last] == seat_) continue;
                   if (own_[move.first] == seat_ && own_[move.last] == seat_) {
                       int state = 4 * move.last + d;
                       if (!seen[state] && node.turns < 16) {
                           seen[state] = true;
                           routes_[tail++] = {move.last, d, node.turns + 1, node.turns ? node.firstDir : d, 0, parent};
                       }
                       continue;
                   }
                   if (node.turns == 0 || node.cell == start || maxTurns_ - turnNo_ < node.turns + 3) continue;
                   const int safety = std::min(15, de_[move.last] - node.turns);
                   if (safety < (scoreLead_ > 0 ? 5 : 3)) continue;
                   int score = safety - 3 * node.turns - revisitPenalty(node.cell);
                   if (raiding_) score -= 6 * std::min(100, raidDist_[move.first]);
                   int cell = node.cell;
                   for (int i = 0; i < 5; ++i) {
                       cell = moves_[cell][d].first;
                       if (cell < 0 || base_[cell] >= 0 || own_[cell] == seat_) break;
                       score += 3 + (terr_[cell] == T_KEY ? 3 : 0) + (own_[cell] == opp_ ? 1 : 0);
                   }
                   if (score > bestScore) {
                       bestScore = score;
                       bestDir = node.firstDir;
                       proposal_ = {TransitKind::Frontier, routeCommands(parent), node.turns, node.cell, d};
                   }
               }
           }
           return bestDir;
       }
       bool stepSafe(int d) const {
           return firstMoveSafe_[d];
       }
#if P_ANNEAL_ITERS > 0
       void annealLoops(int limit, double& bestRate, int& bestDir, Leg* bestLegs, int& bestNl) {
           if (limit < 3) return;
           constexpr int cycle = 2400;
           std::uint64_t rng = 88172645463325252ULL + 0x9e3779b97f4a7c15ULL *
               (turnNo_ * MAXC + idx(meX_, meY_) + seat_);
           auto random = [&]() {
               rng ^= rng << 13;
               rng ^= rng >> 7;
               rng ^= rng << 17;
               return static_cast<std::uint32_t>(rng >> 32);
           };
           Leg current[6];
           int currentNl = 0;
           double currentRate = 0.0, temperature = 0.0;
           Sim sample;
           for (int i = 0; i < P_ANNEAL_ITERS && elapsedMs() < P_ANNEAL_MS; ++i) {
               if (i % cycle == 0) {
                   currentNl = bestNl;
                   std::copy_n(bestLegs, bestNl, current);
                   currentRate = bestNl > 0 && simulate(current, currentNl, sample) && pathSafe(sample)
                       ? exactGain(sample) * sample.riskFactor / (loopCost_ + sample.turns) : 0.0;
                   temperature = 0.14 * std::max(1.0, currentRate);
               } else {
                   temperature *= 0.9986;
               }

               Leg proposal[6];
               int count = currentNl;
               const unsigned operation = random() % 16;
               const int finite = count > 0 && current[count - 1].len < 0 ? count - 1 : count;
               if (operation < 2 || finite == 0) {
                   count = 3 + random() % 4;
                   int dir = random() % 4;
                   if (dir == (meDir_ ^ 1)) dir = meDir_;
                   for (int j = 0; j < count; ++j) {
                       proposal[j] = {dir, j == count - 1 ? -1 : 1 + int(random() % (j == 0 ? 30 : 19))};
                       dir = (dir < 2 ? 2 : 0) + (random() & 1);
                   }
               } else {
                   std::copy_n(current, count, proposal);
                   const int edge = random() % finite;
                   const int delta = 1 + int(random() % (operation < 6 ? 7 : 3));
                   proposal[edge].len += (random() & 1) ? delta : -delta;
                   if (proposal[edge].len < 1) continue;
                   if (operation == 2) proposal[edge].d ^= 1;
                   if (operation == 3) {
                       Leg repaired[6];
                       if (!completeLoop(proposal, edge + 1, limit, repaired, count)) continue;
                       std::copy_n(repaired, count, proposal);
                   }
               }
               if (!simulate(proposal, count, sample) || !sample.cap || sample.turns > limit || !pathSafe(sample)) continue;
               const double rate = exactGain(sample) * sample.riskFactor / (loopCost_ + sample.turns);
               if (rate > bestRate) {
                   bestRate = rate;
                   bestDir = proposal[0].d;
                   bestNl = count;
                   std::copy_n(proposal, count, bestLegs);
               }
               const double change = rate - currentRate;
               const double draw = double(random()) / 4294967296.0;
               if (change >= 0.0 || draw < std::exp(change / temperature)) {
                   currentRate = rate;
                   currentNl = count;
                   std::copy_n(proposal, count, current);
               }
           }
       }
#endif
       int ambush(int remaining, double incumbent) {
           if (!opAlive_ || forecast_.length < 3 || remaining < 3 ||
               proposal_.kind == TransitKind::Comet || proposal_.kind == TransitKind::Core ||
               std::abs(meX_ - opX_) + std::abs(meY_ - opY_) > 13) return -1;
           const int start = idx(meX_, meY_);
           const int enemyStart = idx(opX_, opY_);
           const int lastForecast = forecast_.ticks[forecast_.length - 1];
           const int horizon = std::min({remaining, 6, (lastForecast + 1) / 2, minDe_ - 1});
           if (horizon < 2) return -1;
           const int latest = forecast_.closeTick > 0 ? forecast_.closeTick - 1 : lastForecast;
           const double accuracy = mirrorHits_ / mirrorSamples_;
           int front = 0, back = 1, direction = -1;
           double best = std::max(4.0, 1.28 * incumbent);
           std::array<bool, 4 * MAXC> seen{};
           routes_[0] = {start, meDir_, 0, -1, horizon};
           seen[4 * start + meDir_] = true;
           while (front < back) {
               const auto node = routes_[front++];
               const int arrive = node.turns + 1;
               if (arrive > node.deadline || 2 * arrive - 1 > latest) continue;
               for (int d = 0; d < 4; ++d) {
                   if (d == (node.heading ^ 1) || (arrive == 1 && !firstMoveSafe_[d])) continue;
                   const auto move = moveAt(node.cell, d, myHold_, node.turns);
                   if (move.last < 0 || trl_[move.first] == seat_ || trl_[move.last] == seat_) continue;
                   const int firstDir = arrive == 1 ? d : node.firstDir;
                   const int steps = 1 + (move.first != move.last);
                   int priorEnemy = enemyStart;
                   int enemyMoves[2] = {-1, -1};
                   for (int i = 0; i < forecast_.length; ++i) {
                       const int tick = forecast_.ticks[i];
                       if (tick <= 2 * node.turns) priorEnemy = forecast_.cells[i];
                       else if (tick <= 2 * arrive) enemyMoves[tick - 2 * node.turns - 1] = forecast_.cells[i];
                   }
                   if (enemyMoves[0] < 0) continue;
                   if (enemyMoves[1] < 0) enemyMoves[1] = enemyMoves[0];
                   int victim = 0;
                   bool blocked = false;
                   for (int step = 0; step < 2; ++step) {
                       const int cell = step == 0 ? move.first : move.last;
                       const int previous = step == 0 ? node.cell : move.first;
                       const int tick = 2 * node.turns + step + 1;
                       if (cell == enemyMoves[step] ||
                           (previous == enemyMoves[step] && cell == priorEnemy)) {
                           blocked = true;
                           break;
                       }
                       priorEnemy = enemyMoves[step];
                       if (step >= steps || tick > latest) continue;
                       bool hit = trl_[cell] == opp_;
                       int trail = opTl_;
                       for (int i = 0; i < forecast_.length && forecast_.ticks[i] < tick; ++i) {
                           const int drawn = forecast_.cells[i];
                           if (own_[drawn] == opp_ || trl_[drawn] == opp_) continue;
                           ++trail;
                           hit |= cell == drawn;
                       }
                       if (hit) victim = std::max(victim, trail);
                   }
                   if (blocked) continue;
                   if (victim >= 5 && (arrive == 1 || hd_[move.last] <= 5)) {
                       const double probability = std::pow(accuracy, 0.55 * arrive + 0.6);
                       const double resource = std::max(0, enemyHold_ - arrive) * 0.9;
                       const double payoff = probability * (bounty(victim) + 2.2 * victim + resource) -
                           (1.0 - probability) * (12.0 + 3.0 * hd_[move.last] + 0.7 * myHold_);
                       const double rate = payoff / (2.0 + 1.08 * arrive);
                       if (rate > best) { best = rate; direction = firstDir; }
                       continue;
                   }
                   const int key = 4 * move.last + d;
                   if (arrive >= horizon || seen[key] || own_[move.first] != seat_ ||
                       own_[move.last] != seat_ || de_[move.last] <= arrive) continue;
                   seen[key] = true;
                   routes_[back++] = {move.last, d, arrive, firstDir, node.deadline};
               }
           }
           return direction;
       }
       int decide() {
           int remaining = maxTurns_ - turnNo_ + 1;
           proposal_ = {};
           if (raiding_) buildRaidDist();
           priceTerritory(remaining);
           // Cheap bounding-box score used before evaluating the actual capture.
           int W1 = W_ + 1;
           for (int y = 0; y < H_; ++y) {
               for (int x = 0; x < W_; ++x) {
                   int k = y * W_ + x;
                   ps_[(y + 1) * W1 + x + 1] = ps_[y * W1 + x + 1] + ps_[(y + 1) * W1 + x]
                                          - ps_[y * W1 + x] + int(4 * cellVal(k));
               }
           }
           buildRows();
           buildEnemyReach();
           observeCoreRace();
           for (int d = 0; d < 4; ++d) firstMoveSafe_[d] = firstMoveSurvives(d);
           minDe_ = INF;
           minDeTick_ = INF;
           for (int k : myTrail_) {
               minDe_ = std::min(minDe_, de_[k]);
               minDeTick_ = std::min(minDeTick_, deTick_[k]);
           }
           buildHomeDist();
           // commitment: while outside, the plan may never get longer than what is left
           if (!meAlive_ || meTl_ == 0) { committed_ = INF; planNl_ = 0; }
           int limitT = (meTl_ > 0) ? committed_ - 1 : INF;
#ifndef USE_LIMIT
           limitT = INF;
#endif
           if (limitT > remaining) limitT = remaining;
           // ---- loop candidates ----
           std::vector<Cand> cands;
           cands.reserve(4096);
           Sim s;
           const int A = 32, B = 26;
           for (int d1 = 0; d1 < 4; ++d1) {
               if (d1 == (meDir_ ^ 1)) continue;
               for (int a = 1; a <= A; ++a) {
                   for (int si = 0; si < 2; ++si) {
                       int sd = ((d1 < 2) ? 2 : 0) + si;
                       {
                           Cand c; c.nl = 2;
                           c.legs[0] = {d1, a}; c.legs[1] = {sd, -1};
                           if (simulate(c.legs, 2, s) && s.cap && s.turns <= limitT && pathSafe(s)) {
                               c.est = estGain(s) * s.riskFactor / (s.turns + loopCost_);
                               cands.push_back(c);
                           }
                       }
                       for (int b = 1; b <= B; ++b) {
                           Cand c; c.nl = 3;
                           c.legs[0] = {d1, a}; c.legs[1] = {sd, b}; c.legs[2] = {d1 ^ 1, -1};
                           if (simulate(c.legs, 3, s) && s.cap && s.turns <= limitT && pathSafe(s)) {
                               c.est = estGain(s) * s.riskFactor / (s.turns + loopCost_);
                               cands.push_back(c);
                           }
                       }
                   }
               }
           }
           int K = std::min<int>(P_TOPK, (int)cands.size());
           if (K > 0) {
               std::partial_sort(cands.begin(), cands.begin() + K, cands.end(),
                   [](const Cand& a, const Cand& b) { return a.est > b.est; });
           }
           double bestRate = 0;
           int bestDir = -1;
           Leg bestLegs[6]; int bestNl = 0;
           if constexpr (profile == Profile::C12 || expanded) {
               for (int d = 0; d < 4; ++d) {
                   if (!firstMoveSafe_[d]) continue;
                   for (int side : {0, 1}) {
                       const int across = (d < 2 ? 2 : 0) + side;
                       const int stride = expanded ? 2 : 3;
                       for (int a = 3; a <= 30; a += stride)
                           for (int b = 3; b <= 30; b += stride)
                               for (int offset : {-2, 0, 2}) {
                                   Leg loop[] = {{d, a}, {across, b}, {d ^ 1, a + offset}, {across ^ 1, -1}};
                                   if (!simulate(loop, 4, s) || s.turns > limitT || !pathSafe(s)) continue;
                                   const double rate = exactGain(s) * s.riskFactor / (loopCost_ + s.turns);
                                   if (rate <= bestRate) continue;
                                   bestRate = rate; bestDir = d; bestNl = 4;
                                   std::copy_n(loop, 4, bestLegs);
                               }
                   }
               }
           }
           if (planNl_ > 0 && meTl_ > 0) {
               Leg rem[6]; int remNl = 0;
               if (consumePlan(planLegs_, planNl_, meX_, meY_, rem, remNl) && remNl > 0) {
                   if (simulate(rem, remNl, s) && s.cap && s.turns <= limitT && pathSafe(s)) {
                       double g = exactGain(s);
                       double rate = g * s.riskFactor / (s.turns + loopCost_);
                       if (rate * 1.02 > bestRate) {
                           bestRate = rate * 1.02;
                           bestDir = rem[0].d;
                           bestNl = remNl;
                           std::copy_n(rem, remNl, bestLegs);
                       }
                   }
               }
           }
           for (int i = 0; i < K; ++i) {
               if (elapsedMs() > P_BUDGET_MS) break;
               Cand& c = cands[i];
               if (!simulate(c.legs, c.nl, s)) continue;
               if (!s.cap || s.turns > limitT || !pathSafe(s)) continue;
               double g = exactGain(s);
               double rate = g * s.riskFactor / (s.turns + loopCost_);
               if (rate > bestRate) {
                   bestRate = rate; bestDir = c.legs[0].d;
                   bestNl = c.nl; for (int j = 0; j < c.nl; ++j) bestLegs[j] = c.legs[j];
               }
           }
           auto considerReturn = [&](const Leg* prefix, int length) {
               Leg route[6];
               int count = 0;
               if (!completeLoop(prefix, length, limitT, route, count) ||
                   !simulate(route, count, s) || !pathSafe(s)) return;
               const double rate = exactGain(s) * s.riskFactor / (s.turns + loopCost_);
               if (rate > bestRate) {
                   bestRate = rate;
                   bestDir = route[0].d;
                   bestNl = count;
                   std::copy_n(route, count, bestLegs);
               }
           };
           if (meTl_ > 0) considerReturn(nullptr, 0);
           for (int d = 0; d < 4; ++d) {
               if (d == (meDir_ ^ 1)) continue;
               for (int length = 1; length <= 23 && elapsedMs() < (longerBudget ? 24.0 : 10.0); length += 2) {
                   Leg prefix[2] = {{d, length}, {0, 0}};
                   considerReturn(prefix, 1);
                   for (int side : {0, 1}) {
                       for (int lateral : {2, 5, 9, 15}) {
                           prefix[1] = {(d < 2 ? 2 : 0) + side, lateral};
                           considerReturn(prefix, 2);
                       }
                   }
               }
           }
           if (meTl_ == 0 && remaining > 4) {
               const int d = chooseLaunch(remaining, bestRate);
               if (d >= 0) { bestDir = d; bestNl = 0; }
           }
           // random / hill-climbing refinement with the remaining budget
           {
               static std::uint64_t rs = 88172645463325252ULL;
               auto rnd = [&]() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs >> 11); };
               int iters = 0;
               while (iters < P_RAND_ITERS && elapsedMs() < P_RAND_MS) {
                   ++iters;
                   Leg lg[6]; int nl;
                   if (bestNl > 0 && (rnd() & 1)) {
                       nl = bestNl;
                       for (int j = 0; j < nl; ++j) lg[j] = bestLegs[j];
                       int m = rnd() % nl;
                       if (lg[m].len < 0) m = (nl >= 2) ? nl - 2 : 0;
                       if (lg[m].len < 0) continue;
                       int delta = (int)(rnd() % 7) - 3;
                       if (delta == 0) delta = 1;
                       lg[m].len += delta;
                       if (lg[m].len < 1) continue;
                       if (rnd() % 3 == 0 && nl >= 2) {  // second mutation
                           int m2 = rnd() % nl;
                           if (lg[m2].len > 0) { lg[m2].len += (int)(rnd() % 5) - 2; if (lg[m2].len < 1) continue; }
                       }
                   } else {
                       nl = 3 + rnd() % 3;
                       int d = rnd() % 4;
                       if (d == (meDir_ ^ 1)) d = meDir_;
                       lg[0] = {d, 1 + (int)(rnd() % 22)};
                       for (int j = 1; j < nl; ++j) {
                           int pd = lg[j - 1].d;
                           int nd = ((pd < 2) ? 2 : 0) + (rnd() & 1);
                           lg[j] = {nd, j == nl - 1 ? -1 : 1 + (int)(rnd() % 14)};
                       }
                   }
                   if (!simulate(lg, nl, s) || !s.cap || s.turns > limitT || !pathSafe(s)) continue;
                   double g = exactGain(s);
                   double rate = g * s.riskFactor / (s.turns + loopCost_);
                   if (rate > bestRate) {
                       bestRate = rate; bestDir = lg[0].d;
                       bestNl = nl; for (int j = 0; j < nl; ++j) bestLegs[j] = lg[j];
                   }
               }
           }
#if P_ANNEAL_ITERS > 0
           annealLoops(limitT, bestRate, bestDir, bestLegs, bestNl);
#endif
           if (bestNl > 0) proposal_ = {};
           const double previousRate = transitRate(remaining, s);
           if (previousRate > 0.0 && previousRate * 1.16 >= bestRate) {
               bestRate = previousRate * 1.16;
               if (transit_.turns > 0) {
                   proposal_ = transit_;
                   bestDir = int(proposal_.commands & 3);
                   bestNl = 0;
               } else if (transit_.kind == TransitKind::Launch) {
                   proposal_ = {};
                   bestNl = transit_.loopCount;
                   std::copy_n(transit_.loop.begin(), bestNl, bestLegs);
                   bestDir = bestLegs[0].d;
               }
           }
           int bestL = 0;
           if (bestNl > 0) {
               if (simulate(bestLegs, bestNl, s)) bestL = s.turns; else bestL = INF;
           }
           int arrival = 0;
           if constexpr (rewards) {
               const int coreDir = approachCore(remaining, bestRate);
               if (coreDir >= 0) { bestDir = coreDir; bestNl = 0; bestL = INF; }
               const int attackDir = rewardIntercept(remaining, bestRate, arrival);
               if (attackDir >= 0) { bestDir = attackDir; bestNl = 0; bestL = arrival; proposal_ = {}; }
           } else {
           const bool contested = recentLoss_ >= 15.0 || opTl_ >= 18;
           const bool intrusion = profile != Profile::V2 && invadedTrailValue_ >= 4;
           const int cutHorizon = intrusion ? 10 : (raiding_ ? (contested ? 4 : 1) : remaining);
           int attackDir = intercept(std::min(remaining, cutHorizon), arrival);
           bool patrol = false;
           if (attackDir < 0 && intrusion && meTl_ == 0) {
               attackDir = intercept(std::min(remaining, 8), arrival, true);
               patrol = attackDir >= 0;
           }
           if constexpr (profile == Profile::Core || profile == Profile::Adaptive) {
               const int coreDir = approachCore(remaining, bestRate);
               if (coreDir >= 0) { bestDir = coreDir; bestNl = 0; bestL = INF; }
           }
           if (attackDir >= 0) {
               double disrupted = P_KB + P_KW * opTl_ + 0.12 * std::min(1600, opTl_ * opTl_);
               if constexpr (profile != Profile::V2) disrupted += 3.0 * invadedTrailValue_;
               if (finals_) {
                   const int multiplier = scoreLead_ < 0 ? params_.bounty_comeback_mult : 1;
                   disrupted += std::min(params_.bounty_base_cap, opTl_ * params_.bounty_per_cell) * multiplier;
                   disrupted += 0.8 * enemyHold_;
               }
               if (patrol) disrupted *= 0.55;
               if (raiding_ && contested) disrupted *= 1.0 + std::min(0.60, recentLoss_ / 90.0);
               if (disrupted / (arrival + 2.0) > bestRate) {
                   bestDir = attackDir;
                   bestNl = 0;
                   bestL = arrival;
                   proposal_ = {};
               }
           }
           }
#ifdef DEBUG
           if (turnNo_ >= DBG_T0 && turnNo_ < DBG_T1) {
               std::cerr << "E" << opX_ << ',' << opY_ << 'd' << opDir_ << " etl" << opTl_
                         << " t" << turnNo_ << " tl" << meTl_ << " pos " << meX_ << ',' << meY_
                         << " best " << bestDir << " rate " << bestRate << " nl " << bestNl
                         << " cands " << cands.size() << " minDe " << minDe_
                         << " limitT " << limitT << " bestL " << bestL << std::endl;
           }
#endif
           if (const int intercept = ambush(remaining, bestRate); intercept >= 0) {
               bestDir = intercept;
               bestNl = 0;
               bestL = 1;
               proposal_ = {};
           }
           if (bestDir >= 0) {
               transit_ = {};
               if (bestNl == 0 && proposal_.turns > 0 && bestDir == int(proposal_.commands & 3))
                   bestDir = executeTransit(proposal_);
               if (bestNl > 0) {
                   planNl_ = bestNl;
                   for (int j = 0; j < bestNl; ++j) planLegs_[j] = bestLegs[j];
                   planX0_ = meX_; planY0_ = meY_;
               } else {
                   planNl_ = 0;
               }
               committed_ = bestL;
               return bestDir;
           }
           planNl_ = 0;
           transit_ = {};
           // ---- fallbacks ----
#ifdef DEBUG
           static int fbCount = 0;
           ++fbCount;
           if (turnNo_ % 5 == 0 && meTl_ == 0) {
               std::cerr << "FB t" << turnNo_ << " tl " << meTl_ << " pos " << meX_ << ',' << meY_
                         << " cands " << cands.size() << " limitT " << limitT << std::endl;
           }
#endif
           if (meTl_ == 0) {
               int d = frontierMove();
               if (d >= 0) return executeTransit(proposal_);
           }
           {
               int bd = -1, bv = INF;
               for (int d = 0; d < 4; ++d) {
                   if (d == (meDir_ ^ 1)) continue;
                   int nx = meX_ + strat_detail::DX[d], ny = meY_ + strat_detail::DY[d];
                   if (!inb(nx, ny)) continue;
                   int k = ny * W_ + nx;
                   if (terr_[k] == T_WALL || trl_[k] == seat_) continue;
                   if (!stepSafe(d)) continue;
                   const int landing = moveAt(idx(meX_, meY_), d, myHold_).last;
                   int v = hd_[landing];
                   if (v < bv) { bv = v; bd = d; }
               }
               if (bd >= 0) return bd;
           }
           for (int d = 0; d < 4; ++d) {
               if (d == (meDir_ ^ 1)) continue;
               int nx = meX_ + strat_detail::DX[d], ny = meY_ + strat_detail::DY[d];
               if (inb(nx, ny) && terr_[ny * W_ + nx] != T_WALL && stepSafe(d)) return d;
           }
           return meDir_;
       }
       using Rows = std::array<std::uint64_t, 48>;
       Rows exterior(const Rows& wall) const {
           Rows reach{};
           std::uint64_t edge = edgeMask_;
           for (int y = 0; y < H_; ++y) {
               std::uint64_t fr = ~wall[y] & rowFull_;
               reach[y] = (y == 0 || y == H_ - 1) ? fr : (fr & edge);
           }
           bool ch = true;
           while (ch) {
               ch = false;
               for (int y = 0; y < H_; ++y) {
                   std::uint64_t fr = ~wall[y] & rowFull_;
                   std::uint64_t sd = reach[y] | (fr & ((y > 0 ? reach[y - 1] : 0ULL)
                                                     | (y + 1 < H_ ? reach[y + 1] : 0ULL)));
                   std::uint64_t nr = strat_detail::hfillFwd(sd, fr) | strat_detail::hfillRev(sd, fr);
                   if (nr != reach[y]) { reach[y] = nr; ch = true; }
               }
               for (int y = H_ - 1; y >= 0; --y) {
                   std::uint64_t fr = ~wall[y] & rowFull_;
                   std::uint64_t sd = reach[y] | (fr & ((y > 0 ? reach[y - 1] : 0ULL)
                                                     | (y + 1 < H_ ? reach[y + 1] : 0ULL)));
                   std::uint64_t nr = strat_detail::hfillFwd(sd, fr) | strat_detail::hfillRev(sd, fr);
                   if (nr != reach[y]) { reach[y] = nr; ch = true; }
               }
           }
           return reach;
       }
       void findPockets() {
           const auto outer = exterior(rOwn_);
           pocket_.fill(-1);
           for (int y = 0; y < H_; ++y) {
               auto enclosed = rowFull_ & ~(outer[y] | rOwn_[y]);
               while (enclosed) {
                   const int k = y * W_ + strat_detail::ctz64(enclosed);
                   enclosed &= enclosed - 1;
                   if (own_[k] < 0 && terr_[k] != T_WALL && base_[k] < 0) pocket_[k] = -2;
               }
           }
           for (int k = 0; k < tileCount_; ++k) {
               if (pocket_[k] != -2) continue;
               int head = 0, tail = 1;
               qbuf_[0] = k;
               pocket_[k] = k;
               while (head < tail) {
                   const int cell = qbuf_[head++];
                   for (const auto m : moves_[cell]) {
                       if (m.first < 0 || pocket_[m.first] != -2) continue;
                       pocket_[m.first] = k;
                       qbuf_[tail++] = m.first;
                   }
               }
           }
       }
       double exactGain(const Sim& s) {
           ++claimStamp_;
           Rows wall{};
           for (int y = 0; y < H_; ++y) wall[y] = rOwn_[y] | rTrl_[y];
           for (int k : myTrail_)
               if (pocket_[k] >= 0) touched_[pocket_[k]] = claimStamp_;
           double gain = constGain_ + s.pickupCredit;
           int rawFace = trailFace_;
           for (int i = 0; i < s.nt; ++i) {
               const int k = s.tcells[i];
               wall[k / W_] |= 1ULL << (k % W_);
               if (pocket_[k] >= 0) touched_[pocket_[k]] = claimStamp_;
               if (base_[k] >= 0) continue;
               gain += cellVal(k);
               rawFace += face(k);
           }
           const auto reach = exterior(wall);
           for (int y = 0; y < H_; ++y) {
               auto cells = ~wall[y] & rowFull_ & ~reach[y];
               while (cells) {
                   const int k = y * W_ + strat_detail::ctz64(cells);
                   cells &= cells - 1;
                   if (base_[k] >= 0 || terr_[k] == T_WALL) continue;
                   if (pocket_[k] >= 0 && touched_[pocket_[k]] != claimStamp_) continue;
                   gain += cellVal(k);
                   rawFace += face(k);
               }
           }
           if (s.coreAtClose) {
               const int rate = int(params_.core_closure_bonus_rate * 1000 + 0.5);
               const int bonus = rawFace * rate / 1000;
               const double future = std::clamp((maxTurns_ - turnNo_ - s.turns) / 230.0, 0.0, 1.0);
               gain += bonus * (1.0 + 1.5 * future);
           }
           return gain;
       }
};

using Strategy = FinalsPlanner<Profile::Adaptive, true, true>;
