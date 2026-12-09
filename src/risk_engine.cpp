#include "ccs/risk_engine.hpp"
#include "ccs/curve_bootstrapper.hpp"
#include "ccs/swap_pricer.hpp"
#include "checks.hpp"
#include "quote_units.hpp"
#include "report_file.hpp"
#include <iostream>

namespace ccs {
using namespace detail;

// Central quote bumps with independent full-market recalibration.
void RiskEngine::run(const Trade& t, const Market& m, const Path& out, bool inc) {
    auto f = reportFile(out / "risk.csv");
    f << "risk,quote_id,bump_raw,unit,base_npv,up_npv,down_npv,central_pnl,second_difference,status\n";
    double p = price(t, m, inc).npv;
    for (size_t i = 0; i < m.quotes.size() + 1; ++i) {
        Market up = m, down = m;
        bool spot = i == m.quotes.size();
        double h = spot ? m.pip : 0;
        std::string id = spot ? "SPOT" : m.quotes[i].id, unit = spot ? "OUTRIGHT" : m.quotes[i].unit;
        try {
            if (spot) {
                up.spot += h;
                down.spot -= h;
                require(down.spot > 0, "Spot bump makes FX nonpositive");
            } else {
                auto& q = m.quotes[i];
                h = (q.type == "FX_SWAP" || q.type == "FX_ANCHOR") ? (q.unit == "PIPS" ? 1 : m.pip)
                    : q.type == "DF"                               ? .0001
                                                                   : raw(.0001, q.unit, m.pip);
                up.quotes[i].value += h;
                down.quotes[i].value -= h;
            }
            bootstrap(up);
            bootstrap(down);
            double u = price(t, up, inc).npv, d = price(t, down, inc).npv;
            f << (spot ? "FX_SPOT" : "MARKET_QUOTE") << ',' << id << ',' << h << ',' << unit << ',' << p
              << ',' << u << ',' << d << ',' << (u - d) / 2 << ',' << u - 2 * p + d << ",OK\n";
        } catch (const std::exception& e) {
            std::cerr << "Risk failed " << id << ": " << e.what() << '\n';
            f << "FAILED," << id << ',' << h << ',' << unit << ',' << p << ",,,,,ERROR\n";
            throw;
        }
    }
}

void risk(const Trade& t, const Market& m, const Path& out, bool inc) { RiskEngine::run(t, m, out, inc); }
} // namespace ccs
