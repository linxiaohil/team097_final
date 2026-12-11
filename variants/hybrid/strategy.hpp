#pragma once
#define P_BUDGET_MS 20.0
#define P_RAND_MS 55.0
#define P_RAND_ITERS 6500
#define P_TOPK 1700
#define P_ANNEAL_MS 90.0
#define P_ANNEAL_ITERS 12000
#include "../../src/planner.hpp"

using Strategy = FinalsPlanner<Profile::Adaptive, true, true, true, true>;
