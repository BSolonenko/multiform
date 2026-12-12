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
	static id read(const sr::value&);
};

const sr::value tree;
const auto read = sr::from_value<id>(tree);
