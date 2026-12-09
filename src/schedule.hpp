#pragma once
#include "ccs/market.hpp"
#include "ccs/trade.hpp"

namespace ccs::detail {

class Schedule {
  public:
    static Date addMonths(Date, int months, bool eom);
    static std::vector<Date> legDates(const Trade&, const Market&, const Leg&);
    static std::vector<Date> resetDates(const Trade&, const Market&);
    static Date couponPayment(const Leg&, const Market&, Date);
    static Date principalPayment(const Trade&, const Leg&, const Market&, Date);

  private:
    static std::vector<Date> build(Date start, Date end, int months, const Calendar&, const std::string& bdc,
                                   bool eom, const std::string& stub);
};

} // namespace ccs::detail
