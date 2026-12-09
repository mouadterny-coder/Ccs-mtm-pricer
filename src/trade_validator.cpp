#include "ccs/trade_validator.hpp"
#include "checks.hpp"
#include "day_count.hpp"
#include "input_parsing.hpp"

namespace ccs {
using namespace detail;

// Fail closed for unsupported product combinations and inconsistent CSA.
void TradeValidator::check(const Trade& t, const Market& m) {
    require(safeToken(t.id) && t.legs.size() == 2 && t.start < t.end && t.fairLeg >= 0 && t.fairLeg < 2,
            "Two legs, valid dates and fair_leg required");
    require(t.base == m.base && t.quote == m.quote, "Trade/market FX pair mismatch");
    require(t.reporting == t.base || t.reporting == t.quote, "Reporting currency must be in pair");
    bool same = t.legs[0].currency == t.legs[1].currency;
    if (same)
        require(t.collateral == t.legs[0].currency && t.reset == "NONE",
                "Domestic calibration trade must be domestic CSA and no reset");
    else
        require(t.collateral == m.collateral, "Trade CSA mismatch");
    require(t.legs[0].direction == -t.legs[1].direction, "Opposite leg directions required");
    require(t.reset == "NONE" || (!same && (t.reset == t.base || t.reset == t.quote)),
            "Unsupported reset currency");
    for (auto& l : t.legs) {
        require(l.currency == t.base || l.currency == t.quote, "Currency outside pair");
        require(l.notional >= 0 && l.months > 0 && l.months <= 120 && l.paymentLag >= 0 && l.fixingLag >= 0 &&
                    l.indexMonths >= 0 && l.indexMonths <= 120 && l.lookback >= 0 && l.lockout >= 0,
                "Invalid notional/lag/frequency");
        require(l.type == "FIXED" || l.type == "RFR" || l.type == "TERM", "Unsupported coupon type");
        require(l.type == "FIXED" || (!l.index.empty() && !l.projection.empty()),
                "Floating index/projection required");
        require(l.type == "RFR" || (!l.lookback && !l.lockout && !l.observationShift && !l.spreadInside),
                "RFR options on non-RFR leg");
        require(!l.observationShift || l.lookback > 0, "Observation shift needs lookback");
        require(l.type != "RFR" || l.dayCount != "30E/360", "RFR requires ACT/360 or ACT/365F");
        require(l.type != "RFR" || l.fixingLag == 0, "Use lookback for RFR, not fixing_lag");
        m.cal(l.calendar);
        m.cal(l.paymentCalendar);
        m.cal(l.fixingCalendar);
        yearFraction(t.start, t.end, l.dayCount);
        yearFraction(t.start, t.end, l.indexDayCount);
        require(l.type == "TERM" || l.indexMonths == 0, "index_months only valid on TERM");
        require(l.type == "TERM" || l.indexDayCount == l.dayCount,
                "Separate index day count only supported for TERM");
        require(l.type != "FIXED" || l.gearing == 1, "Fixed gearing must be one");
        for (auto& a : l.amortization)
            require(a.first > t.start && a.first < t.end && a.second >= 0, "Bad amortization event");
        if (t.reset == l.currency)
            require(l.amortization.empty(), "Amortization belongs to reference leg");
    }
    if (t.reset != "NONE") {
        require(t.resetMonths > 0 && t.resetMonths <= 120 && t.resetFixLag >= 0 && t.resetValueLag >= 0 &&
                    t.resetPayLag >= 0 && !t.resetIndex.empty(),
                "Bad reset settings");
        require(t.initialMethod == "FX" || t.initialMethod == "EXPLICIT", "Bad initial method");
        if (t.initialMethod == "EXPLICIT")
            require(t.initialFx > 0 && std::isfinite(t.initialFx), "Explicit initial FX must be positive");
        m.cal(t.resetCalendar);
        m.cal(t.resetFixCalendar);
        m.cal(t.resetValueCalendar);
    }
}

void validate(const Trade& t, const Market& m) { TradeValidator::check(t, m); }
} // namespace ccs
