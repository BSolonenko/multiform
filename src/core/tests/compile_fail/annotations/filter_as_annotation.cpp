#include <multiform/core.h>

struct point
{
	[[=mf::all]] int x = 1;
};

constexpr auto count = mf::property_count<point>;
