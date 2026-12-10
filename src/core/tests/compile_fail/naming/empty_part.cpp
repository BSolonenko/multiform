#include <multiform/core.h>

struct [[=mf::type_name("a..b")]] point {};

constexpr auto name = mf::type_name_v<point>;
