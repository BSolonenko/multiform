#include <multiform/core.h>

#include <gtest/gtest.h>

namespace core_test
{
	enum class mode
	{
		idle,
	};

	struct base {};

	struct player : base
	{
		[[=mf::save]] int m_health = 100;
	};
}

static_assert(mf::type_name_v<core_test::player> == "core_test.player");
static_assert(mf::property_count<core_test::player, mf::only<mf::save>> == 1);
static_assert(mf::enums::to_string(core_test::mode::idle) == "idle");
static_assert(mf::info_of<core_test::player>.derives_from(mf::info_of<core_test::base>));
static_assert(mf::has_annotation<mf::save_t>(^^core_test::player::m_health));
static_assert(mf::property_name_of(^^core_test::player::m_health) == "health");
static_assert(mf::type_list().empty());
static_assert(mf::enums::from_string<core_test::mode>("none").error() == mf::enums::error::unknown_name);
static_assert(mf::info_of<core_test::player>.bases.size() == 1);

TEST(core, the_module_header_brings_everything_and_the_alias)
{
	EXPECT_EQ(mf::info_of<core_test::player>.name, "core_test.player");
}
