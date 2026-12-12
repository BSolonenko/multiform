#include <multiform/serialization.h>

struct record
{
	explicit record(int) {}

	[[=mf::save]] int id = 1;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
