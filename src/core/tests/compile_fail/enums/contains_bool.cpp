#include <multiform/core.h>

enum class mode
{
	idle,
};

constexpr bool known = mf::enums::contains<mode>(true);
