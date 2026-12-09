#pragma once
#include "ccs/market.hpp"
#include "ccs/trade.hpp"

namespace ccs {

class RiskEngine {
  public:
    static void run(const Trade&, const Market&, const Path&, bool includeToday);
};
void risk(const Trade&, const Market&, const Path&, bool includeToday);

} // namespace ccs
