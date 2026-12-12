#include <multiform/serialization.h>
#include <optional>

struct record
{
	[[=mf::save]] std::optional<std::optional<int>> place;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
