#include <multiform/core.h>

enum class mode
{
	idle [[=mf::rename("running")]],
	running,
};

constexpr auto names = mf::enums::names<mode>;
