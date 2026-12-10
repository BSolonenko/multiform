#include <multiform/core.h>

struct root
{
	[[=mf::property]] int id = 0;
};

struct left : root {};
struct right : root {};
struct both : left, right {};

constexpr auto count = mf::property_count<both>;
