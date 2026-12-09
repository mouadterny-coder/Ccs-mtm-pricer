#pragma once
#include "ccs/market.hpp"
#include "ccs/trade.hpp"

namespace ccs::detail {
struct Notional {
    double n;
    bool known;
    Date fix;
    Date value;
    double fx = 0;
};

class NotionalSchedule {
  public:
    static std::map<Date, Notional> build(const Trade&, const Market&, std::size_t leg,
                                          const std::vector<Date>& dates, Date needed);
};

} // namespace ccs::detail
