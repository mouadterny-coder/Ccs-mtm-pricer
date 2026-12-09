#include "ccs/curve.hpp"
#include "checks.hpp"
#include <iterator>

namespace ccs {
using namespace detail;

// Log-linear interpolation of discount/pseudo-discount factors; no extrapolation.
double Curve::df(Date d) const {
    require(d >= today, "Curve queried before valuation date: " + iso(d));
    if (d == today)
        return 1;
    require(!logdf.empty() && d <= logdf.rbegin()->first, "Curve coverage exceeded at " + iso(d));
    auto hi = logdf.lower_bound(d);
    if (hi->first == d)
        return std::exp(hi->second);
    Date loDate = today;
    double lo = 0;
    if (hi != logdf.begin()) {
        auto l = std::prev(hi);
        loDate = l->first;
        lo = l->second;
    }
    double w = double((d - loDate).days()) / (hi->first - loDate).days();
    return checkedFinite(std::exp(lo + w * (hi->second - lo)));
}
} // namespace ccs
