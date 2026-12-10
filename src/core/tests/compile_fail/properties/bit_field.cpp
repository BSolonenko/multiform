#include <multiform/core.h>

struct flags
{
	[[=mf::property]] unsigned ready : 1 = 0;
};

constexpr auto count = mf::property_count<flags>;
