#include <multiform/serialization.h>
#include <set>

struct order
{
	order() = default;
	order(const order&) = default;
	order& operator=(const order&) { return *this; }
	bool operator()(int left, int right) const { return left < right; }
};

struct record
{
	[[=mf::save]] std::set<int, order> ids;
};

const mf::serialization::value tree;
record target;
const auto done = mf::serialization::update_from_value(target, tree);
