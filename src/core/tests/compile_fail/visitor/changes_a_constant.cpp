#include <multiform/core.h>
#include <string_view>

struct point
{
	[[=mf::property]] int x = 1;
	[[=mf::property]] double ratio = 1.5;
};

void run()
{
	const point value;
	mf::for_each_property(value, [](std::string_view, auto& field) { field = {}; });
}
