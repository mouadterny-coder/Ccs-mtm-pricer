#include "calibration_instrument.hpp"
#include "ccs/fair_quote.hpp"
#include "ccs/input.hpp"
#include "ccs/trade_validator.hpp"
#include "checks.hpp"
#include "quote_units.hpp"
#include "schedule.hpp"
#include <algorithm>

namespace ccs::detail {
// A market quote is a distinct calibration instrument, not the client trade.
static Trade marketTrade(const Market& m, const Quote& q) {
    auto t = loadTrade(m.folder / q.templateFile);
    t.start = q.start;
    t.end = q.end;
    validate(t, m);
    require(q.type == "CCS" ? (t.legs[0].currency != t.legs[1].currency && t.collateral == m.collateral)
                            : (t.legs[0].currency == t.legs[1].currency),
            "Calibration template type mismatch: " + q.id);
    if (q.type != "CCS") {
        require(t.legs[q.leg].type == "FIXED", "OIS/IRS quote leg must be fixed");
        require(t.legs[1 - q.leg].type == (q.type == "OIS" ? "RFR" : "TERM"),
                "Wrong calibration floating coupon type");
        require(q.target == t.legs[1 - q.leg].projection, "Calibration target differs from projection curve");
        if (q.type == "OIS")
            require(q.target == "D." + t.collateral + "." + t.collateral,
                    "OIS must target domestic discount curve");
    } else {
        require(q.target == "D." + (m.collateral == m.base ? m.quote : m.base) + "." + m.collateral,
                "CCS must target foreign collateral curve");
    }
    return t;
}
static Date computePillar(const Market& m, const Quote& q, const Trade& t) {
    if (q.type == "DF" || q.type == "FX_SWAP" || q.type == "FX_ANCHOR")
        return q.end;
    Date p = q.end;
    for (const auto& l : t.legs) {
        auto s = Schedule::legDates(t, m, l);
        p = std::max(p, Schedule::couponPayment(l, m, s.back()));
        p = std::max(p, Schedule::principalPayment(t, l, m, s.back()));
        if (l.type == "TERM" && l.indexMonths) {
            for (size_t i = 1; i < s.size(); ++i)
                p = std::max(p, m.cal(l.fixingCalendar)
                                    .adjust(Schedule::addMonths(s[i - 1], l.indexMonths, l.eom), l.bdc));
        }
    }
    if (t.reset != "NONE") {
        auto rd = Schedule::resetDates(t, m);
        for (size_t i = 0; i + 1 < rd.size(); ++i) {
            p = std::max(
                p, m.cal(t.resetValueCalendar)
                       .advance(m.cal(t.resetFixCalendar).advance(rd[i], -t.resetFixLag), t.resetValueLag));
        }
    }
    return p;
}
double CalibrationInstrument::modelQuote(const Market& m) const {
    const auto& q = quote_;
    if (q.type == "DF")
        return m.curve(q.target).df(q.end);
    if (q.type == "FX_ANCHOR")
        return (m.spot - m.sameDay()) / m.pip;
    if (q.type == "FX_SWAP") {
        double far = m.fx(q.end);
        if (q.unit == "OUTRIGHT")
            return far;
        return (far - m.fx(q.start)) / m.pip;
    }
    return raw(fair(trade_, m, q.leg, q.type != "CCS", true), q.unit, m.pip);
}

CalibrationInstrument::CalibrationInstrument(const Market& market, const Quote& quote)
    : quote_(quote),
      trade_(quote.type == "OIS" || quote.type == "IRS" || quote.type == "CCS" ? marketTrade(market, quote)
                                                                               : Trade{}),
      pillar_(computePillar(market, quote, trade_)) {}

Date CalibrationInstrument::pillar() const { return pillar_; }
} // namespace ccs::detail
