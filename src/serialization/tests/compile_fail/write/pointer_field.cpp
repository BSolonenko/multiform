#include <multiform/serialization.h>

struct record
{
	[[=mf::save]] record* next = nullptr;
};

const auto written = mf::serialization::to_value(record{});
