#pragma once

#include <multiform/core/naming.h>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace multiform::enums
{
	enum class error
	{
		unknown_value,
		unknown_name,
	};

	namespace detail
	{
		consteval std::size_t count_enumerators(std::meta::info type)
		{
			if (!std::meta::is_enum_type(type))
			{
				multiform::detail::fail(type, "multiform::enums works with enums only");
			}
			if (!std::meta::is_enumerable_type(type))
			{
				multiform::detail::fail(type, "the enum is only declared here, so its enumerators are not known yet; use it after the definition of the enum");
			}
			multiform::detail::check_annotations(type);
			for (std::meta::info enumerator : std::meta::enumerators_of(type))
			{
				multiform::detail::check_annotations(enumerator);
			}
			return std::meta::enumerators_of(type).size();
		}
	}

	template <typename E>
	inline constexpr std::size_t count = detail::count_enumerators(^^E);

	consteval std::string_view enumerator_name_of(std::meta::info enumerator)
	{
		if (!std::meta::is_enumerator(enumerator))
		{
			multiform::detail::fail(enumerator, "enumerator_name_of takes an enumerator");
		}
		multiform::detail::check_annotations(std::meta::parent_of(enumerator));
		multiform::detail::check_annotations(enumerator);
		if (const auto renamed = annotation_of<rename>(enumerator))
		{
			return renamed->value;
		}
		return std::meta::identifier_of(enumerator);
	}

	namespace detail
	{
		template <typename E>
		consteval std::array<std::remove_cv_t<E>, count<E>> collect_values()
		{
			std::array<std::remove_cv_t<E>, count<E>> result{};
			std::size_t index = 0;
			for (std::meta::info enumerator : std::meta::enumerators_of(^^E))
			{
				result[index++] = std::meta::extract<std::remove_cv_t<E>>(enumerator);
			}
			return result;
		}

		template <typename E>
		consteval std::array<std::string_view, count<E>> collect_names()
		{
			std::array<std::string_view, count<E>> result{};
			std::size_t index = 0;
			for (std::meta::info enumerator : std::meta::enumerators_of(^^E))
			{
				result[index++] = enumerator_name_of(enumerator);
			}
			const auto enumerators = std::meta::enumerators_of(^^E);
			for (std::size_t renamed = 0; renamed < enumerators.size(); ++renamed)
			{
				if (!has_annotation<rename>(enumerators[renamed]))
				{
					continue;
				}
				for (std::size_t other = 0; other < enumerators.size(); ++other)
				{
					if (other != renamed && result[other] == result[renamed])
					{
						multiform::detail::fail(enumerators[renamed], "mf::rename gives the name '" + std::string(result[renamed]) + "', which is also the name of the enumerator '" + std::string(std::meta::identifier_of(enumerators[other])) + "'; choose another name");
					}
				}
			}
			return result;
		}
	}

	template <typename E>
	inline constexpr std::array<std::remove_cv_t<E>, count<E>> values = detail::collect_values<E>();

	template <typename E>
	inline constexpr std::array<std::string_view, count<E>> names = detail::collect_names<E>();

	template <typename E>
	[[nodiscard]] constexpr bool contains(E value) noexcept
	{
		if constexpr (std::is_enum_v<E>)
		{
			for (const E known : values<E>)
			{
				if (std::to_underlying(known) == std::to_underlying(value))
				{
					return true;
				}
			}
			return false;
		}
		else
		{
			return count<E> != 0;
		}
	}

	namespace detail
	{
		template <std::integral A, std::integral B>
		constexpr bool same_number(A left, B right) noexcept
		{
			bool left_negative = false;
			bool right_negative = false;
			if constexpr (std::is_signed_v<A>)
			{
				left_negative = left < 0;
			}
			if constexpr (std::is_signed_v<B>)
			{
				right_negative = right < 0;
			}
			if (left_negative || right_negative)
			{
				return left_negative && right_negative && static_cast<std::intmax_t>(left) == static_cast<std::intmax_t>(right);
			}
			return static_cast<std::uintmax_t>(left) == static_cast<std::uintmax_t>(right);
		}
	}

	template <typename E, typename N>
		requires std::is_enum_v<E> && (!std::same_as<std::remove_cv_t<E>, std::remove_cv_t<N>>)
	[[nodiscard]] constexpr bool contains(N number) noexcept
	{
		if constexpr (sizeof(N) > sizeof(std::uintmax_t) || sizeof(std::underlying_type_t<E>) > sizeof(std::uintmax_t))
		{
			static_assert(false, "multiform: enums::contains<E>(number) does not take numbers wider than std::uintmax_t; compare with the values of enums::values<E> instead");
			return false;
		}
		else if constexpr (std::integral<N> && !std::same_as<N, bool>)
		{
			for (const E known : values<E>)
			{
				if (detail::same_number(std::to_underlying(known), number))
				{
					return true;
				}
			}
			return false;
		}
		else
		{
			static_assert(false, "multiform: enums::contains<E>(number) takes an integer other than bool; convert the value explicitly, for example with std::to_underlying for a value of another enum");
			return false;
		}
	}

	namespace detail
	{
		template <typename E>
		consteval bool check_unique_values()
		{
			const auto enumerators = std::meta::enumerators_of(^^E);
			std::vector<std::size_t> order(enumerators.size());
			for (std::size_t index = 0; index < order.size(); ++index)
			{
				order[index] = index;
			}
			const auto& all = values<E>;
			std::ranges::sort(order, [&all](std::size_t left, std::size_t right)
			{
				return std::to_underlying(all[left]) < std::to_underlying(all[right]) || (std::to_underlying(all[left]) == std::to_underlying(all[right]) && left < right);
			});
			for (std::size_t index = 1; index < order.size(); ++index)
			{
				if (std::to_underlying(all[order[index - 1]]) == std::to_underlying(all[order[index]]))
				{
					multiform::detail::fail(enumerators[order[index]], "has the same value as the enumerator '" + std::string(std::meta::identifier_of(enumerators[order[index - 1]])) + "', so enums::to_string cannot tell which name to return; it needs an enum whose enumerators all have different values");
				}
			}
			return true;
		}

		template <typename E>
		inline constexpr bool has_unique_values = check_unique_values<E>();
	}

	template <typename E>
	[[nodiscard]] constexpr std::expected<std::string_view, error> to_string(E value) noexcept
	{
		if constexpr (std::is_enum_v<E>)
		{
			static_cast<void>(detail::has_unique_values<std::remove_cv_t<E>>);
			for (std::size_t index = 0; index < count<E>; ++index)
			{
				if (std::to_underlying(values<E>[index]) == std::to_underlying(value))
				{
					return names<E>[index];
				}
			}
			return std::unexpected(error::unknown_value);
		}
		else
		{
			static_cast<void>(count<E>);
			return std::unexpected(error::unknown_value);
		}
	}

	template <typename E>
	[[nodiscard]] constexpr std::expected<E, error> from_string(std::string_view text) noexcept
	{
		for (std::size_t index = 0; index < count<E>; ++index)
		{
			if (names<E>[index] == text)
			{
				return values<E>[index];
			}
		}
		return std::unexpected(error::unknown_name);
	}
}
