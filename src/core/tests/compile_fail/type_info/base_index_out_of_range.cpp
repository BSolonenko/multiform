#include <multiform/core.h>

struct entity {};
struct player : entity {};

constexpr bool abstract = mf::info_of<player>.bases[1].abstract;
