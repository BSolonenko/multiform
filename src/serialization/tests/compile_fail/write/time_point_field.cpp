#include <multiform/serialization.h>
#include <chrono>

struct record
{
	[[=mf::save]] std::chrono::system_clock::time_point moment;
};

const auto written = mf::serialization::to_value(record{});
