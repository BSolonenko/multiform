#include <multiform/core.h>

struct box
{
	[[=mf::save]] int size = 0;
	[[=mf::config]] int m_size = 0;
};

constexpr auto count = mf::property_count<box, mf::only<mf::save>>;
