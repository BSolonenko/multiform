#include <multiform/serialization.h>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <initializer_list>
#include <list>
#include <map>
#include <optional>
#include <queue>
#include <set>
#include <stack>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace sr = mf::serialization;

namespace collections_test
{
	enum class color { red, green, blue };

	struct item
	{
		[[=mf::save]] std::string name;
		[[=mf::save]] int count = 7;

		friend bool operator==(const item&, const item&) = default;
	};

	struct strict_item
	{
		[[=mf::config]] std::string name;
		[[=mf::config]] int count = 7;

		friend bool operator==(const strict_item&, const strict_item&) = default;
	};

	struct shelf
	{
		[[=mf::save]] std::vector<int> numbers;
		[[=mf::save]] std::vector<bool> flags;
		[[=mf::save]] std::deque<double> weights;
		[[=mf::save]] std::list<std::string> names;
		[[=mf::save]] std::forward_list<int> order;
		[[=mf::save]] std::set<int> ids;
		[[=mf::save]] std::multiset<int> marks;
		[[=mf::save]] std::map<std::string, int> prices;
		[[=mf::save]] std::multimap<int, std::string> tags;
		[[=mf::save]] std::array<int, 3> triple{};
		[[=mf::save]] std::pair<int, std::string> pair;
		[[=mf::save]] std::tuple<int, double, std::string> tuple;
		[[=mf::save]] std::stack<int> stack;
		[[=mf::save]] std::queue<std::string> queue;
		[[=mf::save]] std::vector<color> colors;
		[[=mf::save]] std::vector<item> items;
		[[=mf::save]] std::map<std::string, std::vector<item>> groups;
		[[=mf::save]] std::vector<std::vector<int>> grid;

		friend bool operator==(const shelf&, const shelf&) = default;
	};

	struct small
	{
		[[=mf::save]] std::vector<int> numbers;
		[[=mf::save]] std::set<int> ids;
		[[=mf::save]] std::map<std::string, int> prices;
		[[=mf::save]] std::array<int, 3> triple{};
		[[=mf::save]] std::pair<int, std::string> pair;
		[[=mf::save]] std::vector<item> items;
		[[=mf::save]] std::array<item, 2> two_items;
		[[=mf::save]] std::vector<color> colors;
		[[=mf::save]] std::stack<int> stack;

		friend bool operator==(const small&, const small&) = default;
	};

	struct maybe
	{
		[[=mf::save]] std::optional<int> number;
		[[=mf::save]] std::optional<std::string> name;
		[[=mf::save]] std::optional<item> thing;
		[[=mf::save]] std::optional<std::vector<int>> list;
		[[=mf::save]] std::vector<std::optional<int>> holes;
		[[=mf::save]] int plain = 1;

		friend bool operator==(const maybe&, const maybe&) = default;
	};

	struct maybe_needed
	{
		[[=mf::config]] std::optional<int> number;
		[[=mf::optional_config]] std::optional<int> extra;

		friend bool operator==(const maybe_needed&, const maybe_needed&) = default;
	};

	struct strict
	{
		[[=mf::config]] std::vector<strict_item> items;

		friend bool operator==(const strict&, const strict&) = default;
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

	shelf filled_shelf()
	{
		shelf result;
		result.numbers = { 3, 1, 2 };
		result.flags = { true, false, true };
		result.weights = { 0.5, 1.5 };
		result.names = { "b", "a" };
		result.order = { 9, 8, 7 };
		result.ids = { 5, 1, 3 };
		result.marks = { 2, 2, 1 };
		result.prices = { { "tea", 3 }, { "milk", 2 } };
		result.tags = { { 1, "x" }, { 1, "y" }, { 0, "z" } };
		result.triple = { 4, 5, 6 };
		result.pair = { 1, "one" };
		result.tuple = { 2, 2.5, "two" };
		result.stack.push(1);
		result.stack.push(2);
		result.queue.push("first");
		result.queue.push("second");
		result.colors = { color::blue, color::red };
		result.items = { { "nail", 100 }, { "bolt", 20 } };
		result.groups = { { "tools", { { "saw", 1 } } }, { "empty", {} } };
		result.grid = { { 1, 2 }, {}, { 3 } };
		return result;
	}

	template <typename T>
	sr::read_failure failure_of(const sr::value& tree)
	{
		const auto read = sr::from_value<T>(tree);
		EXPECT_FALSE(read.has_value());
		return read.has_value() ? sr::read_failure{} : read.error();
	}
}

TEST(collections, every_collection_comes_back_as_it_was)
{
	const collections_test::shelf shelf = collections_test::filled_shelf();
	const auto written = sr::to_value(shelf);
	ASSERT_TRUE(written.has_value());
	const auto read = sr::from_value<collections_test::shelf>(*written);
	ASSERT_TRUE(read.has_value());
	EXPECT_EQ(*read, shelf);

	const collections_test::shelf empty;
	const auto written_empty = sr::to_value(empty);
	ASSERT_TRUE(written_empty.has_value());
	const auto read_empty = sr::from_value<collections_test::shelf>(*written_empty);
	ASSERT_TRUE(read_empty.has_value());
	EXPECT_EQ(*read_empty, empty);
}

TEST(collections, a_collection_is_written_as_an_array)
{
	using collections_test::array_of;
	using collections_test::record_of;

	collections_test::small small;
	small.numbers = { 3, 1, 2 };
	small.ids = { 5, 1, 3 };
	small.prices = { { "tea", 3 }, { "milk", 2 } };
	small.triple = { 4, 5, 6 };
	small.pair = { 1, "one" };
	small.items = { { "nail", 100 } };
	small.two_items = { { { "a", 1 }, { "b", 2 } } };
	small.colors = { collections_test::color::blue };
	small.stack.push(1);
	small.stack.push(2);

	const auto written = sr::to_value(small);
	ASSERT_TRUE(written.has_value());
	EXPECT_EQ(*written, record_of({
		{ "numbers", array_of({ 3, 1, 2 }) },
		{ "ids", array_of({ 1, 3, 5 }) },
		{ "prices", array_of({ array_of({ "milk", 2 }), array_of({ "tea", 3 }) }) },
		{ "triple", array_of({ 4, 5, 6 }) },
		{ "pair", array_of({ 1, "one" }) },
		{ "items", array_of({ record_of({ { "name", "nail" }, { "count", 100 } }) }) },
		{ "two_items", array_of({ record_of({ { "name", "a" }, { "count", 1 } }), record_of({ { "name", "b" }, { "count", 2 } }) }) },
		{ "colors", array_of({ "blue" }) },
		{ "stack", array_of({ 1, 2 }) },
	}));
}

TEST(collections, an_error_inside_a_collection_says_where)
{
	using collections_test::array_of;
	using collections_test::failure_of;
	using collections_test::record_of;
	using collections_test::small;

	EXPECT_EQ(failure_of<small>(record_of({ { "numbers", 5 } })), (sr::read_failure{ sr::read_error::another_kind, { "numbers" } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "numbers", record_of({}) } })), (sr::read_failure{ sr::read_error::another_kind, { "numbers" } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "numbers", array_of({ 1, "two", 3 }) } })), (sr::read_failure{ sr::read_error::another_kind, { "numbers", std::size_t{ 1 } } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "numbers", array_of({ 1, 5'000'000'000 }) } })), (sr::read_failure{ sr::read_error::out_of_range, { "numbers", std::size_t{ 1 } } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "items", array_of({ record_of({}), record_of({ { "count", "many" } }) }) } })), (sr::read_failure{ sr::read_error::another_kind, { "items", std::size_t{ 1 }, "count" } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "items", array_of({ record_of({ { "price", 1 } }) }) } })), (sr::read_failure{ sr::read_error::unknown_entry, { "items", std::size_t{ 0 }, "price" } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "prices", array_of({ array_of({ "tea", "cheap" }) }) } })), (sr::read_failure{ sr::read_error::another_kind, { "prices", std::size_t{ 0 }, std::size_t{ 1 } } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "prices", array_of({ array_of({ 1, 1 }) }) } })), (sr::read_failure{ sr::read_error::another_kind, { "prices", std::size_t{ 0 }, std::size_t{ 0 } } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "colors", array_of({ "red", "pink" }) } })), (sr::read_failure{ sr::read_error::unknown_enumerator, { "colors", std::size_t{ 1 } } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "stack", array_of({ 1, true }) } })), (sr::read_failure{ sr::read_error::another_kind, { "stack", std::size_t{ 1 } } }));
}

TEST(collections, a_repeated_element_of_a_set_or_key_of_a_map_is_an_error)
{
	using collections_test::array_of;
	using collections_test::failure_of;
	using collections_test::record_of;
	using collections_test::small;

	EXPECT_EQ(failure_of<small>(record_of({ { "ids", array_of({ 1, 2, 1 }) } })), (sr::read_failure{ sr::read_error::duplicate_element, { "ids", std::size_t{ 2 } } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "prices", array_of({ array_of({ "tea", 1 }), array_of({ "tea", 2 }) }) } })), (sr::read_failure{ sr::read_error::duplicate_element, { "prices", std::size_t{ 1 } } }));

	const auto repeated = sr::from_value<collections_test::shelf>(record_of({ { "marks", array_of({ 2, 2 }) }, { "tags", array_of({ array_of({ 1, "x" }), array_of({ 1, "y" }) }) } }));
	ASSERT_TRUE(repeated.has_value());
	EXPECT_EQ(repeated->marks, (std::multiset<int>{ 2, 2 }));
	EXPECT_EQ(repeated->tags, (std::multimap<int, std::string>{ { 1, "x" }, { 1, "y" } }));
}

TEST(collections, a_collection_of_a_fixed_size_takes_exactly_that_many_elements)
{
	using collections_test::array_of;
	using collections_test::failure_of;
	using collections_test::record_of;
	using collections_test::small;

	EXPECT_EQ(failure_of<small>(record_of({ { "triple", array_of({ 1, 2 }) } })), (sr::read_failure{ sr::read_error::another_size, { "triple" } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "triple", array_of({ 1, 2, 3, 4 }) } })), (sr::read_failure{ sr::read_error::another_size, { "triple" } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "pair", array_of({ 1 }) } })), (sr::read_failure{ sr::read_error::another_size, { "pair" } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "pair", array_of({ 1, "one", 2 }) } })), (sr::read_failure{ sr::read_error::another_size, { "pair" } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "pair", array_of({ "one", 1 }) } })), (sr::read_failure{ sr::read_error::another_kind, { "pair", std::size_t{ 0 } } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "prices", array_of({ array_of({ "tea" }) }) } })), (sr::read_failure{ sr::read_error::another_size, { "prices", std::size_t{ 0 } } }));
	EXPECT_EQ(failure_of<small>(record_of({ { "triple", array_of({ 1, 2, 2.5 }) } })), (sr::read_failure{ sr::read_error::another_kind, { "triple", std::size_t{ 2 } } }));
}

TEST(collections, an_enumerator_without_a_name_inside_a_collection_says_where)
{
	collections_test::small small;
	small.colors = { collections_test::color::red, static_cast<collections_test::color>(9) };
	const auto written = sr::to_value(small);
	ASSERT_FALSE(written.has_value());
	EXPECT_EQ(written.error(), (sr::write_failure{ sr::write_error::unknown_enumerator, { "colors", std::size_t{ 1 } } }));
	EXPECT_EQ(sr::to_string(written.error().where), "colors[1]");
}

TEST(collections, an_update_replaces_a_collection_as_a_whole)
{
	using collections_test::array_of;
	using collections_test::record_of;

	collections_test::small small;
	small.numbers = { 1, 2, 3 };
	small.ids = { 4 };
	small.items = { { "old", 5 }, { "older", 6 } };
	small.two_items = { { { "a", 1 }, { "b", 2 } } };
	const collections_test::small before = small;

	const sr::value change = record_of({
		{ "numbers", array_of({ 9 }) },
		{ "items", array_of({ record_of({ { "name", "new" } }) }) },
		{ "two_items", array_of({ record_of({}), record_of({ { "count", 3 } }) }) },
	});
	ASSERT_TRUE(sr::update_from_value(small, change).has_value());
	EXPECT_EQ(small.numbers, (std::vector<int>{ 9 }));
	EXPECT_EQ(small.ids, before.ids);
	EXPECT_EQ(small.items, (std::vector<collections_test::item>{ { "new", 7 } }));
	EXPECT_EQ(small.two_items, (std::array<collections_test::item, 2>{ { { "", 7 }, { "", 3 } } }));

	const collections_test::small changed = small;
	const sr::value wrong = record_of({ { "numbers", array_of({ 1 }) }, { "ids", array_of({ 1, 1 }) } });
	EXPECT_EQ(sr::update_from_value(small, wrong).error(), (sr::read_failure{ sr::read_error::duplicate_element, { "ids", std::size_t{ 1 } } }));
	EXPECT_EQ(small, changed);
}

TEST(collections, an_element_is_always_created_so_its_required_properties_are_needed_in_an_update_too)
{
	using collections_test::array_of;
	using collections_test::record_of;

	collections_test::strict strict;
	strict.items = { { "old", 1 } };
	const sr::value incomplete = record_of({ { "items", array_of({ record_of({ { "name", "new" } }) }) } });
	EXPECT_EQ(sr::update_from_value<mf::config_t>(strict, incomplete).error(), (sr::read_failure{ sr::read_error::missing_entry, { "items", std::size_t{ 0 }, "count" } }));
	EXPECT_EQ(strict.items, (std::vector<collections_test::strict_item>{ { "old", 1 } }));

	const sr::value complete = record_of({ { "items", array_of({ record_of({ { "name", "new" }, { "count", 2 } }) }) } });
	ASSERT_TRUE(sr::update_from_value<mf::config_t>(strict, complete).has_value());
	EXPECT_EQ(strict.items, (std::vector<collections_test::strict_item>{ { "new", 2 } }));
}

TEST(collections, an_empty_optional_is_null_and_a_filled_one_is_its_content)
{
	using collections_test::array_of;
	using collections_test::record_of;

	const collections_test::maybe empty;
	const auto written_empty = sr::to_value(empty);
	ASSERT_TRUE(written_empty.has_value());
	EXPECT_EQ(*written_empty, record_of({ { "number", sr::value() }, { "name", sr::value() }, { "thing", sr::value() }, { "list", sr::value() }, { "holes", array_of({}) }, { "plain", 1 } }));

	collections_test::maybe filled;
	filled.number = 5;
	filled.name = "";
	filled.thing = collections_test::item{ "nail", 2 };
	filled.list = std::vector<int>{};
	filled.holes = { 1, std::nullopt, 3 };
	const auto written = sr::to_value(filled);
	ASSERT_TRUE(written.has_value());
	EXPECT_EQ(*written, record_of({
		{ "number", 5 },
		{ "name", "" },
		{ "thing", record_of({ { "name", "nail" }, { "count", 2 } }) },
		{ "list", array_of({}) },
		{ "holes", array_of({ 1, sr::value(), 3 }) },
		{ "plain", 1 },
	}));

	const auto read_empty = sr::from_value<collections_test::maybe>(*written_empty);
	ASSERT_TRUE(read_empty.has_value());
	EXPECT_EQ(*read_empty, empty);
	const auto read = sr::from_value<collections_test::maybe>(*written);
	ASSERT_TRUE(read.has_value());
	EXPECT_EQ(*read, filled);
}

TEST(collections, null_is_taken_by_an_optional_only)
{
	using collections_test::array_of;
	using collections_test::failure_of;
	using collections_test::maybe;
	using collections_test::record_of;

	EXPECT_EQ(failure_of<maybe>(record_of({ { "plain", sr::value() } })), (sr::read_failure{ sr::read_error::another_kind, { "plain" } }));
	EXPECT_EQ(failure_of<maybe>(record_of({ { "number", "five" } })), (sr::read_failure{ sr::read_error::another_kind, { "number" } }));
	EXPECT_EQ(failure_of<maybe>(record_of({ { "thing", record_of({ { "count", true } }) } })), (sr::read_failure{ sr::read_error::another_kind, { "thing", "count" } }));
	EXPECT_EQ(failure_of<maybe>(record_of({ { "holes", array_of({ sr::value(), 1.5 }) } })), (sr::read_failure{ sr::read_error::another_kind, { "holes", std::size_t{ 1 } } }));
	EXPECT_EQ(failure_of<collections_test::small>(record_of({ { "numbers", array_of({ 1, sr::value() }) } })), (sr::read_failure{ sr::read_error::another_kind, { "numbers", std::size_t{ 1 } } }));
	EXPECT_EQ(failure_of<collections_test::small>(record_of({ { "items", sr::value() } })), (sr::read_failure{ sr::read_error::another_kind, { "items" } }));
}

TEST(collections, an_entry_that_is_absent_and_an_entry_that_is_null_are_different)
{
	using collections_test::record_of;

	const auto without = sr::from_value<collections_test::maybe_needed, mf::config_t>(record_of({}));
	ASSERT_FALSE(without.has_value());
	EXPECT_EQ(without.error(), (sr::read_failure{ sr::read_error::missing_entry, { "number" } }));
	const auto with_null = sr::from_value<collections_test::maybe_needed, mf::config_t>(record_of({ { "number", sr::value() } }));
	ASSERT_TRUE(with_null.has_value());
	EXPECT_EQ(*with_null, collections_test::maybe_needed{});

	collections_test::maybe maybe;
	maybe.number = 5;
	maybe.name = "kept";
	maybe.thing = collections_test::item{ "old", 9 };
	ASSERT_TRUE(sr::update_from_value(maybe, record_of({ { "number", sr::value() }, { "thing", record_of({ { "name", "new" } }) } })).has_value());
	EXPECT_EQ(maybe.number, std::nullopt);
	EXPECT_EQ(maybe.name, "kept");
	EXPECT_EQ(maybe.thing, (collections_test::item{ "new", 7 }));
}
