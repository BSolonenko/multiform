#include <multiform/serialization.h>

namespace sr = mf::serialization;

struct format;
struct another;

struct [[=sr::written_as<format>, =sr::written_as<another>]] id
{
	int number = 0;
};

const auto written = sr::to_value(id{});
