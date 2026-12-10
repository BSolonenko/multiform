#pragma once

#include <meta>
#include <string>
#include <string_view>

#pragma GCC diagnostic error "-Wattributes"

namespace multiform::detail
{
	consteval std::u8string to_u8(std::string_view text)
	{
		std::u8string result;
		for (const char symbol : text)
		{
			result += static_cast<char8_t>(symbol);
		}
		return result;
	}

	[[noreturn]] consteval void fail(std::string_view message)
	{
		throw std::meta::exception(u8"multiform: " + to_u8(message), ^^::);
	}

	[[noreturn]] consteval void fail(std::meta::info where, std::string_view message)
	{
		throw std::meta::exception(u8"multiform: '" + std::u8string(std::meta::u8display_string_of(where)) + u8"': " + to_u8(message), where);
	}
}
