#include <multiform/core.h>

struct value
{
	union
	{
		[[=mf::property]] int number;
		float real;
	};
};

constexpr auto count = mf::property_count<value>;
