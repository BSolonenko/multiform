#include <multiform/core.h>

struct point
{
	[[=mf::property, =mf::rename("a"), =mf::rename("b")]] int x = 1;
};

constexpr auto count = mf::property_count<point>;
