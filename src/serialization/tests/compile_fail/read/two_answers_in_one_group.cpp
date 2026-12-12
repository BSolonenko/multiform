#include <multiform/serialization.h>

struct record
{
	[[=mf::save, =mf::required_save]] int level = 1;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
