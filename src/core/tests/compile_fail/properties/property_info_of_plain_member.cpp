#include <multiform/core.h>

struct plain
{
	int x = 1;
};

constexpr auto name = mf::property_info<^^plain::x>::name;
