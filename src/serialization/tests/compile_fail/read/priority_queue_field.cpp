#include <multiform/serialization.h>
#include <queue>

struct record
{
	[[=mf::save]] std::priority_queue<int> tasks;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
