#include "ccs/input.hpp"
#include "checks.hpp"
#include "input_parsing.hpp"

namespace ccs {
using namespace detail;

// Trade economics and conventions are independent of market quote templates.
Trade TradeLoader::load(const Path& p) {
    auto j = json(p);
    keys(j, {"id", "base", "quote", "collateral", "reporting", "start", "end", "fair_leg", "reset", "legs"},
         "trade");
    if (auto r = j.get_child_optional("reset"))
        keys(*r,
             {"currency", "index", "calendar", "fixing_calendar", "value_calendar", "bdc", "months",
              "fixing_lag", "value_lag", "payment_lag", "eom", "initial_method", "initial_fx"},
             "reset");
    Trade t;
    t.id = j.get<std::string>("id");
    t.base = j.get<std::string>("base");
    t.quote = j.get<std::string>("quote");
    t.collateral = j.get<std::string>("collateral");
    t.reporting = j.get<std::string>("reporting");
    t.start = dt(j, "start");
    t.end = dt(j, "end");
    t.fairLeg = opt<int>(j, "fair_leg", 0);
    t.reset = opt<std::string>(j, "reset.currency", "NONE");
    t.resetIndex = opt<std::string>(j, "reset.index", "");
    t.resetCalendar = opt<std::string>(j, "reset.calendar", "");
    t.resetFixCalendar = opt<std::string>(j, "reset.fixing_calendar", t.resetCalendar);
    t.resetValueCalendar = opt<std::string>(j, "reset.value_calendar", t.resetCalendar);
    t.resetBdc = opt<std::string>(j, "reset.bdc", "MF");
    t.resetMonths = opt<int>(j, "reset.months", 3);
    t.resetFixLag = opt<int>(j, "reset.fixing_lag", 2);
    t.resetValueLag = opt<int>(j, "reset.value_lag", 2);
    t.resetPayLag = opt<int>(j, "reset.payment_lag", 0);
    t.resetEom = opt<bool>(j, "reset.eom", false);
    t.initialMethod = opt<std::string>(j, "reset.initial_method", "FX");
    t.initialFx = checkedFinite(opt<double>(j, "reset.initial_fx", 0));
    for (const auto& kv : j.get_child("legs")) {
        auto& a = kv.second;
        require(kv.first.empty(), "legs must be a JSON array");
        keys(a,
             {"currency",
              "type",
              "index",
              "projection",
              "calendar",
              "payment_calendar",
              "fixing_calendar",
              "day_count",
              "index_day_count",
              "bdc",
              "stub",
              "direction",
              "months",
              "payment_lag",
              "fixing_lag",
              "index_months",
              "lookback",
              "lockout",
              "eom",
              "observation_shift",
              "spread_inside",
              "initial_exchange",
              "final_exchange",
              "intermediate_exchange",
              "notional",
              "fixed_rate",
              "spread",
              "gearing",
              "amortization"},
             "leg");
        Leg l;
        l.currency = a.get<std::string>("currency");
        l.type = a.get<std::string>("type");
        l.index = opt<std::string>(a, "index", "");
        l.projection = opt<std::string>(a, "projection", "");
        l.calendar = a.get<std::string>("calendar");
        l.paymentCalendar = opt<std::string>(a, "payment_calendar", l.calendar);
        l.fixingCalendar = opt<std::string>(a, "fixing_calendar", l.calendar);
        l.dayCount = opt<std::string>(a, "day_count", "ACT/360");
        l.indexDayCount = opt<std::string>(a, "index_day_count", l.dayCount);
        l.bdc = opt<std::string>(a, "bdc", "MF");
        l.stub = opt<std::string>(a, "stub", "SHORT_BACK");
        auto side = a.get<std::string>("direction");
        require(side == "PAY" || side == "RECEIVE", "Invalid direction");
        l.direction = side == "PAY" ? -1 : 1;
        l.months = opt<int>(a, "months", 3);
        l.paymentLag = opt<int>(a, "payment_lag", 0);
        l.fixingLag = opt<int>(a, "fixing_lag", 0);
        l.indexMonths = opt<int>(a, "index_months", 0);
        l.lookback = opt<int>(a, "lookback", 0);
        l.lockout = opt<int>(a, "lockout", 0);
        l.eom = opt<bool>(a, "eom", false);
        l.observationShift = opt<bool>(a, "observation_shift", false);
        l.spreadInside = opt<bool>(a, "spread_inside", false);
        l.initial = opt<bool>(a, "initial_exchange", true);
        l.final = opt<bool>(a, "final_exchange", true);
        l.intermediate = opt<bool>(a, "intermediate_exchange", true);
        l.notional = checkedFinite(a.get<double>("notional"));
        l.rate = checkedFinite(opt<double>(a, "fixed_rate", 0));
        l.spread = checkedFinite(opt<double>(a, "spread", 0));
        l.gearing = checkedFinite(opt<double>(a, "gearing", 1));
        if (auto am = a.get_child_optional("amortization"))
            for (auto& x : *am) {
                require(x.first.empty(), "amortization must be an array");
                keys(x.second, {"date", "notional"}, "amortization");
                require(l.amortization
                            .emplace(dt(x.second, "date"), checkedFinite(x.second.get<double>("notional")))
                            .second,
                        "Duplicate amortization date");
            }
        t.legs.push_back(l);
    }
    return t;
}

Trade loadTrade(const Path& p) { return TradeLoader::load(p); }
} // namespace ccs
