#include "notional_schedule.hpp"
#include "checks.hpp"
#include "fixing_resolver.hpp"
#include "schedule.hpp"
#include <iterator>

namespace ccs::detail {
static double refNotional(const Leg& l, Date d) {
    auto it = l.amortization.upper_bound(d);
    return it == l.amortization.begin() ? l.notional : std::prev(it)->second;
}
// Build effective notionals; skip only history irrelevant to unsettled obligations.
std::map<Date, Notional> NotionalSchedule::build(const Trade& t, const Market& m, size_t k,
                                                 const std::vector<Date>& dates, Date needed) {
    const Leg& l = t.legs[k];
    std::map<Date, Notional> out;
    if (l.currency != t.reset) {
        out[dates.front()] = {l.notional, true, {}, {}, 0};
        for (auto& a : l.amortization) {
            require(a.first > dates.front() && a.first < dates.back() && m.cal(l.calendar).business(a.first),
                    "Amortization date must be an adjusted business date");
            out[a.first] = {a.second, true, {}, {}, 0};
        }
        return out;
    }
    auto& ref = t.legs[1 - k];
    auto rd = Schedule::resetDates(t, m);
    require(rd.front() == dates.front() && rd.back() == dates.back(),
            "Reset and resetting-leg effective/maturity dates must align");
    std::set<Date> events(rd.begin(), std::prev(rd.end()));
    for (auto& a : ref.amortization) {
        require(events.count(a.first), "Reference amortization must align with FX reset date");
    }
    auto& fc = m.cal(t.resetFixCalendar);
    auto& vc = m.cal(t.resetValueCalendar);
    auto first = events.upper_bound(needed);
    if (first != events.begin())
        --first;
    for (auto it = first; it != events.end(); ++it) {
        Date d = *it;
        Notional nn{0, true, {}, {}, 0};
        double fx;
        if (d == rd.front() && t.initialMethod == "EXPLICIT") {
            fx = t.initialFx;
        } else {
            nn.fix = fc.advance(d, -t.resetFixLag);
            nn.value = vc.advance(nn.fix, t.resetValueLag);
            fx = FixingResolver::resolve(m, t.resetIndex, nn.fix, [&] { return m.fx(nn.value); }, nn.known);
        }
        require(fx > 0, "FX fixing must be positive");
        nn.fx = fx;
        nn.n = refNotional(ref, d) * (l.currency == t.quote ? fx : 1 / fx);
        out[d] = nn;
    }
    return out;
}
} // namespace ccs::detail
