#include <multiform/serialization.h>
#include <string_view>
#include <vector>

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<std::vector<std::string_view>>(tree);
