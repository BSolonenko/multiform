#include <multiform/serialization.h>
#include <vector>

struct point
{
	[[=mf::config]] int x = 0;
};

struct record
{
	[[=mf::save]] std::vector<point> points;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
