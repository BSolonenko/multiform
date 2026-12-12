#include <multiform/serialization.h>

struct record
{
	[[=mf::save]] int id = 1;
};

const mf::serialization::value tree;
const record target;
const auto done = mf::serialization::update_from_value(target, tree);
