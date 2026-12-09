#pragma once
#include "ccs/market.hpp"
#include "ccs/trade.hpp"

namespace ccs {

class FairQuoteSolver {
  public:
    // Signed PV change from increasing one contractual spread by one basis point.
    static double spreadPv01(const Trade&, const Market&, int leg, double baseNpv, bool includeToday = false);
    static double solve(const Trade&, const Market&, int leg, bool fixed = false, bool includeToday = false);
};
double fair(const Trade&, const Market&, int leg, bool fixed = false, bool settlementToday = false);

} // namespace ccs
