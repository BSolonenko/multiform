#include <multiform/core/type_info.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <meta>
#include <ranges>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>

namespace mf = multiform;

namespace type_info_test
{
	struct base
	{
		virtual ~base() = default;
		virtual void run() = 0;
	};

	struct mixin {};

	struct player : base, mixin
	{
		void run() override {}
	};

	struct unrelated {};

	struct needs_argument
	{
		explicit needs_argument(int) {}
	};

	class private_constructor
	{
		private_constructor() = default;
	};
}

static_assert(!std::is_copy_constructible_v<mf::type_info>);
static_assert(!std::is_move_constructible_v<mf::type_info>);
static_assert(!std::is_copy_assignable_v<mf::type_info>);
static_assert(!std::is_move_assignable_v<mf::type_info>);

namespace type_info_test
{
	union variant
	{
		int number;
	};

	struct hidden_base : private mixin, protected unrelated {};

	template <typename T>
	struct counted : mixin {};

	struct through_template : counted<through_template>, unrelated {};

	struct only_declared;

	struct misplaced
	{
		[[=mf::properties]] int value = 0;
	};

	consteval bool is_described(std::meta::info type)
	{
		try
		{
			static_cast<void>(mf::detail::described_name_of(type));
			return true;
		}
		catch (const std::meta::exception& error)
		{
			if (!std::string_view(error.what()).starts_with("multiform: "))
			{
				throw;
			}
			return false;
		}
	}
}

static_assert(type_info_test::is_described(^^type_info_test::player));
static_assert(!type_info_test::is_described(^^const type_info_test::player));
static_assert(!type_info_test::is_described(^^volatile type_info_test::player));
static_assert(!type_info_test::is_described(^^int));
static_assert(!type_info_test::is_described(^^type_info_test::variant));
static_assert(!type_info_test::is_described(^^type_info_test::player*));

static_assert(!type_info_test::is_described(^^type_info_test::only_declared));
static_assert(!type_info_test::is_described(^^type_info_test::misplaced));
static_assert(type_info_test::is_described(^^type_info_test::counted<int>));
static_assert(mf::info_of<type_info_test::counted<int>>.name.empty());
static_assert(!mf::supports_type_name(^^type_info_test::counted<int>));
static_assert(mf::supports_type_name(^^type_info_test::player));
static_assert(!std::is_constructible_v<mf::type_info, std::string_view, bool, bool, mf::type_list>);

static_assert(mf::info_of<type_info_test::through_template>.bases.size() == 2);
static_assert(&mf::info_of<type_info_test::through_template>.bases[0] == &mf::info_of<type_info_test::counted<type_info_test::through_template>>);
static_assert(mf::info_of<type_info_test::through_template>.bases.begin()->name.empty());
static_assert(mf::info_of<type_info_test::through_template>.derives_from(mf::info_of<type_info_test::counted<type_info_test::through_template>>));
static_assert(mf::info_of<type_info_test::through_template>.derives_from(mf::info_of<type_info_test::mixin>));

static_assert(mf::info_of<type_info_test::hidden_base>.bases.empty());
static_assert(!mf::info_of<type_info_test::hidden_base>.derives_from(mf::info_of<type_info_test::mixin>));

static_assert(mf::info_of<type_info_test::player>.name == "type_info_test.player");
static_assert(mf::info_of<type_info_test::base>.bases.empty());
static_assert(mf::info_of<type_info_test::player>.bases.size() == 2);
static_assert(&mf::info_of<type_info_test::player>.bases[0] == &mf::info_of<type_info_test::base>);
static_assert(&mf::info_of<type_info_test::player>.bases[1] == &mf::info_of<type_info_test::mixin>);
static_assert(mf::info_of<type_info_test::base>.abstract);
static_assert(!mf::info_of<type_info_test::player>.abstract);

static_assert(mf::info_of<type_info_test::player>.default_constructible);
static_assert(mf::info_of<type_info_test::unrelated>.default_constructible);
static_assert(!mf::info_of<type_info_test::base>.default_constructible);
static_assert(!mf::info_of<type_info_test::needs_argument>.default_constructible);
static_assert(!mf::info_of<type_info_test::private_constructor>.default_constructible);

static_assert(mf::info_of<type_info_test::player>.derives_from(mf::info_of<type_info_test::player>));
static_assert(mf::info_of<type_info_test::player>.derives_from(mf::info_of<type_info_test::base>));
static_assert(mf::info_of<type_info_test::player>.derives_from(mf::info_of<type_info_test::mixin>));
static_assert(!mf::info_of<type_info_test::base>.derives_from(mf::info_of<type_info_test::player>));
static_assert(!mf::info_of<type_info_test::player>.derives_from(mf::info_of<type_info_test::unrelated>));

namespace type_info_shape_test
{
	struct root {};
	struct left : root {};
	struct right : root {};
	struct diamond : left, right {};

	struct virtual_left : virtual root {};
	struct virtual_right : virtual root {};
	struct virtual_diamond : virtual_left, virtual_right {};

	class private_by_default : root {};

	using root_alias = root;
	using const_root = const root;
	struct from_const_alias : const_root {};

	enum class color { red };

	struct [[=mf::type_name("shapes.named")]] named
	{
		struct inner {};
	};

	struct [[=mf::type_name("a"), =mf::type_name("b")]] named_twice {};

	template <typename T>
	struct [[=mf::type_name("shapes.box")]] named_template {};

	struct outer
	{
		struct inner
		{
			int value = 0;
		};

		static constexpr bool inner_is_described_inside = type_info_test::is_described(^^inner);
	};

	struct deleted_constructor
	{
		deleted_constructor() = delete;
	};

	class protected_constructor
	{
	protected:
		protected_constructor() = default;
	};

	struct const_member
	{
		const int value;
	};

	struct reference_member
	{
		int& value;
	};

	class private_destructor
	{
		~private_destructor() = default;
	};

	struct explicit_constructor
	{
		explicit explicit_constructor() = default;
	};

	struct default_arguments
	{
		default_arguments(int = 0) {}
	};

	struct aggregate
	{
		int value = 1;
	};

	struct abstract_child : type_info_test::base {};

	struct final_child final : type_info_test::base
	{
		void run() override {}
	};
}

namespace
{
	struct in_unnamed_namespace {};
	struct [[=mf::type_name("hidden")]] named_in_unnamed_namespace {};
}

static_assert(mf::info_of<type_info_shape_test::diamond>.bases.size() == 2);
static_assert(mf::info_of<type_info_shape_test::diamond>.derives_from(mf::info_of<type_info_shape_test::root>));
static_assert(mf::info_of<type_info_shape_test::virtual_diamond>.derives_from(mf::info_of<type_info_shape_test::root>));
static_assert(!mf::info_of<type_info_shape_test::diamond>.derives_from(mf::info_of<type_info_shape_test::virtual_left>));
static_assert(mf::info_of<type_info_shape_test::private_by_default>.bases.empty());
static_assert(mf::info_of<type_info_shape_test::left>.bases.begin().operator->() == &mf::info_of<type_info_shape_test::root_alias>);
static_assert(&mf::info_of<type_info_shape_test::from_const_alias>.bases[0] == &mf::info_of<type_info_shape_test::root>);

static_assert(!type_info_test::is_described(^^type_info_shape_test::color));
static_assert(!type_info_test::is_described(^^type_info_shape_test::root&));
static_assert(!type_info_test::is_described(^^type_info_shape_test::root[2]));
static_assert(!type_info_test::is_described(^^void()));
static_assert(!type_info_test::is_described(^^void));
static_assert(!type_info_test::is_described(^^type_info_shape_test::const_root));
static_assert(!type_info_test::is_described(^^type_info_shape_test::named_twice));
static_assert(!type_info_test::is_described(^^type_info_shape_test::named_template<int>));
static_assert(!type_info_test::is_described(^^named_in_unnamed_namespace));
static_assert(!type_info_shape_test::outer::inner_is_described_inside);
static_assert(type_info_test::is_described(^^type_info_shape_test::outer::inner));
static_assert(mf::info_of<type_info_shape_test::outer::inner>.default_constructible);

static_assert(mf::info_of<type_info_shape_test::named>.name == "shapes.named");
static_assert(mf::info_of<type_info_shape_test::named::inner>.name == "shapes.named.inner");
static_assert(mf::info_of<in_unnamed_namespace>.name.empty());

static_assert(!mf::info_of<type_info_shape_test::deleted_constructor>.default_constructible);
static_assert(!mf::info_of<type_info_shape_test::protected_constructor>.default_constructible);
static_assert(!mf::info_of<type_info_shape_test::const_member>.default_constructible);
static_assert(!mf::info_of<type_info_shape_test::reference_member>.default_constructible);
static_assert(!mf::info_of<type_info_shape_test::private_destructor>.default_constructible);
static_assert(mf::info_of<type_info_shape_test::explicit_constructor>.default_constructible);
static_assert(mf::info_of<type_info_shape_test::default_arguments>.default_constructible);
static_assert(mf::info_of<type_info_shape_test::aggregate>.default_constructible);
static_assert(mf::info_of<type_info_shape_test::abstract_child>.abstract);
static_assert(!mf::info_of<type_info_shape_test::final_child>.abstract);

static_assert(std::forward_iterator<mf::type_list::iterator>);
static_assert(std::ranges::forward_range<mf::type_list>);
static_assert(std::ranges::sized_range<mf::type_list>);
static_assert(std::ranges::borrowed_range<mf::type_list>);
static_assert(mf::type_list().empty());
static_assert(mf::type_list().begin() == mf::type_list().end());
static_assert(!std::is_constructible_v<mf::type_list, std::span<const mf::type_info* const>>);
static_assert(!std::is_constructible_v<mf::type_list::iterator, const mf::type_info* const*>);
static_assert(std::ranges::find_if(mf::info_of<type_info_test::player>.bases, [](const mf::type_info& base) { return !base.abstract; })->name == "type_info_test.mixin");

TEST(type_info, has_no_name_for_a_type_declared_in_a_function)
{
	struct local {};
	EXPECT_TRUE(mf::info_of<local>.name.empty());
	EXPECT_TRUE(mf::info_of<local>.default_constructible);
}

TEST(type_info, derives_from_works_at_run_time)
{
	const mf::type_info* derived = &mf::info_of<type_info_shape_test::virtual_diamond>;
	const mf::type_info* base = &mf::info_of<type_info_shape_test::root>;
	const mf::type_info* other = &mf::info_of<type_info_test::unrelated>;
	EXPECT_TRUE(derived->derives_from(*base));
	EXPECT_TRUE(derived->derives_from(*derived));
	EXPECT_FALSE(derived->derives_from(*other));
	EXPECT_FALSE(base->derives_from(*derived));
}

TEST(type_info, bases_are_walked_with_iterators)
{
	const mf::type_list bases = mf::info_of<type_info_test::player>.bases;
	auto position = bases.begin();
	const auto first = position++;
	EXPECT_EQ(&*first, &mf::info_of<type_info_test::base>);
	EXPECT_EQ(&*position, &mf::info_of<type_info_test::mixin>);
	EXPECT_EQ(++position, bases.end());
}

TEST(type_info, describes_the_type)
{
	EXPECT_EQ(mf::info_of<type_info_test::player>.name, "type_info_test.player");
}

TEST(type_info, is_one_object_per_type)
{
	const mf::type_info& player = mf::info_of<type_info_test::player>;
	const mf::type_info& first_base = player.bases[0];
	EXPECT_EQ(&first_base, &mf::info_of<type_info_test::base>);
	EXPECT_NE(&first_base, &player);
}

TEST(type_info, bases_are_iterated_as_references)
{
	std::vector<std::string_view> names;
	for (const mf::type_info& base : mf::info_of<type_info_test::player>.bases)
	{
		names.push_back(base.name);
	}
	EXPECT_EQ(names, (std::vector<std::string_view>{ "type_info_test.base", "type_info_test.mixin" }));
}
