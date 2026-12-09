#include "coupon_calculator.hpp"
#include "checks.hpp"
#include "day_count.hpp"
#include "fixing_resolver.hpp"
#include "schedule.hpp"

namespace ccs::detail {
static double projection(const Market& m, const Leg& l, Date a, Date b) {
    require(a >= m.today && b > a, "Invalid projected rate dates");
    auto& c = m.curve(l.projection);
    return (c.df(a) / c.df(b) - 1) / yearFraction(a, b, l.indexDayCount);
}
// Coupon strategy: fixed, term, or contractual overnight compounding.
Coupon CouponCalculator::calculate(const Market& m, const Leg& l, Date a, Date b, double n, Date termA,
                                   Date termB) {
    Coupon z;
    double alpha = yearFraction(a, b, l.dayCount);
    require(alpha > 0, "Zero coupon accrual");
    if (l.type == "FIXED") {
        z.rate = l.rate + l.spread;
        z.amount = n * alpha * z.rate;
        return z;
    }
    if (l.type == "TERM") {
        z.fix = m.cal(l.fixingCalendar).advance(termA, -l.fixingLag);
        double r = FixingResolver::resolve(
            m, l.index, z.fix,
            [&] {
                Date mat = l.indexMonths
                               ? m.cal(l.fixingCalendar)
                                     .adjust(Schedule::addMonths(termA, l.indexMonths, l.eom), l.bdc)
                               : termB;
                return projection(m, l, termA, mat);
            },
            z.known);
        z.rate = l.gearing * r + l.spread;
        z.amount = n * alpha * z.rate;
        return z;
    }
    auto& c = m.cal(l.fixingCalendar);
    require(c.business(a) && c.business(b), "RFR subperiod must start/end on fixing-calendar business days");
    double obs = 0;
    if (a >= m.today && !l.lookback && !l.lockout && !l.spreadInside && !m.observed(l.index, a, obs)) {
        z.fix = a;
        z.known = false;
        auto& pc = m.curve(l.projection);
        double growth = pc.df(a) / pc.df(b) - 1;
        z.amount = n * (l.gearing * growth + l.spread * alpha);
        z.rate = n == 0 ? 0 : z.amount / (n * alpha);
        return z;
    }
    std::vector<Date> v{a};
    while (v.back() < b) {
        auto next = c.advance(v.back(), 1);
        require(next <= b, "RFR schedule incompatible with accrual");
        v.push_back(next);
    }
    size_t count = v.size() - 1;
    require(size_t(l.lockout) < count, "Lockout exceeds observation count");
    double logG = 0;
    for (size_t i = 0; i < count; ++i) {
        size_t j = i;
        if (l.lockout && i >= count - size_t(l.lockout))
            j = count - size_t(l.lockout) - 1;
        Date f = c.advance(v[j], -l.lookback);
        Date fa = c.advance(v[i], -l.lookback), fb = c.advance(v[i + 1], -l.lookback);
        if (i == 0)
            z.fix = f;
        Date next = c.advance(f, 1);
        double r = FixingResolver::resolve(m, l.index, f, [&] { return projection(m, l, f, next); }, z.known);
        double w =
            l.observationShift ? yearFraction(fa, fb, l.dayCount) : yearFraction(v[i], v[i + 1], l.dayCount);
        double x = (l.spreadInside ? (l.gearing * r + l.spread) : r) * w;
        require(x > -1, "Nonpositive compounding factor");
        logG += std::log1p(x);
    }
    double growth = std::expm1(logG);
    z.amount = n * (l.spreadInside ? growth : l.gearing * growth + l.spread * alpha);
    z.rate = n == 0 ? 0 : z.amount / (n * alpha);
    return z;
}
} // namespace ccs::detail
