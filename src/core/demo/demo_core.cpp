// A small warehouse. Every function in the namespace "tools" is written once
// and works with any type that marks its fields as properties.

#include <multiform/core.h>

#include <charconv>
#include <concepts>
#include <iomanip>
#include <iostream>
#include <meta>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace warehouse
{
	enum class unit
	{
		piece [[=mf::rename("pcs")]],
		kilogram [[=mf::rename("kg")]],
		litre [[=mf::rename("l")]],
	};

	enum class zone
	{
		shelf,
		cold_room,
		yard,
	};

	// A group of our own: what is printed on the label of a shelf.
	struct label_t : mf::property_t {};
	inline constexpr label_t label;

	// An annotation of our own: the allowed range of a number.
	struct limits
	{
		double min;
		double max;
	};

	// A filter of our own: the properties that are numbers.
	struct numeric : mf::property_filter
	{
		static consteval bool accepts(std::meta::info member)
		{
			return std::meta::is_arithmetic_type(std::meta::type_of(member));
		}
	};

	struct item
	{
		[[=mf::save, =label]] std::string sku;
		[[=mf::save, =label]] std::string title;
		[[=mf::save, =limits{ 0, 10000 }]] double quantity = 0;
		[[=mf::save, =label]] unit measure = unit::piece;
		[[=mf::save]] zone stored_in = zone::shelf;
		[[=mf::save, =mf::rename("price"), =limits{ 0.01, 100000 }]] double unit_price = 1;
		[[=mf::config, =limits{ 0, 10000 }]] double reorder_level = 0;
		double reserved = 0;   // not a property: the tools below never see it
	};

	struct [[=mf::type_name("warehouse.food")]] perishable : item
	{
		[[=mf::save, =label]] int shelf_life_days = 0;
		[[=mf::save, =limits{ -30, 25 }]] double storage_temperature = 20;
	};
}

namespace tools
{
	template <typename T>
	std::string text_of(const T& value)
	{
		if constexpr (std::is_enum_v<T>)
		{
			return std::string(mf::enums::to_string(value).value_or("?"));
		}
		else if constexpr (std::convertible_to<const T&, std::string>)
		{
			return value;
		}
		else
		{
			std::ostringstream stream;
			stream << value;
			return stream.str();
		}
	}

	// Parses a text into a value of any property type; an empty result means success.
	template <typename T>
	std::string parse(std::string_view text, T& value)
	{
		if constexpr (std::is_enum_v<T>)
		{
			const auto parsed = mf::enums::from_string<T>(text);
			if (!parsed)
			{
				std::string known;
				for (const std::string_view name : mf::enums::names<T>)
				{
					known += (known.empty() ? "" : ", ") + std::string(name);
				}
				return "'" + std::string(text) + "' is not one of: " + known;
			}
			value = *parsed;
			return {};
		}
		else if constexpr (std::is_arithmetic_v<T>)
		{
			T number{};
			const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
			if (error != std::errc{} || end != text.data() + text.size())
			{
				return "'" + std::string(text) + "' is not a number";
			}
			value = number;
			return {};
		}
		else
		{
			value = T(text);
			return {};
		}
	}

	template <typename T, typename Filter = decltype(mf::all)>
	void print_card(const T& object, Filter filter = mf::all)
	{
		mf::for_each_property(object, [](std::string_view name, const auto& value)
		{
			std::cout << "  " << std::left << std::setw(22) << name << text_of(value) << '\n';
		}, filter);
	}

	template <typename T>
	void print_table(const std::vector<T>& rows)
	{
		std::string line;
		mf::for_each_property(T{}, [&line](std::string_view name, const auto&)
		{
			line += (line.empty() ? "" : ";") + std::string(name);
		}, mf::only<mf::save>);
		std::cout << "  " << line << '\n';

		for (const T& row : rows)
		{
			line.clear();
			mf::for_each_property(row, [&line](std::string_view, const auto& value)
			{
				line += (line.empty() ? "" : ";") + text_of(value);
			}, mf::only<mf::save>);
			std::cout << "  " << line << '\n';
		}
	}

	// Checks every number against the limits written next to its field.
	template <typename T>
	std::vector<std::string> problems_of(const T& object)
	{
		std::vector<std::string> problems;
		mf::for_each_property_info(object, [&problems](auto property, const auto& value)
		{
			if constexpr (mf::has_annotation<warehouse::limits>(property))
			{
				constexpr warehouse::limits allowed = *mf::annotation_of<warehouse::limits>(property);
				const double number = static_cast<double>(value);
				if (number < allowed.min || number > allowed.max)
				{
					problems.push_back(std::string(property.name) + " = " + text_of(value) + ", allowed " + text_of(allowed.min) + " .. " + text_of(allowed.max));
				}
			}
		});
		return problems;
	}

	// "set <property> <value>": finds the property by its name and parses the text into it.
	template <typename T>
	void set(T& object, std::string_view property, std::string_view text)
	{
		std::string result = "no such property";
		mf::for_each_property(object, [&](std::string_view name, auto& value)
		{
			if (name == property)
			{
				const std::string error = parse(text, value);
				result = error.empty() ? "ok, now " + text_of(value) : error;
			}
		});
		std::cout << "  set " << std::left << std::setw(20) << property << std::setw(8) << text << "-> " << result << '\n';
	}

	// Stocktaking: what differs between the record and what was counted.
	template <typename T>
	void print_differences(const T& recorded, const T& counted)
	{
		int differences = 0;
		mf::for_each_property_info(recorded, [&](auto property, const auto& value)
		{
			const auto& other = counted.[:decltype(property)::reflection:];
			if (!(value == other))
			{
				std::cout << "  " << std::left << std::setw(22) << property.name << text_of(value) << " -> " << text_of(other) << '\n';
				++differences;
			}
		});
		if (differences == 0)
		{
			std::cout << "  no differences\n";
		}
	}
}

int main()
{
	using namespace warehouse;

	perishable milk;
	milk.sku = "F-0012";
	milk.title = "Milk 3.2%";
	milk.quantity = 140;
	milk.measure = unit::litre;
	milk.stored_in = zone::cold_room;
	milk.unit_price = 1.15;
	milk.reorder_level = 60;
	milk.shelf_life_days = 10;
	milk.storage_temperature = 4;

	const mf::type_info& info = mf::info_of<perishable>;
	std::cout << "1. Card of '" << info.name << "'";
	for (const mf::type_info& base : info.bases)
	{
		std::cout << ", a kind of '" << base.name << "'";
	}
	std::cout << ", " << mf::property_count<perishable> << " properties\n";
	tools::print_card(milk);

	std::cout << "\n2. Shelf label: only the properties of the group 'label'\n";
	tools::print_card(milk, mf::only<label>);

	std::cout << "\n3. Settings: only<config>; then the saved numbers: only<save> && numeric\n";
	tools::print_card(milk, mf::only<mf::config>);
	std::cout << "  --\n";
	tools::print_card(milk, mf::only<mf::save> && numeric{});

	std::cout << "\n4. Export of what is saved; one function for two types\n";
	item nails;
	nails.sku = "H-0400";
	nails.title = "Nails 50 mm";
	nails.quantity = 25;
	nails.measure = unit::kilogram;
	nails.unit_price = 3.4;
	item bricks;
	bricks.sku = "B-0001";
	bricks.title = "Brick";
	bricks.quantity = 4800;
	bricks.stored_in = zone::yard;
	bricks.unit_price = 0.45;
	tools::print_table(std::vector{ nails, bricks });
	tools::print_table(std::vector{ milk });

	std::cout << "\n5. Commands of an operator: a property is found by its name\n";
	tools::set(milk, "quantity", "132.5");
	tools::set(milk, "measure", "kg");
	tools::set(milk, "measure", "box");
	tools::set(milk, "stored_in", "yard");
	tools::set(milk, "price", "cheap");
	tools::set(milk, "storage_temperature", "31");
	tools::set(milk, "reserved", "5");

	std::cout << "\n6. Check against the limits written next to the fields\n";
	milk.quantity = -3;
	for (const std::string& problem : tools::problems_of(milk))
	{
		std::cout << "  " << problem << '\n';
	}

	std::cout << "\n7. Stocktaking: the record against what was counted\n";
	item counted = bricks;
	counted.quantity = 4750;
	counted.stored_in = zone::shelf;
	counted.reserved = 12;
	tools::print_differences(bricks, counted);

	std::cout << "\n8. Units known to the warehouse: " << mf::enums::count<unit> << '\n';
	for (const std::string_view name : mf::enums::names<unit>)
	{
		std::cout << "  " << name << '\n';
	}
}

// The program prints:
//
// 1. Card of 'warehouse.food', a kind of 'warehouse.item', 9 properties
//   sku                   F-0012
//   title                 Milk 3.2%
//   quantity              140
//   measure               l
//   stored_in             cold_room
//   price                 1.15
//   reorder_level         60
//   shelf_life_days       10
//   storage_temperature   4
//
// 2. Shelf label: only the properties of the group 'label'
//   sku                   F-0012
//   title                 Milk 3.2%
//   measure               l
//   shelf_life_days       10
//
// 3. Settings: only<config>; then the saved numbers: only<save> && numeric
//   reorder_level         60
//   --
//   quantity              140
//   price                 1.15
//   shelf_life_days       10
//   storage_temperature   4
//
// 4. Export of what is saved; one function for two types
//   sku;title;quantity;measure;stored_in;price
//   H-0400;Nails 50 mm;25;kg;shelf;3.4
//   B-0001;Brick;4800;pcs;yard;0.45
//   sku;title;quantity;measure;stored_in;price;shelf_life_days;storage_temperature
//   F-0012;Milk 3.2%;140;l;cold_room;1.15;10;4
//
// 5. Commands of an operator: a property is found by its name
//   set quantity            132.5   -> ok, now 132.5
//   set measure             kg      -> ok, now kg
//   set measure             box     -> 'box' is not one of: pcs, kg, l
//   set stored_in           yard    -> ok, now yard
//   set price               cheap   -> 'cheap' is not a number
//   set storage_temperature 31      -> ok, now 31
//   set reserved            5       -> no such property
//
// 6. Check against the limits written next to the fields
//   quantity = -3, allowed 0 .. 10000
//   storage_temperature = 31, allowed -30 .. 25
//
// 7. Stocktaking: the record against what was counted
//   quantity              4800 -> 4750
//   stored_in             yard -> shelf
//
// 8. Units known to the warehouse: 3
//   pcs
//   kg
//   l
