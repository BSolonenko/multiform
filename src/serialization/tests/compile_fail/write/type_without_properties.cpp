#include <multiform/serialization.h>

struct record
{
	int volume = 5;
};

const auto written = mf::serialization::to_value<mf::property_t>(record{});
