#include "ccs/curve_builder.hpp"
#include <cmath>
#include <stdexcept>

int main() {
    const auto today = ccs::date("2026-01-02");
    const auto first = ccs::date("2027-01-02");
    const auto second = ccs::date("2028-01-02");
    ccs::Curve curve{today, {}};
    // Calibrate a one-year simple forward between two curve nodes without loading a CCS trade.
    ccs::CurveBuilder::build(
        curve, {
                   {"forward", second,
                    [=](const ccs::Curve& trial) { return trial.df(first) / trial.df(second) - 1.0 - 0.04; }},
                   {"first", first, 0.96},
               });
    if (std::abs(curve.df(second) - 0.96 / 1.04) > 1e-10)
        return 1;

    const auto previous = curve.logdf;
    try {
        ccs::CurveBuilder::build(curve, {
                                            {"trial", first, 0.90},
                                            {"unbracketed", second, [](const ccs::Curve&) { return 1.0; }},
                                        });
    } catch (const std::runtime_error&) {
        return curve.logdf == previous ? 0 : 2;
    }
    return 3;
}
