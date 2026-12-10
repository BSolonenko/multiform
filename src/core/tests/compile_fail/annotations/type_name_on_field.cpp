#include <multiform/core.h>

struct point
{
	[[=mf::property, =mf::type_name("a")]] int x = 1;
};

constexpr auto count = mf::property_count<point>;
