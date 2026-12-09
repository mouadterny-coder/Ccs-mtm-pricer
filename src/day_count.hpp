#pragma once
#include "ccs/date.hpp"

namespace ccs::detail {
double yearFraction(Date start, Date end, const std::string& convention);

}
