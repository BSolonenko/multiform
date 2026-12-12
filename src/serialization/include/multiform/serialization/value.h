#pragma once

#include <multiform/core/annotations.h>
#include <multiform/core/diagnostics.h>
#include <multiform/core/properties.h>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace multiform::serialization
{
	enum class value_kind
	{
		null,
		boolean,
		integer,
		unsigned_integer,
		real,
		text,
		array,
		record,
	};

	enum class value_error
	{
		another_kind,
	};

	enum class record_error
	{
		duplicate_name,
	};

	class value;
	struct entry;

	namespace detail
	{
		template <typename T>
		concept character = std::same_as<T, char> || std::same_as<T, wchar_t> || std::same_as<T, char8_t> || std::same_as<T, char16_t> || std::same_as<T, char32_t>;

		template <typename T>
		concept signed_number = std::signed_integral<T> && !character<T> && sizeof(T) <= sizeof(std::int64_t);

		template <typename T>
		concept unsigned_number = std::unsigned_integral<T> && !character<T> && !std::same_as<T, bool> && sizeof(T) <= sizeof(std::uint64_t);

		// A type as a field is described after const and volatile are taken off.
		template <typename T>
		concept without_qualifiers = std::same_as<T, std::remove_cv_t<T>>;

		template <typename T>
		concept integer_number = without_qualifiers<T> && (signed_number<T> || unsigned_number<T>);

		template <typename T>
		concept real_number = std::same_as<T, float> || std::same_as<T, double>;

		template <typename T>
		concept text = std::same_as<T, std::string> || std::same_as<T, std::string_view>;

		struct record_access;

		// What says which properties are written and read: a property group such as mf::save_t,
		// or mf::property_t for every property. Nothing else can be given, so the set that is
		// written and the set that is read are named by one word and cannot drift apart.
		template <typename G>
		concept property_group = std::derived_from<G, property_t> && std::is_convertible_v<G*, property_t*> && sizeof(G) == sizeof(property_t);
	}

	// A record is a list of named values. Its entries keep the order in which they were added, and their names are unique.
	class record
	{
	public:
		record() noexcept;
		record(const record&);
		record(record&&) noexcept;
		record& operator=(const record&);
		record& operator=(record&&) noexcept;
		~record();

		[[nodiscard]] std::expected<void, record_error> add(std::string name, value content);
		[[nodiscard]] std::span<const entry> entries() const& noexcept;
		std::span<const entry> entries() const&& = delete("multiform: this would be a view into a temporary value, which is gone at the end of the expression; give the value a name first");

		friend bool operator==(const record& left, const record& right);

	private:
		friend struct detail::record_access;

		std::vector<entry> m_entries;
	};

	class value
	{
	public:
		using array = std::vector<value>;

		value() noexcept = default;

		template <std::same_as<bool> T>
		value(T flag) noexcept : m_data(flag) {}

		template <detail::signed_number T>
		value(T number) noexcept : m_data(static_cast<std::int64_t>(number)) {}

		template <detail::unsigned_number T>
		value(T number) noexcept : m_data(static_cast<std::uint64_t>(number)) {}

		template <detail::real_number T>
		value(T number) noexcept : m_data(static_cast<double>(number)) {}

		template <detail::text T>
		value(const T& text) : m_data(std::string(text)) {}

		template <std::same_as<std::string> T>
		value(T&& text) noexcept : m_data(std::move(text)) {}

		template <std::size_t size>
		value(const char (&text)[size]) : m_data(std::string(text, text[size - 1] == '\0' ? size - 1 : size)) {}

		value(array elements) noexcept : m_data(std::move(elements)) {}

		value(record entries) noexcept : m_data(std::move(entries)) {}

		template <detail::character T>
		value(T) = delete("multiform: a character is either a text or a small number, and serialization does not guess; pass a std::string or convert it to an integer type");

		value(long double) = delete("multiform: a long double does not fit the real number of serialization::value without a loss; convert it to double");

		[[nodiscard]] value_kind kind() const noexcept { return static_cast<value_kind>(m_data.index()); }

		[[nodiscard]] std::expected<bool, value_error> as_boolean() const noexcept { return get<bool>(); }
		[[nodiscard]] std::expected<std::int64_t, value_error> as_integer() const noexcept { return get<std::int64_t>(); }
		[[nodiscard]] std::expected<std::uint64_t, value_error> as_unsigned_integer() const noexcept { return get<std::uint64_t>(); }
		[[nodiscard]] std::expected<double, value_error> as_real() const noexcept { return get<double>(); }

		[[nodiscard]] std::expected<std::string_view, value_error> as_text() const& noexcept
		{
			if (const std::string* text = std::get_if<std::string>(&m_data))
			{
				return std::string_view(*text);
			}
			return std::unexpected(value_error::another_kind);
		}

		[[nodiscard]] std::expected<std::span<const value>, value_error> as_array() const& noexcept
		{
			if (const array* elements = std::get_if<array>(&m_data))
			{
				return std::span<const value>(*elements);
			}
			return std::unexpected(value_error::another_kind);
		}

		[[nodiscard]] std::expected<std::span<const entry>, value_error> as_record() const& noexcept
		{
			if (const record* entries = std::get_if<record>(&m_data))
			{
				return entries->entries();
			}
			return std::unexpected(value_error::another_kind);
		}

		// A view into a temporary value would outlive it.
		std::expected<std::string_view, value_error> as_text() const&& = delete("multiform: this would be a view into a temporary value, which is gone at the end of the expression; give the value a name first");
		std::expected<std::span<const value>, value_error> as_array() const&& = delete("multiform: this would be a view into a temporary value, which is gone at the end of the expression; give the value a name first");
		std::expected<std::span<const entry>, value_error> as_record() const&& = delete("multiform: this would be a view into a temporary value, which is gone at the end of the expression; give the value a name first");

		friend bool operator==(const value& left, const value& right);

	private:
		template <typename T>
			requires std::same_as<T, bool> || std::same_as<T, std::int64_t> || std::same_as<T, std::uint64_t> || std::same_as<T, double>
		std::expected<T, value_error> get() const noexcept
		{
			if (const T* content = std::get_if<T>(&m_data))
			{
				return *content;
			}
			return std::unexpected(value_error::another_kind);
		}

		std::variant<std::monostate, bool, std::int64_t, std::uint64_t, double, std::string, array, record> m_data;
	};

	struct entry
	{
		std::string name;
		value content;

		friend bool operator==(const entry&, const entry&) = default;
	};

	inline record::record() noexcept = default;
	inline record::record(const record&) = default;
	inline record::record(record&&) noexcept = default;
	inline record& record::operator=(const record&) = default;
	inline record& record::operator=(record&&) noexcept = default;
	inline record::~record() = default;

	inline std::expected<void, record_error> record::add(std::string name, value content)
	{
		for (const entry& existing : m_entries)
		{
			if (existing.name == name)
			{
				return std::unexpected(record_error::duplicate_name);
			}
		}
		m_entries.push_back(entry{ std::move(name), std::move(content) });
		return {};
	}

	inline std::span<const entry> record::entries() const& noexcept
	{
		return m_entries;
	}

	inline bool operator==(const record& left, const record& right)
	{
		return left.m_entries == right.m_entries;
	}

	// Two values are equal when they have the same kind and the same content: the integer 1 is not the real 1.
	// A real that is not a number is equal to another one that is not a number, so a tree is always equal to its copy.
	inline bool operator==(const value& left, const value& right)
	{
		const double* left_real = std::get_if<double>(&left.m_data);
		const double* right_real = std::get_if<double>(&right.m_data);
		if (left_real != nullptr && right_real != nullptr && std::isnan(*left_real) && std::isnan(*right_real))
		{
			return true;
		}
		return left.m_data == right.m_data;
	}

	namespace detail
	{
		struct record_access
		{
			// For names that are already known to be unique, such as the property names of a class.
			static void append(record& target, std::string_view name, value content)
			{
				target.m_entries.push_back(entry{ std::string(name), std::move(content) });
			}
		};
	}
}
