#include <multiform/serialization.h>
#include <optional>
#include <vector>

struct record
{
	[[=mf::save]] std::vector<std::optional<std::optional<int>>> places;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
