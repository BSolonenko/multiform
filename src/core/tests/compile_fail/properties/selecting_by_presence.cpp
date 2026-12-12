#include <multiform/core.h>

struct point
{
	[[=mf::save]] int x = 1;
};

constexpr auto count = mf::property_count<point, mf::only<mf::required_save>>;
