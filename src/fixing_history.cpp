#include "ccs/market.hpp"

namespace ccs {
bool Market::observed(const std::string& idx, Date d, double& v) const {
    auto it = fixings.find({idx, d});
    if (it == fixings.end())
        return false;
    std::string best;
    for (const auto& f : it->second)
        if (f.published <= cutoff && f.published > best) {
            best = f.published;
            v = f.value;
        }
    return !best.empty();
}
} // namespace ccs
