#pragma once
#include "ccs/input.hpp"
#include <initializer_list>

namespace ccs::detail {

void keys(const Tree&, std::initializer_list<const char*>, const std::string& context);
Date dt(const Tree&, const std::string& key);
std::vector<std::vector<std::string>> csv(const Path&, const std::string& header);
bool safeToken(const std::string&);
double number(const std::string&);
bool timestamp(const std::string&);
template <typename T, typename U> T opt(const Tree& t, const std::string& k, const U& fallback) {
    auto c = t.get_child_optional(k);
    return c ? c->get_value<T>() : T(fallback);
}

} // namespace ccs::detail
