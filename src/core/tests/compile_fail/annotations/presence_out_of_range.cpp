#include <multiform/core.h>

struct point
{
	[[=mf::save_t{ static_cast<mf::presence>(2) }]] int x = 1;
};

constexpr auto count = mf::property_count<point>;
