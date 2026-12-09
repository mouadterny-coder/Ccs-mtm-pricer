#include "cashflow_builder.hpp"
#include "checks.hpp"
#include "coupon_calculator.hpp"
#include "notional_schedule.hpp"
#include "schedule.hpp"
#include <algorithm>
#include <iterator>
#include <optional>

namespace ccs::detail {
// Build signed outstanding cash flows in their source currencies.
std::vector<Flow> CashflowBuilder::build(const Trade& t, const Market& m, bool includeToday) {
    std::vector<Flow> flows;
    auto outstanding = [&](Date d) { return d > m.today || (includeToday && d == m.today); };
    for (size_t k = 0; k < 2; ++k) {
        auto& l = t.legs[k];
        auto dates = Schedule::legDates(t, m, l);
        const bool resetting = l.currency == t.reset;
        auto payDate = [&](Date d) { return Schedule::couponPayment(l, m, d); };
        auto payPrincipal = [&](Date d) { return Schedule::principalPayment(t, l, m, d); };
        std::optional<Date> needed;
        const auto need = [&](Date d) { needed = needed ? std::min(*needed, d) : d; };
        for (std::size_t i = 1; i < dates.size(); ++i) {
            if (outstanding(payDate(dates[i]))) {
                need(dates[i - 1]);
                break;
            }
        }
        if (l.initial && outstanding(payPrincipal(dates.front())))
            need(dates.front());
        if (resetting && (l.intermediate || l.final)) {
            const auto resets = Schedule::resetDates(t, m);
            if (l.intermediate) {
                for (std::size_t i = 1; i + 1 < resets.size(); ++i) {
                    if (outstanding(payPrincipal(resets[i]))) {
                        need(resets[i - 1]);
                        break;
                    }
                }
            }
            if (l.final && outstanding(payPrincipal(dates.back())))
                need(resets[resets.size() - 2]);
        }
        if (!resetting && l.final && outstanding(payPrincipal(dates.back())))
            need(dates.back());
        if (!resetting && l.intermediate && !l.amortization.empty() &&
            outstanding(payPrincipal(l.amortization.rbegin()->first))) {
            need(dates.front());
        }
        if (!needed)
            continue;
        auto ns = NotionalSchedule::build(t, m, k, dates, *needed);
        auto add = [&](std::string type, Date a, Date b, Date p, Date f, double n, double r, double amt,
                       bool known, const Notional& nom) {
            if (!outstanding(p))
                return;
            Flow x{l.currency,
                   type,
                   known ? "KNOWN" : "FORECAST",
                   int(k),
                   a,
                   b,
                   p,
                   f,
                   n,
                   r,
                   l.direction * amt,
                   0,
                   0,
                   nom.fix,
                   nom.value,
                   nom.fx};
            flows.push_back(x);
        };
        if (l.initial && outstanding(payPrincipal(dates.front()))) {
            auto n = ns.at(dates.front());
            add("INITIAL", dates.front(), dates.front(), payPrincipal(dates.front()), n.fix, n.n, 0, -n.n,
                n.known, n);
        }
        if (l.intermediate)
            for (auto it = std::next(ns.begin()); it != ns.end(); ++it) {
                auto prev = std::prev(it);
                add(resetting ? "RESET" : "AMORTIZATION", it->first, it->first, payPrincipal(it->first),
                    it->second.fix, it->second.n, 0, prev->second.n - it->second.n,
                    it->second.known && prev->second.known, it->second);
            }
        if (l.final && outstanding(payPrincipal(dates.back()))) {
            auto n = ns.rbegin()->second;
            add("FINAL", dates.back(), dates.back(), payPrincipal(dates.back()), n.fix, n.n, 0, n.n, n.known,
                n);
        }
        for (size_t i = 1; i < dates.size(); ++i) {
            Date a = dates[i - 1], b = dates[i], p = payDate(b);
            if (!outstanding(p))
                continue;
            auto it = ns.upper_bound(a);
            require(it != ns.begin(), "Missing outstanding notional at accrual start");
            --it;
            while (a < b) {
                auto next = std::next(it);
                Date subEnd = next == ns.end() ? b : std::min(b, next->first);
                auto cp = CouponCalculator::calculate(m, l, a, subEnd, it->second.n, dates[i - 1], dates[i]);
                add(l.type + "_COUPON", a, subEnd, p, cp.fix, it->second.n, cp.rate, cp.amount,
                    cp.known && it->second.known, it->second);
                a = subEnd;
                if (a < b)
                    it = next;
            }
        }
    }
    return flows;
}
} // namespace ccs::detail
