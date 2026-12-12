#include <multiform/serialization.h>

struct point
{
	[[=mf::save]] const int x = 0;
};

struct record
{
	[[=mf::save]] point place;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
