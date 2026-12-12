#include <multiform/core.h>
#include <meta>

struct point
{
	[[=mf::save, =mf::config]] int x = 1;
};

constexpr auto needed = mf::presence_of(^^point::x);
