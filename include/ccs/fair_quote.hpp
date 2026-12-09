#pragma once
#include "ccs/market.hpp"
#include "ccs/trade.hpp"

namespace ccs {

class FairQuoteSolver {
  public:
    static double solve(const Trade&, const Market&, int leg, bool fixed = false, bool includeToday = false);
};
double fair(const Trade&, const Market&, int leg, bool fixed = false, bool settlementToday = false);

} // namespace ccs
