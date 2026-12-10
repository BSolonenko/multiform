#include <multiform/serialization.h>

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace sr = mf::serialization;

static_assert(std::is_constructible_v<sr::value, bool>);
static_assert(std::is_constructible_v<sr::value, int>);
static_assert(std::is_constructible_v<sr::value, std::uint8_t>);
static_assert(std::is_constructible_v<sr::value, float>);
static_assert(std::is_constructible_v<sr::value, std::string_view>);
static_assert(!std::is_constructible_v<sr::value, char>);
static_assert(!std::is_constructible_v<sr::value, wchar_t>);
static_assert(!std::is_constructible_v<sr::value, char8_t>);
static_assert(!std::is_constructible_v<sr::value, long double>);
static_assert(!std::is_constructible_v<sr::value, const char*>);
static_assert(!std::is_constructible_v<sr::value, std::nullptr_t>);
static_assert(!std::is_constructible_v<sr::value, void*>);

TEST(value, an_empty_value_is_null)
{
	const sr::value empty;
	EXPECT_EQ(empty.kind(), sr::value_kind::null);
	EXPECT_EQ(empty, sr::value());
}

TEST(value, the_kind_follows_the_type_that_was_given)
{
	EXPECT_EQ(sr::value(true).kind(), sr::value_kind::boolean);
	EXPECT_EQ(sr::value(-5).kind(), sr::value_kind::integer);
	EXPECT_EQ(sr::value(std::int8_t{ -5 }).kind(), sr::value_kind::integer);
	EXPECT_EQ(sr::value(5u).kind(), sr::value_kind::unsigned_integer);
	EXPECT_EQ(sr::value(std::uint8_t{ 5 }).kind(), sr::value_kind::unsigned_integer);
	EXPECT_EQ(sr::value(1.5f).kind(), sr::value_kind::real);
	EXPECT_EQ(sr::value(1.5).kind(), sr::value_kind::real);
	EXPECT_EQ(sr::value("text").kind(), sr::value_kind::text);
	EXPECT_EQ(sr::value(std::string("text")).kind(), sr::value_kind::text);
	EXPECT_EQ(sr::value(std::string_view("text")).kind(), sr::value_kind::text);
	EXPECT_EQ(sr::value(sr::value::array{}).kind(), sr::value_kind::array);
	EXPECT_EQ(sr::value(sr::record{}).kind(), sr::value_kind::record);
}

TEST(value, the_content_is_read_as_its_own_kind_only)
{
	const sr::value number(-5);
	EXPECT_EQ(number.as_integer(), -5);
	EXPECT_EQ(number.as_unsigned_integer().error(), sr::value_error::another_kind);
	EXPECT_EQ(number.as_real().error(), sr::value_error::another_kind);
	EXPECT_EQ(number.as_boolean().error(), sr::value_error::another_kind);
	EXPECT_EQ(number.as_text().error(), sr::value_error::another_kind);
	EXPECT_EQ(number.as_array().error(), sr::value_error::another_kind);
	EXPECT_EQ(number.as_record().error(), sr::value_error::another_kind);

	EXPECT_EQ(sr::value(true).as_boolean(), true);
	EXPECT_EQ(sr::value(7u).as_unsigned_integer(), 7u);
	EXPECT_EQ(sr::value(1.5f).as_real(), 1.5);
	const sr::value text("text");
	EXPECT_EQ(text.as_text(), "text");
	EXPECT_EQ(sr::value(true).as_integer().error(), sr::value_error::another_kind);
}

TEST(value, a_literal_keeps_every_character_before_its_final_zero)
{
	const sr::value with_zero("a\0b");
	EXPECT_EQ(with_zero.as_text(), std::string_view("a\0b", 3));
	const sr::value empty("");
	EXPECT_EQ(empty.as_text(), "");

	const char without_zero[3] = { 'a', 'b', 'c' };
	const sr::value whole(without_zero);
	EXPECT_EQ(whole.as_text(), "abc");
}

TEST(value, the_largest_numbers_are_kept)
{
	EXPECT_EQ(sr::value(INT64_MIN).as_integer(), INT64_MIN);
	EXPECT_EQ(sr::value(UINT64_MAX).as_unsigned_integer(), UINT64_MAX);
}

TEST(value, equal_values_have_the_same_kind_and_content)
{
	EXPECT_EQ(sr::value(1), sr::value(1));
	EXPECT_NE(sr::value(1), sr::value(2));
	EXPECT_NE(sr::value(1), sr::value(1u));
	EXPECT_NE(sr::value(1), sr::value(1.0));
	EXPECT_NE(sr::value(1), sr::value(true));
	EXPECT_NE(sr::value(), sr::value(false));
	EXPECT_NE(sr::value(""), sr::value());
}

TEST(value, a_tree_with_a_real_that_is_not_a_number_is_equal_to_its_copy)
{
	const double nothing = std::numeric_limits<double>::quiet_NaN();
	const double endless = std::numeric_limits<double>::infinity();
	EXPECT_EQ(sr::value(nothing), sr::value(nothing));
	EXPECT_EQ(sr::value(nothing), sr::value(-nothing));
	EXPECT_NE(sr::value(nothing), sr::value(0.0));
	EXPECT_NE(sr::value(nothing), sr::value(endless));
	EXPECT_EQ(sr::value(endless), sr::value(endless));
	EXPECT_NE(sr::value(endless), sr::value(-endless));
	EXPECT_EQ(sr::value(0.0), sr::value(-0.0));

	const sr::value list(sr::value::array{ 1.5, nothing });
	EXPECT_EQ(list, sr::value(list));
	EXPECT_TRUE(std::isnan(*sr::value(nothing).as_real()));
	EXPECT_EQ(sr::value(-endless).as_real(), -endless);
}

TEST(value, an_array_keeps_its_elements_in_order)
{
	const sr::value list(sr::value::array{ 1, "two", 3.0 });
	const auto elements = list.as_array();
	ASSERT_TRUE(elements.has_value());
	ASSERT_EQ(elements->size(), 3u);
	EXPECT_EQ((*elements)[0], sr::value(1));
	EXPECT_EQ((*elements)[1], sr::value("two"));
	EXPECT_EQ((*elements)[2], sr::value(3.0));
}

TEST(value, an_record_keeps_its_entries_in_the_order_of_adding)
{
	sr::record entries;
	ASSERT_TRUE(entries.add("b", 1).has_value());
	ASSERT_TRUE(entries.add("a", "text").has_value());

	const sr::value holder(std::move(entries));
	const auto listed = holder.as_record();
	ASSERT_TRUE(listed.has_value());
	ASSERT_EQ(listed->size(), 2u);
	EXPECT_EQ((*listed)[0].name, "b");
	EXPECT_EQ((*listed)[0].content, sr::value(1));
	EXPECT_EQ((*listed)[1].name, "a");
	EXPECT_EQ((*listed)[1].content, sr::value("text"));
}

TEST(value, an_record_does_not_take_a_name_twice)
{
	sr::record entries;
	ASSERT_TRUE(entries.add("a", 1).has_value());
	EXPECT_EQ(entries.add("a", 2).error(), sr::record_error::duplicate_name);
	ASSERT_EQ(entries.entries().size(), 1u);
	EXPECT_EQ(entries.entries()[0].content, sr::value(1));
}

TEST(value, records_with_the_same_entries_in_another_order_are_different)
{
	sr::record first;
	ASSERT_TRUE(first.add("a", 1).has_value());
	ASSERT_TRUE(first.add("b", 2).has_value());
	sr::record second;
	ASSERT_TRUE(second.add("b", 2).has_value());
	ASSERT_TRUE(second.add("a", 1).has_value());
	EXPECT_NE(first, second);
	EXPECT_EQ(first, sr::record(first));
}

TEST(value, a_value_can_hold_values_inside)
{
	sr::record inner;
	ASSERT_TRUE(inner.add("x", 1).has_value());
	sr::record outer;
	ASSERT_TRUE(outer.add("point", sr::value(inner)).has_value());
	ASSERT_TRUE(outer.add("list", sr::value::array{ sr::value(inner), sr::value() }).has_value());

	const sr::value copy = sr::value(outer);
	EXPECT_EQ(copy, sr::value(outer));
	EXPECT_EQ(copy.as_record()->size(), 2u);
}
