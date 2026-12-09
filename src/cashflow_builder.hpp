#pragma once
#include "ccs/swap_pricer.hpp"

namespace ccs::detail {

class CashflowBuilder {
  public:
    static std::vector<Flow> build(const Trade&, const Market&, bool includeToday);
};

} // namespace ccs::detail
