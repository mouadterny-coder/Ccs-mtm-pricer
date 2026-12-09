#include "ccs/date.hpp"
#include "checks.hpp"

namespace ccs {
using namespace detail;

Date date(const std::string& s) {
    require(s.size() == 10 && s[4] == '-' && s[7] == '-', "Expected YYYY-MM-DD: " + s);
    auto d = boost::gregorian::from_simple_string(s);
    require(iso(d) == s, "Invalid ISO date: " + s);
    return d;
}
std::string iso(Date d) { return d.is_special() ? "" : boost::gregorian::to_iso_extended_string(d); }
} // namespace ccs
