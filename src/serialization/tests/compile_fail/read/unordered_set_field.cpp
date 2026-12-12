#include <multiform/serialization.h>
#include <unordered_set>

struct record
{
	[[=mf::save]] std::unordered_set<int> ids;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
