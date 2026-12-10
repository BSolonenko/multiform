#include <multiform/core.h>
#include <string_view>

struct point
{
	[[=mf::property]] int x = 1;
	[[=mf::property]] double ratio = 1.5;
};

void run()
{
	mf::for_each_property(point{}, [](std::string_view, auto& value) { value = {}; });
}
