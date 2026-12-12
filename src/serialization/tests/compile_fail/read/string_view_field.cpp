#include <multiform/serialization.h>
#include <string_view>

struct record
{
	[[=mf::save]] std::string_view name;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
