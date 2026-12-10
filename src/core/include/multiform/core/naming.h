#pragma once

#include <multiform/core/annotations.h>

#include <cstddef>
#include <meta>
#include <expected>
#include <string>
#include <string_view>
#include <vector>

namespace multiform
{
	namespace detail
	{
		constexpr std::string_view without_decoration(std::string_view name) noexcept
		{
			std::string_view bare = name;
			if (bare.starts_with("m_"))
			{
				bare.remove_prefix(2);
			}
			while (bare.starts_with('_'))
			{
				bare.remove_prefix(1);
			}
			while (bare.ends_with('_'))
			{
				bare.remove_suffix(1);
			}
			return bare;
		}

		consteval std::vector<std::meta::info> scopes_of(std::meta::info entity)
		{
			std::vector<std::meta::info> scopes;
			std::meta::info current = entity;
			while (current != ^^::)
			{
				scopes.push_back(current);
				current = std::meta::has_parent(current) ? std::meta::parent_of(current) : ^^::;
			}
			return scopes;
		}

		consteval std::string_view checked_type_name(std::meta::info type, std::string_view name)
		{
			if (name.starts_with('.') || name.ends_with('.') || name.contains(".."))
			{
				fail(type, "the name in mf::type_name is made of parts joined with '.', and a part cannot be empty");
			}
			return name;
		}

		consteval std::string_view qualified_name_of(std::meta::info entity)
		{
			const std::vector<std::meta::info> scopes = scopes_of(entity);
			std::vector<std::string> parts;
			bool rooted = false;
			for (std::size_t index = 0; index < scopes.size() && !rooted; ++index)
			{
				const std::meta::info scope = scopes[index];
				const bool can_be_named = index > 0 && std::meta::is_type(scope);
				const std::expected<type_name, annotation_error> named = can_be_named ? annotation_of<type_name>(scope) : std::expected<type_name, annotation_error>(std::unexpect, annotation_error::not_found);
				if (named)
				{
					parts.emplace_back(checked_type_name(scope, named->value));
					rooted = true;
				}
				else if (std::meta::has_identifier(scope))
				{
					parts.emplace_back(std::meta::identifier_of(scope));
				}
				else
				{
					fail(scope, "an unnamed type has no type name; give it a name");
				}
			}

			if (parts.empty())
			{
				fail(entity, "the entity has no qualified name");
			}
			std::string joined(parts.back());
			for (parts.pop_back(); !parts.empty(); parts.pop_back())
			{
				joined += '.';
				joined += parts.back();
			}
			return std::define_static_string(joined);
		}
	}

	consteval bool supports_type_name(std::meta::info entity)
	{
		if (!std::meta::is_type(entity))
		{
			return false;
		}
		const std::meta::info type = std::meta::remove_cv(std::meta::dealias(entity));
		const bool is_class = std::meta::is_class_type(type) || std::meta::is_union_type(type);
		if ((!is_class && !std::meta::is_enum_type(type)) || (is_class && !std::meta::is_complete_type(type)))
		{
			return false;
		}
		for (std::meta::info scope : detail::scopes_of(type))
		{
			if (std::meta::has_template_arguments(scope) || std::meta::is_function(scope) || !std::meta::has_identifier(scope))
			{
				return false;
			}
		}
		return true;
	}

	consteval std::string_view type_name_of(std::meta::info entity)
	{
		if (!std::meta::is_type(entity))
		{
			detail::fail(entity, "type_name_of takes a class or an enum");
		}
		detail::check_annotations(entity);
		const std::meta::info type = std::meta::remove_cv(std::meta::dealias(entity));
		const bool is_class = std::meta::is_class_type(type) || std::meta::is_union_type(type);
		if (!is_class && !std::meta::is_enum_type(type))
		{
			detail::fail(type, "only classes and enums have a type name");
		}
		for (std::meta::info scope : detail::scopes_of(type))
		{
			detail::check_annotations(scope);
			if (std::meta::has_template_arguments(scope))
			{
				detail::fail(type, "templates have no type name yet");
			}
			if (std::meta::is_function(scope))
			{
				detail::fail(type, "a type declared inside a function has no type name yet");
			}
			if (std::meta::is_namespace(scope) && !std::meta::has_identifier(scope))
			{
				detail::fail(type, "a type in an unnamed namespace has no type name: a type of another source file could get the same one; move it to a named namespace");
			}
		}
		if (is_class && !std::meta::is_complete_type(type))
		{
			detail::fail(type, "the class is only declared here; ask for its name after its definition");
		}
		if (const auto named = annotation_of<type_name>(type))
		{
			return detail::checked_type_name(type, named->value);
		}
		return detail::qualified_name_of(type);
	}

	template <typename T>
	inline constexpr std::string_view type_name_v = type_name_of(^^T);

	consteval std::string_view property_name_of(std::meta::info member)
	{
		if (!std::meta::is_nonstatic_data_member(member))
		{
			detail::fail(member, "property_name_of takes a non-static data member");
		}
		if (!std::meta::has_identifier(member))
		{
			detail::fail(member, "an unnamed member has no property name");
		}
		detail::check_annotations(member);
		if (const auto renamed = annotation_of<rename>(member))
		{
			return renamed->value;
		}
		const std::string_view written = std::meta::identifier_of(member);
		const std::string_view bare = detail::without_decoration(written);
		return bare.empty() ? written : bare;
	}
}
