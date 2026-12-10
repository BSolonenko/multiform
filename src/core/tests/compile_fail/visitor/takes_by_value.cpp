#include <multiform/core.h>
#include <string_view>

struct point
{
	[[=mf::property]] int x = 1;
};

void run()
{
	point value;
	mf::for_each_property(value, [](std::string_view, int) {}, mf::only<mf::property> && !mf::only<mf::save>);
}
