#include "quote_units.hpp"
#include <stdexcept>

namespace ccs::detail {
double normalized(double v, const std::string& unit, double pip) {
    if (unit == "DECIMAL" || unit == "OUTRIGHT")
        return v;
    if (unit == "BPS")
        return v * 1e-4;
    if (unit == "PERCENT")
        return v * .01;
    if (unit == "PIPS")
        return v * pip;
    throw std::runtime_error("Unknown unit " + unit);
}
double raw(double v, const std::string& unit, double pip) { return v / normalized(1, unit, pip); }
} // namespace ccs::detail
