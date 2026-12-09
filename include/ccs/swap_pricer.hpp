#pragma once
#include "ccs/cashflow.hpp"
#include "ccs/market.hpp"
#include "ccs/trade.hpp"

namespace ccs {

class SwapPricer {
  public:
    static Result price(const Trade&, const Market&, bool includeToday = false);
};
Result price(const Trade&, const Market&, bool settlementToday = false);

} // namespace ccs
