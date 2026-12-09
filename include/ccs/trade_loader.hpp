#pragma once

#include "ccs/market.hpp"
#include "ccs/trade.hpp"

namespace ccs {
class TradeLoader {
  public:
    static Trade load(const Path& path);
};

Trade loadTrade(const Path& path);
} // namespace ccs
