#include "ccs/scenario_engine.hpp"
#include "ccs/report_writer.hpp"
#include "checks.hpp"
#include "input_parsing.hpp"
#include "report_file.hpp"
#include <algorithm>

namespace ccs {
using namespace detail;

// Apply combined raw market shocks without changing historical fixings.
void ScenarioEngine::run(const Trade& t, const Market& m, const Path& path, const Path& out, bool inc) {
    auto j = json(path);
    keys(j, {"id", "spot_delta", "quote_shocks"}, "scenario");
    Market shocked = m;
    shocked.spot += checkedFinite(opt<double>(j, "spot_delta", 0));
    require(shocked.spot > 0, "Scenario spot must be positive");
    std::set<std::string> seen;
    if (auto shocks = j.get_child_optional("quote_shocks"))
        for (auto& x : *shocks) {
            require(x.first.empty(), "quote_shocks must be array");
            keys(x.second, {"quote_id", "delta", "unit"}, "shock");
            auto id = x.second.get<std::string>("quote_id");
            require(seen.insert(id).second, "Duplicate scenario shock");
            auto q = std::find_if(shocked.quotes.begin(), shocked.quotes.end(),
                                  [&](const Quote& z) { return z.id == id; });
            require(q != shocked.quotes.end(), "Unknown scenario quote " + id);
            require(q->unit == x.second.get<std::string>("unit"), "Scenario shock unit mismatch");
            q->value += checkedFinite(x.second.get<double>("delta"));
        }
    auto cr = bootstrap(shocked);
    auto p = price(t, shocked, inc);
    outputs(t, shocked, p, cr, out / "shocked", inc);
    double base = price(t, m, inc).npv;
    auto f = reportFile(out / "scenario.csv");
    f << "scenario,reporting,base_npv,shocked_npv,pnl\n"
      << j.get<std::string>("id") << ',' << t.reporting << ',' << base << ',' << p.npv << ',' << p.npv - base
      << '\n';
}

void scenario(const Trade& t, const Market& m, const Path& path, const Path& out, bool inc) {
    ScenarioEngine::run(t, m, path, out, inc);
}
} // namespace ccs
