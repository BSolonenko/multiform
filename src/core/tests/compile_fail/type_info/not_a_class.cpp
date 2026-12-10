#include <multiform/core.h>

enum class mode
{
	idle,
};

constexpr const mf::type_info& info = mf::info_of<mode>;
