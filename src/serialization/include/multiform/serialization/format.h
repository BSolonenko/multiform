#pragma once

#include <multiform/core/diagnostics.h>

#include <meta>
#include <vector>

namespace multiform::serialization
{
	template <typename T>
	struct format_of
	{
		using not_given = void;
	};

	template <typename Format>
	struct written_as_t {};

	template <typename Format>
	inline constexpr written_as_t<Format> written_as{};

	namespace detail
	{
		template <typename T>
		inline constexpr bool has_format_of = !requires { typename format_of<T>::not_given; };

		consteval std::vector<std::meta::info> formats_named_on(std::meta::info type)
		{
			std::vector<std::meta::info> result;
			if (!std::meta::is_class_type(type) && !std::meta::is_enum_type(type))
			{
				return result;
			}
			for (const std::meta::info annotation : std::meta::annotations_of(type))
			{
				const std::meta::info annotation_type = std::meta::remove_cv(std::meta::type_of(annotation));
				if (std::meta::has_template_arguments(annotation_type) && std::meta::template_of(annotation_type) == ^^written_as_t)
				{
					result.push_back(std::meta::template_arguments_of(annotation_type)[0]);
				}
			}
			return result;
		}

		consteval std::meta::info format_type_of(std::meta::info type)
		{
			type = std::meta::dealias(type);
			const std::vector<std::meta::info> named = formats_named_on(type);
			const bool specialized = std::meta::extract<bool>(std::meta::substitute(^^has_format_of, { type }));
			if (named.size() > 1)
			{
				multiform::detail::fail(type, "the type names two formats with mf::serialization::written_as; a type is written in one way, so leave one");
			}
			if (named.size() == 1 && specialized)
			{
				multiform::detail::fail(type, "the type names a format with mf::serialization::written_as and has a specialization of mf::serialization::format_of too; a type is written in one way, so leave one");
			}
			if (named.size() == 1)
			{
				return named[0];
			}
			if (specialized)
			{
				return std::meta::substitute(^^format_of, { type });
			}
			return {};
		}

		template <typename T>
		inline constexpr bool has_format = format_type_of(^^T) != std::meta::info{};

		template <typename T>
		using format_for = typename [: format_type_of(^^T) :];
	}
}
