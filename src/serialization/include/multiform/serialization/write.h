#pragma once

#include <multiform/core/annotations.h>
#include <multiform/core/diagnostics.h>
#include <multiform/core/enums.h>
#include <multiform/core/naming.h>
#include <multiform/core/properties.h>
#include <multiform/serialization/path.h>
#include <multiform/serialization/value.h>

#include <expected>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace multiform::serialization
{
	enum class write_error
	{
		unknown_enumerator,
	};

	struct write_failure
	{
		write_error reason;
		path where;

		friend bool operator==(const write_failure&, const write_failure&) = default;
	};

	namespace detail
	{
		template <typename T>
		concept written_as_it_is = std::same_as<T, bool> || signed_number<T> || unsigned_number<T> || real_number<T> || text<T>;

		// A class that marks at least one of its fields as a property is written as a record.
		// property_count of a type that is not a class is a compile error, so the class is checked first.
		template <typename T>
		concept written_as_record = std::is_class_v<T> && property_count<T> != 0;

		template <typename Field>
		consteval std::string_view unsupported_message(std::meta::info member)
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
			else
			{
				reason = "serialization cannot write the type '" + std::string(std::meta::display_string_of(std::meta::dealias(^^Field))) + "' yet; it writes bool, integers, float, double, std::string, std::string_view, enums and classes with properties";
			}
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(member)) + "': " + reason);
		}

		consteval std::string_view nothing_selected_message(std::meta::info type)
		{
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(type)) + "': no property is selected, so nothing would be written; serialization writes the properties of the group mf::save unless another filter is given");
		}
	}

	// Writes the selected properties of an object into a value of the kind record.
	// The properties of the group mf::save are written unless another filter is given.
	// A property that is itself an object with properties becomes a record inside, written with the same filter.
	template <typename T, typename Filter = only_t<save_t>>
	[[nodiscard]] std::expected<value, write_failure> to_value(const T& source, Filter = {})
	{
		if constexpr (properties_of<T, Filter>().empty())
		{
			static_assert(false, detail::nothing_selected_message(^^T));
		}

		record result;
		template for (constexpr auto member : properties_of<T, Filter>())
		{
			using field = std::remove_cv_t<typename [: std::meta::type_of(member) :]>;
			if constexpr (detail::written_as_it_is<field>)
			{
				detail::record_access::append(result, property_name_of(member), value(source.[:member:]));
			}
			else if constexpr (std::is_enum_v<field>)
			{
				const auto name = enums::to_string(source.[:member:]);
				if (!name)
				{
					return std::unexpected(write_failure{ write_error::unknown_enumerator, path{ std::string(property_name_of(member)) } });
				}
				detail::record_access::append(result, property_name_of(member), value(*name));
			}
			else if constexpr (detail::written_as_record<field>)
			{
				auto inner = to_value(source.[:member:], Filter{});
				if (!inner)
				{
					inner.error().where.insert(inner.error().where.begin(), std::string(property_name_of(member)));
					return std::unexpected(std::move(inner.error()));
				}
				detail::record_access::append(result, property_name_of(member), std::move(*inner));
			}
			else
			{
				static_assert(false, detail::unsupported_message<field>(member));
			}
		}
		return value(std::move(result));
	}
}
