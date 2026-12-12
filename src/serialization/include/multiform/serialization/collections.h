#pragma once

#include <array>
#include <cstddef>
#include <deque>
#include <forward_list>
#include <list>
#include <map>
#include <meta>
#include <optional>
#include <queue>
#include <set>
#include <stack>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace multiform::serialization::detail
{
	enum class collection
	{
		none,
		sequence,
		set,
		set_of_unique,
		map,
		map_of_unique,
		array_of_fixed_size,
		tuple,
		adapter,
		optional,
		unordered,
		priority_queue,
	};

	template <typename T>
	inline constexpr collection collection_of = collection::none;

	template <typename E, typename A>
	inline constexpr collection collection_of<std::vector<E, A>> = collection::sequence;

	template <typename E, typename A>
	inline constexpr collection collection_of<std::deque<E, A>> = collection::sequence;

	template <typename E, typename A>
	inline constexpr collection collection_of<std::list<E, A>> = collection::sequence;

	template <typename E, typename A>
	inline constexpr collection collection_of<std::forward_list<E, A>> = collection::sequence;

	template <typename K, typename C, typename A>
	inline constexpr collection collection_of<std::multiset<K, C, A>> = collection::set;

	template <typename K, typename C, typename A>
	inline constexpr collection collection_of<std::set<K, C, A>> = collection::set_of_unique;

	template <typename K, typename V, typename C, typename A>
	inline constexpr collection collection_of<std::multimap<K, V, C, A>> = collection::map;

	template <typename K, typename V, typename C, typename A>
	inline constexpr collection collection_of<std::map<K, V, C, A>> = collection::map_of_unique;

	template <typename E, std::size_t N>
	inline constexpr collection collection_of<std::array<E, N>> = collection::array_of_fixed_size;

	template <typename First, typename Second>
	inline constexpr collection collection_of<std::pair<First, Second>> = collection::tuple;

	template <typename... Elements>
	inline constexpr collection collection_of<std::tuple<Elements...>> = collection::tuple;

	template <typename E, typename C>
	inline constexpr collection collection_of<std::stack<E, C>> = collection::adapter;

	template <typename E, typename C>
	inline constexpr collection collection_of<std::queue<E, C>> = collection::adapter;

	template <typename K, typename H, typename E, typename A>
	inline constexpr collection collection_of<std::unordered_set<K, H, E, A>> = collection::unordered;

	template <typename K, typename H, typename E, typename A>
	inline constexpr collection collection_of<std::unordered_multiset<K, H, E, A>> = collection::unordered;

	template <typename K, typename V, typename H, typename E, typename A>
	inline constexpr collection collection_of<std::unordered_map<K, V, H, E, A>> = collection::unordered;

	template <typename K, typename V, typename H, typename E, typename A>
	inline constexpr collection collection_of<std::unordered_multimap<K, V, H, E, A>> = collection::unordered;

	template <typename E, typename C, typename L>
	inline constexpr collection collection_of<std::priority_queue<E, C, L>> = collection::priority_queue;

	template <typename T>
	inline constexpr collection collection_of<std::optional<T>> = collection::optional;

	template <typename T>
	inline constexpr bool is_optional_of_optional = false;

	template <typename T>
	inline constexpr bool is_optional_of_optional<std::optional<std::optional<T>>> = true;

	template <typename T>
	concept collection_of_elements = collection_of<T> == collection::sequence || collection_of<T> == collection::set || collection_of<T> == collection::set_of_unique || collection_of<T> == collection::map || collection_of<T> == collection::map_of_unique;

	template <typename T>
	concept collection_of_unique_elements = collection_of<T> == collection::set_of_unique || collection_of<T> == collection::map_of_unique;

	template <typename T>
	struct element_read_into
	{
		using type = typename T::value_type;
	};

	template <typename T>
		requires(collection_of<T> == collection::map || collection_of<T> == collection::map_of_unique)
	struct element_read_into<T>
	{
		using type = std::pair<typename T::key_type, typename T::mapped_type>;
	};

	template <typename Adapter>
	struct container_inside : Adapter
	{
		static const typename Adapter::container_type& of(const Adapter& adapter) noexcept
		{
			return adapter.*&container_inside::c;
		}
	};

	consteval collection collection_of_type(std::meta::info type)
	{
		return std::meta::extract<collection>(std::meta::substitute(^^collection_of, { type }));
	}

	consteval std::vector<std::meta::info> parts_of(std::meta::info type)
	{
		const std::vector<std::meta::info> arguments = std::meta::template_arguments_of(type);
		switch (collection_of_type(type))
		{
			case collection::sequence:
			case collection::set:
			case collection::set_of_unique:
			case collection::array_of_fixed_size:
			case collection::optional:
				return { arguments[0] };
			case collection::map:
			case collection::map_of_unique:
				return { arguments[0], arguments[1] };
			case collection::tuple:
				return arguments;
			case collection::adapter:
				return { arguments[1] };
			default:
				return {};
		}
	}

	consteval std::meta::info first_unsupported(std::meta::info type, std::meta::info is_supported_alone, bool for_reading)
	{
		type = std::meta::dealias(type);
		if (std::meta::is_const_type(type) || std::meta::is_volatile_type(type))
		{
			if (for_reading)
			{
				return type;
			}
			type = std::meta::remove_cv(type);
		}
		if (std::meta::extract<bool>(std::meta::substitute(is_supported_alone, { type })))
		{
			return {};
		}
		const collection kind = collection_of_type(type);
		if (kind == collection::none || kind == collection::unordered || kind == collection::priority_queue)
		{
			return type;
		}
		if (std::meta::extract<bool>(std::meta::substitute(^^is_optional_of_optional, { type })))
		{
			return type;
		}
		for (const std::meta::info part : parts_of(type))
		{
			if (kind == collection::adapter && collection_of_type(std::meta::dealias(part)) != collection::sequence)
			{
				return type;
			}
			if (const std::meta::info found = first_unsupported(part, is_supported_alone, for_reading); found != std::meta::info{})
			{
				return found;
			}
		}
		return {};
	}
}
