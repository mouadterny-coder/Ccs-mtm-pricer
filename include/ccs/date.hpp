#pragma once
#include <boost/date_time/gregorian/gregorian.hpp>
#include <string>

namespace ccs {
using Date = boost::gregorian::date;
Date date(const std::string& s);
std::string iso(Date d);

} // namespace ccs
