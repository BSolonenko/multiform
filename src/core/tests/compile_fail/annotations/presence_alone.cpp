#include <multiform/core.h>

struct point
{
	[[=mf::save, =mf::required]] int x = 1;
};

constexpr auto count = mf::property_count<point>;
