#pragma once
#include "ccs/market.hpp"

namespace ccs {
struct Calibration {
    std::string id, type, unit, target;
    Date pillar;
    double market, model, error;
};

class CurveBootstrapper {
  public:
    static std::vector<Calibration> build(Market&);
};
std::vector<Calibration> bootstrap(Market&);

} // namespace ccs
