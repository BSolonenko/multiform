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

const auto written = mf::serialization::to_value(record{});
