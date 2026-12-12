#include <multiform/core.h>
#include <meta>

struct point
{
	[[=mf::save]] int x = 1;
};

constexpr auto needed = mf::presence_of<mf::config_t>(^^point::x);
