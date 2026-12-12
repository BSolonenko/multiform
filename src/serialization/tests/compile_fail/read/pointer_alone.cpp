#include <multiform/serialization.h>

const mf::serialization::value tree;
const auto read = mf::serialization::from_value<int*>(tree);
