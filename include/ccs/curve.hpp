#pragma once
#include "ccs/date.hpp"
#include <map>

namespace ccs {
struct Curve {
    Date today;
    std::map<Date, double> logdf;
    double df(Date d) const;
};

} // namespace ccs
