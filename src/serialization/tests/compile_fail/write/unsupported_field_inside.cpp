#include <multiform/serialization.h>

struct point
{
	[[=mf::save]] char letter = 'a';
};

struct record
{
	[[=mf::save]] point place;
};

const auto written = mf::serialization::to_value(record{});
