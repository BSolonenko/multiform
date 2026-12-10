#include <multiform/core.h>

struct version_t : mf::property_t
{
	int number = 0;
};

struct item
{
	[[=version_t{ {}, 2 }]] int x = 0;
};

constexpr auto count = mf::property_count<item, mf::only<version_t{ {}, 2 }>>;
