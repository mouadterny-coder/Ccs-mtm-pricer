#include "ccs/calendar.hpp"
#include "checks.hpp"
#ifdef CCS_QUANTLIB
#include <ql/time/calendars/target.hpp>
#include <ql/time/calendars/unitedkingdom.hpp>
#include <ql/time/calendars/unitedstates.hpp>
#endif

namespace ccs {
using namespace detail;

using boost::gregorian::days;

// Date layer: explicit coverage and deterministic business-day rules.
bool Calendar::business(Date d) const {
    require(d >= from && d <= to, "Calendar coverage exceeded: " + name + " " + iso(d));
    if (holidays.count(d))
        return false;
#ifdef CCS_QUANTLIB
    if (backend != "FILE") {
        QuantLib::Date q(d.day(), static_cast<QuantLib::Month>(d.month().as_number()), d.year());
        if (backend == "TARGET")
            return QuantLib::TARGET().isBusinessDay(q);
        if (backend == "US_SOFR")
            return QuantLib::UnitedStates(QuantLib::UnitedStates::SOFR).isBusinessDay(q);
        if (backend == "US_SETTLEMENT")
            return QuantLib::UnitedStates(QuantLib::UnitedStates::Settlement).isBusinessDay(q);
        if (backend == "UK_SETTLEMENT")
            return QuantLib::UnitedKingdom(QuantLib::UnitedKingdom::Settlement).isBusinessDay(q);
    }
#endif
    require(backend == "FILE", "Unavailable calendar backend: " + backend);
    return d.day_of_week() != boost::date_time::Saturday && d.day_of_week() != boost::date_time::Sunday;
}
Date Calendar::adjust(Date d, const std::string& rule) const {
    require(rule == "F" || rule == "MF" || rule == "P" || rule == "U", "Unknown BDC " + rule);
    if (rule == "U")
        return d;
    Date out = d;
    int step = rule == "P" ? -1 : 1;
    while (!business(out))
        out += days(step);
    if (rule == "MF" && out.month() != d.month()) {
        out = d;
        while (!business(out))
            out -= days(1);
    }
    return out;
}
Date Calendar::advance(Date d, int n) const {
    if (!n)
        return d;
    int step = n > 0 ? 1 : -1;
    while (n) {
        d += days(step);
        if (business(d))
            n -= step;
    }
    return d;
}
} // namespace ccs
