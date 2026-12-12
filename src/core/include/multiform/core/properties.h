#pragma once

#include <multiform/core/annotations.h>
#include <multiform/core/naming.h>

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <functional>
#include <meta>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace multiform
{
	template <typename F>
	concept filter = std::derived_from<F, property_filter> && std::is_empty_v<F> && requires { { F::accepts(std::meta::info{}) } -> std::same_as<bool>; };

	struct all_t : property_filter
	{
		static consteval bool accepts(std::meta::info) { return true; }
	};

	inline constexpr all_t all;

	template <typename G>
	struct only_t : property_filter
	{
		static_assert(std::is_base_of_v<property_t, G>, "multiform: mf::only takes a property group such as mf::save");
		static_assert(std::is_convertible_v<G*, property_t*>, "multiform: a group derives from one group: a group with two would have two answers to whether its property is required; mark the field with both groups instead, [[=mf::save, =mf::config]]");
		static_assert(sizeof(G) == sizeof(property_t), "multiform: mf::only selects by the type of the group and ignores its value, so a group cannot have data of its own; to select by a value write a filter with accepts()");

		static consteval bool accepts(std::meta::info member)
		{
			return std::same_as<G, property_t> || has_annotation_derived_from<G>(member);
		}
	};

	namespace detail
	{
		// mf::only<mf::required_save> would select exactly what mf::only<mf::save> selects.
		template <typename Selector, auto group>
		consteval Selector selector_of()
		{
			using type = std::remove_cv_t<decltype(group)>;
			if constexpr (std::is_convertible_v<type*, property_t*> && std::default_initializable<type>)
			{
				static_assert(group.needed == type{}.needed, "multiform: mf::only and mf::except select by the type of the group and not by whether a property is required, so mf::only<mf::required_save> would select the same as mf::only<mf::save>; name the group alone: mf::only<mf::save>");
			}
			return {};
		}
	}

	template <auto group>
	inline constexpr only_t<std::remove_cv_t<decltype(group)>> only = detail::selector_of<only_t<std::remove_cv_t<decltype(group)>>, group>();

	template <typename G>
	struct except_t : property_filter
	{
		static_assert(std::is_base_of_v<property_t, G>, "multiform: mf::except takes a property group such as mf::save");
		static_assert(std::is_convertible_v<G*, property_t*>, "multiform: a group derives from one group: a group with two would have two answers to whether its property is required; mark the field with both groups instead, [[=mf::save, =mf::config]]");
		static_assert(sizeof(G) == sizeof(property_t), "multiform: mf::except selects by the type of the group and ignores its value, so a group cannot have data of its own; to select by a value write a filter with accepts()");

		static consteval bool accepts(std::meta::info member)
		{
			return !std::same_as<G, property_t> && !has_annotation_derived_from<G>(member);
		}
	};

	template <auto group>
	inline constexpr except_t<std::remove_cv_t<decltype(group)>> except = detail::selector_of<except_t<std::remove_cv_t<decltype(group)>>, group>();

	template <filter A, filter B>
	struct both_t : property_filter
	{
		static consteval bool accepts(std::meta::info member)
		{
			return A::accepts(member) && B::accepts(member);
		}
	};

	template <filter A, filter B>
	struct either_t : property_filter
	{
		static consteval bool accepts(std::meta::info member)
		{
			return A::accepts(member) || B::accepts(member);
		}
	};

	template <filter A>
	struct not_t : property_filter
	{
		static consteval bool accepts(std::meta::info member) { return !A::accepts(member); }
	};

	template <filter A, filter B>
	constexpr both_t<A, B> operator&&(A, B) noexcept { return {}; }

	template <filter A, filter B>
	constexpr either_t<A, B> operator||(A, B) noexcept { return {}; }

	template <filter A>
	constexpr not_t<A> operator!(A) noexcept { return {}; }

	namespace detail
	{
		template <typename T>
		concept group = std::is_base_of_v<property_t, T>;

		template <typename T>
		concept filter_with_data = std::derived_from<T, property_filter> && !std::is_empty_v<T> && !group<T>;

		template <typename T>
		concept filter_or_group = filter<T> || group<T>;
	}

	template <detail::filter_or_group A, detail::filter_or_group B>
		requires detail::group<A> || detail::group<B>
	constexpr all_t operator&&(A, B) noexcept
	{
		static_assert(false, "multiform: a property group is not a filter; write mf::only<mf::save> && ...");
		return {};
	}

	template <detail::filter_or_group A, detail::filter_or_group B>
		requires detail::group<A> || detail::group<B>
	constexpr all_t operator||(A, B) noexcept
	{
		static_assert(false, "multiform: a property group is not a filter; write mf::only<mf::save> || ...");
		return {};
	}

	template <detail::group A>
	constexpr all_t operator!(A) noexcept
	{
		static_assert(false, "multiform: a property group is not a filter; write mf::except<mf::save>");
		return {};
	}

	template <typename A, typename B>
		requires (detail::filter_with_data<A> || detail::filter_with_data<B>) && (!detail::group<A>) && (!detail::group<B>)
	constexpr all_t operator&&(A, B) noexcept
	{
		static_assert(false, "multiform: a property filter is selected by its type and its data is ignored, so a filter must be an empty type; put the value into a template parameter of the filter");
		return {};
	}

	template <typename A, typename B>
		requires (detail::filter_with_data<A> || detail::filter_with_data<B>) && (!detail::group<A>) && (!detail::group<B>)
	constexpr all_t operator||(A, B) noexcept
	{
		static_assert(false, "multiform: a property filter is selected by its type and its data is ignored, so a filter must be an empty type; put the value into a template parameter of the filter");
		return {};
	}

	template <detail::filter_with_data A>
	constexpr all_t operator!(A) noexcept
	{
		static_assert(false, "multiform: a property filter is selected by its type and its data is ignored, so a filter must be an empty type; put the value into a template parameter of the filter");
		return {};
	}

	namespace detail
	{
		struct call_the_function {};

		consteval bool is_declared_in_std(std::meta::info type)
		{
			if (!std::meta::is_class_type(type))
			{
				return false;
			}
			for (std::meta::info scope = type; std::meta::has_parent(scope); )
			{
				scope = std::meta::parent_of(scope);
				if (scope == ^^std)
				{
					return true;
				}
			}
			return false;
		}

		template <typename F>
		concept forwards_to_another_callable = is_declared_in_std(^^F) && !requires { &F::operator(); };

		template <typename F, typename N, typename V>
		constexpr auto exact_operator() noexcept
		{
			using object = std::remove_const_t<F>;
			if constexpr (forwards_to_another_callable<object>)
			{
				return nullptr;
			}
			else if constexpr (requires { static_cast<void (object::*)(N, V) const>(&object::operator()); })
			{
				return static_cast<void (object::*)(N, V) const>(&object::operator());
			}
			else if constexpr (requires { static_cast<void (object::*)(N, V) const&>(&object::operator()); })
			{
				return static_cast<void (object::*)(N, V) const&>(&object::operator());
			}
			else if constexpr (!std::is_const_v<F> && requires { static_cast<void (object::*)(N, V)>(&object::operator()); })
			{
				return static_cast<void (object::*)(N, V)>(&object::operator());
			}
			else if constexpr (!std::is_const_v<F> && requires { static_cast<void (object::*)(N, V) &>(&object::operator()); })
			{
				return static_cast<void (object::*)(N, V) &>(&object::operator());
			}
			else if constexpr (requires { static_cast<void (*)(N, V)>(&object::operator()); })
			{
				return static_cast<void (*)(N, V)>(&object::operator());
			}
			else if constexpr ((std::is_pointer_v<object> || std::is_function_v<object>) && std::is_convertible_v<std::decay_t<object>, void (*)(N, V)>)
			{
				return call_the_function{};
			}
			else
			{
				return nullptr;
			}
		}

		template <typename F, typename N, typename V>
		concept has_exact_call = !std::same_as<decltype(exact_operator<F, N, V>()), std::nullptr_t>;

		template <typename F, typename N, typename V>
		concept takes_exactly = has_exact_call<F, N, V> || has_exact_call<F, const N&, V>;

		template <typename F, typename N, typename Value>
		concept copies_value = !std::is_const_v<std::remove_reference_t<Value>> && takes_exactly<F, N, std::remove_cvref_t<Value>>;

		template <typename F, typename N, typename Value>
		concept takes_value_as_it_is = takes_exactly<F, N, std::remove_cvref_t<Value>> || takes_exactly<F, N, Value> || takes_exactly<F, N, const std::remove_cvref_t<Value>&>;

		template <typename F, typename N, typename V>
		constexpr void call_exact_operator(F& visit, std::type_identity_t<N> name, std::type_identity_t<V> value)
		{
			const auto call = exact_operator<F, N, V>();
			if constexpr (std::same_as<decltype(call), const call_the_function>)
			{
				visit(std::forward<N>(name), std::forward<V>(value));
			}
			else if constexpr (std::is_member_function_pointer_v<decltype(call)>)
			{
				(visit.*call)(std::forward<N>(name), std::forward<V>(value));
			}
			else
			{
				call(std::forward<N>(name), std::forward<V>(value));
			}
		}

		template <typename F, typename N, typename Value>
		constexpr void call_exactly(F& visit, const N& name, Value&& value)
		{
			using copy = std::remove_cvref_t<Value>;
			using constant = const std::remove_cvref_t<Value>&;
			if constexpr (has_exact_call<F, N, copy>)
			{
				call_exact_operator<F, N, copy>(visit, name, value);
			}
			else if constexpr (has_exact_call<F, const N&, copy>)
			{
				call_exact_operator<F, const N&, copy>(visit, name, value);
			}
			else if constexpr (has_exact_call<F, N, Value>)
			{
				call_exact_operator<F, N, Value>(visit, name, value);
			}
			else if constexpr (has_exact_call<F, const N&, Value>)
			{
				call_exact_operator<F, const N&, Value>(visit, name, value);
			}
			else if constexpr (has_exact_call<F, N, constant>)
			{
				call_exact_operator<F, N, constant>(visit, name, value);
			}
			else
			{
				call_exact_operator<F, const N&, constant>(visit, name, value);
			}
		}

		template <typename F, typename N, typename Value>
		concept returns_value = !std::is_void_v<std::invoke_result_t<F&, N, Value>>;

		consteval std::string_view copy_message(std::meta::info member)
		{
			const std::string type(std::meta::display_string_of(std::meta::remove_cvref(std::meta::type_of(member))));
			return std::define_static_string("multiform: the visitor takes the property '" + std::string(std::meta::display_string_of(member)) + "' by value, so a change made by the visitor would be lost; take it as " + type + "& or auto& to change it, as const " + type + "& or const auto& to read it");
		}

		consteval std::string_view signature_message(std::meta::info member)
		{
			const std::string type(std::meta::display_string_of(std::meta::remove_cvref(std::meta::type_of(member))));
			return std::define_static_string("multiform: cannot tell how the visitor takes the property '" + std::string(std::meta::display_string_of(member)) + "' of the type " + type + ", so the value could be converted or copied unnoticed; write the visitor as a lambda or a function whose second parameter is " + type + "&, const " + type + "&, auto& or const auto& and which has no further parameters");
		}

		consteval std::string_view result_message(std::meta::info member, std::meta::info result)
		{
			return std::define_static_string("multiform: the visitor returns " + std::string(std::meta::display_string_of(std::meta::dealias(result))) + " for the property '" + std::string(std::meta::display_string_of(member)) + "', and the result would be ignored: a visit cannot be stopped or report an error this way; return nothing and keep the outcome in the visitor");
		}

		consteval std::string_view no_properties_message(std::meta::info type)
		{
			return std::define_static_string("multiform: '" + std::string(std::meta::display_string_of(std::meta::dealias(type))) + "' has no properties, so nothing would be visited; mark its fields with mf::property, or pass the object that holds the properties if this one only wraps it");
		}

		consteval bool is_property(std::meta::info member)
		{
			if (!std::meta::is_nonstatic_data_member(member) || !std::meta::has_identifier(member) || std::meta::is_bit_field(member))
			{
				return false;
			}
			return has_annotation_derived_from<property_t>(member) || has_annotation<properties_t>(std::meta::parent_of(member));
		}

		consteval void reject_properties_inside(std::meta::info holder)
		{
			const auto context = std::meta::access_context::unchecked();
			for (std::meta::info member : std::meta::nonstatic_data_members_of(std::meta::type_of(holder), context))
			{
				if (!std::meta::has_identifier(member))
				{
					if (!std::meta::is_bit_field(member))
					{
						reject_properties_inside(member);
					}
				}
				else if (has_annotation_derived_from<property_t>(member))
				{
					fail(member, "a member of an anonymous union or struct cannot be a property yet");
				}
			}
		}

		consteval void collect_properties(std::meta::info type, std::vector<std::meta::info>& members, std::vector<std::meta::info>& shared_bases)
		{
			const auto context = std::meta::access_context::unchecked();
			check_class_annotations(type);
			for (std::meta::info base : std::meta::bases_of(type, context))
			{
				const std::meta::info base_type = std::meta::type_of(base);
				const bool is_shared = std::meta::is_virtual(base);
				if (!is_shared || !std::ranges::contains(shared_bases, base_type))
				{
					if (is_shared)
					{
						shared_bases.push_back(base_type);
					}
					collect_properties(base_type, members, shared_bases);
				}
			}

			const bool every_member = has_annotation<properties_t>(type);
			for (std::meta::info member : std::meta::nonstatic_data_members_of(type, context))
			{
				if (!std::meta::has_identifier(member))
				{
					if (!std::meta::is_bit_field(member))
					{
						if (every_member)
						{
							fail(type, "mf::properties cannot cover an anonymous union or struct yet; mark the fields with mf::property");
						}
						reject_properties_inside(member);
					}
				}
				else if (every_member || has_annotation_derived_from<property_t>(member))
				{
					if (every_member && !std::meta::is_public(member))
					{
						fail(member, "mf::properties covers public fields only and this field is not public; mark the fields of the class one by one with mf::property instead");
					}
					if (std::meta::is_bit_field(member))
					{
						fail(member, "a bit-field cannot be a property yet");
					}
					if (std::ranges::contains(members, member))
					{
						fail(member, "its class is a base more than once, so the property is ambiguous; inherit that class with virtual");
					}
					members.push_back(member);
				}
			}
		}

		consteval void require_unique_names(const std::vector<std::meta::info>& members)
		{
			std::vector<std::string_view> names;
			for (std::meta::info member : members)
			{
				const std::string_view name = property_name_of(member);
				const auto same = std::ranges::find(names, name);
				if (same != names.end())
				{
					const std::meta::info first = members[static_cast<std::size_t>(same - names.begin())];
					fail(member, "the property name '" + std::string(name) + "' is already used by '" + std::string(std::meta::display_string_of(first)) + "'; rename one with mf::rename");
				}
				names.push_back(name);
			}
		}

		consteval std::span<const std::meta::info> collect_all_properties(std::meta::info type)
		{
			if (!std::meta::is_class_type(type))
			{
				fail(type, "only a class has properties");
			}
			if (!std::meta::is_complete_type(type))
			{
				fail(type, "the class is only declared here; ask for its properties after its definition");
			}
			std::vector<std::meta::info> members;
			std::vector<std::meta::info> shared_bases;
			collect_properties(type, members, shared_bases);
			require_unique_names(members);
			return std::define_static_array(members);
		}

		consteval std::string_view visitor_message(std::meta::info member, std::meta::info value)
		{
			return std::define_static_string("multiform: the visitor cannot be called with (std::string_view, " + std::string(std::meta::display_string_of(std::meta::dealias(value))) + ") for the property '" + std::string(std::meta::display_string_of(member)) + "'");
		}
	}

	namespace detail
	{
		consteval bool is_checked_property(std::meta::info member)
		{
			return is_property(member) && std::ranges::contains(collect_all_properties(std::meta::parent_of(member)), member);
		}
	}

	template <std::meta::info member>
	struct property_info
	{
		static_assert(detail::is_checked_property(member), "multiform: mf::property_info describes a property: a field marked with mf::property or a group, or a field of a class marked with mf::properties");

		static constexpr std::meta::info reflection = member;
		static constexpr std::string_view name = property_name_of(member);
		static constexpr std::string_view identifier = std::define_static_string(std::meta::identifier_of(member));
	};

	template <typename A, std::meta::info member>
	[[nodiscard]] constexpr std::expected<A, annotation_error> annotation_of(property_info<member>) noexcept
	{
		return annotation_of<A>(member);
	}

	template <typename A, std::meta::info member>
	[[nodiscard]] constexpr bool has_annotation(property_info<member>) noexcept
	{
		return has_annotation<A>(member);
	}

	template <typename A, std::meta::info member>
	[[nodiscard]] constexpr bool has_annotation_derived_from(property_info<member>) noexcept
	{
		return has_annotation_derived_from<A>(member);
	}

	namespace detail
	{
		consteval std::string_view info_visitor_message(std::meta::info member, std::meta::info value)
		{
			return std::define_static_string("multiform: the visitor of for_each_property_info cannot be called with (mf::property_info<...>, " + std::string(std::meta::display_string_of(std::meta::dealias(value))) + ") for the property '" + std::string(std::meta::display_string_of(member)) + "'; write [](auto property, auto& value)");
		}
	}

	template <typename T, typename Filter = all_t>
	[[nodiscard]] consteval std::span<const std::meta::info> properties_of()
	{
		if constexpr (std::derived_from<Filter, property_filter> && !std::is_empty_v<Filter>)
		{
			static_assert(false, "multiform: a property filter is selected by its type and its data is ignored, so a filter must be an empty type; put the value into a template parameter of the filter");
			return {};
		}
		else if constexpr (filter<Filter>)
		{
			std::vector<std::meta::info> members;
			for (std::meta::info member : detail::collect_all_properties(std::meta::remove_cv(^^T)))
			{
				if (Filter::accepts(member))
				{
					members.push_back(member);
				}
			}
			return std::define_static_array(members);
		}
		else
		{
			static_assert(false, "multiform: a property filter derives from mf::property_filter and has 'static consteval bool accepts(std::meta::info)'; to filter by a group write mf::only<mf::save>");
			return {};
		}
	}

	template <typename T, auto filter = all>
	inline constexpr std::size_t property_count = properties_of<T, std::remove_cv_t<decltype(filter)>>().size();

	namespace detail
	{
		template <typename T>
		constexpr decltype(auto) as_visited(std::remove_reference_t<T>& object) noexcept
		{
			if constexpr (std::is_lvalue_reference_v<T>)
			{
				return (object);
			}
			else
			{
				return std::as_const(object);
			}
		}

		consteval bool is_visited_as_nothing(std::meta::info entity)
		{
			const std::meta::info type = std::meta::dealias(entity);
			return std::meta::is_class_type(type) && !has_annotation<properties_t>(type) && collect_all_properties(type).empty();
		}
	}

	template <typename T, typename F, typename Filter = all_t>
	constexpr void for_each_property(T&& object, F&& visit, Filter = {})
	{
		if constexpr (detail::is_visited_as_nothing(^^std::remove_cvref_t<T>))
		{
			static_assert(false, detail::no_properties_message(^^std::remove_cvref_t<T>));
		}
		template for (constexpr auto member : properties_of<std::remove_cvref_t<T>, Filter>())
		{
			using value_type = decltype((detail::as_visited<T>(object).[:member:]));
			using visitor_type = std::remove_reference_t<F>;
			if constexpr (!std::invocable<visitor_type&, std::string_view, value_type>)
			{
				static_assert(false, detail::visitor_message(member, ^^value_type));
			}
			else if constexpr (detail::returns_value<visitor_type, std::string_view, value_type>)
			{
				static_assert(false, detail::result_message(member, ^^std::invoke_result_t<visitor_type&, std::string_view, value_type>));
			}
			else if constexpr (detail::copies_value<visitor_type, std::string_view, value_type>)
			{
				static_assert(false, detail::copy_message(member));
			}
			else if constexpr (!detail::takes_value_as_it_is<visitor_type, std::string_view, value_type>)
			{
				static_assert(false, detail::signature_message(member));
			}
			else
			{
				detail::call_exactly<visitor_type, std::string_view, value_type>(visit, property_name_of(member), detail::as_visited<T>(object).[:member:]);
			}
		}
	}

	template <typename T, typename F, typename Filter = all_t>
	constexpr void for_each_property_info(T&& object, F&& visit, Filter = {})
	{
		if constexpr (detail::is_visited_as_nothing(^^std::remove_cvref_t<T>))
		{
			static_assert(false, detail::no_properties_message(^^std::remove_cvref_t<T>));
		}
		template for (constexpr auto member : properties_of<std::remove_cvref_t<T>, Filter>())
		{
			using value_type = decltype((detail::as_visited<T>(object).[:member:]));
			using visitor_type = std::remove_reference_t<F>;
			if constexpr (!std::invocable<visitor_type&, property_info<member>, value_type>)
			{
				static_assert(false, detail::info_visitor_message(member, ^^value_type));
			}
			else if constexpr (detail::returns_value<visitor_type, property_info<member>, value_type>)
			{
				static_assert(false, detail::result_message(member, ^^std::invoke_result_t<visitor_type&, property_info<member>, value_type>));
			}
			else if constexpr (detail::copies_value<visitor_type, property_info<member>, value_type>)
			{
				static_assert(false, detail::copy_message(member));
			}
			else if constexpr (!detail::takes_value_as_it_is<visitor_type, property_info<member>, value_type>)
			{
				static_assert(false, detail::signature_message(member));
			}
			else
			{
				detail::call_exactly<visitor_type, property_info<member>, value_type>(visit, property_info<member>{}, detail::as_visited<T>(object).[:member:]);
			}
		}
	}
}
