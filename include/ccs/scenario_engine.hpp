#pragma once
#include "ccs/market.hpp"
#include "ccs/trade.hpp"

namespace ccs {

class ScenarioEngine {
  public:
    static void run(const Trade&, const Market&, const Path& scenarioFile, const Path& out,
                    bool includeToday);
};
void scenario(const Trade&, const Market&, const Path& scenarioFile, const Path& out, bool includeToday);

} // namespace ccs
