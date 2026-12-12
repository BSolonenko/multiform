#include <multiform/serialization.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>

namespace sr = mf::serialization;

namespace write_test
{
	enum class team
	{
		red,
		blue [[=mf::rename("navy")]],
	};

	struct network_t : mf::property_t {};
	inline constexpr network_t network;

	struct entity
	{
		[[=mf::save]] std::uint32_t id = 7;
	};

	struct player : entity
	{
		[[=mf::save]] std::string m_name = "Ada";
		[[=mf::save, =mf::rename("hp")]] int m_health = -100;
		[[=mf::save]] float m_speed = 4.5f;
		[[=mf::save]] double m_weight = 70.25;
		[[=mf::save]] bool m_alive = true;
		[[=mf::save, =network]] team m_team = team::blue;
		[[=mf::save]] std::int8_t m_small = -3;
		[[=mf::save]] const std::uint64_t m_large = UINT64_MAX;
		[[=mf::save]] std::string_view m_title = "captain";
		[[=mf::config]] int m_volume = 5;
		[[=network]] std::uint16_t m_port = 8080;
		int m_cache = 1;
	};

	struct position
	{
		[[=mf::save, =network]] double x = 1.5;
		[[=mf::save, =network]] double y = -2;
	};

	struct weapon
	{
		[[=mf::save]] std::string m_title = "bow";
		[[=mf::save, =network]] team m_owner = team::red;
		[[=mf::save]] position m_offset;
	};

	struct soldier : entity
	{
		[[=mf::save, =network]] position m_place;
		[[=mf::save, =network, =mf::rename("gun")]] weapon m_weapon;
		[[=mf::save]] const position m_home{ 0, 0 };
		[[=mf::config]] int m_volume = 5;
	};

	struct dotted_inside
	{
		[[=mf::save, =mf::rename("b.c")]] team m_owner = static_cast<team>(9);
	};

	struct dotted_outside
	{
		[[=mf::save, =mf::rename("a")]] dotted_inside m_inside;
	};

	struct dotted_name
	{
		[[=mf::save, =mf::rename("c")]] team m_owner = static_cast<team>(9);
	};

	struct dotted_holder
	{
		[[=mf::save, =mf::rename("a.b")]] dotted_name m_inside;
	};

	sr::value record_of(std::initializer_list<sr::entry> entries)
	{
		sr::record result;
		for (const sr::entry& entry : entries)
		{
			EXPECT_TRUE(result.add(entry.name, entry.content).has_value());
		}
		return sr::value(std::move(result));
	}
}

namespace write_test
{
	struct with_data_t : mf::property_t
	{
		int number = 0;
	};

	struct of_two_groups_t : mf::save_t, mf::config_t {};
}

static_assert(sr::detail::property_group<mf::property_t>);
static_assert(sr::detail::property_group<mf::save_t>);
static_assert(sr::detail::property_group<mf::config_t>);
static_assert(sr::detail::property_group<write_test::network_t>);
static_assert(!sr::detail::property_group<mf::all_t>);
static_assert(!sr::detail::property_group<mf::only_t<mf::save_t>>);
static_assert(!sr::detail::property_group<mf::properties_t>);
static_assert(!sr::detail::property_group<mf::presence>);
static_assert(!sr::detail::property_group<int>);
static_assert(!sr::detail::property_group<write_test::with_data_t>);
static_assert(!sr::detail::property_group<write_test::of_two_groups_t>);

static_assert(sr::detail::written_as_record<write_test::position>);
static_assert(sr::detail::written_as_record<write_test::soldier>);
static_assert(!sr::detail::written_as_record<std::string>);
static_assert(!sr::detail::written_as_record<std::string_view>);
static_assert(!sr::detail::written_as_record<int>);
static_assert(!sr::detail::written_as_record<write_test::team>);
static_assert(!sr::detail::written_as_record<write_test::position*>);
static_assert(!sr::detail::written_as_record<write_test::network_t>);

TEST(write, the_saved_properties_are_written_with_their_names_and_kinds)
{
	const write_test::player player;
	const auto written = sr::to_value(player);
	ASSERT_TRUE(written.has_value());
	EXPECT_EQ(*written, write_test::record_of({
		{ "id", 7u },
		{ "name", "Ada" },
		{ "hp", -100 },
		{ "speed", 4.5 },
		{ "weight", 70.25 },
		{ "alive", true },
		{ "team", "navy" },
		{ "small", -3 },
		{ "large", UINT64_MAX },
		{ "title", "captain" },
	}));
}

TEST(write, another_filter_selects_other_properties)
{
	const write_test::player player;
	EXPECT_EQ(sr::to_value<mf::config_t>(player), write_test::record_of({ { "volume", 5 } }));
	EXPECT_EQ(sr::to_value<write_test::network_t>(player), write_test::record_of({ { "team", "navy" }, { "port", 8080u } }));
}

TEST(write, a_value_that_is_not_an_enumerator_is_an_error_with_the_name_of_the_property)
{
	write_test::player player;
	player.m_team = static_cast<write_test::team>(9);
	const auto written = sr::to_value(player);
	ASSERT_FALSE(written.has_value());
	EXPECT_EQ(written.error(), (sr::write_failure{ sr::write_error::unknown_enumerator, { "team" } }));
}

TEST(write, a_property_that_is_an_object_becomes_a_record_inside)
{
	const write_test::soldier soldier;
	EXPECT_EQ(sr::to_value(soldier), write_test::record_of({
		{ "id", 7u },
		{ "place", write_test::record_of({ { "x", 1.5 }, { "y", -2.0 } }) },
		{ "gun", write_test::record_of({
			{ "title", "bow" },
			{ "owner", "red" },
			{ "offset", write_test::record_of({ { "x", 1.5 }, { "y", -2.0 } }) },
		}) },
		{ "home", write_test::record_of({ { "x", 0.0 }, { "y", 0.0 } }) },
	}));
}

TEST(write, the_filter_is_applied_to_the_objects_inside_too)
{
	const write_test::soldier soldier;
	EXPECT_EQ(sr::to_value<write_test::network_t>(soldier), write_test::record_of({
		{ "place", write_test::record_of({ { "x", 1.5 }, { "y", -2.0 } }) },
		{ "gun", write_test::record_of({ { "owner", "red" } }) },
	}));
}

TEST(write, an_error_inside_gives_the_path_from_the_outer_object)
{
	write_test::soldier soldier;
	soldier.m_weapon.m_owner = static_cast<write_test::team>(9);
	const auto written = sr::to_value(soldier);
	ASSERT_FALSE(written.has_value());
	EXPECT_EQ(written.error(), (sr::write_failure{ sr::write_error::unknown_enumerator, { "gun", "owner" } }));
}

TEST(write, names_with_a_dot_give_different_paths)
{
	const auto first = sr::to_value(write_test::dotted_outside{});
	const auto second = sr::to_value(write_test::dotted_holder{});
	ASSERT_FALSE(first.has_value());
	ASSERT_FALSE(second.has_value());
	EXPECT_EQ(first.error().where, (sr::path{ "a", "b.c" }));
	EXPECT_EQ(second.error().where, (sr::path{ "a.b", "c" }));
	EXPECT_NE(first.error().where, second.error().where);
	EXPECT_EQ(sr::to_string(first.error().where), "a[\"b.c\"]");
	EXPECT_EQ(sr::to_string(second.error().where), "[\"a.b\"].c");
}

TEST(write, a_path_is_printed_for_a_person)
{
	EXPECT_EQ(sr::to_string(sr::path{}), "");
	EXPECT_EQ(sr::to_string(sr::path{ "antenna", "state" }), "antenna.state");
	EXPECT_EQ(sr::to_string(sr::path{ "items", std::size_t{ 2 }, "price" }), "items[2].price");
	EXPECT_EQ(sr::to_string(sr::path{ std::size_t{ 0 }, std::size_t{ 1 } }), "[0][1]");
	EXPECT_EQ(sr::to_string(sr::path{ "", "a\"b", "c[0]" }), "[\"\"][\"a\\\"b\"][\"c[0]\"]");
}

TEST(write, a_temporary_object_can_be_written)
{
	EXPECT_EQ(sr::to_value(write_test::entity{ 3 }), write_test::record_of({ { "id", 3u } }));
}

TEST(write, the_result_chains)
{
	const write_test::entity entity;
	const auto count = sr::to_value(entity).transform([](const sr::value& tree) { return tree.as_record()->size(); });
	EXPECT_EQ(count, 1u);
}
