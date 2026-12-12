#include <multiform/serialization.h>

#include <gtest/gtest.h>

#include <array>
#include <bitset>
#include <chrono>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <initializer_list>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace sr = mf::serialization;

namespace foreign
{
	struct vec3
	{
		float x = 0;
		float y = 0;
		float z = 0;

		friend bool operator==(const vec3&, const vec3&) = default;
	};
}

template <>
struct mf::serialization::format_of<foreign::vec3>
{
	static std::expected<value, write_failure> write(const foreign::vec3& source)
	{
		return to_value(std::array<float, 3>{ source.x, source.y, source.z });
	}

	static std::expected<foreign::vec3, read_failure> read(const value& tree)
	{
		return from_value<std::array<float, 3>>(tree).transform([](const std::array<float, 3>& parts) { return foreign::vec3{ parts[0], parts[1], parts[2] }; });
	}
};

namespace formats_test
{
	struct user_id_format;

	struct [[=sr::written_as<user_id_format>]] user_id
	{
		explicit user_id(std::uint64_t given) : number(given) {}

		std::uint64_t number;

		friend bool operator==(const user_id&, const user_id&) = default;
	};

	struct user_id_format
	{
		static std::expected<sr::value, sr::write_failure> write(const user_id& source)
		{
			return sr::to_value(source.number);
		}

		static std::expected<user_id, sr::read_failure> read(const sr::value& tree)
		{
			return sr::from_value<std::uint64_t>(tree).and_then([](std::uint64_t number) -> std::expected<user_id, sr::read_failure>
			{
				if (number == 0)
				{
					return std::unexpected(sr::read_failure{ sr::read_error::rejected, {} });
				}
				return user_id(number);
			});
		}
	};

	struct limits
	{
		[[=mf::save]] int low = 0;
		[[=mf::save]] int high = 0;

		friend bool operator==(const limits&, const limits&) = default;
	};

	struct range_format;

	struct [[=sr::written_as<range_format>]] range
	{
		[[=mf::save]] int low = 0;
		[[=mf::save]] int high = 10;
		[[=mf::save]] int step = 1;

		friend bool operator==(const range&, const range&) = default;
	};

	struct range_format
	{
		static std::expected<sr::value, sr::write_failure> write(const range& source)
		{
			return sr::to_value(limits{ source.low, source.high });
		}

		static std::expected<range, sr::read_failure> read(const sr::value& tree)
		{
			return sr::from_value<limits, mf::property_t>(tree).and_then([](const limits& given) -> std::expected<range, sr::read_failure>
			{
				if (given.low > given.high)
				{
					return std::unexpected(sr::read_failure{ sr::read_error::rejected, { "high" } });
				}
				return range{ given.low, given.high, 1 };
			});
		}
	};

	struct account
	{
		[[=mf::save]] std::optional<user_id> owner;
		[[=mf::save]] std::vector<user_id> friends;
		[[=mf::save]] foreign::vec3 place;
		[[=mf::save]] range allowed;

		friend bool operator==(const account&, const account&) = default;
	};

	struct standard
	{
		[[=mf::save]] std::chrono::seconds timeout{ 0 };
		[[=mf::save]] std::chrono::duration<double> delay{ 0 };
		[[=mf::save]] std::chrono::duration<std::int8_t> small{ 0 };
		[[=mf::save]] std::filesystem::path file;
		[[=mf::save]] std::complex<double> point;
		[[=mf::save]] std::bitset<5> flags;

		friend bool operator==(const standard&, const standard&) = default;
	};

	sr::value array_of(std::initializer_list<sr::value> elements)
	{
		return sr::value(sr::value::array(elements));
	}

	sr::value record_of(std::initializer_list<sr::entry> entries)
	{
		sr::record result;
		for (const sr::entry& entry : entries)
		{
			EXPECT_TRUE(result.add(entry.name, entry.content).has_value());
		}
		return sr::value(std::move(result));
	}

	template <typename T>
	sr::read_failure failure_of(const sr::value& tree)
	{
		const auto read = sr::from_value<T>(tree);
		EXPECT_FALSE(read.has_value());
		return read.has_value() ? sr::read_failure{} : read.error();
	}
}

static_assert(sr::detail::has_format<formats_test::user_id>);
static_assert(sr::detail::has_format<foreign::vec3>);
static_assert(sr::detail::has_format<std::chrono::seconds>);
static_assert(sr::detail::has_format<std::filesystem::path>);
static_assert(!sr::detail::has_format<int>);
static_assert(!sr::detail::has_format<formats_test::limits>);
static_assert(!sr::detail::has_format<std::vector<int>>);
static_assert(!sr::detail::has_format<std::chrono::duration<long double>>);

TEST(formats, a_value_that_is_not_an_object_is_written_and_read_alone)
{
	using formats_test::array_of;

	EXPECT_EQ(sr::to_value(5), sr::value(5));
	EXPECT_EQ(sr::to_value(std::string("text")), sr::value("text"));
	EXPECT_EQ(sr::to_value(std::vector<int>{ 1, 2 }), array_of({ 1, 2 }));
	EXPECT_EQ(sr::to_value(std::optional<int>()), sr::value());

	EXPECT_EQ(sr::from_value<int>(sr::value(5)), 5);
	EXPECT_EQ(sr::from_value<std::vector<std::string>>(array_of({ "a", "b" })), (std::vector<std::string>{ "a", "b" }));
	EXPECT_EQ(sr::from_value<int>(sr::value("five")).error(), (sr::read_failure{ sr::read_error::another_kind, {} }));
	EXPECT_EQ(sr::from_value<std::vector<int>>(array_of({ 1, 2.5 })).error(), (sr::read_failure{ sr::read_error::another_kind, { std::size_t{ 1 } } }));
}

TEST(formats, a_type_is_written_by_the_format_that_it_names)
{
	using formats_test::array_of;
	using formats_test::record_of;

	formats_test::account account;
	account.owner = formats_test::user_id(7);
	account.friends = { formats_test::user_id(8), formats_test::user_id(9) };
	account.place = { 1.5f, 2.5f, 3.5f };
	account.allowed = { 2, 4, 1 };

	const auto written = sr::to_value(account);
	ASSERT_TRUE(written.has_value());
	EXPECT_EQ(*written, record_of({
		{ "owner", 7u },
		{ "friends", array_of({ 8u, 9u }) },
		{ "place", array_of({ 1.5, 2.5, 3.5 }) },
		{ "allowed", record_of({ { "low", 2 }, { "high", 4 } }) },
	}));

	const auto read = sr::from_value<formats_test::account>(*written);
	ASSERT_TRUE(read.has_value());
	EXPECT_EQ(*read, account);

	EXPECT_EQ(sr::to_value(formats_test::user_id(7)), sr::value(7u));
	EXPECT_EQ(sr::from_value<formats_test::user_id>(sr::value(7)), formats_test::user_id(7));
}

TEST(formats, an_error_of_a_format_is_an_error_of_reading_at_its_place)
{
	using formats_test::account;
	using formats_test::array_of;
	using formats_test::failure_of;
	using formats_test::record_of;

	EXPECT_EQ(failure_of<account>(record_of({ { "owner", 0 } })), (sr::read_failure{ sr::read_error::rejected, { "owner" } }));
	EXPECT_EQ(failure_of<account>(record_of({ { "owner", "seven" } })), (sr::read_failure{ sr::read_error::another_kind, { "owner" } }));
	EXPECT_EQ(failure_of<account>(record_of({ { "friends", array_of({ 1, 0 }) } })), (sr::read_failure{ sr::read_error::rejected, { "friends", std::size_t{ 1 } } }));
	EXPECT_EQ(failure_of<account>(record_of({ { "place", array_of({ 1.5, 2.5 }) } })), (sr::read_failure{ sr::read_error::another_size, { "place" } }));
	EXPECT_EQ(failure_of<account>(record_of({ { "place", array_of({ 1.5, 2.5, "far" }) } })), (sr::read_failure{ sr::read_error::another_kind, { "place", std::size_t{ 2 } } }));
	EXPECT_EQ(failure_of<account>(record_of({ { "allowed", record_of({ { "low", 5 }, { "high", 1 } }) } })), (sr::read_failure{ sr::read_error::rejected, { "allowed", "high" } }));
	EXPECT_EQ(failure_of<account>(record_of({ { "allowed", record_of({ { "low", 1 }, { "high", 2 }, { "step", 1 } }) } })), (sr::read_failure{ sr::read_error::unknown_entry, { "allowed", "step" } }));
}

TEST(formats, an_update_replaces_a_value_that_has_a_format_as_a_whole)
{
	using formats_test::record_of;

	formats_test::account account;
	account.allowed = { 2, 4, 3 };
	account.owner = formats_test::user_id(7);
	ASSERT_TRUE(sr::update_from_value(account, record_of({ { "allowed", record_of({ { "low", 0 }, { "high", 1 } }) } })).has_value());
	EXPECT_EQ(account.allowed, (formats_test::range{ 0, 1, 1 }));
	EXPECT_EQ(account.owner, formats_test::user_id(7));

	const formats_test::account before = account;
	EXPECT_FALSE(sr::update_from_value(account, record_of({ { "allowed", record_of({ { "low", 0 }, { "high", 9 } }) }, { "owner", 0 } })).has_value());
	EXPECT_EQ(account, before);
}

TEST(formats, the_standard_types_have_formats)
{
	using formats_test::array_of;
	using formats_test::record_of;

	formats_test::standard standard;
	standard.timeout = std::chrono::seconds(90);
	standard.delay = std::chrono::duration<double>(0.25);
	standard.small = std::chrono::duration<std::int8_t>(-3);
	standard.file = std::filesystem::path(u8"logs/\u0434\u0435\u043d\u044c/today.txt");
	standard.point = { 1.5, -2.0 };
	standard.flags = std::bitset<5>(0b10110);

	const auto written = sr::to_value(standard);
	ASSERT_TRUE(written.has_value());
	EXPECT_EQ(*written, record_of({
		{ "timeout", 90 },
		{ "delay", 0.25 },
		{ "small", -3 },
		{ "file", "logs/\xD0\xB4\xD0\xB5\xD0\xBD\xD1\x8C/today.txt" },
		{ "point", array_of({ 1.5, -2.0 }) },
		{ "flags", "10110" },
	}));

	const auto read = sr::from_value<formats_test::standard>(*written);
	ASSERT_TRUE(read.has_value());
	EXPECT_EQ(*read, standard);
}

TEST(formats, the_standard_formats_refuse_what_does_not_fit)
{
	using formats_test::array_of;
	using formats_test::failure_of;
	using formats_test::record_of;
	using formats_test::standard;

	EXPECT_EQ(failure_of<standard>(record_of({ { "timeout", 1.5 } })), (sr::read_failure{ sr::read_error::another_kind, { "timeout" } }));
	EXPECT_EQ(failure_of<standard>(record_of({ { "small", 300 } })), (sr::read_failure{ sr::read_error::out_of_range, { "small" } }));
	EXPECT_EQ(failure_of<standard>(record_of({ { "file", 5 } })), (sr::read_failure{ sr::read_error::another_kind, { "file" } }));
	EXPECT_EQ(failure_of<standard>(record_of({ { "file", "bad\xFF" } })), (sr::read_failure{ sr::read_error::rejected, { "file" } }));
	EXPECT_EQ(failure_of<standard>(record_of({ { "file", "bad\xC0\x80" } })), (sr::read_failure{ sr::read_error::rejected, { "file" } }));
	EXPECT_EQ(failure_of<standard>(record_of({ { "file", "cut\xD0" } })), (sr::read_failure{ sr::read_error::rejected, { "file" } }));
	EXPECT_EQ(failure_of<standard>(record_of({ { "point", array_of({ 1.5 }) } })), (sr::read_failure{ sr::read_error::another_size, { "point" } }));
	EXPECT_EQ(failure_of<standard>(record_of({ { "point", array_of({ 1.5, "i" }) } })), (sr::read_failure{ sr::read_error::another_kind, { "point", std::size_t{ 1 } } }));
	EXPECT_EQ(failure_of<standard>(record_of({ { "flags", "1011" } })), (sr::read_failure{ sr::read_error::another_size, { "flags" } }));
	EXPECT_EQ(failure_of<standard>(record_of({ { "flags", "10120" } })), (sr::read_failure{ sr::read_error::rejected, { "flags" } }));
	EXPECT_EQ(failure_of<standard>(record_of({ { "flags", 22 } })), (sr::read_failure{ sr::read_error::another_kind, { "flags" } }));
}
