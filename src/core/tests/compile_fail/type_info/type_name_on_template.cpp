#include <multiform/core.h>

template <typename T>
struct [[=mf::type_name("box")]] box {};

constexpr const mf::type_info& info = mf::info_of<box<int>>;
