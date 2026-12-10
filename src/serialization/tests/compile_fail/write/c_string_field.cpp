#include <multiform/serialization.h>

struct record
{
	[[=mf::save]] const char* name = "a";
};

const auto written = mf::serialization::to_value(record{});
