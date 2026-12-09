#include "report_file.hpp"
#include "checks.hpp"
#include <iomanip>

namespace ccs::detail {
std::ofstream reportFile(const Path& p) {
    std::ofstream f(p);
    require(bool(f), "Cannot write " + p.string());
    f << std::setprecision(15);
    return f;
}
} // namespace ccs::detail
