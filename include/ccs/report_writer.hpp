#pragma once
#include "ccs/curve_bootstrapper.hpp"
#include "ccs/swap_pricer.hpp"

namespace ccs {

class ReportWriter {
  public:
    static void curves(const Market&, const std::vector<Calibration>&, const Path&);
    static void valuation(const Trade&, const Market&, const Result&, const std::vector<Calibration>&,
                          const Path&, bool includeToday);
};
void outputs(const Trade&, const Market&, const Result&, const std::vector<Calibration>&, const Path&,
             bool settlementToday);
void curvesOutput(const Market&, const std::vector<Calibration>&, const Path&);

} // namespace ccs
