#pragma once
#include "ccs/market.hpp"
#include "ccs/trade.hpp"

namespace ccs {

class TradeValidator {
  public:
    static void check(const Trade&, const Market&);
};
void validate(const Trade&, const Market&);

} // namespace ccs
