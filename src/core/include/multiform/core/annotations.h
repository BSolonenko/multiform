#pragma once

#include <multiform/core/diagnostics.h>

#include <concepts>
#include <cstddef>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace multiform
{
	namespace detail
	{
		consteval const char* checked_name(std::string_view annotation, std::string_view text)
		{
			if (text.empty())
			{
				fail(std::string(annotation) + " needs a name that is not empty");
			}
			if (text.contains('\0'))
			{
				fail(std::string(annotation) + " needs a name without a zero character");
			}
			return std::define_static_string(text);
		}

		consteval std::string_view literal_text(std::string_view annotation, const char* text, std::size_t size)
		{
			if (text[size - 1] != '\0')
			{
				fail(std::string(annotation) + " got a character array that does not end with a zero character, so its last character would be dropped; pass a string literal or a std::string_view");
			}
			return std::string_view(text, size - 1);
		}
	}

	struct type_name
	{
		const char* const value;

		consteval type_name(std::string_view text) : value(detail::checked_name("mf::type_name", text)) {}

		template <std::size_t N>
		consteval type_name(const char (&text)[N]) : type_name(detail::literal_text("mf::type_name", text, N)) {}
	};

	struct rename
	{
		const char* const value;

		consteval rename(std::string_view text) : value(detail::checked_name("mf::rename", text)) {}

		template <std::size_t N>
		consteval rename(const char (&text)[N]) : rename(detail::literal_text("mf::rename", text, N)) {}
	};

	struct property_t {};

	inline constexpr property_t property;

	struct config_t : property_t {};

	inline constexpr config_t config;

	struct save_t : property_t {};

	inline constexpr save_t save;

	struct properties_t {};

	inline constexpr properties_t properties;

	namespace detail
	{
		consteval bool can_be_annotated(std::meta::info entity)
		{
			if (std::meta::is_nonstatic_data_member(entity))
			{
				return std::meta::has_identifier(entity) || !std::meta::is_bit_field(entity);
			}
			return std::meta::is_type(entity) || std::meta::is_type_alias(entity) || std::meta::is_variable(entity) || std::meta::is_function(entity) || std::meta::is_namespace(entity) || std::meta::is_enumerator(entity) || std::meta::is_base(entity) || std::meta::is_function_parameter(entity);
		}

		template <typename A>
		concept annotation_type = std::is_object_v<A> && std::same_as<A, std::remove_cv_t<A>> && requires { sizeof(A); };

		template <typename A>
		consteval void require_annotation_type()
		{
			static_assert(annotation_type<A>, "multiform: the annotation type must be a complete object type without const, volatile or a reference, such as mf::save_t");
		}
	}

	template <typename A>
	[[nodiscard]] consteval std::optional<A> annotation_of(std::meta::info entity)
	{
		detail::require_annotation_type<A>();
		if (!detail::can_be_annotated(entity))
		{
			return std::nullopt;
		}
		const auto found = std::meta::annotations_of_with_type(entity, ^^A);
		if (found.empty())
		{
			return std::nullopt;
		}
		if (found.size() > 1)
		{
			detail::fail(entity, "more than one annotation of the type '" + std::string(std::meta::display_string_of(^^A)) + "'; annotation_of expects at most one, all_annotations_of returns every one");
		}
		return std::meta::extract<A>(found.front());
	}

	template <typename A>
	[[nodiscard]] consteval std::vector<A> all_annotations_of(std::meta::info entity)
	{
		detail::require_annotation_type<A>();
		std::vector<A> values;
		if (detail::can_be_annotated(entity))
		{
			for (std::meta::info annotation : std::meta::annotations_of_with_type(entity, ^^A))
			{
				values.push_back(std::meta::extract<A>(annotation));
			}
		}
		return values;
	}

	template <typename A>
	[[nodiscard]] consteval bool has_annotation(std::meta::info entity)
	{
		detail::require_annotation_type<A>();
		return detail::can_be_annotated(entity) && !std::meta::annotations_of_with_type(entity, ^^A).empty();
	}

	template <typename A>
	[[nodiscard]] consteval bool has_annotation_derived_from(std::meta::info entity)
	{
		detail::require_annotation_type<A>();
		if (!detail::can_be_annotated(entity))
		{
			return false;
		}
		for (std::meta::info annotation : std::meta::annotations_of(entity))
		{
			const std::meta::info type = std::meta::remove_cv(std::meta::type_of(annotation));
			if (std::meta::is_same_type(type, ^^A) || (std::meta::is_class_type(type) && std::meta::is_base_of_type(^^A, type)))
			{
				return true;
			}
		}
		return false;
	}

	struct property_filter {};

	namespace detail
	{
		enum class annotation_kind
		{
			foreign,
			type_name,
			rename,
			properties,
			property,
		};

		consteval bool is_derived_type(std::meta::info type, std::meta::info base)
		{
			return std::meta::is_class_type(type) && !std::meta::is_same_type(type, base) && std::meta::is_base_of_type(base, type);
		}

		consteval annotation_kind kind_of(std::meta::info entity, std::meta::info annotation)
		{
			const std::meta::info type = std::meta::remove_cv(std::meta::type_of(annotation));
			if (std::meta::is_same_type(type, ^^multiform::type_name))
			{
				return annotation_kind::type_name;
			}
			if (std::meta::is_same_type(type, ^^multiform::rename))
			{
				return annotation_kind::rename;
			}
			if (std::meta::is_same_type(type, ^^properties_t))
			{
				return annotation_kind::properties;
			}
			if (std::meta::is_same_type(type, ^^property_filter) || is_derived_type(type, ^^property_filter))
			{
				fail(entity, "a property filter is not an annotation; mark the field with mf::property or a group such as mf::save");
			}
			if (is_derived_type(type, ^^multiform::type_name) || is_derived_type(type, ^^multiform::rename) || is_derived_type(type, ^^properties_t))
			{
				fail(entity, "an annotation derived from mf::type_name, mf::rename or mf::properties_t is not recognised; only mf::property_t can be a base");
			}
			if (std::meta::is_same_type(type, ^^property_t) || is_derived_type(type, ^^property_t))
			{
				return annotation_kind::property;
			}
			return annotation_kind::foreign;
		}

		consteval void check_annotations(std::meta::info entity)
		{
			if (!can_be_annotated(entity))
			{
				return;
			}

			const bool is_type = std::meta::is_type(entity);
			const bool is_class = is_type && std::meta::is_class_type(entity);
			const bool is_union = is_type && std::meta::is_union_type(entity);
			const bool is_enum = is_type && std::meta::is_enum_type(entity);
			const bool is_field = std::meta::is_nonstatic_data_member(entity);
			const bool is_enumerator = std::meta::is_enumerator(entity);

			std::optional<std::string_view> type_name_value;
			std::optional<std::string_view> rename_value;
			bool is_property = false;
			for (std::meta::info annotation : std::meta::annotations_of(entity))
			{
				const annotation_kind kind = kind_of(entity, annotation);
				if (kind != annotation_kind::foreign && std::meta::is_type_alias(entity))
				{
					fail(entity, "an annotation on an alias is ignored; put it on the type itself");
				}
				switch (kind)
				{
				case annotation_kind::type_name:
				{
					if (!is_class && !is_union && !is_enum)
					{
						fail(entity, "mf::type_name names a class or an enum; to rename a property or an enumerator use mf::rename");
					}
					const std::string_view value = std::meta::extract<multiform::type_name>(annotation).value;
					if (type_name_value)
					{
						fail(entity, "mf::type_name is given twice; keep one");
					}
					type_name_value = value;
					break;
				}
				case annotation_kind::rename:
				{
					if (!is_field && !is_enumerator)
					{
						fail(entity, "mf::rename renames a property or an enumerator; to name a type use mf::type_name");
					}
					const std::string_view value = std::meta::extract<multiform::rename>(annotation).value;
					if (rename_value)
					{
						fail(entity, "mf::rename is given twice; keep one");
					}
					rename_value = value;
					break;
				}
				case annotation_kind::properties:
					if (is_union)
					{
						fail(entity, "a union cannot have properties");
					}
					if (is_field)
					{
						fail(entity, "mf::properties marks a whole class; to mark one field use mf::property");
					}
					if (!is_class)
					{
						fail(entity, "mf::properties marks a class; only a class has properties");
					}
					break;
				case annotation_kind::property:
					if (is_class || is_union)
					{
						fail(entity, "mf::property and property groups mark a field; to mark a whole class use mf::properties");
					}
					if (!is_field)
					{
						fail(entity, "only a non-static data member can be a property");
					}
					is_property = true;
					break;
				case annotation_kind::foreign:
					break;
				}
			}

			if (is_field && rename_value && !is_property && !has_annotation<properties_t>(std::meta::parent_of(entity)))
			{
				fail(entity, "mf::rename on a field that is not a property; add mf::property");
			}
		}

		consteval void check_class_annotations(std::meta::info type)
		{
			check_annotations(type);
			if (!std::meta::is_type(type) || !(std::meta::is_class_type(type) || std::meta::is_union_type(type)) || !std::meta::is_complete_type(type))
			{
				return;
			}
			const auto context = std::meta::access_context::unchecked();
			for (std::meta::info base : std::meta::bases_of(type, context))
			{
				check_annotations(base);
			}
			for (std::meta::info member : std::meta::members_of(type, context))
			{
				check_annotations(member);
				if (std::meta::is_nonstatic_data_member(member) && !std::meta::has_identifier(member) && !std::meta::is_bit_field(member))
				{
					check_class_annotations(std::meta::type_of(member));
				}
			}
		}
	}
}
