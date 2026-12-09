#include "root_solver.hpp"
#include "checks.hpp"

namespace ccs::detail {
// A deterministic bracketed root solver. The curve unknown is a log DF.
double RootSolver::bisect(const std::function<double(double)>& f, double lo, double hi, double tol) {
    double fl = checkedFinite(f(lo)), fh = checkedFinite(f(hi));
    if (std::abs(fl) < tol)
        return lo;
    if (std::abs(fh) < tol)
        return hi;
    require((fl < 0) != (fh < 0),
            "Root not bracketed: residuals " + std::to_string(fl) + ", " + std::to_string(fh));
    for (int i = 0; i < 150; ++i) {
        double mid = (lo + hi) * .5, fm = checkedFinite(f(mid));
        if (std::abs(fm) < tol || hi - lo < 1e-13)
            return mid;
        if ((fm < 0) == (fl < 0)) {
            lo = mid;
            fl = fm;
        } else
            hi = mid;
    }
    throw std::runtime_error("Root did not converge");
}
} // namespace ccs::detail
