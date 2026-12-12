#include <multiform/serialization.h>
#include <vector>

struct record
{
	[[=mf::save]] std::vector<char> letters;
};

const auto written = mf::serialization::to_value(record{});
