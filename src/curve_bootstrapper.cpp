#include "ccs/curve_bootstrapper.hpp"
#include "calibration_instrument.hpp"
#include "ccs/curve_builder.hpp"
#include "checks.hpp"
#include "quote_units.hpp"

namespace ccs {
using namespace detail;

// Solve one curve pillar at a time, then reprice all input quotes.
std::vector<Calibration> CurveBootstrapper::build(Market& market) {
    // Commit the curves only after every instrument reprices successfully.
    Market m = market;
    m.curves.clear();
    std::vector<CalibrationInstrument> instruments;
    instruments.reserve(m.quotes.size());
    for (const auto& quote : m.quotes)
        instruments.emplace_back(m, quote);
    for (const auto& id : m.curveOrder) {
        auto& curve = m.curves[id];
        curve.today = m.today;
        std::vector<CurvePillar> pillars;
        for (std::size_t i = 0; i < m.quotes.size(); ++i) {
            const auto& quote = m.quotes[i];
            if (quote.target != id)
                continue;
            const auto& instrument = instruments[i];
            if (quote.type == "DF") {
                pillars.push_back({quote.id, instrument.pillar(), quote.value});
            } else {
                const double scale = normalized(1, quote.unit, m.pip);
                pillars.push_back(
                    {quote.id, instrument.pillar(), [&m, &instrument, &quote, scale](const Curve&) {
                         return (instrument.modelQuote(m) - quote.value) * scale;
                     }});
            }
        }
        require(!pillars.empty(), "No quotes for " + id);
        CurveBuilder::build(curve, std::move(pillars));
    }
    std::vector<Calibration> report;
    for (std::size_t i = 0; i < m.quotes.size(); ++i) {
        const auto& q = m.quotes[i];
        const auto& instrument = instruments[i];
        double v = instrument.modelQuote(m), e = v - q.value;
        double norm = std::abs(e) * normalized(1, q.unit, m.pip);
        require(norm <= 1e-8, "Final calibration residual too large: " + q.id);
        report.push_back({q.id, q.type, q.unit, q.target, instrument.pillar(), q.value, v, e});
    }
    market.curves.swap(m.curves);
    return report;
}

std::vector<Calibration> bootstrap(Market& market) { return CurveBootstrapper::build(market); }
} // namespace ccs
