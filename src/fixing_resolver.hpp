#pragma once
#include "ccs/market.hpp"
#include <functional>

namespace ccs::detail {

class FixingResolver {
  public:
    static double resolve(const Market&, const std::string& index, Date,
                          const std::function<double()>& forecast, bool& known);
};

} // namespace ccs::detail
