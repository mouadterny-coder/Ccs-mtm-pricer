#pragma once

#include "ccs/curve.hpp"
#include <functional>
#include <variant>
#include <vector>

namespace ccs {

using CurveResidual = std::function<double(const Curve&)>;

struct CurvePillar {
    std::string id;
    Date date;
    // Either a directly supplied discount factor or a normalized model-minus-market residual.
    std::variant<double, CurveResidual> input;
};

class CurveBuilder {
  public:
    // Replaces the target curve's nodes. Residuals see the trial node and every earlier pillar.
    // On failure, the target's previous nodes are restored.
    static void build(Curve& target, std::vector<CurvePillar> pillars);
};

} // namespace ccs
