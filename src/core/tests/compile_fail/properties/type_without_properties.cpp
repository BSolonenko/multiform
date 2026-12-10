#include <multiform/core.h>
#include <string_view>

struct plain
{
	int x = 1;
};

void run()
{
	plain value;
	mf::for_each_property(value, [](std::string_view, auto&) {});
}
