#include <multiform/core/naming.h>

#include <gtest/gtest.h>

#include <meta>
#include <string_view>

namespace mf = multiform;

struct naming_test_global {};

namespace naming_test
{
	struct player
	{
		int m_health = 0;
		int speed = 0;
		[[=mf::property, =mf::rename("hp")]] int m_points = 0;

		struct inventory {};
	};

	struct [[=mf::type_name("custom.name")]] renamed {};

	namespace nested
	{
		struct item {};
	}

	inline namespace v2
	{
		struct versioned {};
	}

	namespace
	{
		struct hidden {};
	}
}

namespace naming_test
{
	template <typename T>
	struct box
	{
		struct node {};
	};

	template <typename T>
	struct [[=mf::type_name("custom.box")]] named_box {};

	struct [[=mf::rename("other")]] renamed_with_rename {};

	struct [[=mf::type_name("first"), =mf::type_name("second")]] named_twice {};

	struct misplaced
	{
		[[=mf::type_name("field")]] int value = 0;
	};

	using player_alias = player;

	struct only_declared;

	union [[=mf::properties]] marked_union
	{
		int whole;
	};

	struct [[=mf::type_name("hero")]] named_outer
	{
		struct inner {};
	};

	enum class color { red };
	enum plain_color { green };
	enum class [[=mf::type_name("custom.shade")]] shade { dark };
	union variant { int a; float b; };
	typedef struct {} named_by_typedef;

	template <typename T>
	using box_alias = box<T>;

	using marked_alias [[=mf::type_name("alias")]] = player;

	struct { int value; } unnamed_object;
	enum { unnamed_value } unnamed_enum_object;
	inline constexpr auto lambda = [] {};

	consteval std::meta::info local_type()
	{
		struct local {};
		return ^^local;
	}

	struct [[=mf::type_name(".leading")]] leading_dot {};
	struct [[=mf::type_name("trailing.")]] trailing_dot {};
	struct [[=mf::type_name("empty..part")]] empty_part {};
	struct [[=mf::type_name(".")]] dot_prefix
	{
		struct inner {};
	};

	struct with_members
	{
		static int shared;
		int a = 0;
		union
		{
			int in_union;
			float other;
		};
		void method();
	};

	int function();
	inline int variable = 0;

	consteval bool has_no_property_name(std::meta::info member)
	{
		try
		{
			static_cast<void>(mf::property_name_of(member));
			return false;
		}
		catch (const std::meta::exception& error)
		{
			if (!std::string_view(error.what()).starts_with("multiform: "))
			{
				throw;
			}
			return true;
		}
	}

	consteval bool has_no_type_name(std::meta::info type)
	{
		try
		{
			static_cast<void>(mf::type_name_of(type));
			return false;
		}
		catch (const std::meta::exception& error)
		{
			if (!std::string_view(error.what()).starts_with("multiform: "))
			{
				throw;
			}
			return true;
		}
	}
}

static_assert(!naming_test::has_no_type_name(^^naming_test::player));
static_assert(naming_test::has_no_type_name(^^naming_test::box<int>));
static_assert(naming_test::has_no_type_name(^^naming_test::box<int>::node));
static_assert(naming_test::has_no_type_name(^^naming_test::named_box<int>));
static_assert(naming_test::has_no_type_name(^^int));
static_assert(naming_test::has_no_type_name(^^naming_test::player*));
static_assert(naming_test::has_no_type_name(^^naming_test));
static_assert(naming_test::has_no_type_name(^^naming_test::player::speed));
static_assert(naming_test::has_no_type_name(^^naming_test::renamed_with_rename));
static_assert(naming_test::has_no_type_name(^^naming_test::named_twice));
static_assert(naming_test::has_no_property_name(^^naming_test::player));
static_assert(naming_test::has_no_property_name(^^naming_test::misplaced::value));
static_assert(!naming_test::has_no_property_name(^^naming_test::player::speed));

static_assert(naming_test::has_no_type_name(^^naming_test::only_declared));
static_assert(naming_test::has_no_type_name(^^naming_test::marked_union));
static_assert(mf::type_name_v<naming_test::named_outer::inner> == "hero.inner");

static_assert(mf::type_name_of(^^naming_test::player_alias) == "naming_test.player");
static_assert(mf::type_name_v<const naming_test::player> == "naming_test.player");

static_assert(mf::type_name_v<naming_test_global> == "naming_test_global");
static_assert(mf::type_name_v<naming_test::player> == "naming_test.player");
static_assert(mf::type_name_v<naming_test::player::inventory> == "naming_test.player.inventory");
static_assert(mf::type_name_v<naming_test::nested::item> == "naming_test.nested.item");
static_assert(mf::type_name_v<naming_test::versioned> == "naming_test.v2.versioned");
static_assert(naming_test::has_no_type_name(^^naming_test::hidden));
static_assert(!mf::supports_type_name(^^naming_test::hidden));
static_assert(mf::type_name_v<naming_test::renamed> == "custom.name");

static_assert(mf::property_name_of(^^naming_test::player::m_health) == "health");
static_assert(mf::property_name_of(^^naming_test::player::speed) == "speed");
static_assert(mf::property_name_of(^^naming_test::player::m_points) == "hp");

TEST(naming, type_name_is_available_at_runtime)
{
	EXPECT_EQ(mf::type_name_v<naming_test::nested::item>, "naming_test.nested.item");
}

namespace NamingTest
{
	struct PlayerState
	{
		double _maxSpeed = 0.0;
		int m_currentLevel = 0;
		int trailing_ = 0;
		int _both_ = 0;
		int m__double = 0;
		int m_ = 0;
		int mass = 0;
		int m_m_twice = 0;
		[[=mf::property, =mf::rename("HP")]] int healthPoints = 0;
	};
}

namespace [[=mf::property]] marked_namespace
{
	struct item {};
}

static_assert(mf::type_name_v<NamingTest::PlayerState> == "NamingTest.PlayerState");
static_assert(mf::property_name_of(^^NamingTest::PlayerState::_maxSpeed) == "maxSpeed");
static_assert(mf::property_name_of(^^NamingTest::PlayerState::m_currentLevel) == "currentLevel");
static_assert(mf::property_name_of(^^NamingTest::PlayerState::trailing_) == "trailing");
static_assert(mf::property_name_of(^^NamingTest::PlayerState::_both_) == "both");
static_assert(mf::property_name_of(^^NamingTest::PlayerState::m__double) == "double");
static_assert(mf::property_name_of(^^NamingTest::PlayerState::m_) == "m_");
static_assert(mf::property_name_of(^^NamingTest::PlayerState::mass) == "mass");
static_assert(mf::property_name_of(^^NamingTest::PlayerState::m_m_twice) == "m_twice");
static_assert(mf::property_name_of(^^NamingTest::PlayerState::healthPoints) == "HP");
static_assert(mf::property_name_of(^^naming_test::player::m_health) == "health");
static_assert(naming_test::has_no_type_name(^^marked_namespace::item));

TEST(naming, property_name_is_available_at_runtime)
{
	EXPECT_EQ(mf::property_name_of(^^NamingTest::PlayerState::m_currentLevel), "currentLevel");
}

static_assert(mf::type_name_v<naming_test::color> == "naming_test.color");
static_assert(mf::type_name_v<naming_test::plain_color> == "naming_test.plain_color");
static_assert(mf::type_name_v<naming_test::shade> == "custom.shade");
static_assert(mf::type_name_v<naming_test::variant> == "naming_test.variant");
static_assert(mf::type_name_v<naming_test::named_by_typedef> == "naming_test.named_by_typedef");
static_assert(mf::type_name_v<const volatile naming_test::player> == "naming_test.player");

static_assert(naming_test::has_no_type_name(^^naming_test::box));
static_assert(naming_test::has_no_type_name(^^naming_test::box_alias<int>));
static_assert(naming_test::has_no_type_name(^^naming_test::marked_alias));
static_assert(naming_test::has_no_type_name(^^decltype(naming_test::unnamed_object)));
static_assert(naming_test::has_no_type_name(^^decltype(naming_test::unnamed_enum_object)));
static_assert(naming_test::has_no_type_name(^^decltype(naming_test::lambda)));
static_assert(naming_test::has_no_type_name(naming_test::local_type()));
static_assert(naming_test::has_no_type_name(^^naming_test::player&));
static_assert(naming_test::has_no_type_name(^^naming_test::player[2]));
static_assert(naming_test::has_no_type_name(^^naming_test::function));
static_assert(naming_test::has_no_type_name(^^naming_test::variable));
static_assert(naming_test::has_no_type_name(^^naming_test::color::red));
static_assert(naming_test::has_no_type_name(^^naming_test::leading_dot));
static_assert(naming_test::has_no_type_name(^^naming_test::trailing_dot));
static_assert(naming_test::has_no_type_name(^^naming_test::empty_part));
static_assert(naming_test::has_no_type_name(^^naming_test::dot_prefix::inner));

static_assert(mf::supports_type_name(^^naming_test::player));
static_assert(mf::supports_type_name(^^naming_test::player_alias));
static_assert(mf::supports_type_name(^^const naming_test::player));
static_assert(mf::supports_type_name(^^naming_test::player::inventory));
static_assert(mf::supports_type_name(^^naming_test::color));
static_assert(mf::supports_type_name(^^naming_test::variant));
static_assert(mf::supports_type_name(^^naming_test::named_twice));
static_assert(!mf::supports_type_name(^^naming_test::box<int>));
static_assert(!mf::supports_type_name(^^naming_test::box<int>::node));
static_assert(!mf::supports_type_name(^^naming_test::box));
static_assert(!mf::supports_type_name(^^naming_test::only_declared));
static_assert(!mf::supports_type_name(^^decltype(naming_test::unnamed_object)));
static_assert(!mf::supports_type_name(^^decltype(naming_test::lambda)));
static_assert(!mf::supports_type_name(naming_test::local_type()));
static_assert(!mf::supports_type_name(^^int));
static_assert(!mf::supports_type_name(^^naming_test::player*));
static_assert(!mf::supports_type_name(^^naming_test));
static_assert(!mf::supports_type_name(^^naming_test::function));

static_assert(naming_test::has_no_property_name(^^naming_test::with_members::shared));
static_assert(naming_test::has_no_property_name(^^naming_test::with_members::method));
static_assert(naming_test::has_no_property_name(std::meta::nonstatic_data_members_of(^^naming_test::with_members, std::meta::access_context::unchecked())[1]));
static_assert(mf::property_name_of(^^naming_test::with_members::in_union) == "in_union");
