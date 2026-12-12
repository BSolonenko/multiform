#include <multiform/serialization.h>
#include <string>
#include <unordered_map>
#include <vector>

struct record
{
	[[=mf::save]] std::vector<std::unordered_map<std::string, int>> groups;
};

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<record>(tree);
