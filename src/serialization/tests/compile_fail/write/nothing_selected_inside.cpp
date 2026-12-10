#include <multiform/serialization.h>

struct point
{
	[[=mf::config]] int x = 0;
};

struct record
{
	[[=mf::save]] point place;
};

const auto written = mf::serialization::to_value(record{});
