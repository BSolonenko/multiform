#include <multiform/serialization.h>

struct record
{
	[[=mf::config]] int volume = 5;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree, mf::only<mf::config>);
