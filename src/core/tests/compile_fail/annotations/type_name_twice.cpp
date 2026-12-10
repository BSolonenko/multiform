#include <multiform/core.h>

struct [[=mf::type_name("a"), =mf::type_name("b")]] point {};

constexpr auto name = mf::type_name_v<point>;
