#include <multiform/core.h>

enum class mode
{
	idle [[=mf::property]],
};

constexpr auto count = mf::enums::count<mode>;
