#include <multiform/core.h>

struct point
{
	[[=mf::property]] int x = 1;
	[[=mf::property]] double ratio = 1.5;
};

struct nothing : mf::property_filter {};

constexpr auto count = mf::property_count<point, nothing{}>;
