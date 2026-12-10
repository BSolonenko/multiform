#pragma once

#include <multiform/core/diagnostics.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace multiform::serialization
{
	// One step from a value to a value inside it: the name of an entry of a record or the index of an element of an array.
	using path_step = std::variant<std::string, std::size_t>;

	// The way from the outermost value to the place of an error. An empty path is the outermost value itself.
	using path = std::vector<path_step>;

	namespace detail
	{
		constexpr bool is_plain_name(std::string_view name) noexcept
		{
			return !name.empty() && name.find_first_of(".[]\"\\") == std::string_view::npos;
		}
	}

	// A text for a person: "antenna.state", "items[2].price". A name that would make the text
	// ambiguous is written in brackets and quotes: the entry "a.b" is ["a.b"].
	[[nodiscard]] inline std::string to_string(const path& where)
	{
		std::string result;
		for (const path_step& step : where)
		{
			if (const std::size_t* index = std::get_if<std::size_t>(&step))
			{
				result += "[" + std::to_string(*index) + "]";
				continue;
			}
			const std::string& name = std::get<std::string>(step);
			if (detail::is_plain_name(name))
			{
				result += (result.empty() ? "" : ".") + name;
				continue;
			}
			result += "[\"";
			for (const char symbol : name)
			{
				if (symbol == '"' || symbol == '\\')
				{
					result += '\\';
				}
				result += symbol;
			}
			result += "\"]";
		}
		return result;
	}
}
