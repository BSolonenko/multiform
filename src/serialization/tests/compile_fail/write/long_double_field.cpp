#include <multiform/serialization.h>

struct record
{
	[[=mf::save]] long double ratio = 1;
};

const auto written = mf::serialization::to_value(record{});
