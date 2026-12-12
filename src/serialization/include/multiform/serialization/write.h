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

#include <cstddef>
#include <expected>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <tuple>
#include <utility>
#include <vector>

namespace multiform::serialization
{
	enum class write_error
	{
		unknown_enumerator,
		rejected,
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
		concept written_as_it_is = std::same_as<T, bool> || integer_number<T> || real_number<T> || text<T>;

		template <typename T>
		concept written_as_record = std::is_class_v<T> && property_count<T> != 0;

		template <typename T>
		concept format_writes = requires(const T& source) { { format_for<T>::write(source) } -> std::same_as<std::expected<value, write_failure>>; };

		template <typename T>
		inline constexpr bool is_written_alone = has_format<T> || written_as_it_is<T> || std::is_enum_v<T> || written_as_record<T>;

		template <without_qualifiers Field>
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
				reason = "serialization cannot write the type '" + std::string(std::meta::display_string_of(std::meta::dealias(^^Field))) + "' yet; it writes bool, integers, float, double, std::string, std::string_view, enums, classes with properties, and the ordered containers, std::pair, std::tuple, std::stack, std::queue and std::optional of these";
			}
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(member)) + "': " + reason);
		}

		consteval std::string_view format_cannot_write_message(std::meta::info type)
		{
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(type)) + "': the format of the type cannot write it; the format needs a static function 'std::expected<mf::serialization::value, mf::serialization::write_failure> write(const T&)' with exactly this result");
		}

		consteval std::string_view nothing_selected_message(std::meta::info type)
		{
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(type)) + "': no property is selected, so nothing would be written; serialization writes the properties of the group mf::save unless another group is named, as in to_value<mf::config_t>(object)");
		}

		inline std::unexpected<write_failure> inside(path_step step, write_failure&& failure)
		{
			failure.where.insert(failure.where.begin(), std::move(step));
			return std::unexpected(std::move(failure));
		}

		template <property_group Group, typename T>
		std::expected<value, write_failure> written(const T& source);

		template <property_group Group, typename T>
		std::expected<value, write_failure> written_record(const T& source)
		{
			using Filter = only_t<Group>;
			if constexpr (properties_of<T, Filter>().empty())
			{
				static_assert(false, nothing_selected_message(^^T));
			}

			record result;
			template for (constexpr auto member : properties_of<T, Filter>())
			{
				using field = std::remove_cv_t<typename [: std::meta::type_of(member) :]>;
				constexpr std::meta::info unsupported = first_unsupported(^^field, ^^is_written_alone, false);
				if constexpr (unsupported != std::meta::info{})
				{
					static_assert(false, unsupported_message<typename [: unsupported :]>(member));
				}
				else
				{
					auto content = written<Group>(source.[:member:]);
					if (!content)
					{
						return inside(std::string(property_name_of(member)), std::move(content.error()));
					}
					record_access::append(result, property_name_of(member), std::move(*content));
				}
			}
			return value(std::move(result));
		}

		template <property_group Group, typename T, std::size_t... Index>
		std::expected<value, write_failure> written_tuple(const T& source, std::index_sequence<Index...>)
		{
			value::array elements;
			elements.reserve(sizeof...(Index));
			std::expected<void, write_failure> done;
			const auto add = [&](std::size_t position, const auto& element)
			{
				auto content = written<Group>(element);
				if (!content)
				{
					done = inside(position, std::move(content.error()));
					return false;
				}
				elements.push_back(std::move(*content));
				return true;
			};
			static_cast<void>((add(Index, std::get<Index>(source)) && ...));
			if (!done)
			{
				return std::unexpected(std::move(done.error()));
			}
			return value(std::move(elements));
		}

		template <property_group Group, typename T>
		std::expected<value, write_failure> written(const T& source)
		{
			if constexpr (has_format<T>)
			{
				if constexpr (!format_writes<T>)
				{
					static_assert(false, format_cannot_write_message(^^T));
				}
				else
				{
					return format_for<T>::write(source);
				}
			}
			else if constexpr (written_as_it_is<T>)
			{
				return value(source);
			}
			else if constexpr (std::is_enum_v<T>)
			{
				const auto name = enums::to_string(source);
				if (!name)
				{
					return std::unexpected(write_failure{ write_error::unknown_enumerator, {} });
				}
				return value(*name);
			}
			else if constexpr (written_as_record<T>)
			{
				return written_record<Group>(source);
			}
			else if constexpr (collection_of<T> == collection::adapter)
			{
				return written<Group>(container_inside<T>::of(source));
			}
			else if constexpr (collection_of<T> == collection::optional)
			{
				if (!source.has_value())
				{
					return value();
				}
				return written<Group>(*source);
			}
			else if constexpr (collection_of<T> == collection::tuple)
			{
				return written_tuple<Group>(source, std::make_index_sequence<std::tuple_size_v<T>>{});
			}
			else
			{
				value::array elements;
				std::size_t position = 0;
				for (const auto& element : source)
				{
					auto content = written<Group>(element);
					if (!content)
					{
						return inside(position, std::move(content.error()));
					}
					elements.push_back(std::move(*content));
					++position;
				}
				return value(std::move(elements));
			}
		}
	}

	template <detail::property_group Group = save_t, typename T>
	[[nodiscard]] std::expected<value, write_failure> to_value(const T& source)
	{
		if constexpr (std::is_class_v<T> && !detail::is_written_alone<T> && detail::collection_of<T> == detail::collection::none)
		{
			return detail::written_record<Group>(source);
		}
		else if constexpr (constexpr std::meta::info unsupported = detail::first_unsupported(^^T, ^^detail::is_written_alone, false); unsupported != std::meta::info{})
		{
			static_assert(false, detail::unsupported_message<typename [: unsupported :]>(^^T));
		}
		else
		{
			return detail::written<Group>(source);
		}
	}
}
