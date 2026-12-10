#include <multiform/serialization.h>

enum class status
{
	success = 0,
	ok = 0,
};

struct record
{
	[[=mf::save]] status state = status::ok;
};

const auto written = mf::serialization::to_value(record{});
