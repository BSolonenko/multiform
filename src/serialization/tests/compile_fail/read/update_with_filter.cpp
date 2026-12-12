#include <multiform/serialization.h>

struct record
{
	[[=mf::config]] int volume = 5;
};

const mf::serialization::value tree;
record target;
const auto done = mf::serialization::update_from_value(target, tree, mf::only<mf::config>);
