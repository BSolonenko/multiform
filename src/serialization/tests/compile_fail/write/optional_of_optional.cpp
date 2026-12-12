#include <multiform/serialization.h>
#include <optional>

struct record
{
	[[=mf::save]] std::optional<std::optional<int>> place;
};

const auto written = mf::serialization::to_value(record{});
