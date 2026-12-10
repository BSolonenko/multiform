#include <multiform/core.h>

enum class mode
{
	idle,
};

enum class other
{
	first,
};

constexpr bool known = mf::enums::contains<mode>(other::first);
