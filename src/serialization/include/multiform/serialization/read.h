#pragma once

#include <multiform/core/annotations.h>
#include <multiform/core/diagnostics.h>
#include <multiform/core/enums.h>
#include <multiform/core/naming.h>
#include <multiform/core/properties.h>
#include <multiform/serialization/collections.h>
#include <multiform/serialization/format.h>
#include <multiform/serialization/path.h>
#include <multiform/serialization/value.h>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <iterator>
#include <limits>
#include <meta>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <tuple>
#include <utility>
#include <vector>

namespace multiform::serialization
{
	enum class read_error
	{
		another_kind,
		missing_entry,
		unknown_entry,
		out_of_range,
		loses_precision,
		unknown_enumerator,
		another_size,
		duplicate_element,
		rejected,
	};

	struct read_failure
	{
		read_error reason;
		path where;

		friend bool operator==(const read_failure&, const read_failure&) = default;
	};

	namespace detail
	{
		template <typename T>
		concept read_from_record = std::is_class_v<T> && property_count<T> != 0;

		template <without_qualifiers Field>
		consteval std::string_view unreadable_message(std::meta::info member)
		{
			std::string reason;
			if constexpr (character<Field>)
			{
				reason = "a character is either a text or a small number, and serialization does not guess; use std::string for a text, std::int8_t or std::uint8_t for a number";
			}
			else if constexpr (std::same_as<Field, long double>)
			{
				reason = "a long double does not fit the real number of serialization::value without a loss; use double";
			}
			else if constexpr (std::same_as<Field, std::string_view>)
			{
				reason = "a std::string_view does not own its text, so there is nothing to read into; use std::string";
			}
			else if constexpr (is_optional_of_optional<Field>)
			{
				reason = "an optional of an optional has two ways to be empty and the tree has one null, so one of them would be lost; use one std::optional";
			}
			else if constexpr (collection_of<Field> == collection::unordered)
			{
				reason = "the order of the elements of an unordered container is not a part of its value, so two equal containers would give two different trees; use std::set or std::map";
			}
			else if constexpr (collection_of<Field> == collection::priority_queue)
			{
				reason = "a std::priority_queue keeps its elements in an order that depends on how they were added, so two equal queues would give two different trees; keep the elements in a std::multiset or a std::vector";
			}
			else
			{
				reason = "serialization cannot read the type '" + std::string(std::meta::display_string_of(std::meta::dealias(^^Field))) + "' yet; it reads bool, integers, float, double, std::string, enums, classes with properties, and the ordered containers, std::pair, std::tuple, std::stack, std::queue and std::optional of these";
			}
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(member)) + "': " + reason);
		}

		consteval std::string_view constant_message(std::meta::info member)
		{
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(member)) + "': a const field cannot be read into; remove const, or read a group that this property is not in");
		}

		consteval std::string_view constant_part_message(std::meta::info member, std::meta::info part)
		{
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(member)) + "': the type of the property holds '" + std::string(std::meta::display_string_of(part)) + "', which cannot be read into; remove the qualifier");
		}

		consteval std::string_view format_cannot_read_message(std::meta::info type)
		{
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(type)) + "': the format of the type cannot read it; the format needs a static function 'std::expected<T, mf::serialization::read_failure> read(const mf::serialization::value&)' with exactly this result");
		}

		consteval std::string_view throwing_move_message(std::meta::info member)
		{
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(member)) + "': update_from_value moves the property into the object after everything is read, and this step must not fail, so the move assignment of the type of the property must be noexcept");
		}

		consteval std::string_view nothing_to_read_message(std::meta::info type)
		{
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(type)) + "': no property is selected, so nothing would be read; serialization reads the properties of the group mf::save unless another group is named, as in from_value<T, mf::config_t>(tree)");
		}

		consteval std::string_view requirement_message(std::meta::info type, std::string_view requirement)
		{
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(type)) + "': " + std::string(requirement));
		}

		inline std::unexpected<read_failure> failed(read_error reason, std::string_view name)
		{
			return std::unexpected(read_failure{ reason, path{ std::string(name) } });
		}

		template <integer_number Number>
		std::expected<Number, read_error> integer_from(const value& given) noexcept
		{
			if (const auto number = given.as_integer())
			{
				if (std::in_range<Number>(*number))
				{
					return static_cast<Number>(*number);
				}
				return std::unexpected(read_error::out_of_range);
			}
			if (const auto number = given.as_unsigned_integer())
			{
				if (std::in_range<Number>(*number))
				{
					return static_cast<Number>(*number);
				}
				return std::unexpected(read_error::out_of_range);
			}
			return std::unexpected(read_error::another_kind);
		}

		inline constexpr std::uint64_t largest_exact_integer = std::uint64_t{ 1 } << std::numeric_limits<double>::digits;

		inline std::expected<double, read_error> double_from(const value& given) noexcept
		{
			if (const auto number = given.as_real())
			{
				return *number;
			}
			if (const auto number = given.as_integer())
			{
				const std::uint64_t size = *number < 0 ? std::uint64_t{ 0 } - static_cast<std::uint64_t>(*number) : static_cast<std::uint64_t>(*number);
				if (size > largest_exact_integer)
				{
					return std::unexpected(read_error::loses_precision);
				}
				return static_cast<double>(*number);
			}
			if (const auto number = given.as_unsigned_integer())
			{
				if (*number > largest_exact_integer)
				{
					return std::unexpected(read_error::loses_precision);
				}
				return static_cast<double>(*number);
			}
			return std::unexpected(read_error::another_kind);
		}

		inline std::expected<float, read_error> float_from(const value& given) noexcept
		{
			const auto number = double_from(given);
			if (!number)
			{
				return std::unexpected(number.error());
			}
			if (std::isnan(*number) || std::isinf(*number))
			{
				return static_cast<float>(*number);
			}
			if (std::fabs(*number) > static_cast<double>(std::numeric_limits<float>::max()))
			{
				return std::unexpected(read_error::out_of_range);
			}
			const float narrow = static_cast<float>(*number);
			if (static_cast<double>(narrow) != *number)
			{
				return std::unexpected(read_error::loses_precision);
			}
			return narrow;
		}

		template <typename T>
		concept read_from_one_value = std::same_as<T, bool> || integer_number<T> || real_number<T> || std::same_as<T, std::string> || std::is_enum_v<T>;

		template <read_from_one_value Field>
		std::expected<Field, read_error> one_value_from(const value& given)
		{
			const auto another_kind = [](value_error) { return read_error::another_kind; };
			if constexpr (std::same_as<Field, bool>)
			{
				return given.as_boolean().transform_error(another_kind);
			}
			else if constexpr (integer_number<Field>)
			{
				return integer_from<Field>(given);
			}
			else if constexpr (std::same_as<Field, float>)
			{
				return float_from(given);
			}
			else if constexpr (std::same_as<Field, double>)
			{
				return double_from(given);
			}
			else if constexpr (std::same_as<Field, std::string>)
			{
				return given.as_text().transform_error(another_kind).transform([](std::string_view text) { return std::string(text); });
			}
			else
			{
				return given.as_text().transform_error(another_kind).and_then([](std::string_view text)
				{
					return enums::from_string<Field>(text).transform_error([](enums::error) { return read_error::unknown_enumerator; });
				});
			}
		}

		inline const value* find_entry(std::span<const entry> entries, std::string_view name) noexcept
		{
			for (const entry& candidate : entries)
			{
				if (candidate.name == name)
				{
					return &candidate.content;
				}
			}
			return nullptr;
		}

		template <typename T, property_group Group>
		constexpr bool is_selected_property(std::string_view name) noexcept
		{
			template for (constexpr auto member : properties_of<T, only_t<Group>>())
			{
				if (name == property_name_of(member))
				{
					return true;
				}
			}
			return false;
		}

		inline std::unexpected<read_failure> inside(path_step step, read_failure&& failure)
		{
			failure.where.insert(failure.where.begin(), std::move(step));
			return std::unexpected(std::move(failure));
		}

		template <typename T>
		concept format_reads = requires(const value& tree) { { format_for<T>::read(tree) } -> std::same_as<std::expected<T, read_failure>>; };

		template <typename T>
		concept read_in_place = !has_format<T> && read_from_record<T>;

		template <typename T>
		inline constexpr bool is_read_alone = has_format<T> || read_from_one_value<T> || read_from_record<T>;

		template <bool creating, property_group Group, typename T>
			requires std::is_class_v<T> && without_qualifiers<T>
		std::expected<void, read_failure> read_into(T& target, const value& tree);

		template <property_group Group, without_qualifiers T>
		std::expected<T, read_failure> read_new(const value& tree);

		template <property_group Group, typename T, std::size_t... Index>
		std::expected<void, read_failure> read_tuple(T& target, std::span<const value> elements, std::index_sequence<Index...>)
		{
			std::expected<void, read_failure> done;
			const auto take = [&]<std::size_t Position>()
			{
				auto element = read_new<Group, std::tuple_element_t<Position, T>>(elements[Position]);
				if (!element)
				{
					done = inside(Position, std::move(element.error()));
					return false;
				}
				std::get<Position>(target) = std::move(*element);
				return true;
			};
			static_cast<void>((take.template operator()<Index>() && ...));
			return done;
		}

		template <property_group Group, without_qualifiers T>
		std::expected<T, read_failure> read_new(const value& tree)
		{
			if constexpr (has_format<T>)
			{
				if constexpr (!format_reads<T>)
				{
					static_assert(false, format_cannot_read_message(^^T));
				}
				else
				{
					return format_for<T>::read(tree);
				}
			}
			else if constexpr (read_from_one_value<T>)
			{
				return one_value_from<T>(tree).transform_error([](read_error reason) { return read_failure{ reason, {} }; });
			}
			else if constexpr (collection_of<T> == collection::adapter)
			{
				return read_new<Group, typename T::container_type>(tree).transform([](typename T::container_type&& elements) { return T(std::move(elements)); });
			}
			else if constexpr (collection_of<T> == collection::optional)
			{
				if (tree.kind() == value_kind::null)
				{
					return T();
				}
				return read_new<Group, typename T::value_type>(tree).transform([](typename T::value_type&& content) { return T(std::move(content)); });
			}
			else if constexpr (collection_of_elements<T>)
			{
				using element_type = typename element_read_into<T>::type;
				const auto elements = tree.as_array();
				if (!elements)
				{
					return std::unexpected(read_failure{ read_error::another_kind, {} });
				}
				std::vector<element_type> read;
				read.reserve(elements->size());
				for (std::size_t position = 0; position < elements->size(); ++position)
				{
					auto element = read_new<Group, element_type>((*elements)[position]);
					if (!element)
					{
						return inside(position, std::move(element.error()));
					}
					read.push_back(std::move(*element));
				}
				if constexpr (std::same_as<T, std::vector<element_type>>)
				{
					return read;
				}
				else if constexpr (collection_of_unique_elements<T>)
				{
					std::expected<T, read_failure> result(std::in_place);
					for (std::size_t position = 0; position < read.size(); ++position)
					{
						if (!result->insert(std::move(read[position])).second)
						{
							return std::unexpected(read_failure{ read_error::duplicate_element, { position } });
						}
					}
					return result;
				}
				else
				{
					return T(std::make_move_iterator(read.begin()), std::make_move_iterator(read.end()));
				}
			}
			else if constexpr (!std::default_initializable<T>)
			{
				static_assert(false, requirement_message(^^T, "serialization creates the object before it reads into it, so the type needs a default constructor"));
			}
			else if constexpr (read_from_record<T>)
			{
				std::expected<T, read_failure> result(std::in_place);
				if (auto done = read_into<true, Group>(*result, tree); !done)
				{
					return std::unexpected(std::move(done.error()));
				}
				return result;
			}
			else
			{
				const auto elements = tree.as_array();
				if (!elements)
				{
					return std::unexpected(read_failure{ read_error::another_kind, {} });
				}
				if (elements->size() != std::tuple_size_v<T>)
				{
					return std::unexpected(read_failure{ read_error::another_size, {} });
				}
				std::expected<T, read_failure> result(std::in_place);
				if constexpr (collection_of<T> == collection::array_of_fixed_size)
				{
					for (std::size_t position = 0; position < elements->size(); ++position)
					{
						auto element = read_new<Group, typename T::value_type>((*elements)[position]);
						if (!element)
						{
							return inside(position, std::move(element.error()));
						}
						(*result)[position] = std::move(*element);
					}
				}
				else if (auto done = read_tuple<Group>(*result, *elements, std::make_index_sequence<std::tuple_size_v<T>>{}); !done)
				{
					return std::unexpected(std::move(done.error()));
				}
				return result;
			}
		}

		template <bool creating, property_group Group, typename T>
			requires std::is_class_v<T> && without_qualifiers<T>
		std::expected<void, read_failure> read_into(T& target, const value& tree)
		{
			using Filter = only_t<Group>;
			if constexpr (properties_of<T, Filter>().empty())
			{
				static_assert(false, nothing_to_read_message(^^T));
			}

			const auto entries = tree.as_record();
			if (!entries)
			{
				return std::unexpected(read_failure{ read_error::another_kind, {} });
			}

			for (const entry& given : *entries)
			{
				if (!is_selected_property<T, Group>(given.name))
				{
					return failed(read_error::unknown_entry, given.name);
				}
			}

			template for (constexpr auto member : properties_of<T, Filter>())
			{
				using declared = typename [: std::meta::type_of(member) :];
				using field = std::remove_cv_t<declared>;
				constexpr std::string_view name = property_name_of(member);

				if constexpr (std::is_const_v<declared>)
				{
					static_assert(false, constant_message(member));
				}
				else if constexpr (constexpr std::meta::info unreadable = first_unsupported(^^field, ^^is_read_alone, true); unreadable != std::meta::info{})
				{
					if constexpr (std::meta::is_const_type(unreadable) || std::meta::is_volatile_type(unreadable))
					{
						static_assert(false, constant_part_message(member, unreadable));
					}
					else
					{
						static_assert(false, unreadable_message<typename [: unreadable :]>(member));
					}
				}
				else if (const value* given = find_entry(*entries, name); given == nullptr)
				{
					if constexpr (creating && presence_of<Group>(member) == presence::required)
					{
						return failed(read_error::missing_entry, name);
					}
				}
				else if constexpr (read_in_place<field>)
				{
					if (auto read = read_into<creating, Group>(target.[:member:], *given); !read)
					{
						return inside(std::string(name), std::move(read.error()));
					}
				}
				else
				{
					auto read = read_new<Group, field>(*given);
					if (!read)
					{
						return inside(std::string(name), std::move(read.error()));
					}
					target.[:member:] = std::move(*read);
				}
			}
			return {};
		}
	}

	namespace detail
	{
		template <property_group Group, typename T>
			requires std::is_class_v<T> && without_qualifiers<T>
		void move_named_properties(T& target, T& changed, const value& tree) noexcept
		{
			const auto entries = tree.as_record();
			template for (constexpr auto member : properties_of<T, only_t<Group>>())
			{
				using field = std::remove_cv_t<typename [: std::meta::type_of(member) :]>;
				if (const value* given = find_entry(*entries, property_name_of(member)); given != nullptr)
				{
					if constexpr (read_in_place<field>)
					{
						move_named_properties<Group>(target.[:member:], changed.[:member:], *given);
					}
					else
					{
						static_assert(std::is_nothrow_move_assignable_v<field>, throwing_move_message(member));
						target.[:member:] = std::move(changed.[:member:]);
					}
				}
			}
		}
	}

	template <typename T, detail::property_group Group = save_t>
	[[nodiscard]] std::expected<T, read_failure> from_value(const value& tree)
	{
		if constexpr (std::is_const_v<T> || std::is_volatile_v<T>)
		{
			static_assert(false, detail::requirement_message(^^T, "from_value creates a new value, so the type is written without const or volatile"));
		}
		else if constexpr (!std::is_class_v<T> || detail::has_format<T> || detail::read_from_one_value<T> || detail::collection_of<T> != detail::collection::none)
		{
			if constexpr (constexpr std::meta::info unreadable = detail::first_unsupported(^^T, ^^detail::is_read_alone, true); unreadable == std::meta::info{})
			{
				return detail::read_new<Group, T>(tree);
			}
			else if constexpr (std::meta::is_const_type(unreadable) || std::meta::is_volatile_type(unreadable))
			{
				static_assert(false, detail::constant_part_message(^^T, unreadable));
			}
			else
			{
				static_assert(false, detail::unreadable_message<typename [: unreadable :]>(^^T));
			}
		}
		else if constexpr (!std::default_initializable<T>)
		{
			static_assert(false, detail::requirement_message(^^T, "from_value creates the object before it reads into it, so the type needs a default constructor; to read into an object that exists use update_from_value"));
		}
		else
		{
			return detail::read_new<Group, T>(tree);
		}
	}

	template <detail::property_group Group = save_t, typename T>
	[[nodiscard]] std::expected<void, read_failure> update_from_value(T& target, const value& tree)
	{
		if constexpr (!std::is_class_v<T> || std::is_const_v<T> || std::is_volatile_v<T>)
		{
			static_assert(false, detail::requirement_message(^^T, "update_from_value changes an object of a class, and a constant object cannot be changed"));
		}
		else if constexpr (detail::has_format<T>)
		{
			static_assert(false, detail::requirement_message(^^T, "the type is written by its format as one value, so it cannot be changed in part; create it with from_value"));
		}
		else if constexpr (!std::copy_constructible<T>)
		{
			static_assert(false, detail::requirement_message(^^T, "update_from_value reads into a copy first, so that an error leaves the object as it was; the type needs a copy constructor"));
		}
		else
		{
			T changed(target);
			if (auto done = detail::read_into<false, Group>(changed, tree); !done)
			{
				return std::unexpected(std::move(done.error()));
			}
			detail::move_named_properties<Group>(target, changed, tree);
			return {};
		}
	}
}
