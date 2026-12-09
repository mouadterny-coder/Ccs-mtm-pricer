#include "ccs/input.hpp"
#include <boost/property_tree/json_parser.hpp>

namespace ccs {
Tree json(const Path& p) {
    Tree t;
    boost::property_tree::read_json(p.string(), t);
    return t;
}
} // namespace ccs
