#include "input_parsing.hpp"
#include "checks.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>

namespace ccs::detail {
// Reject misspelled or unsupported JSON fields rather than silently changing economics.
void keys(const Tree& t, std::initializer_list<const char*> allowed, const std::string& context) {
    std::set<std::string> seen;
    for (auto& x : t) {
        require(std::find_if(allowed.begin(), allowed.end(), [&](const char* k) { return x.first == k; }) !=
                    allowed.end(),
                "Unknown field " + context + "." + x.first);
        require(seen.insert(x.first).second, "Duplicate field " + context + "." + x.first);
    }
}
Date dt(const Tree& t, const std::string& k) { return date(t.get<std::string>(k)); }
static std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> a;
    std::stringstream ss(s);
    std::string v;
    while (std::getline(ss, v, ','))
        a.push_back(v);
    if (!s.empty() && s.back() == ',')
        a.push_back("");
    return a;
}
std::vector<std::vector<std::string>> csv(const Path& p, const std::string& header) {
    std::ifstream f(p);
    require(bool(f), "Cannot open " + p.string());
    std::string line;
    require(bool(std::getline(f, line)), "Empty CSV: " + p.string());
    if (!line.empty() && line.back() == '\r')
        line.pop_back();
    require(line == header, "Unexpected header in " + p.string() + ": " + line);
    auto n = split(header).size();
    std::vector<std::vector<std::string>> a;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;
        auto r = split(line);
        require(r.size() == n, "Wrong CSV column count: " + line);
        a.push_back(r);
    }
    return a;
}
bool safeToken(const std::string& s) { return !s.empty() && s.find_first_of(",\r\n\"") == std::string::npos; }
double number(const std::string& x) {
    size_t n = 0;
    double v = std::stod(x, &n);
    require(n == x.size(), "Bad numeric field: " + x);
    return checkedFinite(v);
}
bool timestamp(const std::string& s) {
    if (s.size() != 20 || s[10] != 'T' || s[13] != ':' || s[16] != ':' || s[19] != 'Z')
        return false;
    date(s.substr(0, 10));
    for (int i : {11, 12, 14, 15, 17, 18})
        if (s[i] < '0' || s[i] > '9')
            return false;
    return std::stoi(s.substr(11, 2)) < 24 && std::stoi(s.substr(14, 2)) < 60 &&
           std::stoi(s.substr(17, 2)) < 60;
}
} // namespace ccs::detail
