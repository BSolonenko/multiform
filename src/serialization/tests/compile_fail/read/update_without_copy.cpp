#include <multiform/serialization.h>

struct record
{
	record() = default;
	record(const record&) = delete;

	[[=mf::save]] int id = 1;
};

const mf::serialization::value tree;
record target;
const auto done = mf::serialization::update_from_value(target, tree);
