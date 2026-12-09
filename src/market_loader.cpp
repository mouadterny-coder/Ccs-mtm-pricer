#include "ccs/input.hpp"
#include "checks.hpp"
#include "input_parsing.hpp"
#include "quote_units.hpp"
#include <algorithm>

namespace ccs {
using namespace detail;

static void loadQuoteMetadata(Market& market, const Path& file) {
    for (const auto& row : csv(file, "quote_id,observed_utc,source,bid,ask")) {
        const auto& id = row[0];
        const auto quote = std::find_if(market.quotes.begin(), market.quotes.end(),
                                        [&](const Quote& item) { return item.id == id; });
        require(quote != market.quotes.end(), "Unknown quote metadata ID: " + id);
        require(timestamp(row[1]) && row[1] <= market.cutoff,
                "Quote observation must be at or before market cutoff: " + id);
        require(safeToken(row[2]), "Quote metadata source required: " + id);
        const double bid = number(row[3]);
        const double ask = number(row[4]);
        require(bid <= quote->value && quote->value <= ask, "Quote mid outside bid/ask: " + id);
        require(
            market.quoteMetadata.emplace(id, QuoteMetadata{row[1], row[2], bid, quote->value, ask}).second,
            "Duplicate quote metadata: " + id);
    }
}

// Load immutable raw snapshot inputs before building any curves.
Market MarketLoader::load(const Path& p) {
    auto j = json(p);
    keys(j,
         {"valuation_date", "cutoff_utc", "base", "quote", "collateral", "quality", "snapshot_id", "source",
          "spot", "spot_date", "pip_size", "calendars", "holidays_file", "quotes_file", "fixings_file",
          "curve_order", "quote_metadata_file"},
         "market");
    Market m;
    m.folder = p.parent_path();
    m.today = dt(j, "valuation_date");
    m.cutoff = j.get<std::string>("cutoff_utc");
    require(timestamp(m.cutoff) && m.cutoff.substr(0, 10) == iso(m.today),
            "cutoff must be valuation-date UTC ISO timestamp");
    m.spotDate = dt(j, "spot_date");
    m.base = j.get<std::string>("base");
    m.quote = j.get<std::string>("quote");
    m.collateral = j.get<std::string>("collateral");
    m.quality = j.get<std::string>("quality");
    m.snapshotId = j.get<std::string>("snapshot_id");
    m.source = j.get<std::string>("source");
    require(safeToken(m.snapshotId) && safeToken(m.source), "Snapshot ID and source required");
    m.spot = checkedFinite(j.get<double>("spot"));
    m.pip = checkedFinite(j.get<double>("pip_size"));
    require(m.base != m.quote && (m.collateral == m.base || m.collateral == m.quote) && m.spot > 0 &&
                m.pip > 0 && m.spotDate >= m.today,
            "Invalid market pair/spot/CSA");
    require(m.quality == "SYNTHETIC" || m.quality == "APPROVED", "Market not approved");
    for (auto& x : j.get_child("calendars")) {
        keys(x.second, {"from", "to", "backend"}, "calendar");
        Calendar c;
        c.name = x.first;
        c.from = dt(x.second, "from");
        c.to = dt(x.second, "to");
        c.backend = opt<std::string>(x.second, "backend", "FILE");
        require(c.from <= m.today && c.to >= m.spotDate, "Calendar range invalid");
        require(m.calendars.emplace(c.name, c).second, "Duplicate calendar");
    }
    for (auto& r : csv(m.folder / j.get<std::string>("holidays_file"), "calendar,date")) {
        auto it = m.calendars.find(r[0]);
        require(it != m.calendars.end(), "Unknown holiday calendar");
        auto d = date(r[1]);
        require(d >= it->second.from && d <= it->second.to, "Holiday outside declared coverage");
        it->second.holidays.insert(d);
    }
    for (auto& r :
         csv(m.folder / j.get<std::string>("fixings_file"), "index,date,value,unit,published_utc")) {
        Date d = date(r[1]);
        require(timestamp(r[4]) && r[4].substr(0, 10) >= r[1], "Bad fixing publication timestamp");
        auto& list = m.fixings[{r[0], d}];
        require(std::none_of(list.begin(), list.end(), [&](const Fix& f) { return f.published == r[4]; }),
                "Duplicate fixing revision");
        require(r[3] == "DECIMAL" || r[3] == "PERCENT" || r[3] == "BPS" || r[3] == "OUTRIGHT",
                "Bad fixing unit");
        list.push_back({normalized(number(r[2]), r[3], m.pip), r[4]});
    }
    std::set<std::string> ids;
    for (auto& r : csv(m.folder / j.get<std::string>("quotes_file"),
                       "id,type,target,start,end,value,unit,template,leg")) {
        Quote q;
        q.id = r[0];
        q.type = r[1];
        q.target = r[2];
        q.start = date(r[3]);
        q.end = date(r[4]);
        q.value = number(r[5]);
        q.unit = r[6];
        q.templateFile = r[7];
        double li = number(r[8]);
        require(li == 0 || li == 1, "Quote leg must be 0 or 1");
        q.leg = int(li);
        require(safeToken(q.id) && ids.insert(q.id).second && q.start >= m.today && q.end > q.start &&
                    q.leg >= 0 && q.leg < 2,
                "Bad or duplicate quote " + q.id);
        require(q.type == "OIS" || q.type == "IRS" || q.type == "CCS" || q.type == "FX_SWAP" ||
                    q.type == "FX_ANCHOR" || q.type == "DF",
                "Unsupported quote type " + q.type);
        if (q.type == "FX_ANCHOR" || q.type == "FX_SWAP")
            require(q.target == "D." + (m.collateral == m.base ? m.quote : m.base) + "." + m.collateral,
                    "FX quote target must be foreign collateral curve");
        if (q.type == "FX_ANCHOR")
            require(q.start == m.today && q.end == m.spotDate && q.unit == "PIPS",
                    "FX_ANCHOR requires today-to-spot points in PIPS");
        else if (q.type == "FX_SWAP")
            require(q.unit == "PIPS" || q.unit == "OUTRIGHT", "FX swap expects points or outright far rate");
        else if (q.type == "DF")
            require(q.unit == "DECIMAL" && q.start == m.today && q.value > 0,
                    "DF input must be positive today-based DF");
        else
            require(q.unit == "DECIMAL" || q.unit == "BPS" || q.unit == "PERCENT", "Rate quote unit invalid");
        m.quotes.push_back(q);
    }
    if (const auto file = j.get_optional<std::string>("quote_metadata_file"))
        loadQuoteMetadata(m, m.folder / *file);
    std::set<std::string> cs;
    for (auto& x : j.get_child("curve_order")) {
        auto id = x.second.get_value<std::string>();
        require(cs.insert(id).second, "Duplicate curve order");
        require(safeToken(id) && x.first.empty(), "curve_order must be a JSON array of curve IDs");
        m.curveOrder.push_back(id);
    }
    for (auto& q : m.quotes)
        require(cs.count(q.target), "Quote target missing in curve_order");
    return m;
}

Market loadMarket(const Path& p) { return MarketLoader::load(p); }
} // namespace ccs
