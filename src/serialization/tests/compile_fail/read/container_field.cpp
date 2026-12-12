#include <multiform/serialization.h>
#include <vector>

struct record
{
	[[=mf::save]] std::vector<int> numbers;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
