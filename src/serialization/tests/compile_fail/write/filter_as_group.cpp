#include <multiform/serialization.h>

struct record
{
	[[=mf::config]] int volume = 5;
};

const auto written = mf::serialization::to_value<mf::only_t<mf::config_t>>(record{});
