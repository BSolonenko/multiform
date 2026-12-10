#include <multiform/core.h>

struct point
{
	[[=mf::property]] void run();
};

constexpr auto count = mf::property_count<point>;
