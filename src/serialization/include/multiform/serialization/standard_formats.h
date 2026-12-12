#pragma once

#include <multiform/core/annotations.h>
#include <multiform/serialization/format.h>
#include <multiform/serialization/read.h>
#include <multiform/serialization/value.h>
#include <multiform/serialization/write.h>

#include <array>
#include <bitset>
#include <chrono>
#include <complex>
#include <cstddef>
#include <exception>
#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

namespace multiform::serialization
{
	namespace detail
	{
		template <typename T>
		concept number_of_the_tree = integer_number<T> || real_number<T>;

		constexpr bool is_utf8(std::string_view text) noexcept
		{
			std::size_t position = 0;
			while (position < text.size())
			{
				const auto first = static_cast<unsigned char>(text[position]);
				std::size_t length = 0;
				char32_t point = 0;
				char32_t smallest = 0;
				if (first < 0x80)
				{
					++position;
					continue;
				}
				else if ((first & 0xE0) == 0xC0)
				{
					length = 2;
					point = first & 0x1Fu;
					smallest = 0x80;
				}
				else if ((first & 0xF0) == 0xE0)
				{
					length = 3;
					point = first & 0x0Fu;
					smallest = 0x800;
				}
				else if ((first & 0xF8) == 0xF0)
				{
					length = 4;
					point = first & 0x07u;
					smallest = 0x10000;
				}
				else
				{
					return false;
				}
				if (text.size() - position < length)
				{
					return false;
				}
				for (std::size_t offset = 1; offset < length; ++offset)
				{
					const auto next = static_cast<unsigned char>(text[position + offset]);
					if ((next & 0xC0) != 0x80)
					{
						return false;
					}
					point = (point << 6) | (next & 0x3Fu);
				}
				if (point < smallest || point > 0x10FFFF || (point >= 0xD800 && point <= 0xDFFF))
				{
					return false;
				}
				position += length;
			}
			return true;
		}
	}

	template <detail::number_of_the_tree Count, typename Period>
	struct format_of<std::chrono::duration<Count, Period>>
	{
		using duration = std::chrono::duration<Count, Period>;

		static std::expected<value, write_failure> write(const duration& source)
		{
			return value(source.count());
		}

		static std::expected<duration, read_failure> read(const value& tree)
		{
			return detail::read_new<property_t, Count>(tree).transform([](Count count) { return duration(count); });
		}
	};

	template <detail::real_number Part>
	struct format_of<std::complex<Part>>
	{
		static std::expected<value, write_failure> write(const std::complex<Part>& source)
		{
			return detail::written<property_t>(std::array<Part, 2>{ source.real(), source.imag() });
		}

		static std::expected<std::complex<Part>, read_failure> read(const value& tree)
		{
			return detail::read_new<property_t, std::array<Part, 2>>(tree).transform([](const std::array<Part, 2>& parts) { return std::complex<Part>(parts[0], parts[1]); });
		}
	};

	template <std::size_t Size>
	struct format_of<std::bitset<Size>>
	{
		static std::expected<value, write_failure> write(const std::bitset<Size>& source)
		{
			return value(source.to_string());
		}

		static std::expected<std::bitset<Size>, read_failure> read(const value& tree)
		{
			const auto text = tree.as_text();
			if (!text)
			{
				return std::unexpected(read_failure{ read_error::another_kind, {} });
			}
			if (text->size() != Size)
			{
				return std::unexpected(read_failure{ read_error::another_size, {} });
			}
			std::bitset<Size> result;
			for (std::size_t position = 0; position < Size; ++position)
			{
				const char digit = (*text)[position];
				if (digit != '0' && digit != '1')
				{
					return std::unexpected(read_failure{ read_error::rejected, {} });
				}
				result.set(Size - 1 - position, digit == '1');
			}
			return result;
		}
	};

	template <>
	struct format_of<std::filesystem::path>
	{
		static std::expected<value, write_failure> write(const std::filesystem::path& source)
		{
			try
			{
				const std::u8string text = source.generic_u8string();
				return value(std::string(text.begin(), text.end()));
			}
			catch (const std::exception&)
			{
				return std::unexpected(write_failure{ write_error::rejected, {} });
			}
		}

		static std::expected<std::filesystem::path, read_failure> read(const value& tree)
		{
			const auto text = tree.as_text();
			if (!text)
			{
				return std::unexpected(read_failure{ read_error::another_kind, {} });
			}
			if (!detail::is_utf8(*text))
			{
				return std::unexpected(read_failure{ read_error::rejected, {} });
			}
			try
			{
				return std::filesystem::path(std::u8string(text->begin(), text->end()));
			}
			catch (const std::exception&)
			{
				return std::unexpected(read_failure{ read_error::rejected, {} });
			}
		}
	};
}
