#include <multiform/serialization.h>
#include <map>
#include <string>

struct record
{
	[[=mf::save]] std::map<std::string, int*> links;
};

const auto written = mf::serialization::to_value(record{});
