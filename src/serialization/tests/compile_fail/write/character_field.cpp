#include <multiform/serialization.h>

struct record
{
	[[=mf::save]] char letter = 'a';
};

const auto written = mf::serialization::to_value(record{});
