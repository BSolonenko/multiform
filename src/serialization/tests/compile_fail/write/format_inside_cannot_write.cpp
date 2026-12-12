#include <multiform/serialization.h>
#include <vector>

namespace sr = mf::serialization;

struct format;

struct [[=sr::written_as<format>]] id
{
	int number = 0;
};

struct format
{
	static std::expected<id, sr::read_failure> read(const sr::value&);
};

struct record
{
	[[=mf::save]] std::vector<id> ids;
};

const auto written = sr::to_value(record{});
