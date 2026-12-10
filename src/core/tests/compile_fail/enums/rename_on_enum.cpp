#include <multiform/core.h>

enum class [[=mf::rename("state")]] mode
{
	idle,
};

constexpr auto count = mf::enums::count<mode>;
