#include <multiform/serialization.h>
#include <chrono>

struct record
{
	[[=mf::save]] std::chrono::duration<long double> time{};
};

const auto written = mf::serialization::to_value(record{});
