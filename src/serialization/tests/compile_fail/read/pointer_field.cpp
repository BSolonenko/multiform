#include <multiform/serialization.h>

struct record
{
	[[=mf::save]] record* next = nullptr;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
