#include <multiform/core.h>

struct entity
{
	[[=mf::properties]] int id = 0;
};

struct player : entity {};

constexpr const mf::type_info& info = mf::info_of<player>;
