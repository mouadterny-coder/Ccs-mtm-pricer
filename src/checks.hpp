#pragma once
#include <cmath>
#include <stdexcept>
#include <string>

namespace ccs::detail {
inline void require(bool ok, const std::string& msg) {
    if (!ok)
        throw std::runtime_error(msg);
}
inline double checkedFinite(double x) {
    require(std::isfinite(x), "Nonfinite numerical input/result");
    return x;
}

} // namespace ccs::detail
