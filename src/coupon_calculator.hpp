#pragma once
#include "ccs/market.hpp"
#include "ccs/trade.hpp"

namespace ccs::detail {
struct Coupon {
    double amount = 0, rate = 0;
    bool known = true;
    Date fix;
};

class CouponCalculator {
  public:
    static Coupon calculate(const Market&, const Leg&, Date start, Date end, double notional, Date termStart,
                            Date termEnd);
};

} // namespace ccs::detail
