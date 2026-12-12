#pragma once

#include <multiform/core/annotations.h>
#include <multiform/core/diagnostics.h>
#include <multiform/core/enums.h>
#include <multiform/core/naming.h>
#include <multiform/core/properties.h>
#include <multiform/serialization/path.h>
#include <multiform/serialization/value.h>

#include <cmath>
#include <concepts>
#include <cstdint>
#include <expected>
#include <limits>
#include <meta>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace multiform::serialization
{
	enum class read_error
	{
		another_kind,         // the value has a kind that the property does not take
		missing_entry,        // the record has no entry for a property that must be read
		unknown_entry,        // the record has an entry that is not one of the selected properties
		out_of_range,         // the number does not fit the type of the property
		loses_precision,      // the number cannot be stored in the type of the property exactly
		unknown_enumerator,   // the text is not the name of an enumerator
	};

	struct read_failure
	{
		read_error reason;
		path where;

		friend bool operator==(const read_failure&, const read_failure&) = default;
	};

	namespace detail
	{
		// A class that marks at least one of its fields as a property is read from a record.
		// property_count of a type that is not a class is a compile error, so the class is checked first.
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
			else
			{
				reason = "serialization cannot read the type '" + std::string(std::meta::display_string_of(std::meta::dealias(^^Field))) + "' yet; it reads bool, integers, float, double, std::string, enums and classes with properties";
			}
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(member)) + "': " + reason);
		}

		consteval std::string_view constant_message(std::meta::info member)
		{
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(member)) + "': a const field cannot be read into; remove const, or read a group that this property is not in");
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

		// An integer of either kind is taken when it fits; a real is never taken, even 3.0.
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

		// The largest integer up to which every integer is a double exactly: 2 to the power 53.
		inline constexpr std::uint64_t largest_exact_integer = std::uint64_t{ 1 } << std::numeric_limits<double>::digits;

		// A real is taken as it is. An integer is taken when the result is exactly the same number,
		// because a text format cannot tell 5 from 5.0.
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

		// What is read from a single value, as opposed to a record.
		template <typename T>
		concept read_from_one_value = std::same_as<T, bool> || integer_number<T> || real_number<T> || std::same_as<T, std::string> || std::is_enum_v<T>;

		// Nothing is converted between kinds: a boolean from a boolean, a text from a text,
		// an enum from the name of an enumerator; the numbers follow the rules above.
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

		// An error that happened inside the property with this name.
		inline std::unexpected<read_failure> inside(std::string_view name, read_failure&& failure)
		{
			failure.where.insert(failure.where.begin(), std::string(name));
			return std::unexpected(std::move(failure));
		}

		// Reads into an object that nobody else sees yet: after an error the object is half changed.
		// When an object is created a required property must have an entry; in an update no property must.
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
				else if constexpr (!read_from_one_value<field> && !read_from_record<field>)
				{
					static_assert(false, unreadable_message<field>(member));
				}
				else if (const value* given = find_entry(*entries, name); given == nullptr)
				{
					if constexpr (creating && presence_of<Group>(member) == presence::required)
					{
						return failed(read_error::missing_entry, name);
					}
				}
				else if constexpr (read_from_record<field>)
				{
					if (auto read = read_into<creating, Group>(target.[:member:], *given); !read)
					{
						return inside(name, std::move(read.error()));
					}
				}
				else
				{
					auto read = one_value_from<field>(*given);
					if (!read)
					{
						return failed(read.error(), name);
					}
					target.[:member:] = std::move(*read);
				}
			}
			return {};
		}
	}

	// Creates an object from a record. The record must have an entry for every selected property that
	// is required, and no entry that is not a selected property. A property without an entry, and a
	// property that is not selected, keep the value the type gives them by default.
	// The properties of the group mf::save are read unless another group is named: from_value<T, mf::config_t>(tree).
	// Whether a property is required is said by that group: mf::config is, mf::save is not,
	// and a field can say otherwise: [[=mf::required_save]], [[=mf::optional_config]].
	template <typename T, detail::property_group Group = save_t>
	[[nodiscard]] std::expected<T, read_failure> from_value(const value& tree)
	{
		if constexpr (!std::is_class_v<T> || std::is_const_v<T> || std::is_volatile_v<T>)
		{
			static_assert(false, detail::requirement_message(^^T, "from_value creates an object of a class, written without const or volatile"));
		}
		else if constexpr (!std::default_initializable<T>)
		{
			static_assert(false, detail::requirement_message(^^T, "from_value creates the object before it reads into it, so the type needs a default constructor; to read into an object that exists use update_from_value"));
		}
		else
		{
			std::expected<T, read_failure> result(std::in_place);
			if (auto done = detail::read_into<true, Group>(*result, tree); !done)
			{
				return std::unexpected(std::move(done.error()));
			}
			return result;
		}
	}

	// Changes an object that exists. Every entry of the record must be a selected property; a selected
	// property without an entry keeps its value. Either every entry is applied or the object is not changed.
	// The group is named first: update_from_value<owner_write_t>(account, tree).
	template <detail::property_group Group = save_t, typename T>
	[[nodiscard]] std::expected<void, read_failure> update_from_value(T& target, const value& tree)
	{
		if constexpr (!std::is_class_v<T> || std::is_const_v<T> || std::is_volatile_v<T>)
		{
			static_assert(false, detail::requirement_message(^^T, "update_from_value changes an object of a class, and a constant object cannot be changed"));
		}
		else if constexpr (!std::copy_constructible<T> || !std::is_move_assignable_v<T>)
		{
			static_assert(false, detail::requirement_message(^^T, "update_from_value changes a copy and puts it back, so that an error leaves the object as it was; the type needs a copy constructor and a move assignment"));
		}
		else
		{
			T changed(target);
			if (auto done = detail::read_into<false, Group>(changed, tree); !done)
			{
				return std::unexpected(std::move(done.error()));
			}
			target = std::move(changed);
			return {};
		}
	}
}
