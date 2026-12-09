#include "ccs/report_writer.hpp"
#include "ccs/fair_quote.hpp"
#include "checks.hpp"
#include "day_count.hpp"
#include "report_file.hpp"
#include <algorithm>
#include <iomanip>
#include <iostream>

namespace ccs {
using namespace detail;

void ReportWriter::curves(const Market& m, const std::vector<Calibration>& r, const Path& out) {
    std::filesystem::create_directories(out);
    auto f = reportFile(out / "curves.csv");
    f << "curve,date,discount_factor,zero_cc_act365f\n";
    for (auto& kv : m.curves)
        for (auto& n : kv.second.logdf)
            f << kv.first << ',' << iso(n.first) << ',' << std::exp(n.second) << ','
              << -n.second / yearFraction(m.today, n.first, "ACT/365F") << '\n';
    auto g = reportFile(out / "calibration.csv");
    g << "quote_id,type,target,pillar,unit,market,model,error\n";
    for (auto& x : r)
        g << x.id << ',' << x.type << ',' << x.target << ',' << iso(x.pillar) << ',' << x.unit << ','
          << x.market << ',' << x.model << ',' << x.error << '\n';
    auto metadata = reportFile(out / "quote_metadata.csv");
    metadata << "quote_id,unit,observed_utc,source,bid,observed_mid,ask,calibration_input\n";
    for (const auto& quote : m.quotes) {
        const auto observed = m.quoteMetadata.find(quote.id);
        if (observed == m.quoteMetadata.end())
            continue;
        const auto& item = observed->second;
        metadata << quote.id << ',' << quote.unit << ',' << item.observedUtc << ',' << item.source << ','
                 << item.bid << ',' << item.mid << ',' << item.ask << ',' << quote.value << '\n';
    }
    auto h = reportFile(out / "fx_forwards.csv");
    h << "date,quote_per_base\n";
    std::set<Date> ds{m.today, m.spotDate};
    auto& b = m.curve("D." + m.base + "." + m.collateral);
    auto& q = m.curve("D." + m.quote + "." + m.collateral);
    Date last = std::min(b.logdf.rbegin()->first, q.logdf.rbegin()->first);
    for (auto& n : b.logdf)
        if (n.first <= last)
            ds.insert(n.first);
    for (auto& n : q.logdf)
        if (n.first <= last)
            ds.insert(n.first);
    for (auto d : ds)
        h << iso(d) << ',' << m.fx(d) << '\n';
}
void ReportWriter::valuation(const Trade& t, const Market& m, const Result& p,
                             const std::vector<Calibration>& r, const Path& out, bool inc) {
    curvesOutput(m, r, out);
    auto f = reportFile(out / "cashflows.csv");
    f << "leg,currency,type,state,accrual_start,accrual_end,payment,first_rate_or_event_fixing,notional_"
         "fixing,fx_value_date,reset_fx_quote_per_base,notional,rate,signed_amount,discount_factor,pv_"
         "reporting\n";
    for (auto& x : p.flows)
        f << x.leg << ',' << x.currency << ',' << x.type << ',' << x.state << ',' << iso(x.start) << ','
          << iso(x.end) << ',' << iso(x.pay) << ',' << iso(x.fix) << ',' << iso(x.notionalFix) << ','
          << iso(x.fxValueDate) << ',' << x.resetFx << ',' << x.notional << ',' << x.rate << ',' << x.amount
          << ',' << x.df << ',' << x.pv << '\n';
    auto reset = reportFile(out / "notional_resets.csv");
    reset << "currency,event,payment,fixing,value_date,fx_quote_per_base,notional,signed_exchange,state\n";
    for (auto& x : p.flows)
        if (x.currency == t.reset && (x.type == "INITIAL" || x.type == "RESET" || x.type == "FINAL"))
            reset << x.currency << ',' << x.type << ',' << iso(x.pay) << ',' << iso(x.notionalFix) << ','
                  << iso(x.fxValueDate) << ',' << x.resetFx << ',' << x.notional << ',' << x.amount << ','
                  << x.state << '\n';
    auto s = reportFile(out / "summary.txt");
    s << "trade=" << t.id << "\nvaluation_date=" << iso(m.today) << "\ncutoff_utc=" << m.cutoff
      << "\nsnapshot_id=" << m.snapshotId << "\nsource=" << m.source << "\nquality=" << m.quality
      << "\nmodel=DETERMINISTIC_DAILY_RFR\ncollateral=" << t.collateral << "\nreporting=" << t.reporting
      << "\ninclude_today=" << inc << "\nnpv_dirty=" << p.npv << "\nleg0_pv=" << p.legPv[0]
      << "\nleg1_pv=" << p.legPv[1] << "\nspot=" << m.spot << "\nsame_day_fx=" << m.sameDay() << "\n";
    s << "npv_dirty_" << t.base << '=' << p.npv * m.convert(t.reporting, t.base) << '\n'
      << "npv_dirty_" << t.quote << '=' << p.npv * m.convert(t.reporting, t.quote) << '\n'
      << "fair_spread_reference_leg=" << t.fairLeg << '\n';
    for (int i = 0; i < 2; ++i) {
        const auto& leg = t.legs[i];
        s << "leg" << i << "_currency=" << leg.currency << '\n'
          << "leg" << i << "_pv_local=" << p.legPv[i] * m.convert(t.reporting, leg.currency) << '\n'
          << "contractual_spread_leg" << i << "_bps=" << leg.spread * 1e4 << '\n';
        s << "fair_spread_leg" << i << "_bps=";
        try {
            s << fair(t, m, i, false, inc) * 1e4;
        } catch (const std::exception&) {
            s << "undefined";
        }
        s << '\n';
        if (t.legs[i].type == "FIXED") {
            s << "fair_fixed_rate_leg" << i << "_percent=";
            try {
                s << fair(t, m, i, true, inc) * 100;
            } catch (const std::exception&) {
                s << "undefined";
            }
            s << '\n';
        }
        const double pv01 = FairQuoteSolver::spreadPv01(t, m, i, p.npv, inc);
        s << "spread_pv01_leg" << i << '=' << pv01 << '\n';
        s << "signed_spread_annuity_leg" << i << '=';
        if (leg.spreadInside)
            s << "undefined";
        else
            s << pv01 * 1e4;
        s << '\n';
    }
    s << "warning=Deterministic future FX and rate approximation; no XVA or collateral optionality.\n";
    std::cout << std::setprecision(12) << "NPV " << t.reporting << ' ' << p.npv << " | " << p.flows.size()
              << " cash flows\n";
}

void curvesOutput(const Market& m, const std::vector<Calibration>& r, const Path& out) {
    ReportWriter::curves(m, r, out);
}

void outputs(const Trade& t, const Market& m, const Result& p, const std::vector<Calibration>& r,
             const Path& out, bool inc) {
    ReportWriter::valuation(t, m, p, r, out, inc);
}
} // namespace ccs
