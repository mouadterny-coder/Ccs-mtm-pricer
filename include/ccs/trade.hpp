#pragma once
#include "ccs/date.hpp"
#include <map>
#include <vector>

namespace ccs {
struct Leg {
    std::string currency, type, index, projection, calendar, paymentCalendar, fixingCalendar, dayCount,
        indexDayCount, bdc, stub;
    int direction = 0, months = 3, paymentLag = 0, fixingLag = 0, indexMonths = 0, lookback = 0, lockout = 0;
    bool eom = false, observationShift = false, spreadInside = false, initial = true, final = true,
         intermediate = true;
    double notional = 0, rate = 0, spread = 0, gearing = 1;
    std::map<Date, double> amortization;
};
struct Trade {
    std::string id, base, quote, collateral, reporting, reset, resetIndex, resetCalendar, resetFixCalendar,
        resetValueCalendar, resetBdc, initialMethod;
    Date start, end;
    int resetMonths = 3, resetFixLag = 2, resetValueLag = 2, resetPayLag = 0, fairLeg = 0;
    double initialFx = 0;
    bool resetEom = false;
    std::vector<Leg> legs;
};

} // namespace ccs
