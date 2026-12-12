// A space probe. Its state is an object with objects inside: a position, a power system and
// an antenna. It is written once into a tree of values, and the same tree is then printed as
// JSON, printed as "path = value" lines, measured as a binary packet and compared with a later
// tree. None of the four tools knows the type "probe": they see the tree only.
// Then the tree goes the other way: the probe is restored from it, and commands from Earth
// change the probe, but only the properties that Earth is allowed to change.
//
// The three "formats" here are written for the demo in a few lines each;
// the real formats will be parts of the module.

#include <multiform/serialization.h>

#include <cstddef>
#include <cstdint>
#include <format>
#include <initializer_list>
#include <iostream>
#include <span>
#include <string>
#include <string_view>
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

	// A group of our own: what is sent to Earth every minute.
	struct telemetry_t : mf::property_t {};
	inline constexpr telemetry_t telemetry;

	// Another group: what a command from Earth may change.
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

	struct probe
	{
		[[=mf::save]] std::string name = "Kobzar-1";
		[[=mf::save]] std::string target = "Europa";
		[[=mf::save, =telemetry]] std::uint32_t mission_day = 812;
		[[=mf::save, =telemetry, =command]] mode current_mode = mode::cruise;
		[[=mf::save, =telemetry]] vector position{ 512.4e6, -361.9e6, 12.7e6 };
		[[=mf::save, =telemetry, =command, =mf::rename("power")]] power power_system;
		[[=mf::save, =telemetry, =command, =mf::rename("antenna")]] antenna main_antenna;
		std::uint64_t packets_sent = 0;   // not a property: never written
	};
}

namespace tools
{
	std::string json(const sr::value& tree);

	std::string quoted(std::string_view text)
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

	// Format 1: JSON. A record inside a record becomes an object inside an object.
	std::string json(const sr::value& tree)
	{
		switch (tree.kind())
		{
			case sr::value_kind::text:
				return quoted(*tree.as_text());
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
					result += (result.empty() ? "" : ", ") + quoted(entry.name) + ": " + json(entry.content);
				}
				return "{" + result + "}";
			}
			default:
				return text_of(tree);
		}
	}

	// The same JSON with a line for every entry.
	void print_json(const sr::value& tree, const std::string& indent = "  ")
	{
		const std::span<const sr::entry> entries = *tree.as_record();
		std::cout << "{\n";
		for (std::size_t index = 0; index < entries.size(); ++index)
		{
			std::cout << indent << "  " << quoted(entries[index].name) << ": ";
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

	// Format 2: a line for every value with its path and its kind.
	// The names of the kinds come from mf::enums: the library describes its own enum.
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

	// Format 3: the size of a simple binary form. Names are not stored: both sides know the type.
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

	// What changed between two trees of the same type, however deep.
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
	// A tree written by hand, as a command that came from Earth would be after its format was parsed.
	sr::value record_of(std::initializer_list<sr::entry> entries)
	{
		sr::record result;
		for (const sr::entry& entry : entries)
		{
			result.add(entry.name, entry.content).value();
		}
		return sr::value(std::move(result));
	}

	// Applies a command with the filter 'command' and says what happened.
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
//     }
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
//
// 3. The packet for Earth: the group 'telemetry', also inside the objects
//   {"mission_day": 812, "current_mode": "cruise", "position": {"x": 512400000, "y": -361900000, "z": 12700000}, "power": {"battery": 87.5}, "antenna": {"state": "tracking Earth", "signal": -91.5}}
//   as JSON: snapshot 323 bytes, packet 193 bytes
//   packed:  snapshot 119 bytes, packet 70 bytes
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
//   {"mission_day": 852, "current_mode": "safe", "position": {"x": 1100000, "y": -4e+05, "z": 2e+05}, "power": {"battery": 79.25}, "antenna": {"state": "stowed", "signal": -97}}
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
