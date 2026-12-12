#include <multiform/serialization.h>
#include <utility>

struct record
{
	[[=mf::save]] std::pair<const int, int> pair;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
