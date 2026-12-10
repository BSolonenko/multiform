#include <multiform/core.h>

enum class status
{
	success = 0,
	ok = 0,
};

constexpr auto name = mf::enums::to_string(status::ok);
