#include "ccs/fair_quote.hpp"
#include "ccs/swap_pricer.hpp"
#include "checks.hpp"
#include "root_solver.hpp"
#include <algorithm>

namespace ccs {
using namespace detail;

// Hold market curves fixed while solving one contractual spread or fixed rate.
double FairQuoteSolver::solve(const Trade& t, const Market& m, int leg, bool fixed, bool includeToday) {
    Trade a = t;
    auto& l = a.legs.at(leg);
    auto set = [&](double b) {
        if (fixed)
            l.rate = b;
        else
            l.spread = b;
        return price(a, m, includeToday).npv;
    };
    double b = fixed ? l.rate : l.spread;
    const auto base = SwapPricer::price(a, m, includeToday);
    double p = base.npv;
    if (!l.spreadInside || fixed) {
        double h = .0001;
        double slope = (set(b + h) - p) / h;
        require(std::abs(slope) > 1e-8, "Fair quote undefined: zero spread annuity");
        return b - p / slope;
    }
    const bool hasSpreadExposure = std::any_of(base.flows.begin(), base.flows.end(), [&](const Flow& flow) {
        return flow.leg == leg && flow.type == "RFR_COUPON" && flow.notional != 0;
    });
    require(hasSpreadExposure, "Fair quote undefined: zero spread annuity");
    return RootSolver::bisect([&](double x) { return set(x) / std::max(1., l.notional); }, -.5, .5, 1e-13);
}

double FairQuoteSolver::spreadPv01(const Trade& trade, const Market& market, int leg, double baseNpv,
                                   bool includeToday) {
    Trade bumped = trade;
    bumped.legs.at(leg).spread += .0001;
    return SwapPricer::price(bumped, market, includeToday).npv - baseNpv;
}

double fair(const Trade& t, const Market& m, int leg, bool fixed, bool includeToday) {
    return FairQuoteSolver::solve(t, m, leg, fixed, includeToday);
}
} // namespace ccs
