#include <multiform/serialization.h>
#include <vector>

struct record
{
	[[=mf::save]] std::vector<char> letters;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
