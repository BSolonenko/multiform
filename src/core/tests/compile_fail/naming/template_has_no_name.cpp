#include <multiform/core.h>

template <typename T>
struct box {};

constexpr auto name = mf::type_name_v<box<int>>;
