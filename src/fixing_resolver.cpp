#include "fixing_resolver.hpp"
#include "checks.hpp"

namespace ccs::detail {
// Resolve history first. Only call the forecast lazily when permitted.
double FixingResolver::resolve(const Market& m, const std::string& idx, Date d,
                               const std::function<double()>& forecast, bool& known) {
    double v = 0;
    if (m.observed(idx, d, v)) {
        require(d <= m.today, "Future-dated fixing visible at cutoff");
        return v;
    }
    known = false;
    require(d >= m.today, "Missing published historical fixing: " + idx + " " + iso(d));
    return forecast();
}
} // namespace ccs::detail
