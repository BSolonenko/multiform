#include <multiform/core.h>
#include <meta>

struct range
{
	int max = 0;
};

struct point
{
	[[=mf::property, =range{ 1 }, =range{ 2 }]] int x = 1;
};

constexpr auto limit = mf::annotation_of<range>(^^point::x);
