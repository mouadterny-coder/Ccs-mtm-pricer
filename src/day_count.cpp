#include "day_count.hpp"
#include "checks.hpp"
#include <algorithm>

namespace ccs::detail {
double yearFraction(Date a, Date b, const std::string& dc) {
    require(b >= a, "Negative accrual");
    if (dc == "ACT/360")
        return (b - a).days() / 360.;
    if (dc == "ACT/365F")
        return (b - a).days() / 365.;
    if (dc == "30E/360")
        return (360 * (int(b.year()) - int(a.year())) + 30 * (int(b.month()) - int(a.month())) +
                std::min(30, int(b.day())) - std::min(30, int(a.day()))) /
               360.;
    throw std::runtime_error("Unknown day count " + dc);
}
} // namespace ccs::detail
