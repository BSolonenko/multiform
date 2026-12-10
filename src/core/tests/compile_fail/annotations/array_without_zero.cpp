#include <multiform/core.h>

constexpr char name[3] = { 'a', 'b', 'c' };

struct point
{
	[[=mf::property, =mf::rename(name)]] int x = 1;
};
