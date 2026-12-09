#include "schedule.hpp"
#include "checks.hpp"
#include <algorithm>

namespace ccs::detail {
using boost::gregorian::months;

Date Schedule::addMonths(Date d, int n, bool eom) {
    auto out = d + months(n);
    if (eom && d == d.end_of_month())
        out = out.end_of_month();
    else if (!eom) {
        auto first = Date(out.year(), out.month(), 1);
        auto day = std::min<unsigned>(d.day(), first.end_of_month().day());
        out = Date(first.year(), first.month(), day);
    }
    return out;
}
// Build unadjusted dates from the chosen anchor, then adjust each boundary.
std::vector<Date> Schedule::build(Date start, Date end, int step, const Calendar& c, const std::string& bdc,
                                  bool eom, const std::string& stub) {
    require(start < end && step > 0 && step <= 120, "Bad schedule boundaries/frequency");
    require(stub == "SHORT_BACK" || stub == "LONG_BACK" || stub == "SHORT_FRONT" || stub == "LONG_FRONT",
            "Unsupported stub " + stub);
    std::vector<Date> r;
    if (stub.find("BACK") != std::string::npos) {
        r.push_back(start);
        for (int i = 1;; ++i) {
            Date d = addMonths(start, i * step, eom);
            if (d >= end) {
                if (d > end && stub == "LONG_BACK" && r.size() > 1)
                    r.pop_back();
                break;
            }
            r.push_back(d);
        }
        r.push_back(end);
    } else {
        r.push_back(end);
        for (int i = 1;; ++i) {
            Date d = addMonths(end, -i * step, eom);
            if (d <= start) {
                if (d < start && stub == "LONG_FRONT" && r.size() > 1)
                    r.pop_back();
                break;
            }
            r.push_back(d);
        }
        r.push_back(start);
        std::reverse(r.begin(), r.end());
    }
    for (auto& d : r)
        d = c.adjust(d, bdc);
    for (size_t i = 1; i < r.size(); ++i)
        require(r[i] > r[i - 1], "Collapsed adjusted schedule");
    return r;
}
std::vector<Date> Schedule::legDates(const Trade& t, const Market& m, const Leg& l) {
    return build(t.start, t.end, l.months, m.cal(l.calendar), l.bdc, l.eom, l.stub);
}
std::vector<Date> Schedule::resetDates(const Trade& t, const Market& m) {
    return build(t.start, t.end, t.resetMonths, m.cal(t.resetCalendar), t.resetBdc, t.resetEom, "SHORT_BACK");
}

Date Schedule::couponPayment(const Leg& leg, const Market& market, Date date) {
    const auto& calendar = market.cal(leg.paymentCalendar);
    return calendar.advance(calendar.adjust(date, "F"), leg.paymentLag);
}

Date Schedule::principalPayment(const Trade& trade, const Leg& leg, const Market& market, Date date) {
    const bool resetting = leg.currency == trade.reset;
    const auto& calendar = market.cal(resetting ? trade.resetCalendar : leg.paymentCalendar);
    return calendar.advance(calendar.adjust(date, "F"), resetting ? trade.resetPayLag : 0);
}
} // namespace ccs::detail
