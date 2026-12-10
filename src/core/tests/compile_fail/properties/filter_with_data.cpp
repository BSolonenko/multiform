#include <multiform/core.h>
#include <meta>

struct point
{
	[[=mf::property]] int x = 1;
	[[=mf::property]] double ratio = 1.5;
};

struct since : mf::property_filter
{
	int version = 0;

	static consteval bool accepts(std::meta::info) { return true; }
};

constexpr auto count = mf::property_count<point, since{ {}, 2 }>;
