#pragma once
#include <string>

namespace ccs::detail {
double normalized(double value, const std::string& unit, double pip);
double raw(double value, const std::string& unit, double pip);

} // namespace ccs::detail
