#include <multiform/core.h>

struct entity
{
	[[=mf::property]] int id = 0;
};

struct player : entity
{
	[[=mf::property, =mf::rename("id")]] int number = 0;
};

constexpr auto count = mf::property_count<player>;
