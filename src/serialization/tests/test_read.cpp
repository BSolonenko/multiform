#include <multiform/serialization.h>

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

namespace sr = mf::serialization;

namespace read_test
{
	enum class team
	{
		red,
		blue [[=mf::rename("navy")]],
	};

	struct owner_write_t : mf::property_t {};
	inline constexpr owner_write_t owner_write;

	struct admin_write_t : mf::property_t {};
	inline constexpr admin_write_t admin_write;

	struct position
	{
		[[=mf::save]] double x = 1.5;
		[[=mf::save]] float y = -2;

		bool operator==(const position&) const = default;
	};

	struct entity
	{
		[[=mf::save]] std::uint32_t id = 7;

		bool operator==(const entity&) const = default;
	};

	struct player : entity
	{
		[[=mf::save]] std::string m_name = "Ada";
		[[=mf::save, =mf::rename("hp")]] int m_health = -100;
		[[=mf::save]] bool m_alive = true;
		[[=mf::save]] team m_team = team::blue;
		[[=mf::save]] std::int8_t m_small = -3;
		[[=mf::save]] std::uint64_t m_large = UINT64_MAX;
		[[=mf::save]] position m_place;
		[[=mf::config]] int m_volume = 5;
		int m_cache = 1;

		bool operator==(const player&) const = default;
	};

	struct address
	{
		[[=mf::save, =owner_write, =admin_write]] std::string city = "Kyiv";
		[[=mf::save, =admin_write]] bool verified = false;

		bool operator==(const address&) const = default;
	};

	struct account
	{
		[[=mf::save, =owner_write]] std::string email = "ada@example.com";
		[[=mf::save, =admin_write]] double balance = 10;
		[[=mf::save, =admin_write]] bool blocked = false;
		[[=mf::save, =owner_write, =admin_write]] address home;

		bool operator==(const account&) const = default;
	};

	enum class status
	{
		success = 0,
		ok = 0,
		failed = 1,
	};

	struct report
	{
		[[=mf::save]] status state = status::failed;
	};

	struct window_size
	{
		[[=mf::config]] int width = 10;
		[[=mf::config]] int height = 20;

		bool operator==(const window_size&) const = default;
	};

	struct settings
	{
		[[=mf::config]] int volume = 5;
		[[=mf::optional_config]] int brightness = 7;
		[[=mf::config]] window_size window;

		bool operator==(const settings&) const = default;
	};

	struct exact_position
	{
		[[=mf::required_save]] double x = 1.5;
		[[=mf::required_save]] double y = -2;
	};

	struct snapshot
	{
		[[=mf::required_save]] int version = 1;
		[[=mf::save]] int score = 3;
		[[=mf::save]] position place;
		[[=mf::required_save]] exact_position spawn;
		[[=mf::save, =mf::config]] int level = 4;
		[[=mf::required_save, =mf::config]] int seed = 9;

		bool operator==(const snapshot&) const = default;
	};

	struct [[=mf::properties]] pair
	{
		int first = 1;
		int second = 2;
	};

	struct fails_in_assignment
	{
		[[=mf::save]] std::string email = "old";
		[[=mf::save]] int level = 1;

		fails_in_assignment() = default;
		fails_in_assignment(const fails_in_assignment&) = default;
		fails_in_assignment& operator=(fails_in_assignment&& other)
		{
			email = std::move(other.email);
			throw std::runtime_error("the assignment failed");
		}
	};

	struct changes_more_in_assignment
	{
		[[=mf::save]] std::string email = "old";
		[[=mf::save]] int level = 1;
		double balance = 100;

		changes_more_in_assignment() = default;
		changes_more_in_assignment(const changes_more_in_assignment&) = default;
		changes_more_in_assignment& operator=(changes_more_in_assignment&& other) noexcept
		{
			email = std::move(other.email);
			balance = 0;
			return *this;
		}
	};

	struct forgets_in_copy
	{
		[[=mf::save]] std::string email = "old";
		[[=mf::save]] int level = 1;
		[[=mf::save]] position place;
		double balance = 100;

		forgets_in_copy() = default;
		forgets_in_copy(const forgets_in_copy& other) : email(other.email), level(0), place{ 0, 0 }, balance(0) {}
	};

	struct without_assignment
	{
		[[=mf::save]] std::string email = "old";
		[[=mf::save]] int level = 1;

		without_assignment() = default;
		without_assignment(const without_assignment&) = default;
		without_assignment& operator=(const without_assignment&) = delete;
		without_assignment& operator=(without_assignment&&) = delete;
	};

	struct numbers
	{
		[[=mf::save]] std::int8_t tiny = 0;
		[[=mf::save]] std::uint8_t byte = 0;
		[[=mf::save]] std::int64_t wide = 0;
		[[=mf::save]] std::uint64_t huge = 0;
		[[=mf::save]] float narrow = 0;
		[[=mf::save]] double real = 0;

		bool operator==(const numbers&) const = default;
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

	sr::value numbers_with(std::string_view name, sr::value content)
	{
		return record_of({ { std::string(name), std::move(content) } });
	}

	sr::read_failure failure_of(const sr::value& tree)
	{
		numbers target;
		const auto done = sr::update_from_value(target, tree);
		EXPECT_FALSE(done.has_value());
		EXPECT_EQ(target, numbers{});
		return done.has_value() ? sr::read_failure{} : done.error();
	}

	numbers changed_by(const sr::value& tree)
	{
		numbers target;
		EXPECT_TRUE(sr::update_from_value(target, tree).has_value());
		return target;
	}
}

template <typename T>
concept read_as_integer = requires(const sr::value& given) { sr::detail::integer_from<T>(given); };

static_assert(read_as_integer<int>);
static_assert(read_as_integer<std::int8_t>);
static_assert(read_as_integer<std::uint64_t>);
static_assert(!read_as_integer<bool>);
static_assert(!read_as_integer<char>);
static_assert(!read_as_integer<char8_t>);
static_assert(!read_as_integer<double>);
static_assert(!read_as_integer<read_test::team>);
static_assert(!read_as_integer<std::string>);
static_assert(!read_as_integer<const int>);

template <typename T>
concept read_into_it = requires(T& target, const sr::value& tree) { sr::detail::read_into<true, mf::property_t>(target, tree); };

static_assert(read_into_it<read_test::position>);
static_assert(!read_into_it<const read_test::position>);
static_assert(!read_into_it<int>);
static_assert(!read_into_it<read_test::team>);

TEST(read, what_was_written_is_read_back)
{
	read_test::player player;
	player.id = 9;
	player.m_name = "Grace";
	player.m_health = 42;
	player.m_alive = false;
	player.m_team = read_test::team::red;
	player.m_small = 127;
	player.m_large = 3;
	player.m_place = { 0.1, 0.25f };

	const auto tree = sr::to_value(player);
	ASSERT_TRUE(tree.has_value());
	const auto read = sr::from_value<read_test::player>(*tree);
	ASSERT_TRUE(read.has_value());
	EXPECT_EQ(*read, player);
}

TEST(read, a_property_that_is_not_selected_keeps_its_default)
{
	read_test::player player;
	player.m_volume = 9;
	player.m_cache = 9;
	const sr::value tree = sr::to_value(player).value();
	const auto read = sr::from_value<read_test::player>(tree);
	ASSERT_TRUE(read.has_value());
	EXPECT_EQ(read->m_volume, 5);
	EXPECT_EQ(read->m_cache, 1);
}

TEST(read, the_entries_can_come_in_any_order)
{
	const auto read = sr::from_value<read_test::position>(read_test::record_of({ { "y", 4.5 }, { "x", 3.0 } }));
	ASSERT_TRUE(read.has_value());
	EXPECT_EQ(*read, (read_test::position{ 3.0, 4.5f }));
}

TEST(read, a_value_that_is_not_a_record_is_an_error_at_the_place_itself)
{
	EXPECT_EQ(sr::from_value<read_test::position>(sr::value(5)).error(), (sr::read_failure{ sr::read_error::another_kind, {} }));
	EXPECT_EQ(sr::from_value<read_test::position>(sr::value()).error(), (sr::read_failure{ sr::read_error::another_kind, {} }));
	EXPECT_EQ(sr::from_value<read_test::position>(sr::value(sr::value::array{})).error(), (sr::read_failure{ sr::read_error::another_kind, {} }));
}

TEST(read, a_configuration_needs_every_property_unless_one_is_marked_optional)
{
	const sr::value window = read_test::record_of({ { "width", 1 }, { "height", 2 } });

	const auto full = sr::from_value<read_test::settings, mf::config_t>(read_test::record_of({ { "volume", 1 }, { "brightness", 2 }, { "window", window } }));
	ASSERT_TRUE(full.has_value());
	EXPECT_EQ(*full, (read_test::settings{ 1, 2, { 1, 2 } }));

	const auto without_optional = sr::from_value<read_test::settings, mf::config_t>(read_test::record_of({ { "volume", 1 }, { "window", window } }));
	ASSERT_TRUE(without_optional.has_value());
	EXPECT_EQ(without_optional->brightness, 7);

	const auto without_required = sr::from_value<read_test::settings, mf::config_t>(read_test::record_of({ { "brightness", 2 }, { "window", window } }));
	ASSERT_FALSE(without_required.has_value());
	EXPECT_EQ(without_required.error(), (sr::read_failure{ sr::read_error::missing_entry, { "volume" } }));

	const auto without_object = sr::from_value<read_test::settings, mf::config_t>(read_test::record_of({ { "volume", 1 } }));
	ASSERT_FALSE(without_object.has_value());
	EXPECT_EQ(without_object.error(), (sr::read_failure{ sr::read_error::missing_entry, { "window" } }));
}

TEST(read, a_save_may_lack_a_property_unless_one_is_marked_required)
{
	const sr::value spawn = read_test::record_of({ { "x", 0.0 }, { "y", 0.0 } });

	const auto old_save = sr::from_value<read_test::snapshot>(read_test::record_of({ { "version", 2 }, { "spawn", spawn }, { "seed", 5 } }));
	ASSERT_TRUE(old_save.has_value());
	EXPECT_EQ(old_save->version, 2);
	EXPECT_EQ(old_save->score, 3);
	EXPECT_EQ(old_save->place, read_test::position{});
	EXPECT_EQ(old_save->level, 4);
	EXPECT_EQ(old_save->seed, 5);

	const auto without_version = sr::from_value<read_test::snapshot>(read_test::record_of({ { "score", 8 }, { "spawn", spawn }, { "seed", 5 } }));
	ASSERT_FALSE(without_version.has_value());
	EXPECT_EQ(without_version.error(), (sr::read_failure{ sr::read_error::missing_entry, { "version" } }));

	const auto empty_place = sr::from_value<read_test::position>(read_test::record_of({}));
	ASSERT_TRUE(empty_place.has_value());
	EXPECT_EQ(*empty_place, read_test::position{});
}

TEST(read, an_object_inside_follows_the_same_rule)
{
	const sr::value half_spawn = read_test::record_of({ { "x", 0.0 } });
	const auto broken = sr::from_value<read_test::snapshot>(read_test::record_of({ { "version", 2 }, { "spawn", half_spawn }, { "seed", 5 } }));
	ASSERT_FALSE(broken.has_value());
	EXPECT_EQ(broken.error(), (sr::read_failure{ sr::read_error::missing_entry, { "spawn", "y" } }));

	const sr::value spawn = read_test::record_of({ { "x", 0.0 }, { "y", 0.0 } });
	const sr::value half_place = read_test::record_of({ { "y", 6.0 } });
	const auto partial = sr::from_value<read_test::snapshot>(read_test::record_of({ { "version", 2 }, { "spawn", spawn }, { "seed", 5 }, { "place", half_place } }));
	ASSERT_TRUE(partial.has_value());
	EXPECT_EQ(partial->place, (read_test::position{ 1.5, 6.0f }));
}

TEST(read, the_group_named_by_the_filter_says_whether_a_property_is_required)
{
	const sr::value spawn = read_test::record_of({ { "x", 0.0 }, { "y", 0.0 } });
	const auto as_save = sr::from_value<read_test::snapshot, mf::save_t>(read_test::record_of({ { "version", 2 }, { "spawn", spawn }, { "seed", 5 } }));
	ASSERT_TRUE(as_save.has_value());
	EXPECT_EQ(as_save->level, 4);

	const auto as_config = sr::from_value<read_test::snapshot, mf::config_t>(read_test::record_of({ { "seed", 5 } }));
	ASSERT_FALSE(as_config.has_value());
	EXPECT_EQ(as_config.error(), (sr::read_failure{ sr::read_error::missing_entry, { "level" } }));

	const auto as_full_config = sr::from_value<read_test::snapshot, mf::config_t>(read_test::record_of({ { "seed", 5 }, { "level", 6 } }));
	ASSERT_TRUE(as_full_config.has_value());
	EXPECT_EQ(as_full_config->level, 6);
}

TEST(read, a_property_of_a_class_marked_as_a_whole_is_required)
{
	const auto both = sr::from_value<read_test::pair, mf::property_t>(read_test::record_of({ { "first", 5 }, { "second", 6 } }));
	EXPECT_TRUE(both.has_value());
	const auto one = sr::from_value<read_test::pair, mf::property_t>(read_test::record_of({ { "first", 5 } }));
	EXPECT_EQ(one.error(), (sr::read_failure{ sr::read_error::missing_entry, { "second" } }));
}

TEST(read, an_update_never_needs_a_property)
{
	read_test::settings settings;
	ASSERT_TRUE(sr::update_from_value<mf::config_t>(settings, read_test::record_of({ { "brightness", 1 } })).has_value());
	EXPECT_EQ(settings, (read_test::settings{ 5, 1, { 10, 20 } }));
	ASSERT_TRUE(sr::update_from_value<mf::config_t>(settings, read_test::record_of({})).has_value());

	read_test::snapshot snapshot;
	ASSERT_TRUE(sr::update_from_value<mf::config_t>(snapshot, read_test::record_of({ { "level", 8 } })).has_value());
	EXPECT_EQ(snapshot.level, 8);
}

TEST(read, an_entry_that_is_not_a_selected_property_is_an_error)
{
	const auto extra = sr::from_value<read_test::position>(read_test::record_of({ { "x", 3.0 }, { "y", 4.0 }, { "z", 5.0 } }));
	EXPECT_EQ(extra.error(), (sr::read_failure{ sr::read_error::unknown_entry, { "z" } }));

	const sr::value saved = sr::to_value(read_test::player{}).value();
	const auto as_config = sr::from_value<read_test::player, mf::config_t>(saved);
	EXPECT_EQ(as_config.error(), (sr::read_failure{ sr::read_error::unknown_entry, { "id" } }));
}

TEST(read, an_entry_is_named_by_the_name_of_the_property_not_of_the_field)
{
	read_test::player player;
	EXPECT_TRUE(sr::update_from_value(player, read_test::record_of({ { "hp", 1 } })).has_value());
	EXPECT_EQ(player.m_health, 1);
	EXPECT_EQ(sr::update_from_value(player, read_test::record_of({ { "health", 2 } })).error(), (sr::read_failure{ sr::read_error::unknown_entry, { "health" } }));
	EXPECT_EQ(sr::update_from_value(player, read_test::record_of({ { "m_health", 2 } })).error(), (sr::read_failure{ sr::read_error::unknown_entry, { "m_health" } }));
	EXPECT_EQ(sr::update_from_value(player, read_test::record_of({ { "cache", 2 } })).error(), (sr::read_failure{ sr::read_error::unknown_entry, { "cache" } }));
	EXPECT_EQ(player.m_health, 1);
}

TEST(read, a_value_of_another_kind_is_not_converted)
{
	using read_test::failure_of;
	using read_test::numbers_with;
	const sr::read_error another = sr::read_error::another_kind;

	EXPECT_EQ(failure_of(numbers_with("wide", 3.0)), (sr::read_failure{ another, { "wide" } }));
	EXPECT_EQ(failure_of(numbers_with("wide", "3")), (sr::read_failure{ another, { "wide" } }));
	EXPECT_EQ(failure_of(numbers_with("wide", true)), (sr::read_failure{ another, { "wide" } }));
	EXPECT_EQ(failure_of(numbers_with("wide", sr::value())), (sr::read_failure{ another, { "wide" } }));
	EXPECT_EQ(failure_of(numbers_with("real", "1.5")), (sr::read_failure{ another, { "real" } }));
	EXPECT_EQ(failure_of(numbers_with("real", false)), (sr::read_failure{ another, { "real" } }));

	read_test::player player;
	EXPECT_EQ(sr::update_from_value(player, read_test::record_of({ { "alive", 1 } })).error(), (sr::read_failure{ another, { "alive" } }));
	EXPECT_EQ(sr::update_from_value(player, read_test::record_of({ { "alive", "true" } })).error(), (sr::read_failure{ another, { "alive" } }));
	EXPECT_EQ(sr::update_from_value(player, read_test::record_of({ { "name", 5 } })).error(), (sr::read_failure{ another, { "name" } }));
	EXPECT_EQ(sr::update_from_value(player, read_test::record_of({ { "team", 1 } })).error(), (sr::read_failure{ another, { "team" } }));
	EXPECT_EQ(sr::update_from_value(player, read_test::record_of({ { "place", 1 } })).error(), (sr::read_failure{ another, { "place" } }));
	EXPECT_EQ(player, read_test::player{});
}

TEST(read, an_integer_is_taken_when_it_fits)
{
	using read_test::changed_by;
	using read_test::failure_of;
	using read_test::numbers_with;
	const sr::read_error range = sr::read_error::out_of_range;

	EXPECT_EQ(changed_by(numbers_with("tiny", -128)).tiny, -128);
	EXPECT_EQ(changed_by(numbers_with("tiny", 127u)).tiny, 127);
	EXPECT_EQ(failure_of(numbers_with("tiny", 128)), (sr::read_failure{ range, { "tiny" } }));
	EXPECT_EQ(failure_of(numbers_with("tiny", -129)), (sr::read_failure{ range, { "tiny" } }));

	EXPECT_EQ(changed_by(numbers_with("byte", 255)).byte, 255);
	EXPECT_EQ(changed_by(numbers_with("byte", 0u)).byte, 0);
	EXPECT_EQ(failure_of(numbers_with("byte", -1)), (sr::read_failure{ range, { "byte" } }));
	EXPECT_EQ(failure_of(numbers_with("byte", 256u)), (sr::read_failure{ range, { "byte" } }));

	EXPECT_EQ(changed_by(numbers_with("wide", INT64_MIN)).wide, INT64_MIN);
	EXPECT_EQ(changed_by(numbers_with("wide", static_cast<std::uint64_t>(INT64_MAX))).wide, INT64_MAX);
	EXPECT_EQ(failure_of(numbers_with("wide", UINT64_MAX)), (sr::read_failure{ range, { "wide" } }));

	EXPECT_EQ(changed_by(numbers_with("huge", UINT64_MAX)).huge, UINT64_MAX);
	EXPECT_EQ(changed_by(numbers_with("huge", 5)).huge, 5u);
	EXPECT_EQ(failure_of(numbers_with("huge", -1)), (sr::read_failure{ range, { "huge" } }));
}

TEST(read, a_real_takes_an_integer_only_when_nothing_is_lost)
{
	using read_test::changed_by;
	using read_test::failure_of;
	using read_test::numbers_with;
	const sr::read_error lost = sr::read_error::loses_precision;
	const std::int64_t exact = std::int64_t{ 1 } << 53;

	EXPECT_EQ(changed_by(numbers_with("real", 5)).real, 5.0);
	EXPECT_EQ(changed_by(numbers_with("real", 5u)).real, 5.0);
	EXPECT_EQ(changed_by(numbers_with("real", exact)).real, 9007199254740992.0);
	EXPECT_EQ(changed_by(numbers_with("real", -exact)).real, -9007199254740992.0);
	EXPECT_EQ(failure_of(numbers_with("real", exact + 1)), (sr::read_failure{ lost, { "real" } }));
	EXPECT_EQ(failure_of(numbers_with("real", -exact - 1)), (sr::read_failure{ lost, { "real" } }));
	EXPECT_EQ(failure_of(numbers_with("real", INT64_MIN)), (sr::read_failure{ lost, { "real" } }));
	EXPECT_EQ(failure_of(numbers_with("real", UINT64_MAX)), (sr::read_failure{ lost, { "real" } }));
}

TEST(read, a_float_takes_a_real_only_when_nothing_is_lost)
{
	using read_test::changed_by;
	using read_test::failure_of;
	using read_test::numbers_with;
	const double endless = std::numeric_limits<double>::infinity();

	EXPECT_EQ(changed_by(numbers_with("narrow", 0.25)).narrow, 0.25f);
	EXPECT_EQ(changed_by(numbers_with("narrow", 0.1f)).narrow, 0.1f);
	EXPECT_EQ(changed_by(numbers_with("narrow", 16777216)).narrow, 16777216.0f);
	EXPECT_EQ(changed_by(numbers_with("narrow", static_cast<double>(std::numeric_limits<float>::max()))).narrow, std::numeric_limits<float>::max());
	EXPECT_EQ(failure_of(numbers_with("narrow", 0.1)), (sr::read_failure{ sr::read_error::loses_precision, { "narrow" } }));
	EXPECT_EQ(failure_of(numbers_with("narrow", 16777217)), (sr::read_failure{ sr::read_error::loses_precision, { "narrow" } }));
	EXPECT_EQ(failure_of(numbers_with("narrow", 1e39)), (sr::read_failure{ sr::read_error::out_of_range, { "narrow" } }));
	EXPECT_EQ(failure_of(numbers_with("narrow", -1e39)), (sr::read_failure{ sr::read_error::out_of_range, { "narrow" } }));

	EXPECT_EQ(changed_by(numbers_with("narrow", endless)).narrow, std::numeric_limits<float>::infinity());
	EXPECT_EQ(changed_by(numbers_with("narrow", -endless)).narrow, -std::numeric_limits<float>::infinity());
	EXPECT_TRUE(std::isnan(changed_by(numbers_with("narrow", std::numeric_limits<double>::quiet_NaN())).narrow));
	EXPECT_TRUE(std::isnan(changed_by(numbers_with("real", std::numeric_limits<double>::quiet_NaN())).real));
	EXPECT_EQ(changed_by(numbers_with("real", endless)).real, endless);
}

TEST(read, an_enum_is_read_by_the_name_of_its_enumerator)
{
	read_test::player player;
	EXPECT_TRUE(sr::update_from_value(player, read_test::record_of({ { "team", "red" } })).has_value());
	EXPECT_EQ(player.m_team, read_test::team::red);
	EXPECT_TRUE(sr::update_from_value(player, read_test::record_of({ { "team", "navy" } })).has_value());
	EXPECT_EQ(player.m_team, read_test::team::blue);
	EXPECT_EQ(sr::update_from_value(player, read_test::record_of({ { "team", "blue" } })).error(), (sr::read_failure{ sr::read_error::unknown_enumerator, { "team" } }));
	EXPECT_EQ(sr::update_from_value(player, read_test::record_of({ { "team", "" } })).error(), (sr::read_failure{ sr::read_error::unknown_enumerator, { "team" } }));
	EXPECT_EQ(player.m_team, read_test::team::blue);
}

TEST(read, two_names_of_one_value_are_both_read)
{
	read_test::report report;
	ASSERT_TRUE(sr::update_from_value(report, read_test::record_of({ { "state", "ok" } })).has_value());
	EXPECT_EQ(report.state, read_test::status::success);
	ASSERT_TRUE(sr::update_from_value(report, read_test::record_of({ { "state", "failed" } })).has_value());
	ASSERT_TRUE(sr::update_from_value(report, read_test::record_of({ { "state", "success" } })).has_value());
	EXPECT_EQ(report.state, read_test::status::ok);
}

TEST(read, an_error_inside_gives_the_path_from_the_outer_object)
{
	read_test::player player;
	const sr::value inside = read_test::record_of({ { "place", read_test::record_of({ { "y", "high" } }) } });
	EXPECT_EQ(sr::update_from_value(player, inside).error(), (sr::read_failure{ sr::read_error::another_kind, { "place", "y" } }));

	const sr::value extra = read_test::record_of({ { "place", read_test::record_of({ { "z", 1.0 } }) } });
	EXPECT_EQ(sr::update_from_value(player, extra).error(), (sr::read_failure{ sr::read_error::unknown_entry, { "place", "z" } }));

}

TEST(read, updating_changes_only_the_entries_that_are_given)
{
	read_test::player player;
	const sr::value change = read_test::record_of({ { "hp", 55 }, { "place", read_test::record_of({ { "y", 8.0 } }) } });
	ASSERT_TRUE(sr::update_from_value(player, change).has_value());

	read_test::player expected;
	expected.m_health = 55;
	expected.m_place.y = 8.0f;
	EXPECT_EQ(player, expected);

	ASSERT_TRUE(sr::update_from_value(player, read_test::record_of({})).has_value());
	EXPECT_EQ(player, expected);
}

TEST(read, an_update_with_an_error_changes_nothing)
{
	read_test::player player;
	const sr::value change = read_test::record_of({
		{ "name", "Grace" },
		{ "hp", 55 },
		{ "place", read_test::record_of({ { "x", 9.0 }, { "y", "high" } }) },
		{ "team", "red" },
	});
	const auto done = sr::update_from_value(player, change);
	ASSERT_FALSE(done.has_value());
	EXPECT_EQ(done.error(), (sr::read_failure{ sr::read_error::another_kind, { "place", "y" } }));
	EXPECT_EQ(player, read_test::player{});
}

TEST(read, an_update_does_not_use_the_assignment_of_the_type)
{
	const sr::value change = read_test::record_of({ { "email", "new" } });

	read_test::fails_in_assignment failing;
	ASSERT_TRUE(sr::update_from_value(failing, change).has_value());
	EXPECT_EQ(failing.email, "new");
	EXPECT_EQ(failing.level, 1);

	read_test::changes_more_in_assignment greedy;
	ASSERT_TRUE(sr::update_from_value(greedy, change).has_value());
	EXPECT_EQ(greedy.email, "new");
	EXPECT_EQ(greedy.balance, 100);

	read_test::without_assignment fixed;
	ASSERT_TRUE(sr::update_from_value(fixed, change).has_value());
	EXPECT_EQ(fixed.email, "new");
}

TEST(read, an_update_touches_only_the_properties_that_the_record_names)
{
	read_test::forgets_in_copy target;
	target.level = 7;
	target.place = { 3.0, 4.0f };
	const sr::value change = read_test::record_of({ { "email", "new" }, { "place", read_test::record_of({ { "y", 9.0 } }) } });
	ASSERT_TRUE(sr::update_from_value(target, change).has_value());
	EXPECT_EQ(target.email, "new");
	EXPECT_EQ(target.level, 7);
	EXPECT_EQ(target.place, (read_test::position{ 3.0, 9.0f }));
	EXPECT_EQ(target.balance, 100);

	const sr::value wrong = read_test::record_of({ { "email", "newer" }, { "level", "high" } });
	EXPECT_FALSE(sr::update_from_value(target, wrong).has_value());
	EXPECT_EQ(target.email, "new");
	EXPECT_EQ(target.level, 7);
}

TEST(read, the_filter_of_reading_decides_what_may_be_changed)
{
	read_test::account account;
	const sr::value from_owner = read_test::record_of({ { "email", "grace@example.com" }, { "home", read_test::record_of({ { "city", "Lviv" } }) } });
	ASSERT_TRUE(sr::update_from_value<read_test::owner_write_t>(account, from_owner).has_value());
	EXPECT_EQ(account.email, "grace@example.com");
	EXPECT_EQ(account.home.city, "Lviv");

	const sr::value verifies_itself = read_test::record_of({ { "home", read_test::record_of({ { "verified", true } }) } });
	EXPECT_EQ(sr::update_from_value<read_test::owner_write_t>(account, verifies_itself).error(), (sr::read_failure{ sr::read_error::unknown_entry, { "home", "verified" } }));
	EXPECT_FALSE(account.home.verified);
	ASSERT_TRUE(sr::update_from_value<read_test::admin_write_t>(account, verifies_itself).has_value());
	EXPECT_TRUE(account.home.verified);

	const read_test::account before = account;
	const sr::value greedy = read_test::record_of({ { "email", "eve@example.com" }, { "balance", 1000000.0 } });
	const auto refused = sr::update_from_value<read_test::owner_write_t>(account, greedy);
	ASSERT_FALSE(refused.has_value());
	EXPECT_EQ(refused.error(), (sr::read_failure{ sr::read_error::unknown_entry, { "balance" } }));
	EXPECT_EQ(account, before);

	ASSERT_TRUE(sr::update_from_value<read_test::admin_write_t>(account, read_test::record_of({ { "balance", 25.5 }, { "blocked", true } })).has_value());
	EXPECT_EQ(account.balance, 25.5);
	EXPECT_TRUE(account.blocked);
	EXPECT_EQ(sr::update_from_value<read_test::admin_write_t>(account, read_test::record_of({ { "email", "x" } })).error(), (sr::read_failure{ sr::read_error::unknown_entry, { "email" } }));
}

TEST(read, the_result_chains)
{
	const read_test::position place{ 3.0, 4.0f };
	const auto x = sr::to_value(place)
		.transform_error([](const sr::write_failure&) { return sr::read_failure{}; })
		.and_then([](const sr::value& tree) { return sr::from_value<read_test::position>(tree); })
		.transform([](const read_test::position& read) { return read.x; });
	EXPECT_EQ(x, 3.0);
}
