#pragma once

#include <multiform/core/diagnostics.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace multiform::serialization
{
	using path_step = std::variant<std::string, std::size_t>;

	using path = std::vector<path_step>;

	namespace detail
	{
		constexpr bool is_plain_name(std::string_view name) noexcept
		{
			return !name.empty() && name.find_first_of(".[]\"\\") == std::string_view::npos;
		}
	}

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
