#include <multiform/core.h>

struct both_t : mf::save_t, mf::config_t {};

struct point
{
	[[=mf::save]] int x = 1;
};

constexpr auto count = mf::property_count<point, mf::only<both_t{}>>;
