#include <multiform/serialization.h>
#include <string>
#include <unordered_map>
#include <vector>

struct record
{
	[[=mf::save]] std::vector<std::unordered_map<std::string, int>> groups;
};

const auto written = mf::serialization::to_value(record{});
