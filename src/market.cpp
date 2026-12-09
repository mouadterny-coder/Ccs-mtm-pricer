#include "ccs/market.hpp"
#include "checks.hpp"

namespace ccs {
using namespace detail;

const Calendar& Market::cal(const std::string& id) const {
    auto i = calendars.find(id);
    require(i != calendars.end(), "Missing calendar " + id);
    return i->second;
}
const Curve& Market::curve(const std::string& id) const {
    auto i = curves.find(id);
    require(i != curves.end(), "Missing curve " + id);
    return i->second;
}
double Market::discount(const std::string& c, const std::string& col, Date d) const {
    return curve("D." + c + "." + col).df(d);
}
static double crossRatio(const Market& m, Date d) {
    return m.discount(m.base, m.collateral, d) / m.discount(m.quote, m.collateral, d);
}
double Market::sameDay() const {
    double s = spot / crossRatio(*this, spotDate);
    require(s > 0 && std::isfinite(s), "Invalid same-day FX");
    return s;
}
double Market::fx(Date d) const { return sameDay() * crossRatio(*this, d); }
double Market::convert(const std::string& from, const std::string& to) const {
    if (from == to)
        return 1;
    require((from == base && to == quote) || (from == quote && to == base),
            "Unsupported conversion " + from + "/" + to);
    return from == base ? sameDay() : 1 / sameDay();
}
} // namespace ccs
