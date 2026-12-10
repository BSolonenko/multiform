#include <multiform/serialization.h>

struct point
{
	[[=mf::save]] int x = 0;
};

const auto entries = mf::serialization::to_value(point{}).value().as_record();
