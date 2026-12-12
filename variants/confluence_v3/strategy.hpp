#pragma once
#include "bot_sdk.hpp"
#include <chrono>

namespace confluence {
using Word = unsigned long long;
static_assert(sizeof(Word) == 8, "64-bit board rows required");

template<class T> constexpr T least(T a, T b) { return a < b ? a : b; }
template<class T> constexpr T most(T a, T b) { return a < b ? b : a; }
template<class T> constexpr T bounded(T v, T lo, T hi) { return least(hi, most(lo, v)); }
template<class Input, class Output>
void copyItems(Input src, int count, Output dest) {
    for (int i = 0; i < count; ++i) *dest++ = *src++;
}

// Stable ranking keeps discovery order on ties for geometrically symmetric moves.
template<class T, class Before>
void rankBy(std::vector<T>& items, Before before) {
    const int n = static_cast<int>(items.size());
    if (n < 2) return;
    std::vector<T> scratch(n);
    for (int span = 1; span < n; span *= 2) {
        for (int start = 0; start < n; start += 2 * span) {
            int left = start, right = least(n, start + span);
            const int middle = right, end = least(n, right + span);
            for (int out = start; out < end; ++out) {
                const bool takeRight = right < end &&
                    (left == middle || before(items[right], items[left]));
                scratch[out] = std::move(items[takeRight ? right++ : left++]);
            }
        }
        items.swap(scratch);
    }
}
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
inline Word hfillFwd(Word seed, Word freeMask) {
       Word g = seed, p = freeMask;
       g |= p & (g << 1); p &= p << 1;
       g |= p & (g << 2); p &= p << 2;
       g |= p & (g << 4); p &= p << 4;
       g |= p & (g << 8); p &= p << 8;
       g |= p & (g << 16); p &= p << 16;
       g |= p & (g << 32);
       return g;
}
inline Word hfillRev(Word seed, Word freeMask) {
       Word g = seed, p = freeMask;
       g |= p & (g >> 1); p &= p >> 1;
       g |= p & (g >> 2); p &= p >> 2;
       g |= p & (g >> 4); p &= p >> 4;
       g |= p & (g >> 8); p &= p >> 8;
       g |= p & (g >> 16); p &= p >> 16;
       g |= p & (g >> 32);
       return g;
}
inline int ctz64(Word v) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_ctzll(v);
#else
    int n = 0;
    while ((v & 1) == 0) { v >>= 1; ++n; }
    return n;
#endif
}
class FinalsPlanner {
public:
       explicit FinalsPlanner(const bot_sdk::InitState& init) {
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
                   const int dx = DX[d], dy = DY[d];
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
               strategic_[k] = most(0.0, 1.0 - coreDistance[k] / 14.0)
                   + 0.45 * most(0.0, 1.0 - balance / 19.0);
           }
       }
       std::string act(const bot_sdk::TurnState& state) {
           turnStart_ = std::chrono::steady_clock::now();
           readState(state);
           if (!meAlive_ || (transit_.kind != TransitKind::None &&
               (expectedLanding_ != idx(meX_, meY_) || expectedHeading_ != meDir_))) transit_ = {};
           if (meAlive_) lastVisit_[idx(meX_, meY_)] = turnNo_;
           int d;
           if (!meAlive_) {
               planNl_ = 0;

               d = meDir_;
           } else {
               d = decide();
               if (!firstMoveSafe_[d]) {
                   int alternative = -1, best = -INF;
                   for (int dir = 0; dir < 4; ++dir) {
                       if (!firstMoveSafe_[dir]) continue;
                       const auto m = moveAt(idx(meX_, meY_), dir, myHold_);
                       const int value = (own_[m.last] == seat_ ? 40 : 0) +
                           least(20, de_[m.last]) - least(100, hd_[m.last]);
                       if (value > best) { best = value; alternative = dir; }
                   }
                   if (alternative >= 0) { d = alternative; planNl_ = 0; transit_ = {}; }
               }
           }
           return std::string(1, DC[d]);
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
           int holdAfterClose;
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
           Leg legs[6]{};
           int nl;
       };
       // ================= static map =================
       int W_ = 0, H_ = 0, tileCount_ = 0;
       int seat_ = 0, opp_ = 1;
       int maxTurns_ = 600;
       double loopCost_ = 25.0;
       int calibX_[2]{}, calibY_[2]{};
       std::array<int, MAXC> base_{}, terr_{};
       std::array<bool, MAXC> boost_{};
       std::vector<int> markers_;
       std::vector<std::array<int, MAXC>> markerDistance_;
       const std::array<int, MAXC>* forecastDistance_ = nullptr;
       std::array<double, MAXC> strategic_{}, captureValue_{};
       Word rowFull_ = 0, edgeMask_ = 0;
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
       std::array<bool, 4> firstMoveSafe_{};
       struct Move { int first = -1, last = -1; };
       struct RouteNode { int cell, heading, turns, firstDir, deadline, parent = -1; };
       enum class TransitKind { None, Launch, Frontier, Core };
       struct Transit {
           TransitKind kind = TransitKind::None;
           Word commands = 0;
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

       bool finals_ = false;
       // A source enclosed by old territory only pays out when its component is touched.
       std::array<int, MAXC> pocket_{}, touched_{};
       int claimStamp_ = 0, trailFace_ = 0;
       std::array<RouteNode, MAXC * 4> routes_{};
       std::array<int, MAXC> hd_{};       // distance to my territory in cells
       std::array<int, MAXC> raidDist_{}; // map distance to capturable enemy land
       std::array<int, MAXP> ps_{};
       std::array<Word, 48> rOwn_{}, rTrl_{};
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
       // ================= helpers =================
       std::chrono::steady_clock::time_point turnStart_{};
       bool beforeTurnMs(int milliseconds) const {
           return std::chrono::steady_clock::now() - turnStart_ < std::chrono::milliseconds(milliseconds);
       }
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
           const int chosen = dirIndex(st.beams[opp_].dir);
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
           observeCutChoice(st);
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
           const int remaining = maxTurns_ - turnNo_ + 1;
           loopCost_ = (myHold_ > 0 || remaining <= 35) ? 13.0 : 25.0;
           if (myHold_ > 0 && myHold_ <= 10) loopCost_ = 8.0;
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
                         bounded(recentLoss_ / 42.0, 0.0, 1.6) +
                         bounded(-scoreLead_ / 850.0, -0.45, 0.75);
           const auto& me = st.beams[seat_];
           const auto& op = st.beams[opp_];
           meX_ = me.x; meY_ = me.y; meDir_ = dirIndex(me.dir); meAlive_ = me.alive;
           opX_ = op.x; opY_ = op.y; opDir_ = dirIndex(op.dir); opAlive_ = op.alive;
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
               Word o = 0, t = 0;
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
           const double future = bounded((remaining - 15) / 170.0, 0.0, 1.0);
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
                       value += future * announced * most(0.0, 1.0 - distance / 10.0);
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
       void buildEnemyReach() {
           const int start = opAlive_ ? idx(opX_, opY_) : idx(calibX_[opp_], calibY_[opp_]);
           const int heading = opAlive_ ? opDir_ : opp_;
           const int delay = opAlive_ ? 0 : opRestart_;
           std::array<bool, MAXC * 4> seen{};
           de_.fill(INF);
           deTick_.fill(INF);
           de_[start] = delay;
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
                   de_[move.first] = least(de_[move.first], turn);
                   deTick_[move.first] = least(deTick_[move.first], tick);
                   if (own_[move.first] == opp_) enemyHomeTick_ = least(enemyHomeTick_, tick);
                   if (move.last < 0) continue;
                   if (move.last != move.first) {
                       if (trl_[move.last] == opp_ && tick + 1 <= enemyHomeTick_) continue;
                       de_[move.last] = least(de_[move.last], turn);
                       deTick_[move.last] = least(deTick_[move.last], tick + 1);
                       if (own_[move.last] == opp_) enemyHomeTick_ = least(enemyHomeTick_, tick + 1);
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
                   int nx = x + DX[d], ny = y + DY[d];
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
           const int horizon = least(remaining, least((deadline + 1) / 2, minDe_ - 1));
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
                       if (own_[cell] != seat_) safeUntil = least(safeUntil, de_[cell] - 1);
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
                       x += DX[d]; y += DY[d];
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
                                   int nx = x + DX[d], ny = y + DY[d];
                                   if (!inb(nx, ny) || terr_[idx(nx, ny)] == T_WALL) return false;
                               }
                               s.cap = true;
                               s.closeTick = 2 * s.turns + st + 1;
                               ++s.turns;
                               s.coreAtClose = elapsed < coreUntil;
                               s.holdAfterClose = most(0, coreUntil - elapsed - 1);
                               s.pickupCredit = 0;
                               if (picked && coreCell_ >= 0) {
                                   const int pickupTurn = coreUntil - params_.core_hold_turns;
                                   const int race = most(spawnDelay_, de_[coreCell_]);
                                   const int usable = least(coreUntil - elapsed - 1,
                                       maxTurns_ - turnNo_ - elapsed);
                                   const double probability = 1.0 / (1.0 + 0.42 * most(0, pickupTurn - race));
                                   s.pickupCredit = int(most(0, usable) * probability * 5.8);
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
           for (int t = 0; t < least(horizon, 80); ++t) {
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
                   const int cost = 24 * least(1000, home) - least(12, de_[move.last]) + (heading != d);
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
           const int close = 2 * approach + s.closeTick;
           if (approach == 0 && !firstMoveSafe_[s.firstDir]) return false;
           if (meTl_ > 0 && minDeTick_ <= close) return false;
           const double aggression = (2.5 + cutAttempts_) / (4.0 + cutOpportunities_);
           const int allowance = aggression > 0.72 ? 4 : 8;
           int worstWindow = 0, dangerCells = 0;
           for (int i = 0; i < s.nt; ++i) {
               const int arrival = deTick_[s.tcells[i]];
               const int firstCut = 2 * approach + s.drawnTick[i] + 1;
               const int window = close - most(arrival, firstCut) + 1;
               if (window <= 0) continue;
               if (arrival <= 4 || window > allowance || ++dangerCells > 10) return false;
               worstWindow = most(worstWindow, window);
           }
           double penalty = (0.028 * worstWindow + 0.015 * dangerCells) * (0.6 + aggression);
           s.riskFactor = 1.0 - penalty;
           return true;
       }
       double closureRate(const Sim& s, int approach = 0) {
           const double gain = exactGain(s);
           const int turns = s.turns + approach;
           const double earned = gain * s.riskFactor;
           const bool valuable = myHold_ > 0 || s.coreAtClose || scoreLead_ > 0;
           if (!valuable || s.riskFactor >= 1.0)
               return earned / (loopCost_ + turns);
           const int remaining = maxTurns_ - turnNo_ + 1;
           const int trail = meTl_ + s.nt;
           const int bountyRisk = least(params_.bounty_base_cap, params_.bounty_per_cell * trail) *
               (scoreLead_ > 0 ? params_.bounty_comeback_mult : 1);
           const int remainingHold = least(s.holdAfterClose, remaining - turns);
           const double loss = 0.52 * bountyRisk + 1.15 * remainingHold;
           return (earned - (1.0 - s.riskFactor) * loss) / (loopCost_ + turns);
       }
       bool bankThreatened(int remaining, Leg* best, int& count, int& direction) {
           if (meTl_ < 4 || minDe_ > 6 || (myHold_ <= 0 && (scoreLead_ <= 0 || meTl_ < 10))) return false;
           const int limit = least(remaining, least(minDe_, myHold_ > 0 ? 4 : 5));
           int firstTick = 2 * limit + 1;
           double value = -1.0;
           const auto consider = [&](const Leg* prefix, int length) {
               Leg route[6];
               int routeCount = 0;
               Sim simulated;
               if (!completeLoop(prefix, length, limit, route, routeCount) ||
                   !simulate(route, routeCount, simulated) || !pathSafe(simulated) ||
                   simulated.closeTick > firstTick) return;
               const double rate = closureRate(simulated);
               if (simulated.closeTick == firstTick && rate <= value) return;
               firstTick = simulated.closeTick;
               value = rate;
               count = routeCount;
               direction = route[0].d;
               copyItems(route, routeCount, best);
           };
           consider(nullptr, 0);
           for (int d = 0; d < 4; ++d) {
               if (!firstMoveSafe_[d]) continue;
               for (int length : {1, 2, 4}) {
                   const Leg prefix{d, length};
                   consider(&prefix, 1);
               }
           }
           return count > 0;
       }
       Word routeCommands(int node) const {
           Word commands = 0;
           while (node >= 0 && routes_[node].turns > 0) {
               const auto& step = routes_[node];
               commands |= Word(step.heading) << (2 * (step.turns - 1));
               node = step.parent;
           }
           return commands;
       }
       int revisitPenalty(int cell) const {
           const int previous = lastVisit_[cell];
           return previous ? most(0, 18 - (turnNo_ - previous)) : 0;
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
           if (trip.kind == TransitKind::Core) return validateCore(remaining, trip);
           if (trip.kind == TransitKind::None || trip.turns + 3 > remaining || meTl_ > 0) return 0.0;
           int cell = idx(meX_, meY_), heading = meDir_;
           for (int t = 0; t < trip.turns; ++t) {
               const int d = int((trip.commands >> (2 * t)) & 3);
               if (d == (heading ^ 1) || (t == 0 && !firstMoveSafe_[d])) return 0.0;
               const auto move = moveAt(cell, d, myHold_, t);
               if (move.last < 0 || own_[move.first] != seat_ || own_[move.last] != seat_) return 0.0;
               // A new pickup changes all later landing cells.
               if (availableCore(move.first, t) || availableCore(move.last, t) ||
                   (move.last == coreCell_ && t + 1 == spawnDelay_)) return 0.0;
               cell = move.last;
               heading = d;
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
           return 0.94 * closureRate(sim, trip.turns);
       }
       struct CometPath {
           std::array<Word, (MAXC + 63) / 64> trail{};
           Word commands = 0;
           int cell, heading, length, deadline, banked = 0;
           bool existing;
       };
       void observeCoreRace() {
           if (coreCell_ < 0) {
               watchedCore_ = -1;
               enemyTracks_ = 0.5;
               return;
           }
           const int eta = de_[coreCell_];
           if (watchedCore_ == coreCell_ && opAlive_) {
               const double tracking = eta < lastRaceEta_ ? 1.0 : (eta == lastRaceEta_ ? 0.34 : 0.0);
               enemyTracks_ = 0.75 * enemyTracks_ + 0.25 * tracking;
           } else {
               enemyTracks_ = opAlive_ ? 0.5 : 0.0;
           }
           watchedCore_ = coreCell_;
           lastRaceEta_ = eta;
       }
       CometPath cometStart() const {
           return {{}, 0, idx(meX_, meY_), meDir_, meTl_, minDeTick_, 0, meTl_ > 0};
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
                       path.banked += least(18, path.length);
                       path.trail.fill(0);
                       path.length = 0;
                       path.deadline = INF;
                       path.existing = false;
                   }
               } else {
                   path.trail[k / 64] |= bit;
                   ++path.length;
                   path.deadline = least(path.deadline, deTick_[k] + 1);
                   if (path.deadline <= tick) return false;
               }
           }
           path.heading = direction;
           path.cell = move.last;
           path.commands |= Word(direction) << (2 * t);
           return true;
       }
       bool cometReturn(CometPath& picked, int& turns, int limit, int& returnBudget) {
           if (picked.length == 0) return true;
           std::vector<CometPath> layer{picked}, next;
           next.reserve(135);
           const int stop = least(31, least(limit, turns + 13));
           for (int t = turns; t < stop; ++t) {
               next.clear();
               for (const auto& node : layer) {
                   if (returnBudget-- <= 0) return false;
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
               rankBy(next, [&](const CometPath& a, const CometPath& b) {
                   const auto cost = [&](const CometPath& p) {
                       return 7 * least(100, hd_[p.cell]) + p.length - 2 * least(10, p.deadline - 2 * t);
                   };
                   return cost(a) < cost(b);
               });
               std::array<unsigned char, 4 * MAXC> count{};
               layer.clear();
               for (const auto& node : next) {
                   auto& copies = count[4 * node.cell + node.heading];
                   if (copies == 2) continue;
                   ++copies;
                   layer.push_back(node);
                   if (layer.size() == 45) break;
               }
               if (layer.empty()) break;
           }
           return false;
       }
       double coreRate(int arrival, int total, int banked, int remaining) const {
           const int hold = least(params_.core_hold_turns, remaining - arrival);
           const int race = most(spawnDelay_, de_[coreCell_]);
           const int late = most(0, arrival - race);
           const double chance = most(0.12, 1.0 - late * (0.12 + 0.12 * enemyTracks_));
           const int home = total - arrival;
           const double value = 7.0 * hold + 20.0 + 1.5 * least(24, banked);
           return chance * value / (6.0 + arrival + home);
       }
       double validateCore(int remaining, const Transit& trip) {
           if (trip.turns < 1 || trip.turns > remaining || trip.turns > 31) return 0.0;
           const bool held = myHold_ > 0;
           if (held != (trip.pickupIn == 0)) return 0.0;
           if (!held && (trip.target != coreCell_ || trip.pickupIn < 1)) return 0.0;
           if (held && (myHold_ < trip.turns || meTl_ == 0)) return 0.0;
           auto path = cometStart();
           int arrival = held ? 0 : -1;
           Leg legs[31];
           for (int t = 0; t < trip.turns; ++t) {
               const int d = int((trip.commands >> (2 * t)) & 3);
               bool pickup = false;
               if (!cometStep(path, d, t, arrival >= 0, pickup)) return 0.0;
               if (arrival < 0 && (pickup || (t + 1 == spawnDelay_ && path.cell == coreCell_)))
                   arrival = t + 1;
               legs[t] = {d, 1};  // simulate finishes the full command even for a one-cell leg
           }
           if (path.length || arrival < 0 || arrival != trip.pickupIn) return 0.0;
           if (!held) return coreRate(arrival, trip.turns, path.banked, remaining);
           Sim bank;
           if (!simulate(legs, trip.turns, bank) || !pathSafe(bank)) return 0.0;
           // The crystal is already ours. Compare the actual pending closure with fresh loops.
           return closureRate(bank);
       }
       int approachCore(int remaining, double& bestRate) {
           if (!forecastDistance_ || remaining <= 7 || myHold_ > 0) return -1;
           const auto& distance = *forecastDistance_;
           const int earliest = most(spawnDelay_, (distance[idx(meX_, meY_)] + 1) / 2);
           const int race = most(spawnDelay_, de_[coreCell_]);
           const int horizon = least(26, least(remaining - 2, race + (enemyTracks_ > 0.65 ? 3 : 5)));
           if (earliest > horizon || coreRate(earliest, earliest, 24, remaining) <= bestRate) return -1;

           int best = -1, returnBudget = 1800;
           std::vector<CometPath> layer{cometStart()}, next;
           for (int t = 0; t < horizon && !layer.empty(); ++t) {
               const int arrival = t + 1;
               next.clear();
               for (const auto& node : layer) {
                   for (int d = 0; d < 4; ++d) {
                       auto candidate = node;
                       bool pickup = false;
                       if (!cometStep(candidate, d, t, false, pickup)) continue;
                       pickup |= arrival == spawnDelay_ && candidate.cell == coreCell_;
                       if (pickup) {
                           int total = arrival;
                           if (candidate.length) {
                               const int home = (hd_[candidate.cell] + 1) / 2;
                               if (returnBudget <= 0 || home > 13 ||
                                   coreRate(arrival, arrival + home, 24, remaining) <= bestRate) continue;
                               const int limit = least(remaining, arrival + params_.core_hold_turns);
                               if (!cometReturn(candidate, total, limit, returnBudget)) continue;
                           }
                           const double rate = coreRate(arrival, total, candidate.banked, remaining);
                           if (rate > bestRate) {
                               bestRate = rate;
                               best = int(candidate.commands & 3);
                               proposal_ = {TransitKind::Core, candidate.commands, total, coreCell_};
                               proposal_.pickupIn = arrival;
                           }
                       } else if (distance[candidate.cell] <= 2 * (horizon - arrival)) {
                           next.push_back(candidate);
                       }
                   }
               }
               const auto cost = [&](const CometPath& p) {
                   return 8 * distance[p.cell] + p.length - least(10, p.deadline - 2 * arrival);
               };
               rankBy(next, [&](const CometPath& a, const CometPath& b) { return cost(a) < cost(b); });
               layer.clear();
               std::array<unsigned char, 4 * MAXC> kept{};
               for (const auto& p : next) {
                   auto& count = kept[4 * p.cell + p.heading];
                   if (count == 2) continue;
                   ++count;
                   layer.push_back(p);
                   if (layer.size() == 64) break;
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
                   int value = least(36, slack) - node.turns - revisitPenalty(node.cell);
                   int ahead = node.cell;
                   for (int i = 0; i < 8; ++i) {
                       ahead = moves_[ahead][d].first;
                       if (ahead < 0 || own_[ahead] == seat_) break;
                       value += int(2 * cellVal(ahead));
                   }
                   exits.push_back({node.cell, node.heading, d, node.turns, node.firstDir, value, parent});
               }
           }
           rankBy(exits, [](const Launch& a, const Launch& b) {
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
               if (picked.size() >= 12u) break;
           }
           int approachDir = -1;
           for (const auto& e : picked) {

               for (int a : {2, 4, 7, 11, 16}) {
                   for (int b : {2, 5, 9, 15}) {
                       for (int side : {0, 1}) {
                           const Leg prefix[2] = {{e.out, a}, {(e.out < 2 ? 2 : 0) + side, b}};
                           Leg route[6];
                           int count;
                           Sim s;
                           if (!completeLoop(prefix, 2, remaining - e.distance, route, count, e.cell, e.heading, e.distance) ||
                               !simulate(route, count, s, e.cell, e.heading, e.distance) || !pathSafe(s, e.distance)) continue;
                           const double rate = 0.94 * closureRate(s, e.distance);
                           if (rate > bestRate) {
                               bestRate = rate;
                               approachDir = e.first;
                               proposal_ = {TransitKind::Launch, routeCommands(e.routeNode),
                                   e.distance, e.cell, e.out, count};
                               copyItems(route, count, proposal_.loop.begin());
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
           if (walked < 1 || walked > 2 || tx != planX0_ + walked * DX[d] ||
               ty != planY0_ + walked * DY[d]) return false;
           const int left = legs[0].len < 0 ? -1 : most(0, legs[0].len - walked);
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
                   const int safety = least(15, de_[move.last] - node.turns);
                   if (safety < (scoreLead_ > 0 ? 5 : 3)) continue;
                   int score = safety - 3 * node.turns - revisitPenalty(node.cell);
                   if (raiding_) score -= 6 * least(100, raidDist_[move.first]);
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
       static double annealChance(double cost) {
           // Approximate exp(-cost) with four smaller reciprocal steps.
           if (cost >= 12.0) return 0.0;
           double quarter = 1.0 + cost * (0.25 + cost / 32.0);
           return 1.0 / (quarter * quarter * quarter * quarter);
       }
       void annealLoops(int limit, double& bestRate, int& bestDir, Leg* bestLegs, int& bestNl) {
           if (limit < 3) return;
           constexpr int cycle = 1100;
           Word rng = 88172645463325252ULL + 0x9e3779b97f4a7c15ULL *
               (turnNo_ * MAXC + idx(meX_, meY_) + seat_);
           auto random = [&]() {
               rng ^= rng << 13;
               rng ^= rng >> 7;
               rng ^= rng << 17;
               return static_cast<unsigned>(rng >> 32);
           };
           Leg current[6];
           int currentNl = 0;
           double currentRate = 0.0, temperature = 0.0;
           Sim sample;
           for (int i = 0; i < 7400 && beforeTurnMs(58); ++i) {
               if (i % cycle == 0) {
                   currentNl = bestNl;
                   copyItems(bestLegs, bestNl, current);
                   currentRate = bestNl > 0 && simulate(current, currentNl, sample) && pathSafe(sample)
                       ? closureRate(sample) : 0.0;
                   temperature = 0.14 * most(1.0, currentRate);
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
                   copyItems(current, count, proposal);
                   const int edge = random() % finite;
                   const int delta = 1 + int(random() % (operation < 6 ? 7 : 3));
                   proposal[edge].len += (random() & 1) ? delta : -delta;
                   if (proposal[edge].len < 1) continue;
                   if (operation == 2) proposal[edge].d ^= 1;
                   if (operation == 3) {
                       Leg repaired[6];
                       if (!completeLoop(proposal, edge + 1, limit, repaired, count)) continue;
                       copyItems(repaired, count, proposal);
                   }
               }
               if (!simulate(proposal, count, sample) || !sample.cap || sample.turns > limit || !pathSafe(sample)) continue;
               const double rate = closureRate(sample);
               if (rate > bestRate) {
                   bestRate = rate;
                   bestDir = proposal[0].d;
                   bestNl = count;
                   copyItems(proposal, count, bestLegs);
               }
               const double change = rate - currentRate;
               const double draw = double(random()) / 4294967296.0;
               if (change >= 0.0 || draw < annealChance(-change / temperature)) {
                   currentRate = rate;
                   currentNl = count;
                   copyItems(proposal, count, current);
               }
           }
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
               minDe_ = least(minDe_, de_[k]);
               minDeTick_ = least(minDeTick_, deTick_[k]);
           }
           buildHomeDist();
           if (meTl_ == 0) planNl_ = 0;
           const int limitT = remaining;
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
           const int K = least(1550, int(cands.size()));
           rankBy(cands, [](const Cand& a, const Cand& b) { return a.est > b.est; });
           double bestRate = 0;
           int bestDir = -1;
           Leg bestLegs[6]; int bestNl = 0;
           {
               for (int d = 0; d < 4; ++d) {
                   if (!firstMoveSafe_[d]) continue;
                   for (int side : {0, 1}) {
                       const int across = (d < 2 ? 2 : 0) + side;
                       const int stride = 2;
                       for (int a = 3; a <= 30; a += stride)
                           for (int b = 3; b <= 30; b += stride)
                               for (int offset : {-2, 0, 2}) {
                                   Leg loop[] = {{d, a}, {across, b}, {d ^ 1, a + offset}, {across ^ 1, -1}};
                                   if (!simulate(loop, 4, s) || s.turns > limitT || !pathSafe(s)) continue;
                                   const double rate = closureRate(s);
                                   if (rate <= bestRate) continue;
                                   bestRate = rate; bestDir = d; bestNl = 4;
                                   copyItems(loop, 4, bestLegs);
                               }
                   }
               }
           }
           if (planNl_ > 0 && meTl_ > 0) {
               Leg rem[6]; int remNl = 0;
               if (consumePlan(planLegs_, planNl_, meX_, meY_, rem, remNl) && remNl > 0) {
                   if (simulate(rem, remNl, s) && s.cap && s.turns <= limitT && pathSafe(s)) {
                       const double rate = closureRate(s);
                       if (rate * 1.02 > bestRate) {
                           bestRate = rate * 1.02;
                           bestDir = rem[0].d;
                           bestNl = remNl;
                           copyItems(rem, remNl, bestLegs);
                       }
                   }
               }
           }
           for (int i = 0; i < K && beforeTurnMs(15); ++i) {
               Cand& c = cands[i];
               if (!simulate(c.legs, c.nl, s)) continue;
               if (!s.cap || s.turns > limitT || !pathSafe(s)) continue;
               const double rate = closureRate(s);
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
               const double rate = closureRate(s);
               if (rate > bestRate) {
                   bestRate = rate;
                   bestDir = route[0].d;
                   bestNl = count;
                   copyItems(route, count, bestLegs);
               }
           };
           if (meTl_ > 0) considerReturn(nullptr, 0);
           for (int d = 0; d < 4; ++d) {
               if (d == (meDir_ ^ 1)) continue;
               for (int length = 1; length <= 23; length += 2) {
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
               static Word rs = 88172645463325252ULL;
               auto rnd = [&]() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs >> 11); };
               int iters = 0;
               while (iters < 3800 && beforeTurnMs(30)) {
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
                   const double rate = closureRate(s);
                   if (rate > bestRate) {
                       bestRate = rate; bestDir = lg[0].d;
                       bestNl = nl; for (int j = 0; j < nl; ++j) bestLegs[j] = lg[j];
                   }
               }
           }
           annealLoops(limitT, bestRate, bestDir, bestLegs, bestNl);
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
                   copyItems(transit_.loop.begin(), bestNl, bestLegs);
                   bestDir = bestLegs[0].d;
               }
           }
           int bestL = proposal_.turns > 0 ? proposal_.turns : INF;
           if (bestNl > 0) {
               if (simulate(bestLegs, bestNl, s)) bestL = s.turns; else bestL = INF;
           }
           int arrival = 0;
           const bool contested = recentLoss_ >= 15.0 || opTl_ >= 18;
           const bool intrusion = invadedTrailValue_ >= 4;
           const int baselineHorizon = intrusion ? 10 : (raiding_ ? (contested ? 4 : 1) : remaining);
           const int cutHorizon = most(baselineHorizon, least(6, enemyHold_ - 1));
           int attackDir = intercept(least(remaining, cutHorizon), arrival);
           bool patrol = false;
           if (attackDir < 0 && intrusion && meTl_ == 0) {
               attackDir = intercept(least(remaining, 8), arrival, true);
               patrol = attackDir >= 0;
           }
           {
               const int coreDir = approachCore(remaining, bestRate);
               if (coreDir >= 0) { bestDir = coreDir; bestNl = 0; bestL = proposal_.turns; }
           }
           if (attackDir >= 0) {
               double disrupted = 6.0 + 1.5 * opTl_ + 0.12 * least(1600, opTl_ * opTl_);
               disrupted += 3.0 * invadedTrailValue_;
               if (finals_) {
                   const int multiplier = scoreLead_ < 0 ? params_.bounty_comeback_mult : 1;
                   disrupted += least(params_.bounty_base_cap, opTl_ * params_.bounty_per_cell) * multiplier;
                   // A surviving cut transfers the crystal with its remaining timer.
                   const int usable = most(0, least(enemyHold_, remaining) - arrival);
                   disrupted += 5.8 * usable;
               }
               if (patrol) disrupted *= 0.55;
               if (raiding_ && contested) disrupted *= 1.0 + least(0.60, recentLoss_ / 90.0);
               if (disrupted / (arrival + 2.0) > bestRate) {
                   bestDir = attackDir;
                   bestNl = 0;
                   bestL = arrival;
                   proposal_ = {};
               }
           }
           if (bestL > 2 && meTl_ > 0) {
               Leg bank[6];
               int bankCount = 0, bankDir = -1;
               if (bankThreatened(remaining, bank, bankCount, bankDir) &&
                   simulate(bank, bankCount, s) && s.turns + 1 < bestL) {
                   copyItems(bank, bankCount, bestLegs);
                   bestNl = bankCount;
                   bestDir = bankDir;
                   bestL = s.turns;
                   proposal_ = {};
               }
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

               return bestDir;
           }
           planNl_ = 0;
           transit_ = {};
           // ---- fallbacks ----
           if (meTl_ == 0) {
               int d = frontierMove();
               if (d >= 0) return executeTransit(proposal_);
           }
           {
               int bd = -1, bv = INF;
               for (int d = 0; d < 4; ++d) {
                   if (d == (meDir_ ^ 1)) continue;
                   int nx = meX_ + DX[d], ny = meY_ + DY[d];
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
               int nx = meX_ + DX[d], ny = meY_ + DY[d];
               if (inb(nx, ny) && terr_[ny * W_ + nx] != T_WALL && stepSafe(d)) return d;
           }
           return meDir_;
       }
       using Rows = std::array<Word, 48>;
       Rows exterior(const Rows& wall) const {
           Rows reach{};
           Word edge = edgeMask_;
           for (int y = 0; y < H_; ++y) {
               Word fr = ~wall[y] & rowFull_;
               reach[y] = (y == 0 || y == H_ - 1) ? fr : (fr & edge);
           }
           bool ch = true;
           while (ch) {
               ch = false;
               for (int y = 0; y < H_; ++y) {
                   Word fr = ~wall[y] & rowFull_;
                   Word sd = reach[y] | (fr & ((y > 0 ? reach[y - 1] : 0ULL)
                                                     | (y + 1 < H_ ? reach[y + 1] : 0ULL)));
                   Word nr = hfillFwd(sd, fr) | hfillRev(sd, fr);
                   if (nr != reach[y]) { reach[y] = nr; ch = true; }
               }
               for (int y = H_ - 1; y >= 0; --y) {
                   Word fr = ~wall[y] & rowFull_;
                   Word sd = reach[y] | (fr & ((y > 0 ? reach[y - 1] : 0ULL)
                                                     | (y + 1 < H_ ? reach[y + 1] : 0ULL)));
                   Word nr = hfillFwd(sd, fr) | hfillRev(sd, fr);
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
                   const int k = y * W_ + ctz64(enclosed);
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
                   const int k = y * W_ + ctz64(cells);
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
               const double future = bounded((maxTurns_ - turnNo_ - s.turns) / 230.0, 0.0, 1.0);
               gain += bonus * (1.0 + 1.5 * future);
           }
           return gain;
       }
};
}  // namespace confluence

using Strategy = confluence::FinalsPlanner;
