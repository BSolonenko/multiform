#include <multiform/serialization.h>
#include <optional>
#include <string_view>

struct record
{
	[[=mf::save]] std::optional<std::string_view> place;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
