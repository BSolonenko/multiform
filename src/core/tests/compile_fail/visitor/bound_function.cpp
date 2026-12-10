#include <multiform/core.h>
#include <functional>
#include <string_view>

struct point
{
	[[=mf::property]] int x = 1;
};

struct printer
{
	void print(std::string_view, long) const {}
};

void run()
{
	point value;
	const printer target;
	mf::for_each_property(value, std::bind_front(&printer::print, &target));
}
