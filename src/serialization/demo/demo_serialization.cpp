
#include <multiform/serialization.h>

#include <cstddef>
#include <charconv>
#include <cstdint>
#include <expected>
#include <format>
#include <initializer_list>
#include <iostream>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace sr = mf::serialization;

namespace mission
{
	enum class dish
	{
		stowed,
		deployed,
		tracking [[=mf::rename("tracking Earth")]],
	};

	enum class mode
	{
		cruise,
		science,
		safe,
	};

	struct telemetry_t : mf::property_t {};
	inline constexpr telemetry_t telemetry;

	struct command_t : mf::property_t {};
	inline constexpr command_t command;

	struct vector
	{
		[[=mf::save, =telemetry, =command]] double x = 0;
		[[=mf::save, =telemetry, =command]] double y = 0;
		[[=mf::save, =telemetry, =command]] double z = 0;
	};

	struct power
	{
		[[=mf::save, =telemetry]] float battery = 87.5f;
		[[=mf::save]] double solar_output = 41.2;
		[[=mf::save, =command]] bool heater_on = false;
	};

	struct antenna
	{
		[[=mf::save, =telemetry, =command]] dish state = dish::tracking;
		[[=mf::save, =telemetry]] float signal = -91.5f;
		[[=mf::save, =command]] vector pointing{ 0.12, -0.98, 0.15 };
	};

	struct contact_format;

	struct [[=sr::written_as<contact_format>]] contact
	{
		std::uint32_t day = 0;
		std::uint8_t hour = 0;
		std::uint8_t minute = 0;
	};

	struct contact_format
	{
		static std::expected<sr::value, sr::write_failure> write(const contact& source)
		{
			return sr::value(std::format("day {} {:02}:{:02}", source.day, source.hour, source.minute));
		}

		static std::expected<contact, sr::read_failure> read(const sr::value& tree)
		{
			const auto text = tree.as_text();
			if (!text)
			{
				return std::unexpected(sr::read_failure{ sr::read_error::another_kind, {} });
			}
			const auto number = [](std::string_view digits, unsigned largest) -> std::expected<unsigned, sr::read_failure>
			{
				unsigned result = 0;
				const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), result);
				if (digits.empty() || error != std::errc{} || end != digits.data() + digits.size() || result > largest)
				{
					return std::unexpected(sr::read_failure{ sr::read_error::rejected, {} });
				}
				return result;
			};
			const std::size_t space = text->rfind(' ');
			const std::size_t colon = text->rfind(':');
			if (!text->starts_with("day ") || space == std::string_view::npos || space < 4 || colon == std::string_view::npos || colon < space)
			{
				return std::unexpected(sr::read_failure{ sr::read_error::rejected, {} });
			}
			const auto day = number(text->substr(4, space - 4), 100000);
			const auto hour = number(text->substr(space + 1, colon - space - 1), 23);
			const auto minute = number(text->substr(colon + 1), 59);
			if (!day || !hour || !minute)
			{
				return std::unexpected(sr::read_failure{ sr::read_error::rejected, {} });
			}
			return contact{ *day, static_cast<std::uint8_t>(*hour), static_cast<std::uint8_t>(*minute) };
		}
	};

	struct probe
	{
		[[=mf::save]] std::string name = "Kobzar-1";
		[[=mf::save]] std::string target = "Europa";
		[[=mf::save, =telemetry]] std::uint32_t mission_day = 812;
		[[=mf::save, =telemetry, =command]] mode current_mode = mode::cruise;
		[[=mf::save, =telemetry]] vector position{ 512.4e6, -361.9e6, 12.7e6 };
		[[=mf::save, =telemetry, =command, =mf::rename("power")]] power power_system;
		[[=mf::save, =telemetry, =command, =mf::rename("antenna")]] antenna main_antenna;
		[[=mf::save, =telemetry, =command]] contact next_contact{ 815, 7, 30 };
		std::uint64_t packets_sent = 0;
	};
}

namespace tools
{
	std::string json(const sr::value& tree);

	std::string in_quotes(std::string_view text)
	{
		std::string result = "\"";
		for (const char symbol : text)
		{
			if (symbol == '"' || symbol == '\\')
			{
				result += '\\';
			}
			result += symbol;
		}
		return result + '"';
	}

	std::string text_of(const sr::value& tree)
	{
		switch (tree.kind())
		{
			case sr::value_kind::null: return "null";
			case sr::value_kind::boolean: return *tree.as_boolean() ? "true" : "false";
			case sr::value_kind::integer: return std::format("{}", *tree.as_integer());
			case sr::value_kind::unsigned_integer: return std::format("{}", *tree.as_unsigned_integer());
			case sr::value_kind::real: return std::format("{}", *tree.as_real());
			case sr::value_kind::text: return std::string(*tree.as_text());
			default: return json(tree);
		}
	}

	std::string json(const sr::value& tree)
	{
		switch (tree.kind())
		{
			case sr::value_kind::text:
				return in_quotes(*tree.as_text());
			case sr::value_kind::array:
			{
				std::string result;
				for (const sr::value& element : *tree.as_array())
				{
					result += (result.empty() ? "" : ", ") + json(element);
				}
				return "[" + result + "]";
			}
			case sr::value_kind::record:
			{
				std::string result;
				for (const sr::entry& entry : *tree.as_record())
				{
					result += (result.empty() ? "" : ", ") + in_quotes(entry.name) + ": " + json(entry.content);
				}
				return "{" + result + "}";
			}
			default:
				return text_of(tree);
		}
	}

	void print_json(const sr::value& tree, const std::string& indent = "  ")
	{
		const std::span<const sr::entry> entries = *tree.as_record();
		std::cout << "{\n";
		for (std::size_t index = 0; index < entries.size(); ++index)
		{
			std::cout << indent << "  " << in_quotes(entries[index].name) << ": ";
			if (entries[index].content.kind() == sr::value_kind::record)
			{
				print_json(entries[index].content, indent + "  ");
			}
			else
			{
				std::cout << json(entries[index].content);
			}
			std::cout << (index + 1 < entries.size() ? ",\n" : "\n");
		}
		std::cout << indent << "}";
	}

	void print_lines(const sr::value& tree, const std::string& path = "")
	{
		for (const sr::entry& entry : *tree.as_record())
		{
			if (entry.content.kind() == sr::value_kind::record)
			{
				print_lines(entry.content, path + entry.name + ".");
			}
			else
			{
				std::cout << std::format("  {:<26}= {:<16}{}\n", path + entry.name, text_of(entry.content), mf::enums::to_string(entry.content.kind()).value_or("?"));
			}
		}
	}

	std::size_t packed_size(const sr::value& tree)
	{
		switch (tree.kind())
		{
			case sr::value_kind::null: return 0;
			case sr::value_kind::boolean: return 1;
			case sr::value_kind::text: return 1 + tree.as_text()->size();
			case sr::value_kind::array:
			{
				std::size_t size = 1;
				for (const sr::value& element : *tree.as_array())
				{
					size += packed_size(element);
				}
				return size;
			}
			case sr::value_kind::record:
			{
				std::size_t size = 0;
				for (const sr::entry& entry : *tree.as_record())
				{
					size += packed_size(entry.content);
				}
				return size;
			}
			default: return 8;
		}
	}

	void print_changes(const sr::value& before, const sr::value& after, const std::string& path = "")
	{
		const std::span<const sr::entry> old_entries = *before.as_record();
		const std::span<const sr::entry> new_entries = *after.as_record();
		for (std::size_t index = 0; index < old_entries.size(); ++index)
		{
			const sr::value& old_content = old_entries[index].content;
			const sr::value& new_content = new_entries[index].content;
			if (old_content.kind() == sr::value_kind::record)
			{
				print_changes(old_content, new_content, path + old_entries[index].name + ".");
			}
			else if (old_content != new_content)
			{
				std::cout << std::format("  {:<26}{} -> {}\n", path + old_entries[index].name, text_of(old_content), text_of(new_content));
			}
		}
	}
}

namespace tools
{
	sr::value record_of(std::initializer_list<sr::entry> entries)
	{
		sr::record result;
		for (const sr::entry& entry : entries)
		{
			result.add(entry.name, entry.content).value();
		}
		return sr::value(std::move(result));
	}

	void send(mission::probe& target, const sr::value& order)
	{
		std::cout << "  " << json(order) << '\n';
		const sr::value before = sr::to_value(target).value();
		const auto done = sr::update_from_value<mission::command_t>(target, order);
		const sr::value after = sr::to_value(target).value();
		if (done)
		{
			std::cout << "  accepted:\n";
			print_changes(before, after, "  ");
		}
		else
		{
			std::cout << "  refused: " << mf::enums::to_string(done.error().reason).value_or("?") << " at '" << sr::to_string(done.error().where) << "'; the probe is " << (before == after ? "not changed" : "CHANGED") << '\n';
		}
	}
}

int main()
{
	using namespace mission;

	probe kobzar;

	std::cout << "1. The state of the probe as a tree, printed as JSON\n  ";
	const sr::value snapshot = sr::to_value(kobzar).value();
	tools::print_json(snapshot);
	std::cout << '\n';

	std::cout << "\n2. The same tree, a line for every value with its path and its kind\n";
	tools::print_lines(snapshot);

	std::cout << "\n3. The packet for Earth: the group 'telemetry', also inside the objects\n";
	const sr::value packet = sr::to_value<telemetry_t>(kobzar).value();
	std::cout << "  " << tools::json(packet) << '\n';
	std::cout << "  as JSON: snapshot " << tools::json(snapshot).size() << " bytes, packet " << tools::json(packet).size() << " bytes\n";
	std::cout << "  packed:  snapshot " << tools::packed_size(snapshot) << " bytes, packet " << tools::packed_size(packet) << " bytes\n";

	std::cout << "\n4. Forty days later: what changed, found by comparing two trees\n";
	kobzar.mission_day += 40;
	kobzar.current_mode = mode::science;
	kobzar.position = { 1.1e6, -0.4e6, 0.2e6 };
	kobzar.power_system.battery = 79.25f;
	kobzar.power_system.heater_on = true;
	kobzar.main_antenna.signal = -97.0f;
	kobzar.main_antenna.pointing.z = 0.21;
	kobzar.packets_sent = 57600;
	tools::print_changes(snapshot, sr::to_value(kobzar).value());

	std::cout << "\n5. A cosmic ray flips bits in the memory of the antenna\n";
	kobzar.main_antenna.state = static_cast<dish>(6);
	const auto damaged = sr::to_value(kobzar);
	if (!damaged)
	{
		std::cout << "  not written: '" << sr::to_string(damaged.error().where) << "' holds a value that is not an enumerator\n";
	}

	std::cout << "\n6. The probe goes to the safe mode, and the packet is written again\n";
	kobzar.main_antenna.state = dish::stowed;
	kobzar.current_mode = mode::safe;
	const auto recovered = sr::to_value<telemetry_t>(kobzar).transform(tools::json);
	std::cout << "  " << recovered.value_or("not written") << '\n';

	std::cout << "\n7. After a restart the probe is created again from the tree it saved\n";
	const sr::value saved = sr::to_value(kobzar).value();
	const auto restored = sr::from_value<probe>(saved);
	if (restored)
	{
		std::cout << "  restored '" << restored->name << "', day " << restored->mission_day << "; written again it gives " << (sr::to_value(*restored) == saved ? "the same tree" : "ANOTHER tree") << '\n';
		std::cout << "  packets_sent is not a property, so it starts again from " << restored->packets_sent << '\n';
	}

	std::cout << "\n8. A command from Earth changes what the group 'command' allows, also inside the objects\n";
	tools::send(kobzar, tools::record_of({
		{ "current_mode", "science" },
		{ "power", tools::record_of({ { "heater_on", false } }) },
		{ "antenna", tools::record_of({ { "state", "deployed" }, { "pointing", tools::record_of({ { "z", 0.5 } }) } }) },
	}));

	std::cout << "\n9. A command that tries to change what Earth may not: the day of the mission\n";
	tools::send(kobzar, tools::record_of({ { "current_mode", "cruise" }, { "mission_day", 1 } }));

	std::cout << "\n10. The same for a property inside an object: the battery cannot be set by a command\n";
	tools::send(kobzar, tools::record_of({ { "power", tools::record_of({ { "heater_on", true }, { "battery", 100.0 } }) } }));

	std::cout << "\n11. Commands damaged on the way: a misspelled mode, a number instead of a flag\n";
	tools::send(kobzar, tools::record_of({ { "current_mode", "sience" } }));
	tools::send(kobzar, tools::record_of({ { "antenna", tools::record_of({ { "state", "stowed" } }) }, { "power", tools::record_of({ { "heater_on", 1 } }) } }));

	std::cout << "\n12. The time of the next contact is a type with a format of its own: one text, checked by the type\n";
	tools::send(kobzar, tools::record_of({ { "next_contact", "day 860 21:05" } }));
	tools::send(kobzar, tools::record_of({ { "next_contact", "day 860 25:00" } }));
	tools::send(kobzar, tools::record_of({ { "next_contact", tools::record_of({ { "day", 860 } }) } }));
}

// The program prints:
//
// 1. The state of the probe as a tree, printed as JSON
//   {
//     "name": "Kobzar-1",
//     "target": "Europa",
//     "mission_day": 812,
//     "current_mode": "cruise",
//     "position": {
//       "x": 512400000,
//       "y": -361900000,
//       "z": 12700000
//     },
//     "power": {
//       "battery": 87.5,
//       "solar_output": 41.2,
//       "heater_on": false
//     },
//     "antenna": {
//       "state": "tracking Earth",
//       "signal": -91.5,
//       "pointing": {
//         "x": 0.12,
//         "y": -0.98,
//         "z": 0.15
//       }
//     },
//     "next_contact": "day 815 07:30"
//   }
//
// 2. The same tree, a line for every value with its path and its kind
//   name                      = Kobzar-1        text
//   target                    = Europa          text
//   mission_day               = 812             unsigned_integer
//   current_mode              = cruise          text
//   position.x                = 512400000       real
//   position.y                = -361900000      real
//   position.z                = 12700000        real
//   power.battery             = 87.5            real
//   power.solar_output        = 41.2            real
//   power.heater_on           = false           boolean
//   antenna.state             = tracking Earth  text
//   antenna.signal            = -91.5           real
//   antenna.pointing.x        = 0.12            real
//   antenna.pointing.y        = -0.98           real
//   antenna.pointing.z        = 0.15            real
//   next_contact              = day 815 07:30   text
//
// 3. The packet for Earth: the group 'telemetry', also inside the objects
//   {"mission_day": 812, "current_mode": "cruise", "position": {"x": 512400000, "y": -361900000, "z": 12700000}, "power": {"battery": 87.5}, "antenna": {"state": "tracking Earth", "signal": -91.5}, "next_contact": "day 815 07:30"}
//   as JSON: snapshot 356 bytes, packet 226 bytes
//   packed:  snapshot 133 bytes, packet 84 bytes
//
// 4. Forty days later: what changed, found by comparing two trees
//   mission_day               812 -> 852
//   current_mode              cruise -> science
//   position.x                512400000 -> 1100000
//   position.y                -361900000 -> -4e+05
//   position.z                12700000 -> 2e+05
//   power.battery             87.5 -> 79.25
//   power.heater_on           false -> true
//   antenna.signal            -91.5 -> -97
//   antenna.pointing.z        0.15 -> 0.21
//
// 5. A cosmic ray flips bits in the memory of the antenna
//   not written: 'antenna.state' holds a value that is not an enumerator
//
// 6. The probe goes to the safe mode, and the packet is written again
//   {"mission_day": 852, "current_mode": "safe", "position": {"x": 1100000, "y": -4e+05, "z": 2e+05}, "power": {"battery": 79.25}, "antenna": {"state": "stowed", "signal": -97}, "next_contact": "day 815 07:30"}
//
// 7. After a restart the probe is created again from the tree it saved
//   restored 'Kobzar-1', day 852; written again it gives the same tree
//   packets_sent is not a property, so it starts again from 0
//
// 8. A command from Earth changes what the group 'command' allows, also inside the objects
//   {"current_mode": "science", "power": {"heater_on": false}, "antenna": {"state": "deployed", "pointing": {"z": 0.5}}}
//   accepted:
//     current_mode            safe -> science
//     power.heater_on         true -> false
//     antenna.state           stowed -> deployed
//     antenna.pointing.z      0.21 -> 0.5
//
// 9. A command that tries to change what Earth may not: the day of the mission
//   {"current_mode": "cruise", "mission_day": 1}
//   refused: unknown_entry at 'mission_day'; the probe is not changed
//
// 10. The same for a property inside an object: the battery cannot be set by a command
//   {"power": {"heater_on": true, "battery": 100}}
//   refused: unknown_entry at 'power.battery'; the probe is not changed
//
// 11. Commands damaged on the way: a misspelled mode, a number instead of a flag
//   {"current_mode": "sience"}
//   refused: unknown_enumerator at 'current_mode'; the probe is not changed
//   {"antenna": {"state": "stowed"}, "power": {"heater_on": 1}}
//   refused: another_kind at 'power.heater_on'; the probe is not changed
//
// 12. The time of the next contact is a type with a format of its own: one text, checked by the type
//   {"next_contact": "day 860 21:05"}
//   accepted:
//     next_contact            day 815 07:30 -> day 860 21:05
//   {"next_contact": "day 860 25:00"}
//   refused: rejected at 'next_contact'; the probe is not changed
//   {"next_contact": {"day": 860}}
//   refused: another_kind at 'next_contact'; the probe is not changed
