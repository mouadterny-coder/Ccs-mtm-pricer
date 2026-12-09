#pragma once
#include "ccs/market.hpp"
#include <fstream>

namespace ccs::detail {
std::ofstream reportFile(const Path&);

}
