#include <multiform/serialization.h>
#include <unordered_set>

struct record
{
	[[=mf::save]] std::unordered_set<int> ids;
};

const auto written = mf::serialization::to_value(record{});
