#include <multiform/core.h>

class [[=mf::properties]] account
{
public:
	int id = 0;

private:
	int password = 0;
};

constexpr auto count = mf::property_count<account>;
