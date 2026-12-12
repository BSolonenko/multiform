#include <multiform/serialization.h>

namespace sr = mf::serialization;

struct format;

struct [[=sr::written_as<format>]] id
{
	int number = 0;
};

struct format
{
	static sr::value write(const id&);
	static std::expected<id, sr::read_failure> read(const sr::value&);
};

const auto written = sr::to_value(id{});
