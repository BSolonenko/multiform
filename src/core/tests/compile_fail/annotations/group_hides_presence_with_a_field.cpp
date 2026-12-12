#include <multiform/core.h>

struct network_t : mf::property_t
{
	bool needed = false;
};

struct point
{
	[[=network_t{}]] int x = 1;
};

constexpr auto count = mf::property_count<point>;
