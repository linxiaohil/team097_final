#pragma once
#define P_BUDGET_MS 20.0
#define P_RAND_MS 90.0
#define P_RAND_ITERS 18500
#define P_TOPK 1700
#include "../../src/planner.hpp"

using Strategy = FinalsPlanner<Profile::Adaptive, true, true>;
