#include <multiform/core.h>

struct [[=mf::rename("a")]] point {};

constexpr auto count = mf::property_count<point>;
