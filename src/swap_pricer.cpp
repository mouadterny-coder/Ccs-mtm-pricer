#include "ccs/swap_pricer.hpp"
#include "cashflow_builder.hpp"
#include "ccs/trade_validator.hpp"
#include "checks.hpp"
#include <algorithm>

namespace ccs {
using namespace detail;

Result SwapPricer::price(const Trade& trade, const Market& market, bool includeToday) {
    TradeValidator::check(trade, market);
    Result result;
    result.flows = CashflowBuilder::build(trade, market, includeToday);
    for (auto& flow : result.flows) {
        flow.df = market.discount(flow.currency, trade.collateral, flow.pay);
        flow.pv = flow.amount * flow.df * market.convert(flow.currency, trade.reporting);
        result.npv += flow.pv;
        result.legPv[flow.leg] += flow.pv;
    }
    std::stable_sort(result.flows.begin(), result.flows.end(),
                     [](const Flow& a, const Flow& b) { return a.pay < b.pay; });
    checkedFinite(result.npv);
    return result;
}

Result price(const Trade& trade, const Market& market, bool includeToday) {
    return SwapPricer::price(trade, market, includeToday);
}
} // namespace ccs
