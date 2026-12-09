#pragma once
#include "ccs/calendar.hpp"
#include "ccs/curve.hpp"
#include <filesystem>
#include <utility>
#include <vector>

namespace ccs {
using Path = std::filesystem::path;
struct Fix {
    double value;
    std::string published;
};
struct Quote {
    std::string id, type, target, unit, templateFile;
    Date start, end;
    double value = 0;
    int leg = 0;
};
struct QuoteMetadata {
    std::string observedUtc, source;
    double bid, mid, ask;
};
struct Market {
    Date today, spotDate;
    std::string cutoff, base, quote, collateral, quality, snapshotId, source;
    double spot = 0, pip = 0;
    Path folder;
    std::map<std::string, Calendar> calendars;
    std::map<std::pair<std::string, Date>, std::vector<Fix>> fixings;
    std::vector<Quote> quotes;
    std::vector<std::string> curveOrder;
    std::map<std::string, Curve> curves;
    std::map<std::string, QuoteMetadata> quoteMetadata;
    const Calendar& cal(const std::string& id) const;
    const Curve& curve(const std::string& id) const;
    double discount(const std::string& c, const std::string& collateral, Date d) const;
    double sameDay() const;
    double fx(Date valueDate) const;
    double convert(const std::string& from, const std::string& to) const;
    bool observed(const std::string& index, Date d, double& value) const;
};

} // namespace ccs
