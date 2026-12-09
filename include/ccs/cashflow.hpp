#pragma once
#include "ccs/date.hpp"
#include <vector>

namespace ccs {
struct Flow {
    std::string currency, type, state;
    int leg;
    Date start, end, pay, fix;
    double notional, rate, amount, df = 0, pv = 0;
    Date notionalFix, fxValueDate;
    double resetFx = 0;
};
struct Result {
    double npv = 0;
    std::vector<double> legPv{0, 0};
    std::vector<Flow> flows;
};

} // namespace ccs
