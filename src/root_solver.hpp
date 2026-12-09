#pragma once
#include <functional>

namespace ccs::detail {

class RootSolver {
  public:
    static double bisect(const std::function<double(double)>&, double low, double high, double tolerance);
};

} // namespace ccs::detail
