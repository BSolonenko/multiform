#include <multiform/core.h>
struct point
{
	[[=mf::property]] int x = 1;
	[[=mf::property]] double ratio = 1.5;
};

void run()
{
	point value;
	mf::for_each_property_info(value, [](auto, auto copy) { copy = {}; });
}
