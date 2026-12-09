#pragma once

#include "ccs/market.hpp"

namespace ccs {
class MarketLoader {
  public:
    static Market load(const Path& path);
};

Market loadMarket(const Path& path);
} // namespace ccs
