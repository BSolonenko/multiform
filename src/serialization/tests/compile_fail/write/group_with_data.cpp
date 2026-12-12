#include <multiform/serialization.h>

struct version_t : mf::property_t
{
	int number = 0;
};

struct record
{
	[[=version_t{ {}, 2 }]] int volume = 5;
};

const auto written = mf::serialization::to_value<version_t>(record{});
