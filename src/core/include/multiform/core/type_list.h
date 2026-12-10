#pragma once

#include <multiform/core/diagnostics.h>

#include <cstddef>
#include <exception>
#include <iterator>
#include <ranges>
#include <span>

namespace multiform
{
	class type_info;

	namespace detail
	{
		struct type_info_access;
	}

	class type_list
	{
	public:
		class iterator
		{
		public:
			using value_type = type_info;
			using difference_type = std::ptrdiff_t;
			using reference = const type_info&;
			using pointer = const type_info*;
			using iterator_category = std::forward_iterator_tag;

			constexpr iterator() = default;

			[[nodiscard]] constexpr const type_info& operator*() const noexcept { return **m_position; }
			[[nodiscard]] constexpr const type_info* operator->() const noexcept { return *m_position; }

			constexpr iterator& operator++() noexcept
			{
				++m_position;
				return *this;
			}

			constexpr iterator operator++(int) noexcept
			{
				const iterator previous = *this;
				++m_position;
				return previous;
			}

			[[nodiscard]] constexpr bool operator==(const iterator&) const noexcept = default;

		private:
			friend class type_list;

			constexpr explicit iterator(const type_info* const* position) noexcept : m_position(position) {}

			const type_info* const* m_position = nullptr;
		};

		constexpr type_list() = default;

		[[nodiscard]] constexpr std::size_t size() const noexcept { return m_items.size(); }
		[[nodiscard]] constexpr bool empty() const noexcept { return m_items.empty(); }

		[[nodiscard]] constexpr const type_info& operator[](std::size_t index) const noexcept
		{
			if (index >= m_items.size())
			{
				std::terminate();
			}
			return *m_items[index];
		}

		[[nodiscard]] constexpr iterator begin() const noexcept { return iterator(m_items.data()); }
		[[nodiscard]] constexpr iterator end() const noexcept { return iterator(m_items.data() + m_items.size()); }

	private:
		friend struct detail::type_info_access;

		constexpr explicit type_list(std::span<const type_info* const> items) noexcept : m_items(items) {}

		std::span<const type_info* const> m_items;
	};
}

template <>
inline constexpr bool std::ranges::enable_borrowed_range<multiform::type_list> = true;
