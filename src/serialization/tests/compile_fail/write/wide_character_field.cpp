#include <multiform/serialization.h>

struct record
{
	[[=mf::save]] char16_t letter = u'a';
};

const auto written = mf::serialization::to_value(record{});
