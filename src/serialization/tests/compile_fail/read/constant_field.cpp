#include <multiform/serialization.h>

struct record
{
	[[=mf::save]] const int id = 1;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
