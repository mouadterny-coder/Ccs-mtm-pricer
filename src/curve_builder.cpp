#include "ccs/curve_builder.hpp"
#include "checks.hpp"
#include "day_count.hpp"
#include "root_solver.hpp"
#include <algorithm>

namespace ccs {

void CurveBuilder::build(Curve& target, std::vector<CurvePillar> pillars) {
    using detail::require;
    require(!target.today.is_special(), "Curve valuation date is required");
    require(!pillars.empty(), "Curve must contain at least one pillar");
    std::sort(pillars.begin(), pillars.end(),
              [](const CurvePillar& left, const CurvePillar& right) { return left.date < right.date; });

    std::map<Date, double> previousNodes;
    previousNodes.swap(target.logdf);
    try {
        Date previous = target.today;
        for (const auto& pillar : pillars) {
            require(!pillar.date.is_special() && pillar.date > previous,
                    "Duplicate/non-increasing pillar: " + pillar.id);
            if (const auto* factor = std::get_if<double>(&pillar.input)) {
                require(*factor > 0 && std::isfinite(*factor), "Invalid shocked DF: " + pillar.id);
                target.logdf[pillar.date] = std::log(*factor);
            } else {
                const auto& residual = std::get<CurveResidual>(pillar.input);
                const double years = detail::yearFraction(target.today, pillar.date, "ACT/365F");
                auto objective = [&](double logDiscount) {
                    target.logdf[pillar.date] = logDiscount;
                    return residual(target);
                };
                try {
                    target.logdf[pillar.date] = detail::RootSolver::bisect(
                        objective, -std::max(.2, years * .5), std::max(.2, years * .2), 1e-12);
                } catch (const std::exception& error) {
                    throw std::runtime_error("Calibration " + pillar.id + ": " + error.what());
                }
            }
            previous = pillar.date;
        }
    } catch (...) {
        target.logdf.swap(previousNodes);
        throw;
    }
}

} // namespace ccs
