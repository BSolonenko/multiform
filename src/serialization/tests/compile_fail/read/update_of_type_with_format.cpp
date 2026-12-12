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

const sr::value tree;
id target;
const auto done = sr::update_from_value(target, tree);
