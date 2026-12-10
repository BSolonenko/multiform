#include <multiform/core.h>

struct [[=mf::save]] point {};

constexpr auto count = mf::property_count<point>;
