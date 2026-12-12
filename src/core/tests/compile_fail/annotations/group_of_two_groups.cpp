#include <multiform/core.h>

struct both_t : mf::save_t, mf::config_t {};

struct point
{
	[[=both_t{}]] int x = 1;
};

constexpr auto count = mf::property_count<point>;
