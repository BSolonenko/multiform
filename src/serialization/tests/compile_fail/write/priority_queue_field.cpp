#include <multiform/serialization.h>
#include <queue>

struct record
{
	[[=mf::save]] std::priority_queue<int> tasks;
};

const auto written = mf::serialization::to_value(record{});
