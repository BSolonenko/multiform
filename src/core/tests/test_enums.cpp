#include <multiform/core/enums.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <meta>
#include <string_view>
#include <vector>

namespace mf = multiform;

namespace enums_test
{
	enum class mode
	{
		idle,
		running,
	};

	enum plain_color
	{
		red,
		green = 5,
	};

	enum class empty {};
}

static_assert(mf::enums::to_string(enums_test::mode::idle) == "idle");
static_assert(mf::enums::to_string(enums_test::mode::running) == "running");
static_assert(mf::enums::to_string(enums_test::green) == "green");
static_assert(!mf::enums::to_string(static_cast<enums_test::mode>(42)).has_value());
static_assert(!mf::enums::to_string(static_cast<enums_test::empty>(0)).has_value());

static_assert(mf::enums::from_string<enums_test::mode>("idle") == enums_test::mode::idle);
static_assert(mf::enums::from_string<enums_test::plain_color>("green") == enums_test::green);
static_assert(!mf::enums::from_string<enums_test::mode>("missing"));
static_assert(mf::enums::from_string<enums_test::mode>("missing").error() == mf::enums::error::unknown_name);
static_assert(mf::enums::to_string(static_cast<enums_test::mode>(42)).error() == mf::enums::error::unknown_value);
static_assert(mf::enums::from_string<enums_test::mode>("running").and_then([](enums_test::mode value) { return mf::enums::to_string(value); }) == "running");
static_assert(mf::enums::from_string<enums_test::mode>("missing").and_then([](enums_test::mode value) { return mf::enums::to_string(value); }).error() == mf::enums::error::unknown_name);
static_assert(mf::enums::to_string(static_cast<enums_test::mode>(42)).value_or("?") == "?");
static_assert(!mf::enums::from_string<enums_test::mode>("Idle"));
static_assert(!mf::enums::from_string<enums_test::empty>("idle"));

namespace enums_rename_test
{
	enum class quality
	{
		low_quality,
		HighQuality,
		ultra [[=mf::rename("max")]],
	};
}

static_assert(mf::enums::to_string(enums_rename_test::quality::low_quality) == "low_quality");
static_assert(mf::enums::to_string(enums_rename_test::quality::HighQuality) == "HighQuality");
static_assert(mf::enums::to_string(enums_rename_test::quality::ultra) == "max");
static_assert(mf::enums::from_string<enums_rename_test::quality>("max") == enums_rename_test::quality::ultra);
static_assert(!mf::enums::from_string<enums_rename_test::quality>("ultra"));

static_assert(mf::enums::contains(enums_test::mode::idle));
static_assert(mf::enums::contains(enums_test::green));
static_assert(mf::enums::contains<enums_test::plain_color>(5));
static_assert(!mf::enums::contains<enums_test::plain_color>(1));
static_assert(!mf::enums::contains<enums_test::mode>(42));
static_assert(mf::enums::contains<enums_test::mode>(1));
static_assert(!mf::enums::contains<enums_test::empty>(0));

namespace enums_test
{
	enum class small : std::uint8_t
	{
		zero,
		top = 255,
	};

	enum class wide : unsigned
	{
		largest = 4294967295u,
	};

	enum class signed_one
	{
		minus = -1,
	};

	enum class letter : char
	{
		a = 'a',
	};

	enum class marked_enumerator
	{
		idle [[=mf::property]],
	};

	consteval bool is_enumerator_name_rejected(std::meta::info entity)
	{
		try
		{
			mf::enums::enumerator_name_of(entity);
			return false;
		}
		catch (const std::meta::exception&)
		{
			return true;
		}
	}
}

static_assert(mf::enums::contains<enums_test::small>(enums_test::small::top));
static_assert(mf::enums::values<const enums_test::small>[1] == enums_test::small::top);
static_assert(mf::enums::count<const enums_test::small> == 2);
static_assert(mf::enums::contains<enums_test::small>(255));
static_assert(!mf::enums::contains<enums_test::small>(256));
static_assert(!mf::enums::contains<enums_test::small>(-1));
static_assert(mf::enums::contains<enums_test::wide>(4294967295u));
static_assert(!mf::enums::contains<enums_test::wide>(-1));
static_assert(mf::enums::contains<enums_test::signed_one>(-1));
static_assert(!mf::enums::contains<enums_test::signed_one>(4294967295u));
static_assert(mf::enums::contains<enums_test::letter>(97));
static_assert(mf::enums::contains<enums_test::letter>('a'));

static_assert(!enums_test::is_enumerator_name_rejected(^^enums_test::mode::idle));
static_assert(enums_test::is_enumerator_name_rejected(^^enums_test::marked_enumerator::idle));
static_assert(enums_test::is_enumerator_name_rejected(^^enums_test::mode));

static_assert(mf::enums::count<enums_test::mode> == 2);
static_assert(mf::enums::count<enums_test::empty> == 0);
static_assert(mf::enums::values<enums_test::mode>[0] == enums_test::mode::idle);
static_assert(mf::enums::values<enums_test::plain_color>[1] == enums_test::green);
static_assert(mf::enums::names<enums_test::mode>[1] == "running");

namespace enums_check_test
{
	struct not_an_enum {};

	enum class declared_only;

	enum class [[=mf::type_name("checks.named")]] named
	{
		one,
	};

	enum class [[=mf::rename("other")]] renamed_enum
	{
		one,
	};

	enum class [[=mf::property]] property_enum
	{
		one,
	};

	enum class [[=mf::properties]] properties_enum
	{
		one,
	};

	enum class renamed_twice
	{
		one [[=mf::rename("a"), =mf::rename("b")]],
	};

	enum class type_name_on_enumerator
	{
		one [[=mf::type_name("x")]],
	};

	enum class group_on_enumerator
	{
		one [[=mf::save]],
	};

	enum class same_name
	{
		first [[=mf::rename("second")]],
		second,
	};

	enum class swapped_names
	{
		first [[=mf::rename("second")]],
		second [[=mf::rename("first")]],
	};

	enum class same_value
	{
		first = 1,
		second = 1,
	};

	enum class flag : bool
	{
		no,
		yes,
	};

	enum class longest : long long
	{
		lowest = -9223372036854775807LL - 1,
	};

	enum class largest : unsigned long long
	{
		highest = 18446744073709551615ULL,
	};

	enum class compared
	{
		first,
		second,
	};

	constexpr bool operator==(compared, compared) noexcept { return true; }

	consteval bool is_rejected(std::meta::info type)
	{
		try
		{
			static_cast<void>(mf::enums::detail::count_enumerators(type));
			return false;
		}
		catch (const std::meta::exception& error)
		{
			return std::string_view(error.what()).starts_with("multiform: ");
		}
	}

	template <typename E>
	consteval bool are_values_rejected()
	{
		try
		{
			static_cast<void>(mf::enums::detail::check_unique_values<E>());
			return false;
		}
		catch (const std::meta::exception& error)
		{
			return std::string_view(error.what()).starts_with("multiform: ");
		}
	}

	template <typename E>
	consteval bool are_names_rejected()
	{
		try
		{
			static_cast<void>(mf::enums::detail::collect_names<E>());
			return false;
		}
		catch (const std::meta::exception& error)
		{
			return std::string_view(error.what()).starts_with("multiform: ");
		}
	}
}

static_assert(enums_check_test::is_rejected(^^int));
static_assert(enums_check_test::is_rejected(^^enums_check_test::not_an_enum));
static_assert(enums_check_test::is_rejected(^^enums_check_test::declared_only));
static_assert(!enums_check_test::is_rejected(^^enums_check_test::named));
static_assert(enums_check_test::is_rejected(^^enums_check_test::renamed_enum));
static_assert(enums_check_test::is_rejected(^^enums_check_test::property_enum));
static_assert(enums_check_test::is_rejected(^^enums_check_test::properties_enum));
static_assert(enums_check_test::is_rejected(^^enums_check_test::renamed_twice));
static_assert(enums_check_test::is_rejected(^^enums_check_test::type_name_on_enumerator));
static_assert(enums_check_test::is_rejected(^^enums_check_test::group_on_enumerator));
static_assert(enums_test::is_enumerator_name_rejected(^^enums_check_test::renamed_enum::one));

static_assert(!enums_check_test::is_rejected(^^enums_check_test::same_name));
static_assert(enums_check_test::are_names_rejected<enums_check_test::same_name>());
static_assert(!enums_check_test::are_names_rejected<enums_check_test::swapped_names>());
static_assert(!enums_check_test::are_names_rejected<enums_test::mode>());
static_assert(mf::enums::to_string(enums_check_test::swapped_names::first) == "second");

static_assert(mf::enums::count<enums_check_test::same_value> == 2);
static_assert(enums_check_test::are_values_rejected<enums_check_test::same_value>());
static_assert(!enums_check_test::are_values_rejected<enums_test::mode>());
static_assert(!enums_check_test::are_values_rejected<enums_test::empty>());
static_assert(mf::enums::contains(enums_check_test::same_value::second));
static_assert(mf::enums::from_string<enums_check_test::same_value>("second") == enums_check_test::same_value::second);

static_assert(mf::enums::contains<enums_check_test::flag>(1));
static_assert(!mf::enums::contains<enums_check_test::flag>(2));
static_assert(mf::enums::to_string(enums_check_test::flag::yes) == "yes");
static_assert(mf::enums::contains<enums_check_test::longest>(-9223372036854775807LL - 1));
static_assert(!mf::enums::contains<enums_check_test::longest>(9223372036854775808ULL));
static_assert(mf::enums::contains<enums_check_test::largest>(18446744073709551615ULL));
static_assert(!mf::enums::contains<enums_check_test::largest>(-1LL));

static_assert(mf::enums::names<const enums_test::mode>[0] == "idle");
static_assert(mf::enums::from_string<const enums_test::mode>("running") == enums_test::mode::running);

static_assert(!mf::enums::contains(static_cast<enums_check_test::compared>(42)));
static_assert(!mf::enums::to_string(static_cast<enums_check_test::compared>(42)).has_value());
static_assert(mf::enums::to_string(enums_check_test::compared::second) == "second");

TEST(enums, values_and_names_can_be_iterated)
{
	std::vector<std::string_view> seen;
	for (const enums_test::mode value : mf::enums::values<enums_test::mode>)
	{
		seen.push_back(mf::enums::to_string(value).value());
	}
	EXPECT_EQ(seen, (std::vector<std::string_view>{ "idle", "running" }));

	const auto& names = mf::enums::names<enums_test::plain_color>;
	EXPECT_EQ((std::vector<std::string_view>(names.begin(), names.end())), (std::vector<std::string_view>{ "red", "green" }));
}

TEST(enums, name_and_value_round_trip_at_runtime)
{
	const enums_test::mode value = enums_test::mode::running;
	const auto parsed = mf::enums::from_string<enums_test::mode>(mf::enums::to_string(value).value());
	ASSERT_TRUE(parsed.has_value());
	EXPECT_EQ(*parsed, value);
}

TEST(enums, unknown_value_has_no_name)
{
	EXPECT_FALSE(mf::enums::to_string(static_cast<enums_test::mode>(42)).has_value());
}

TEST(enums, contains_checks_a_value_read_as_a_number)
{
	const int stored = 1;
	const int broken = 7;
	EXPECT_TRUE(mf::enums::contains<enums_test::mode>(stored));
	EXPECT_FALSE(mf::enums::contains<enums_test::mode>(broken));
}
