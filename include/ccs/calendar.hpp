#pragma once
#include "ccs/date.hpp"
#include <set>

namespace ccs {
struct Calendar {
    std::string name, backend = "FILE";
    Date from, to;
    std::set<Date> holidays;
    bool business(Date d) const;
    Date adjust(Date d, const std::string& rule) const;
    Date advance(Date d, int days) const;
};

} // namespace ccs
