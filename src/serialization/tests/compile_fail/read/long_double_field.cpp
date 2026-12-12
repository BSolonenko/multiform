#include <multiform/serialization.h>

struct record
{
	[[=mf::save]] long double ratio = 1;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
