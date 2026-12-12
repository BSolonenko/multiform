#include <multiform/serialization.h>
#include <string_view>
#include <vector>

struct record
{
	[[=mf::save]] std::vector<std::string_view> names;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
