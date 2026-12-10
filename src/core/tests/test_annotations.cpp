#include <multiform/core/annotations.h>

#include <gtest/gtest.h>

#include <meta>
#include <string_view>

namespace mf = multiform;

namespace annotations_test
{
	struct network_t : mf::property_t {};

	inline constexpr network_t network;

	struct [[=mf::type_name("custom.hero")]] player
	{
		[[=mf::property, =mf::rename("hp")]] int health = 100;
		[[=mf::property]] int speed = 0;
		[[=mf::save]] int level = 0;
		[[=network]] int ping = 0;
		int cache = 0;
	};
}

static_assert(mf::has_annotation<mf::type_name>(^^annotations_test::player));
static_assert(!mf::has_annotation<mf::rename>(^^annotations_test::player));
static_assert(mf::has_annotation<mf::rename>(^^annotations_test::player::health));
static_assert(mf::has_annotation<mf::property_t>(^^annotations_test::player::health));
static_assert(mf::has_annotation<mf::property_t>(^^annotations_test::player::speed));
static_assert(!mf::has_annotation<mf::property_t>(^^annotations_test::player::cache));
static_assert(!mf::annotation_of<mf::rename>(^^annotations_test::player::speed));
static_assert(mf::annotation_of<mf::rename>(^^annotations_test::player::speed).error() == mf::annotation_error::not_found);
static_assert(mf::annotation_of<mf::rename>(^^annotations_test::player::health).transform([](mf::rename name) { return std::string_view(name.value); }) == "hp");
static_assert(std::string_view(mf::annotation_of<mf::rename>(^^annotations_test::player::health)->value) == "hp");

static_assert(!mf::has_annotation<mf::property_t>(^^annotations_test::player::level));
static_assert(mf::has_annotation<mf::save_t>(^^annotations_test::player::level));
static_assert(mf::has_annotation_derived_from<mf::property_t>(^^annotations_test::player::level));
static_assert(mf::has_annotation_derived_from<mf::property_t>(^^annotations_test::player::ping));
static_assert(mf::has_annotation_derived_from<mf::property_t>(^^annotations_test::player::speed));
static_assert(!mf::has_annotation_derived_from<mf::property_t>(^^annotations_test::player::cache));
static_assert(!mf::has_annotation_derived_from<mf::save_t>(^^annotations_test::player::ping));
static_assert(!mf::has_annotation_derived_from<mf::save_t>(^^annotations_test::player::speed));

namespace annotations_test
{
	consteval bool rejects_empty_names()
	{
		bool rename_rejected = false;
		bool type_name_rejected = false;
		try
		{
			mf::rename("");
		}
		catch (const std::meta::exception&)
		{
			rename_rejected = true;
		}
		try
		{
			mf::type_name("");
		}
		catch (const std::meta::exception&)
		{
			type_name_rejected = true;
		}
		return rename_rejected && type_name_rejected;
	}
}

static_assert(annotations_test::rejects_empty_names());

TEST(annotations, value_is_available_at_runtime)
{
	constexpr mf::type_name name = *mf::annotation_of<mf::type_name>(^^annotations_test::player);
	EXPECT_STREQ(name.value, "custom.hero");
}

namespace annotation_count_test
{
	struct range
	{
		int min;
		int max;
	};

	struct gauge
	{
		[[=range{ 0, 100 }]] int one = 0;
		[[=range{ 0, 100 }, =range{ 0, 1000 }]] int two = 0;
		int none = 0;
	};

	consteval bool is_ambiguous(std::meta::info member)
	{
		try
		{
			static_cast<void>(mf::annotation_of<range>(member));
			return false;
		}
		catch (const std::meta::exception&)
		{
			return true;
		}
	}
}

static_assert(mf::annotation_of<annotation_count_test::range>(^^annotation_count_test::gauge::one)->max == 100);
static_assert(!mf::annotation_of<annotation_count_test::range>(^^annotation_count_test::gauge::none));
static_assert(annotation_count_test::is_ambiguous(^^annotation_count_test::gauge::two));
static_assert(mf::all_annotations_of<annotation_count_test::range>(^^annotation_count_test::gauge::two).size() == 2);
static_assert(mf::all_annotations_of<annotation_count_test::range>(^^annotation_count_test::gauge::two)[1].max == 1000);
static_assert(mf::all_annotations_of<annotation_count_test::range>(^^annotation_count_test::gauge::none).empty());

namespace annotation_rules_test
{
	consteval bool is_rejected(std::meta::info entity)
	{
		try
		{
			mf::detail::check_annotations(entity);
			return false;
		}
		catch (const std::meta::exception&)
		{
			return true;
		}
	}

	consteval bool is_class_rejected(std::meta::info type)
	{
		try
		{
			mf::detail::check_class_annotations(type);
			return false;
		}
		catch (const std::meta::exception&)
		{
			return true;
		}
	}

	consteval bool is_name_rejected(std::string_view text)
	{
		try
		{
			static_cast<void>(mf::rename(text));
			return false;
		}
		catch (const std::meta::exception&)
		{
			return true;
		}
	}

	consteval bool is_array_without_zero_rejected()
	{
		const char text[3] = { 'a', 'b', 'c' };
		int rejected = 0;
		try
		{
			static_cast<void>(mf::rename(text));
		}
		catch (const std::meta::exception&)
		{
			++rejected;
		}
		try
		{
			static_cast<void>(mf::type_name(text));
		}
		catch (const std::meta::exception&)
		{
			++rejected;
		}
		return rejected == 2 && std::string_view(mf::rename(std::string_view(text, 3)).value) == "abc";
	}

	consteval bool is_literal_with_zero_rejected()
	{
		try
		{
			static_cast<void>(mf::type_name("a\0b"));
			return false;
		}
		catch (const std::meta::exception&)
		{
			return true;
		}
	}

	struct foreign {};

	struct filter_as_annotation : mf::property_filter {};
	struct derived_name : mf::type_name { consteval derived_name() : mf::type_name("derived") {} };
	struct group_and_rename : mf::property_t, mf::rename { consteval group_and_rename() : mf::rename("both") {} };
	struct group_and_filter : mf::property_filter, mf::property_t {};

	struct [[=mf::type_name("good"), =mf::properties, =foreign{}]] good
	{
		[[=mf::rename("first")]] int one = 0;
		[[=foreign{}]] int two = 0;
		[[=foreign{}]] static int shared;
		[[=foreign{}]] void method();
	};

	struct marked_fields
	{
		[[=mf::property, =mf::save, =mf::config, =mf::rename("renamed")]] int ok = 0;
		[[=mf::type_name("field")]] int named = 0;
		[[=mf::properties]] int whole = 0;
		[[=mf::rename("lonely")]] int not_a_property = 0;
		[[=mf::property, =mf::rename("a"), =mf::rename("b")]] int renamed_twice = 0;
		[[=mf::property, =mf::rename("a"), =mf::rename("a")]] int renamed_the_same_twice = 0;
		[[=mf::property]] static int shared;
		[[=mf::rename("shared")]] static int renamed_shared;
		[[=mf::property]] void method();
		[[=filter_as_annotation{}]] int filtered = 0;
		[[=derived_name{}]] int derived = 0;
		[[=group_and_rename{}]] int mixed = 0;
		[[=group_and_filter{}]] int mixed_filter = 0;
	};

	struct [[=mf::property]] property_on_a_class {};
	struct [[=mf::save]] group_on_a_class {};
	struct [[=mf::rename("type")]] rename_on_a_class {};
	struct [[=mf::type_name("a"), =mf::type_name("b")]] named_twice {};
	struct [[=mf::type_name("a"), =mf::type_name("a")]] named_the_same_twice {};
	union [[=mf::properties]] properties_on_a_union { int a; float b; };
	union [[=mf::type_name("named.union")]] named_union { int a; float b; };

	enum class [[=mf::properties]] properties_on_an_enum { a };
	enum class [[=mf::type_name("named.enum")]] named_enum
	{
		ok [[=mf::rename("fine")]],
		marked [[=mf::property]],
		named [[=mf::type_name("enumerator")]],
	};

	namespace [[=mf::type_name("space")]] named_space {}
	namespace [[=foreign{}]] foreign_space {}

	struct plain {};
	using marked_alias [[=mf::type_name("alias")]] = plain;
	using foreign_alias [[=foreign{}]] = plain;

	struct base {};
	struct marked_base : [[=mf::property]] base {};
	struct foreign_base : [[=foreign{}]] base {};

	struct inside_anonymous_union
	{
		union
		{
			[[=mf::type_name("inner")]] int a;
			float b;
		};
	};

	struct never_defined;
}

static_assert(annotation_rules_test::is_name_rejected(std::string_view("a\0b", 3)));
static_assert(annotation_rules_test::is_literal_with_zero_rejected());
static_assert(annotation_rules_test::is_array_without_zero_rejected());
static_assert(std::is_const_v<decltype(mf::rename::value)>);
static_assert(std::is_const_v<decltype(mf::type_name::value)>);
static_assert(!std::is_copy_assignable_v<mf::rename>);
static_assert(!std::is_copy_assignable_v<mf::type_name>);
static_assert(!annotation_rules_test::is_name_rejected("plain"));

static_assert(!annotation_rules_test::is_class_rejected(^^annotation_rules_test::good));
static_assert(!annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::ok));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::named));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::whole));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::not_a_property));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::renamed_twice));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::renamed_the_same_twice));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::shared));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::renamed_shared));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::method));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::filtered));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::derived));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::mixed));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_fields::mixed_filter));
static_assert(annotation_rules_test::is_class_rejected(^^annotation_rules_test::marked_fields));

static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::property_on_a_class));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::group_on_a_class));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::rename_on_a_class));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::named_twice));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::named_the_same_twice));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::properties_on_a_union));
static_assert(!annotation_rules_test::is_rejected(^^annotation_rules_test::named_union));

static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::properties_on_an_enum));
static_assert(!annotation_rules_test::is_rejected(^^annotation_rules_test::named_enum));
static_assert(!annotation_rules_test::is_rejected(^^annotation_rules_test::named_enum::ok));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::named_enum::marked));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::named_enum::named));

static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::named_space));
static_assert(!annotation_rules_test::is_rejected(^^annotation_rules_test::foreign_space));
static_assert(annotation_rules_test::is_rejected(^^annotation_rules_test::marked_alias));
static_assert(!annotation_rules_test::is_rejected(^^annotation_rules_test::foreign_alias));

static_assert(annotation_rules_test::is_class_rejected(^^annotation_rules_test::marked_base));
static_assert(!annotation_rules_test::is_class_rejected(^^annotation_rules_test::foreign_base));
static_assert(annotation_rules_test::is_class_rejected(^^annotation_rules_test::inside_anonymous_union));
static_assert(!annotation_rules_test::is_class_rejected(^^annotation_rules_test::never_defined));
static_assert(!annotation_rules_test::is_class_rejected(^^int));

static_assert(mf::has_annotation_derived_from<mf::property_t>(^^annotation_rules_test::marked_fields::ok));
static_assert(mf::has_annotation<annotation_rules_test::foreign>(std::meta::bases_of(^^annotation_rules_test::foreign_base, std::meta::access_context::unchecked())[0]));
static_assert(!mf::detail::annotation_type<mf::save_t&>);
static_assert(!mf::detail::annotation_type<const mf::save_t>);
static_assert(!mf::detail::annotation_type<volatile mf::save_t>);
static_assert(!mf::detail::annotation_type<annotation_rules_test::never_defined>);
static_assert(!mf::detail::annotation_type<void>);
static_assert(mf::detail::annotation_type<mf::save_t>);
