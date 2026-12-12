#include <multiform/core/properties.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <meta>
#include <string>
#include <string_view>
#include <vector>

namespace mf = multiform;

namespace properties_test
{
	struct network_t : mf::property_t {};

	inline constexpr network_t network;

	struct base
	{
		[[=mf::property]] int id = 1;
	};

	struct player : base
	{
		[[=mf::property]] int m_health = 100;
		[[=mf::property, =mf::rename("velocity")]] double speed = 2.5;
		int cache = 0;
	};

	struct plain {};

	struct unmarked
	{
		int x = 0;
		int y = 0;
	};

	struct [[=mf::properties]] point
	{
		int x = 0;
		int y = 0;
	};

	struct point3 : point
	{
		[[=mf::property]] int z = 0;
		int cache = 0;
	};

	struct entity
	{
		[[=mf::save]] int id = 0;
	};

	struct character : entity
	{
		[[=mf::config]] double m_max_speed = 5.0;
		[[=mf::save]] double m_position = 0.0;
		[[=mf::config, =mf::save]] int m_level = 1;
		[[=network]] int m_ping = 0;
		[[=mf::property]] std::string m_name;
		int m_frame_cache = 0;
	};

	struct shared_root
	{
		[[=mf::property]] int id = 1;
	};

	struct left_side : virtual shared_root
	{
		[[=mf::property]] int left = 2;
	};

	struct right_side : virtual shared_root
	{
		[[=mf::property]] int right = 3;
	};

	struct diamond : left_side, right_side
	{
		[[=mf::property]] int own = 4;
	};

	struct same_name_in_base : base
	{
		[[=mf::property]] int id = 2;
	};

	struct same_name_by_rename
	{
		[[=mf::property]] int id = 1;
		[[=mf::property, =mf::rename("id")]] int other = 2;
	};

	struct [[=mf::properties]] packed_flags
	{
		unsigned visible : 1 = 0;
	};

	struct marked_bit_field
	{
		[[=mf::property]] unsigned level : 4 = 0;
		unsigned unmarked : 4 = 0;
	};

	struct unmarked_bit_field
	{
		[[=mf::property]] int id = 0;
		unsigned unmarked : 4 = 0;
	};

	struct properties_on_a_field
	{
		[[=mf::properties]] int value = 0;
	};

	struct [[=mf::property]] property_on_a_type
	{
		int value = 0;
	};

	struct [[=mf::save]] group_on_a_type
	{
		int value = 0;
	};

	struct rename_without_property
	{
		[[=mf::rename("other")]] int value = 0;
	};

	struct [[=mf::properties]] rename_under_properties
	{
		[[=mf::rename("other")]] int value = 0;
	};

	struct renamed_twice
	{
		[[=mf::property, =mf::rename("first"), =mf::rename("second")]] int value = 0;
	};

	struct static_property
	{
		[[=mf::property]] static inline int shared = 0;
	};

	struct function_property
	{
		[[=mf::property]] void run();
	};

	struct [[=mf::properties]] union_under_properties
	{
		union
		{
			int whole;
			float real;
		};
	};

	struct property_inside_union
	{
		union
		{
			[[=mf::property]] int whole;
			float real;
		};
	};

	struct plain_union_member
	{
		union
		{
			int whole;
			float real;
		};
		[[=mf::property]] int id = 0;
	};

	struct left_copy : shared_root {};

	struct right_copy : shared_root {};

	struct ambiguous_diamond : left_copy, right_copy {};

	struct hidden_base : private base
	{
		[[=mf::property]] int own = 2;
	};

	struct no_accepts : mf::property_filter {};

	struct with_templates : std::string
	{
		[[=mf::property]] int value = 0;
		int : 3;

		template <typename T>
		void run(T) {}

		void accept(auto) {}
	};

	struct never_defined;

	struct filter_as_annotation
	{
		[[=mf::only<mf::save>]] int value = 0;
	};

	struct json_name : mf::rename
	{
		using mf::rename::rename;
	};

	struct derived_rename
	{
		[[=mf::property, =json_name("other")]] int value = 0;
	};

	struct [[=mf::properties]] with_private_field
	{
		int balance = 0;

	private:
		int m_token = 0;
	};

	struct [[=mf::properties]] with_protected_field
	{
		int balance = 0;

	protected:
		int m_token = 0;
	};

	class marked_private_fields
	{
		[[=mf::property]] int m_balance = 0;
		[[=mf::save]] int m_token = 0;
		int m_cache = 0;
	};

	struct same_name_in_two_groups
	{
		[[=mf::save, =mf::rename("value")]] int health = 0;
		[[=mf::config, =mf::rename("value")]] int mana = 0;
	};

	template <typename T, typename Filter>
	consteval bool is_rejected_with()
	{
		try
		{
			static_cast<void>(mf::properties_of<T, Filter>());
			return false;
		}
		catch (const std::meta::exception&)
		{
			return true;
		}
	}

	template <typename T>
	consteval bool is_rejected()
	{
		try
		{
			static_cast<void>(mf::properties_of<T>());
			return false;
		}
		catch (const std::meta::exception&)
		{
			return true;
		}
	}

	struct filter_with_data : mf::property_filter
	{
		int version = 0;

		static consteval bool accepts(std::meta::info) { return true; }
	};

	struct integers : mf::property_filter
	{
		static consteval bool accepts(std::meta::info member) { return std::meta::type_of(member) == ^^int; }
	};

	template <typename T, typename Filter = mf::all_t>
	std::vector<std::string> names(Filter filter = {})
	{
		T object;
		std::vector<std::string> result;
		mf::for_each_property(object, [&](std::string_view name, auto&)
		{
			result.emplace_back(name);
		}, filter);
		return result;
	}
}

static_assert(!properties_test::is_rejected<properties_test::player>());
static_assert(properties_test::is_rejected<properties_test::with_private_field>());
static_assert(properties_test::is_rejected<properties_test::with_protected_field>());
static_assert(mf::property_count<properties_test::marked_private_fields> == 2);
static_assert(properties_test::is_rejected<properties_test::same_name_in_base>());
static_assert(properties_test::is_rejected<properties_test::same_name_by_rename>());
static_assert(properties_test::is_rejected<properties_test::same_name_in_two_groups>());
static_assert(properties_test::is_rejected_with<properties_test::same_name_in_two_groups, mf::only_t<mf::save_t>>());
static_assert(properties_test::is_rejected_with<properties_test::same_name_in_two_groups, mf::only_t<mf::config_t>>());
static_assert(properties_test::is_rejected<properties_test::packed_flags>());
static_assert(properties_test::is_rejected<properties_test::marked_bit_field>());
static_assert(!properties_test::is_rejected<properties_test::unmarked_bit_field>());
static_assert(properties_test::is_rejected<properties_test::properties_on_a_field>());
static_assert(properties_test::is_rejected<properties_test::property_on_a_type>());
static_assert(properties_test::is_rejected<properties_test::group_on_a_type>());
static_assert(properties_test::is_rejected<properties_test::rename_without_property>());
static_assert(!properties_test::is_rejected<properties_test::rename_under_properties>());
static_assert(properties_test::is_rejected<properties_test::renamed_twice>());
static_assert(properties_test::is_rejected<properties_test::static_property>());
static_assert(properties_test::is_rejected<properties_test::function_property>());
static_assert(properties_test::is_rejected<properties_test::union_under_properties>());
static_assert(properties_test::is_rejected<properties_test::property_inside_union>());
static_assert(!properties_test::is_rejected<properties_test::plain_union_member>());
static_assert(properties_test::is_rejected<properties_test::ambiguous_diamond>());
static_assert(!properties_test::is_rejected<properties_test::diamond>());
static_assert(properties_test::is_rejected<int>());
static_assert(mf::property_count<properties_test::hidden_base> == 2);
static_assert(mf::property_count<const properties_test::player> == 3);

static_assert(mf::property_count<properties_test::with_templates> == 1);
static_assert(properties_test::is_rejected<properties_test::never_defined>());
static_assert(properties_test::is_rejected<properties_test::filter_as_annotation>());
static_assert(properties_test::is_rejected<properties_test::derived_rename>());
static_assert(mf::property_count<properties_test::character, mf::only<mf::save> || mf::only<mf::config>> == 4);
static_assert(mf::property_count<properties_test::character, !mf::only<mf::save>> == 3);

static_assert(mf::property_count<properties_test::point, mf::only<mf::property>> == 2);
static_assert(mf::property_count<properties_test::point, mf::except<mf::property>> == 0);
static_assert(mf::property_count<properties_test::character, mf::only<mf::property>> == mf::property_count<properties_test::character>);

static_assert(mf::filter<mf::all_t>);
static_assert(mf::filter<properties_test::integers>);
static_assert(!mf::filter<properties_test::filter_with_data>);
static_assert(!mf::filter<properties_test::no_accepts>);
static_assert(!mf::filter<mf::save_t>);

static_assert(mf::property_count<properties_test::player> == 3);
static_assert(mf::property_count<properties_test::plain> == 0);
static_assert(mf::property_count<properties_test::unmarked> == 0);
static_assert(mf::property_count<properties_test::point> == 2);
static_assert(mf::property_count<properties_test::point3> == 3);

static_assert(mf::property_count<properties_test::character> == 6);
static_assert(mf::property_count<properties_test::character, mf::only<mf::config>> == 2);
static_assert(mf::property_count<properties_test::character, mf::only<mf::save>> == 3);
static_assert(mf::property_count<properties_test::character, mf::only<properties_test::network>> == 1);
static_assert(mf::property_count<properties_test::character, mf::except<mf::save>> == 3);
static_assert(mf::property_count<properties_test::character, mf::only<mf::property>> == 6);
static_assert(mf::property_count<properties_test::point, mf::only<mf::save>> == 0);

using string_list = std::vector<std::string>;

TEST(properties, lists_base_properties_first_and_applies_names)
{
	EXPECT_EQ(properties_test::names<properties_test::player>(), (string_list{ "id", "health", "velocity" }));
}

TEST(properties, gives_writable_access)
{
	properties_test::player player;
	mf::for_each_property(player, [](std::string_view name, auto& value)
	{
		if (name == "health")
		{
			value = 7;
		}
	});
	EXPECT_EQ(player.m_health, 7);
}

TEST(properties, a_group_marks_the_field_as_a_property)
{
	EXPECT_EQ(properties_test::names<properties_test::character>(), (string_list{ "id", "max_speed", "position", "level", "ping", "name" }));
}

TEST(properties, only_keeps_the_properties_of_one_group)
{
	EXPECT_EQ(properties_test::names<properties_test::character>(mf::only<mf::config>), (string_list{ "max_speed", "level" }));
	EXPECT_EQ(properties_test::names<properties_test::character>(mf::only<mf::save>), (string_list{ "id", "position", "level" }));
}

TEST(properties, only_works_with_a_user_group)
{
	EXPECT_EQ(properties_test::names<properties_test::character>(mf::only<properties_test::network>), (string_list{ "ping" }));
}

TEST(properties, except_drops_the_properties_of_one_group)
{
	EXPECT_EQ(properties_test::names<properties_test::character>(mf::except<mf::save>), (string_list{ "max_speed", "ping", "name" }));
}

TEST(properties, filters_combine_with_and)
{
	EXPECT_EQ(properties_test::names<properties_test::character>(mf::only<mf::config> && mf::only<mf::save>), (string_list{ "level" }));
	EXPECT_EQ(properties_test::names<properties_test::character>(mf::only<mf::config> && !mf::only<mf::save>), (string_list{ "max_speed" }));
}

TEST(properties, filters_combine_with_or)
{
	EXPECT_EQ(properties_test::names<properties_test::character>(mf::only<mf::config> || mf::only<properties_test::network>), (string_list{ "max_speed", "level", "ping" }));
}

TEST(properties, not_is_the_same_as_except)
{
	EXPECT_EQ(properties_test::names<properties_test::character>(!mf::only<mf::save>), properties_test::names<properties_test::character>(mf::except<mf::save>));
}

TEST(properties, a_user_filter_can_look_at_anything)
{
	EXPECT_EQ(properties_test::names<properties_test::character>(properties_test::integers{}), (string_list{ "id", "level", "ping" }));
	EXPECT_EQ(properties_test::names<properties_test::character>(properties_test::integers{} && mf::only<mf::save>), (string_list{ "id", "level" }));
}

TEST(properties, a_shared_virtual_base_is_listed_once)
{
	EXPECT_EQ(properties_test::names<properties_test::diamond>(), (string_list{ "id", "left", "right", "own" }));

	properties_test::diamond object;
	int sum = 0;
	mf::for_each_property(object, [&](std::string_view, const int& value)
	{
		sum += value;
	});
	EXPECT_EQ(sum, 10);
}

namespace property_info_test
{
	struct range
	{
		int min;
		int max;
	};

	struct gauge
	{
		[[=mf::save, =range{ 0, 100 }]] int m_health = 250;
		[[=mf::property, =mf::rename("mp")]] int m_mana = 40;
		[[=mf::config]] double speed_ = 1.5;
	};

	using health_info = mf::property_info<^^gauge::m_health>;
	using mana_info = mf::property_info<^^gauge::m_mana>;
}

static_assert(std::is_empty_v<property_info_test::health_info>);
static_assert(property_info_test::health_info::name == "health");
static_assert(property_info_test::health_info::identifier == "m_health");
static_assert(property_info_test::health_info::reflection == ^^property_info_test::gauge::m_health);
static_assert(property_info_test::mana_info::name == "mp");
static_assert(property_info_test::mana_info::identifier == "m_mana");
static_assert(mf::annotation_of<property_info_test::range>(property_info_test::health_info{})->max == 100);
static_assert(!mf::annotation_of<property_info_test::range>(property_info_test::mana_info{}));
static_assert(mf::has_annotation<property_info_test::range>(property_info_test::health_info{}));
static_assert(!mf::has_annotation<property_info_test::range>(property_info_test::mana_info{}));
static_assert(mf::has_annotation_derived_from<mf::property_t>(property_info_test::health_info{}));
static_assert(mf::has_annotation_derived_from<mf::save_t>(property_info_test::health_info{}));
static_assert(!mf::has_annotation_derived_from<mf::save_t>(property_info_test::mana_info{}));

TEST(property_info, the_visitor_gets_both_names)
{
	property_info_test::gauge gauge;
	std::vector<std::string> seen;
	mf::for_each_property_info(gauge, [&seen](auto property, const auto&)
	{
		seen.push_back(std::string(property.identifier) + ">" + std::string(property.name));
	});
	EXPECT_EQ(seen, (std::vector<std::string>{ "m_health>health", "m_mana>mp", "speed_>speed" }));
}

TEST(property_info, the_visitor_reads_other_annotations_of_the_field)
{
	property_info_test::gauge gauge;
	int with_range = 0;
	mf::for_each_property_info(gauge, [&with_range](auto property, auto& value)
	{
		if constexpr (mf::has_annotation<property_info_test::range>(property))
		{
			constexpr property_info_test::range limits = *mf::annotation_of<property_info_test::range>(property);
			value = std::clamp(value, limits.min, limits.max);
			++with_range;
		}
	});
	EXPECT_EQ(with_range, 1);
	EXPECT_EQ(gauge.m_health, 100);
	EXPECT_EQ(gauge.m_mana, 40);
}

TEST(property_info, the_filter_applies)
{
	property_info_test::gauge gauge;
	std::vector<std::string> seen;
	mf::for_each_property_info(gauge, [&seen](auto property, const auto&) { seen.emplace_back(property.name); }, mf::only<mf::save>);
	EXPECT_EQ(seen, (std::vector<std::string>{ "health" }));
}

namespace properties_shape_test
{
	struct root
	{
		[[=mf::property]] int root_value = 1;
	};

	struct mixed_bases : virtual root, properties_test::base
	{
		[[=mf::property]] int own = 0;
	};

	union with_property
	{
		[[=mf::property]] int a;
		float b;
	};

	struct clash_by_decoration
	{
		[[=mf::property]] int m_x = 0;
		[[=mf::property]] int x_ = 0;
	};

	struct quick_t : mf::save_t {};
	inline constexpr quick_t quick;

	struct grouped
	{
		[[=quick]] int fast = 0;
		[[=mf::save, =mf::config]] int both = 0;
		[[=mf::config]] int tuned = 0;
	};

	template <typename T>
	struct holder
	{
		[[=mf::property]] T value{};
	};

	namespace
	{
		struct in_unnamed_namespace
		{
			[[=mf::property]] int value = 0;
		};
	}

	class with_private
	{
	public:
		int secret() const { return m_secret; }

	private:
		[[=mf::property]] int m_secret = 1;
	};

	struct with_private_base : private root
	{
		[[=mf::property]] int own = 2;

		int inherited() const { return root_value; }
	};

	struct flexible
	{
		[[=mf::property]] int plain = 1;
		[[=mf::property]] mutable int changeable = 2;
	};

	constexpr int sum_at_compile_time()
	{
		properties_test::point point{ 3, 4 };
		int sum = 0;
		mf::for_each_property(point, [&sum](std::string_view, const int& value) { sum += value; });
		return sum;
	}

	struct without_properties
	{
		int value = 0;
	};

	struct [[=mf::properties]] marked_and_empty {};

	struct only_inherited : properties_test::point {};

	template <typename... Calls>
	struct overloaded_calls : Calls...
	{
		using Calls::operator()...;
	};

	struct static_call
	{
		static void operator()(std::string_view, const int&) {}
	};

	struct mutable_call
	{
		void operator()(std::string_view, int&) noexcept {}
	};

	struct converts_when_constant
	{
		void operator()(std::string_view, double& value) { value = 1.0; }
		void operator()(std::string_view, int) const {}
	};

	struct copies_for_a_temporary_name
	{
		void operator()(const std::string_view&, int& value) const { value = 0; }
		void operator()(std::string_view&&, int) const {}
	};

	class [[=mf::properties]] with_hidden_field
	{
		int hidden = 0;

	public:
		static constexpr std::meta::info hidden_field = ^^hidden;
	};

	struct urgent_t : mf::property_t {};
	inline constexpr urgent_t urgent;

	struct relaxed_t : mf::property_t
	{
		constexpr relaxed_t(mf::presence needed_value = mf::optional) noexcept : mf::property_t(needed_value) {}
	};
	inline constexpr relaxed_t relaxed;

	struct quickly_saved_t : mf::save_t {};
	inline constexpr quickly_saved_t quickly_saved;

	struct with_presence
	{
		[[=mf::property]] int plain = 0;
		[[=mf::property_t{ mf::optional }]] int plain_optional = 0;
		[[=mf::config]] int configured = 0;
		[[=mf::config_t{ mf::optional }]] int configured_optional = 0;
		[[=mf::save]] int saved = 0;
		[[=mf::save_t{ mf::required }]] int saved_required = 0;
		[[=mf::required_save]] int saved_required_short = 0;
		[[=mf::optional_config]] int configured_optional_short = 0;
		[[=mf::optional_property]] int plain_optional_short = 0;
		[[=urgent]] int own = 0;
		[[=urgent_t{ mf::optional }]] int own_optional = 0;
		[[=relaxed]] int own_relaxed = 0;
		[[=relaxed_t{ mf::required }]] int own_relaxed_required = 0;
		[[=quickly_saved]] int derived = 0;
		[[=mf::save, =mf::config]] int disagreeing = 0;
		[[=mf::save, =mf::required_save]] int twice_in_one_group = 0;
		[[=mf::save_t{ mf::required }, =mf::config]] int agreeing = 0;
		[[=mf::save, =mf::config_t{ mf::optional }]] int agreeing_optional = 0;
		int not_a_property = 0;
	};

	struct [[=mf::properties]] all_public
	{
		int first = 0;
	};

	template <typename G>
	consteval bool is_presence_rejected(std::meta::info member)
	{
		try
		{
			static_cast<void>(mf::presence_of<G>(member));
			return false;
		}
		catch (const std::meta::exception& error)
		{
			return std::string_view(error.what()).starts_with("multiform: ");
		}
	}

	consteval bool is_info_rejected(std::meta::info member)
	{
		try
		{
			return !mf::detail::is_checked_property(member);
		}
		catch (const std::meta::exception& error)
		{
			return std::string_view(error.what()).starts_with("multiform: ");
		}
	}

	inline constexpr auto takes_a_copy_of_anything = [](auto, auto) {};
	inline constexpr auto changes_anything = [](std::string_view, auto&) {};
	inline constexpr auto changes_anything_by_name = [](const auto&, auto&&) {};
	inline constexpr auto takes_one_more = [](std::string_view, int&, int = 0) {};
	inline constexpr auto returns_a_flag = [](std::string_view, int&) { return true; };
	inline constexpr overloaded_calls overloaded_by_value{ [](std::string_view, int) {}, [](std::string_view, double&) {} };
	inline constexpr overloaded_calls overloaded_by_reference{ [](std::string_view, int&) {}, [](std::string_view, double&) {} };
	inline constexpr auto takes_int = [](std::string_view, int) {};
	inline constexpr auto takes_const_int_ref = [](std::string_view, const int&) {};
	inline constexpr auto takes_anything = [](std::string_view, const auto&) {};
	void function_taking_long(std::string_view, long);
}

static_assert(properties_test::is_rejected<properties_shape_test::with_property>());
static_assert(properties_test::is_rejected<properties_shape_test::clash_by_decoration>());
static_assert(properties_test::is_rejected<void>());
static_assert(properties_test::is_rejected<properties_test::point*>());
static_assert(properties_test::is_rejected<properties_test::point&>());
static_assert(properties_test::is_rejected<properties_test::point[2]>());

static_assert(mf::property_count<properties_shape_test::mixed_bases> == 3);
static_assert(mf::property_count<properties_shape_test::grouped, mf::only<mf::save>> == 2);
static_assert(mf::property_count<properties_shape_test::grouped, mf::only<mf::config>> == 2);
static_assert(mf::property_count<properties_shape_test::grouped, mf::only<properties_shape_test::quick>> == 1);
static_assert(mf::property_count<properties_shape_test::grouped, mf::only<mf::save> && mf::only<mf::config>> == 1);
static_assert(mf::property_count<properties_shape_test::holder<int>> == 1);
static_assert(mf::property_count<properties_shape_test::in_unnamed_namespace> == 1);
static_assert(mf::property_count<const properties_shape_test::flexible> == 2);
static_assert(properties_shape_test::sum_at_compile_time() == 7);

static_assert(mf::detail::copies_value<decltype(properties_shape_test::takes_int), std::string_view, int&>);
static_assert(!mf::detail::copies_value<decltype(properties_shape_test::takes_int), std::string_view, const int&>);
static_assert(!mf::detail::copies_value<decltype(properties_shape_test::takes_const_int_ref), std::string_view, int&>);
static_assert(!mf::detail::copies_value<decltype(properties_shape_test::takes_anything), std::string_view, int&>);
static_assert(mf::detail::copies_value<decltype(properties_shape_test::takes_a_copy_of_anything), std::string_view, int&>);
static_assert(mf::detail::copies_value<decltype(properties_shape_test::takes_a_copy_of_anything), int, double&>);
static_assert(mf::detail::copies_value<decltype(properties_shape_test::overloaded_by_value), std::string_view, int&>);
static_assert(mf::detail::copies_value<decltype(&properties_shape_test::function_taking_long), std::string_view, long&>);

static_assert(mf::detail::takes_value_as_it_is<decltype(properties_shape_test::takes_int), std::string_view, const int&>);
static_assert(mf::detail::takes_value_as_it_is<decltype(properties_shape_test::takes_const_int_ref), std::string_view, int&>);
static_assert(mf::detail::takes_value_as_it_is<decltype(properties_shape_test::takes_anything), std::string_view, double&>);
static_assert(mf::detail::takes_value_as_it_is<decltype(properties_shape_test::changes_anything), std::string_view, double&>);
static_assert(mf::detail::takes_value_as_it_is<decltype(properties_shape_test::changes_anything), std::string_view, const double&>);
static_assert(mf::detail::takes_value_as_it_is<decltype(properties_shape_test::changes_anything_by_name), std::string_view, int&>);
static_assert(mf::detail::takes_value_as_it_is<decltype(properties_shape_test::overloaded_by_reference), std::string_view, double&>);
static_assert(mf::detail::takes_value_as_it_is<decltype(&properties_shape_test::function_taking_long), std::string_view, const long&>);
static_assert(mf::detail::takes_value_as_it_is<properties_shape_test::static_call, std::string_view, int&>);
static_assert(mf::detail::takes_value_as_it_is<properties_shape_test::mutable_call, std::string_view, int&>);

static_assert(!mf::detail::takes_value_as_it_is<decltype(properties_shape_test::takes_int), std::string_view, double&>);
static_assert(!mf::detail::takes_value_as_it_is<decltype(properties_shape_test::takes_const_int_ref), std::string_view, double&>);
static_assert(!mf::detail::takes_value_as_it_is<decltype(properties_shape_test::takes_int), std::string_view, bool&>);
static_assert(!mf::detail::takes_value_as_it_is<decltype(&properties_shape_test::function_taking_long), std::string_view, int&>);
static_assert(!mf::detail::takes_value_as_it_is<decltype(properties_shape_test::overloaded_by_value), std::string_view, short&>);
static_assert(!mf::detail::takes_value_as_it_is<decltype(properties_shape_test::takes_one_more), std::string_view, int&>);

static_assert(mf::detail::takes_value_as_it_is<properties_shape_test::converts_when_constant, std::string_view, double&>);
static_assert(!mf::detail::takes_value_as_it_is<const properties_shape_test::converts_when_constant, std::string_view, double&>);
static_assert(!mf::detail::takes_value_as_it_is<const properties_shape_test::mutable_call, std::string_view, int&>);
static_assert(mf::detail::takes_value_as_it_is<const properties_shape_test::copies_for_a_temporary_name, std::string_view, int&>);
static_assert(!mf::detail::copies_value<const properties_shape_test::copies_for_a_temporary_name, std::string_view, int&>);

static_assert(mf::property.needed == mf::required);
static_assert(mf::config.needed == mf::required);
static_assert(mf::save.needed == mf::optional);
static_assert(mf::save_t{ mf::required }.needed == mf::required);
static_assert(mf::config_t{ mf::optional }.needed == mf::optional);
static_assert(mf::save_t{ mf::presence::required }.needed == mf::presence::required);
static_assert(mf::save_t{}.needed == mf::presence::optional);
static_assert(mf::config_t{}.needed == mf::presence::required);
static_assert(mf::property_t{ mf::presence::optional }.needed == mf::presence::optional);
static_assert(properties_shape_test::urgent_t{ mf::optional }.needed == mf::optional);
static_assert(properties_shape_test::urgent_t{}.needed == mf::required);
static_assert(properties_shape_test::relaxed_t{}.needed == mf::optional);

static_assert(mf::presence_of(^^properties_shape_test::with_presence::plain) == mf::required);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::plain_optional) == mf::optional);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::configured) == mf::required);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::configured_optional) == mf::optional);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::saved) == mf::optional);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::saved_required) == mf::required);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::saved_required_short) == mf::required);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::configured_optional_short) == mf::optional);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::plain_optional_short) == mf::optional);
static_assert(std::same_as<decltype(mf::required_save), const mf::save_t>);
static_assert(std::same_as<decltype(mf::optional_config), const mf::config_t>);
static_assert(std::same_as<decltype(mf::optional_property), const mf::property_t>);
static_assert(mf::required_save.needed == mf::required);
static_assert(mf::optional_config.needed == mf::optional);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::own) == mf::required);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::own_optional) == mf::optional);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::own_relaxed) == mf::optional);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::own_relaxed_required) == mf::required);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::derived) == mf::optional);
static_assert(mf::presence_of<mf::save_t>(^^properties_shape_test::with_presence::derived) == mf::optional);
static_assert(mf::presence_of(^^properties_shape_test::all_public::first) == mf::required);

static_assert(mf::presence_of<mf::save_t>(^^properties_shape_test::with_presence::disagreeing) == mf::optional);
static_assert(mf::presence_of<mf::config_t>(^^properties_shape_test::with_presence::disagreeing) == mf::required);
static_assert(properties_shape_test::is_presence_rejected<mf::property_t>(^^properties_shape_test::with_presence::disagreeing));
static_assert(properties_shape_test::is_presence_rejected<mf::save_t>(^^properties_shape_test::with_presence::twice_in_one_group));
static_assert(properties_shape_test::is_presence_rejected<mf::property_t>(^^properties_shape_test::with_presence::twice_in_one_group));
static_assert(mf::presence_of(^^properties_shape_test::with_presence::agreeing) == mf::required);
static_assert(mf::presence_of(^^properties_shape_test::with_presence::agreeing_optional) == mf::optional);
static_assert(properties_shape_test::is_presence_rejected<mf::save_t>(^^properties_shape_test::with_presence::configured));
static_assert(properties_shape_test::is_presence_rejected<mf::save_t>(^^properties_shape_test::with_presence::not_a_property));

static_assert(mf::property_count<properties_shape_test::with_presence, mf::only<mf::save>> == 8);
static_assert(mf::property_count<properties_shape_test::with_presence, mf::only<mf::config>> == 6);
static_assert(mf::property_count<properties_shape_test::with_presence> == 18);

static_assert(properties_shape_test::is_info_rejected(properties_shape_test::with_hidden_field::hidden_field));
static_assert(properties_shape_test::is_info_rejected(^^properties_shape_test::without_properties::value));
static_assert(!properties_shape_test::is_info_rejected(^^properties_test::point::x));

static_assert(mf::detail::takes_value_as_it_is<decltype(properties_shape_test::function_taking_long), std::string_view, const long&>);
static_assert(!mf::detail::takes_value_as_it_is<decltype(properties_shape_test::function_taking_long), std::string_view, int&>);

static_assert(mf::detail::returns_value<decltype(properties_shape_test::returns_a_flag), std::string_view, int&>);
static_assert(!mf::detail::returns_value<decltype(properties_shape_test::takes_anything), std::string_view, int&>);

static_assert(mf::detail::is_visited_as_nothing(^^properties_shape_test::without_properties));
static_assert(!mf::detail::is_visited_as_nothing(^^properties_shape_test::marked_and_empty));
static_assert(!mf::detail::is_visited_as_nothing(^^properties_shape_test::only_inherited));
static_assert(!mf::detail::is_visited_as_nothing(^^properties_test::point));
static_assert(mf::property_count<properties_shape_test::without_properties> == 0);

static_assert(mf::detail::is_property(^^property_info_test::gauge::m_health));
static_assert(mf::detail::is_property(^^properties_test::point::x));
static_assert(!mf::detail::is_property(^^properties_shape_test::with_private::secret));
static_assert(!mf::detail::is_property(^^properties_test::marked_private_fields));
static_assert(!mf::detail::is_property(^^int));

TEST(properties, bases_come_first_in_declaration_order)
{
	properties_shape_test::mixed_bases object;
	std::vector<std::string> seen;
	mf::for_each_property(object, [&seen](std::string_view name, const auto&) { seen.emplace_back(name); });
	EXPECT_EQ(seen, (std::vector<std::string>{ "root_value", "id", "own" }));
}

TEST(properties, private_fields_and_private_bases_are_visited_and_writable)
{
	properties_shape_test::with_private hidden;
	mf::for_each_property(hidden, [](std::string_view, int& value) { value = 5; });
	EXPECT_EQ(hidden.secret(), 5);

	properties_shape_test::with_private_base derived;
	int visited = 0;
	mf::for_each_property(derived, [&visited](std::string_view, int& value) { value = 9; ++visited; });
	EXPECT_EQ(visited, 2);
	EXPECT_EQ(derived.inherited(), 9);
}

TEST(properties, a_const_object_gives_const_values_except_mutable_ones)
{
	const properties_shape_test::flexible object;
	int constant = 0;
	int writable = 0;
	mf::for_each_property(object, [&](std::string_view, auto& value)
	{
		if (std::is_const_v<std::remove_reference_t<decltype(value)>>)
		{
			++constant;
		}
		else
		{
			++writable;
		}
	});
	EXPECT_EQ(constant, 1);
	EXPECT_EQ(writable, 1);
}

namespace properties_shape_test
{
	inline int sum_seen_by_function = 0;

	void add_to_sum(std::string_view, const int& value) { sum_seen_by_function += value; }
}

TEST(properties, a_function_can_be_the_visitor)
{
	const properties_test::point value{ 3, 4 };
	properties_shape_test::sum_seen_by_function = 0;
	mf::for_each_property(value, properties_shape_test::add_to_sum);
	mf::for_each_property(value, &properties_shape_test::add_to_sum);
	EXPECT_EQ(properties_shape_test::sum_seen_by_function, 14);
}

TEST(properties, the_checked_overload_is_the_one_that_is_called)
{
	properties_test::point value{ 1, 2 };
	mf::for_each_property(value, properties_shape_test::copies_for_a_temporary_name{});
	EXPECT_EQ(value.x, 0);
	EXPECT_EQ(value.y, 0);
}

TEST(properties, a_temporary_object_is_visited_as_constant)
{
	bool every_value_is_constant = true;
	mf::for_each_property(properties_test::point{ 1, 2 }, [&every_value_is_constant](std::string_view, auto& value)
	{
		every_value_is_constant = every_value_is_constant && std::is_const_v<std::remove_reference_t<decltype(value)>>;
	});
	EXPECT_TRUE(every_value_is_constant);
}

TEST(properties, a_temporary_object_can_be_visited)
{
	int sum = 0;
	mf::for_each_property(properties_test::point{ 1, 2 }, [&sum](std::string_view, const int& value) { sum += value; });
	EXPECT_EQ(sum, 3);
}
