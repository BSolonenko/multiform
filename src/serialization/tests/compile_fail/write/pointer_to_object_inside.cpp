#include <multiform/serialization.h>

struct point
{
	[[=mf::save]] int x = 0;
};

struct record
{
	[[=mf::save]] point* place = nullptr;
};

const auto written = mf::serialization::to_value(record{});
