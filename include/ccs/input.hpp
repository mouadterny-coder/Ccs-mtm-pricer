#pragma once

#include "ccs/market_loader.hpp"
#include "ccs/trade_loader.hpp"
#include <boost/property_tree/ptree.hpp>

namespace ccs {
using Tree = boost::property_tree::ptree;

Tree json(const Path& path);
} // namespace ccs
