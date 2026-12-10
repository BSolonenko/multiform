#include <multiform/core.h>

union [[=mf::properties]] number
{
	int whole;
	float real;
};

constexpr auto name = mf::type_name_v<number>;
