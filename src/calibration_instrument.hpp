#pragma once
#include "ccs/market.hpp"
#include "ccs/trade.hpp"

namespace ccs::detail {

class CalibrationInstrument {
  public:
    CalibrationInstrument(const Market&, const Quote&);
    Date pillar() const;
    double modelQuote(const Market&) const;

  private:
    const Quote& quote_;
    Trade trade_;
    Date pillar_;
};

} // namespace ccs::detail
