#include <multiform/serialization.h>

namespace sr = mf::serialization;

struct format;

struct [[=sr::written_as<format>]] id
{
	int number = 0;
};

struct format
{
	static std::expected<sr::value, sr::write_failure> write(const id&);
	static std::expected<id, sr::read_failure> read(const sr::value&);
};

template <>
struct mf::serialization::format_of<id> : format {};

const auto written = sr::to_value(id{});
