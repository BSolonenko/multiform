#include <multiform/serialization.h>
#include <vector>

struct record
{
	[[=mf::save]] std::vector<int> numbers;
};

const auto written = mf::serialization::to_value(record{});
