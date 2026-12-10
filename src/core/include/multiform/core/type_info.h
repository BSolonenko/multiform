#pragma once

#include <multiform/core/naming.h>
#include <multiform/core/type_list.h>

#include <concepts>
#include <cstddef>
#include <meta>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace multiform
{
	namespace detail
	{
		struct type_info_access;
	}

	class type_info
	{
	public:
		type_info(const type_info&) = delete;
		type_info& operator=(const type_info&) = delete;

		const std::string_view name;
		const bool abstract;
		const bool default_constructible;
		const type_list bases;

		[[nodiscard]] constexpr bool derives_from(const type_info& base) const noexcept
		{
			if (this == &base)
			{
				return true;
			}
			for (const type_info& parent : bases)
			{
				if (parent.derives_from(base))
				{
					return true;
				}
			}
			return false;
		}

	private:
		friend struct detail::type_info_access;

		constexpr type_info(std::string_view type_name, bool is_abstract, bool is_default_constructible, type_list direct_bases) noexcept
			: name(type_name)
			, abstract(is_abstract)
			, default_constructible(is_default_constructible)
			, bases(direct_bases) {}
	};

	namespace detail
	{
		consteval std::string_view described_name_of(std::meta::info type)
		{
			if (!std::meta::is_type(type) || !std::meta::is_class_type(std::meta::dealias(type)))
			{
				fail(type, "info_of describes classes only");
			}
			if (std::meta::is_const_type(type) || std::meta::is_volatile_type(type))
			{
				fail(type, "info_of takes the type without const or volatile");
			}
			if (!std::meta::is_complete_type(type))
			{
				fail(type, "the class is only declared here; describe it after its definition");
			}
			const std::meta::info described = std::meta::dealias(type);
			for (std::meta::info scope = described; std::meta::has_parent(scope); )
			{
				scope = std::meta::parent_of(scope);
				if (std::meta::is_type(scope) && !std::meta::is_complete_type(scope))
				{
					fail(described, "the enclosing class '" + std::string(std::meta::display_string_of(scope)) + "' is not complete here, so the class cannot be described correctly yet; use info_of after the end of the enclosing class");
				}
			}
			check_class_annotations(described);
			if (supports_type_name(described))
			{
				return type_name_of(described);
			}
			if (has_annotation<type_name>(described))
			{
				fail(described, "mf::type_name has no effect here: a template, a type declared in a function and a type in an unnamed namespace have no type name; remove the annotation");
			}
			return std::string_view();
		}

		template <typename T>
		consteval std::span<const type_info* const> direct_bases_of();

		template <typename T>
		concept complete = requires { sizeof(T); };

		template <typename T>
		inline constexpr bool is_abstract = false;

		template <complete T>
		inline constexpr bool is_abstract<T> = std::is_abstract_v<T>;

		template <typename T>
		inline constexpr bool is_default_constructible = false;

		template <complete T>
		inline constexpr bool is_default_constructible<T> = std::default_initializable<T>;

		struct type_info_access
		{
			template <typename T>
			static consteval type_info make()
			{
				const std::string_view name = described_name_of(^^T);
				const type_list bases(direct_bases_of<T>());
				return type_info(name, is_abstract<T>, is_default_constructible<T>, bases);
			}
		};
	}

	template <typename T>
	inline constexpr type_info info_of = detail::type_info_access::make<T>();

	namespace detail
	{
		template <typename T>
		inline constexpr const type_info* info_pointer = &info_of<T>;

		template <typename T>
		consteval std::span<const type_info* const> direct_bases_of()
		{
			std::vector<const type_info*> result;
			for (std::meta::info base : std::meta::bases_of(^^T, std::meta::access_context::unchecked()))
			{
				if (std::meta::is_public(base))
				{
					result.push_back(std::meta::extract<const type_info*>(std::meta::substitute(^^info_pointer, { std::meta::type_of(base) })));
				}
			}
			return std::define_static_array(result);
		}
	}
}
