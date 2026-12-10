#include <multiform/core.h>
#include <string_view>

struct point
{
	[[=mf::property]] int x = 1;
	[[=mf::property]] double ratio = 1.5;
};

struct visitor
{
	void operator()(std::string_view, int&) const {}
	void operator()(std::string_view, double&) {}
	void operator()(std::string_view, int) const {}
};

void run()
{
	point value;
	const visitor visit;
	mf::for_each_property(value, visit);
}
