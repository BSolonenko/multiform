#include <multiform/core.h>
#include <functional>
#include <string_view>

struct point
{
	[[=mf::property]] int x = 1;
	[[=mf::property]] double ratio = 1.5;
};

void run()
{
	point value;
	const auto visit = [](std::string_view, auto&) {};
	mf::for_each_property(value, std::ref(visit));
}
