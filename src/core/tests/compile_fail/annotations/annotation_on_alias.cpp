#include <multiform/core.h>
#include <meta>

struct point {};

using renamed [[=mf::type_name("a")]] = point;

constexpr auto name = mf::type_name_of(^^renamed);
