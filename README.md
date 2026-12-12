# multiform

C++26 Static Reflection Framework. One type. Many forms. Zero mercy for your compiler.

Header-only. The C++ type and its annotations are the single source of information; nothing is registered by hand.

## Design principles

multiform is designed to make correct and safe code the natural choice.

Priorities, highest first. A lower one never overrides a higher one.

1. **Correctness** — the result is right.
2. **Safety** — nothing dangerous happens.
3. **Predictability** — the result is the expected one.
4. **Maintainability** — the code is easy to keep correct.
5. **Performance** — at run time and at build time.
6. **Convenience** — the library is pleasant to use.
7. **Flexibility** — the library adapts to different needs.

Principles:

- **Checked at compile time.** Misuse is detected at compile time whenever the language makes it possible. The error names the entity, explains the problem and says what to write instead.
- **Nothing is ignored silently.** Wrong metadata, an unsupported operation or an ambiguous request is an error, not a fallback value.
- **No silent loss of data.** Data is never dropped, truncated or left out without an explicit rule or the stated intent of the user.
- **Not supported means rejected.** When the library cannot guarantee that an operation is correct, the operation does not compile. Such cases are listed in Known limitations.
- **Explicit over implicit.** Properties are opt-in. Renaming, conversion and anything potentially unsafe happen only when asked for.
- **No guessing.** When a request can be read in more than one way, the library asks for an explicit choice instead of picking one.
- **Deterministic behaviour.** Metadata follows written rules and does not depend on include order, on the order of first use, on the build configuration or on details of the implementation.
- **Safety is not optional.** The checks are active in every supported build configuration, and an optimization must keep every guarantee.
- **Good design is the easy path.** The library is opinionated: it rewards clear, maintainable and predictable code and resists a workaround. When a construct hides a design mistake or cannot be supported safely, the library rejects it and explains the alternative. A restriction that protects correctness is a design decision, not a missing feature.

**An operation that is not supported is better than an operation that silently gives a wrong result.**

Every change to the library, by a person or by an AI agent, is reviewed with one question: **can this code compile, run without an error and still give a wrong result?** If it can, the possibility is removed: the case becomes a compile error, or the interface changes so that the wrong use cannot be written, or the feature is taken out. **Writing a silent error down does not fix it.** Only a limit of the language itself, which the library cannot control, is written down in Known limitations.

Such limits are listed under Known limitations, "Limits of the language", each with the reason why no check is possible.

## Modules

| Module | Header | Contents |
|---|---|---|
| Core | `<multiform/core.h>` | annotations, property lists with bases, names, enums, `type_info` with base types |
| Serialization | `<multiform/serialization.h>` | a tree of values that does not depend on a format, writing the properties of an object into it and reading them back. In progress: the formats are not there yet |

Namespace `multiform`. The module header `<multiform/core.h>` also declares the short alias `mf`; the individual headers do not. The header of a module is `<multiform/[module].h>`; its parts are `<multiform/[module]/[header].h>`.

## Quick start

```cpp
#include <multiform/core.h>

#include <iostream>
#include <string>
#include <string_view>

namespace game
{
	enum class team { red, blue };

	struct entity
	{
		[[=mf::save]] int id = 7;
	};

	struct player : entity
	{
		[[=mf::property]] std::string m_name = "Ada";
		[[=mf::save, =mf::rename("hp")]] int m_health = 100;
		[[=mf::config]] double m_speed = 4.5;
		int m_frame_cache = 0;
	};
}

int main()
{
	game::player player;
	const auto print = [](std::string_view name, const auto& value)
	{
		std::cout << name << " = " << value << '\n';
	};

	mf::for_each_property(player, print);                        // id, name, hp, speed
	mf::for_each_property(player, print, mf::only<mf::save>);    // id, hp
	mf::for_each_property(player, print, !mf::only<mf::save>);   // name, speed

	const mf::type_info& info = mf::info_of<game::player>;
	std::cout << info.name << '\n';                              // game.player
	std::cout << info.derives_from(mf::info_of<game::entity>) << '\n';   // 1

	std::cout << *mf::enums::to_string(game::team::blue) << '\n';     // blue; to_string returns std::expected
	if (const auto parsed = mf::enums::from_string<game::team>("red"))   // std::expected<team, mf::enums::error>
	{
		std::cout << *mf::enums::to_string(*parsed) << '\n';         // red
	}
}
```

| What | How |
|---|---|
| a field is a property | `[[=mf::property]]`, or a group: `[[=mf::save]]`, `[[=mf::config]]` |
| every field of a class is a property | `[[=mf::properties]]` on the class |
| your own group | `struct network_t : mf::property_t {}; inline constexpr network_t network;` |
| a property that must be present where an object is read from | said by the group: `mf::property` and `mf::config` are required, `mf::save` is optional; a field can say otherwise: `[[=mf::required_save]]`, `[[=mf::optional_config]]`, `[[=mf::optional_property]]`, and for a group of your own `[[=network_t{ mf::presence::optional }]]`; `mf::presence_of<group>(member)` asks |
| select properties | `mf::all`, `mf::only<group>`, `mf::except<group>`, combined with `&&`, `\|\|`, `!` |
| your own filter | a type derived from `mf::property_filter` with `static consteval bool accepts(std::meta::info)` |
| visit with the description of the property | `mf::for_each_property_info(object, [](auto property, auto& value) {...})` |
| the list itself | `mf::properties_of<T>()`, `mf::property_count<T, filter>` |
| a result that can be absent | `std::expected`: `annotation_of` with `mf::annotation_error`, `enums::to_string` and `enums::from_string` with `mf::enums::error`; chain with `and_then`, `transform`, `value_or` |
| enums | `mf::enums::values<E>`, `names<E>`, `count<E>`, `to_string`, `from_string<E>`, `contains`, `enumerator_name_of` |
| types | `mf::info_of<T>` (name, abstract, bases, `derives_from`), `mf::type_name_v<T>` |

### Reading other annotations of a property

`for_each_property` gives the visitor the name and the value. `for_each_property_info` gives it a description of the property instead of the name: an empty object whose type carries the field.

```cpp
struct range { int min; int max; };

struct player
{
	[[=mf::save, =range{ 0, 100 }]] int m_health = 100;
};

mf::for_each_property_info(player, [](auto property, auto& value)
{
	property.name;         // "health"
	property.identifier;   // "m_health", the field as written
	property.reflection;   // std::meta::info of the field

	if constexpr (mf::has_annotation<range>(property))
	{
		constexpr range limits = *mf::annotation_of<range>(property);
		value = std::clamp(value, limits.min, limits.max);
	}
});
```

`mf::annotation_of<A>`, `mf::has_annotation<A>` and `mf::has_annotation_derived_from<A>` take the description and work in constant expressions, so the visitor can branch with `if constexpr`. The third argument is a filter, as in `for_each_property`.

## Serialization

The module is being built step by step; this section describes what exists. A demo is in `src/serialization/demo`: an object with objects inside, written into one tree that is printed as JSON, as lines, measured as a binary packet and compared with a later tree. Then the object is restored from the tree, and commands change it through a group of their own, with the commands that reach for anything else refused.

Serialization has two independent halves. An object is written into a tree of values, `mf::serialization::value`, and a format such as JSON or a binary one turns the tree into bytes. The tree knows nothing about a format, and a format knows nothing about reflection.

```cpp
#include <multiform/serialization.h>

struct player
{
	[[=mf::save]] std::string m_name = "Ada";
	[[=mf::save, =mf::rename("hp")]] int m_health = 100;
	[[=mf::config]] double m_volume = 0.5;
};

const std::expected<mf::serialization::value, mf::serialization::write_failure> tree = mf::serialization::to_value(player{});
// a record with the entries name = "Ada", hp = 100

mf::serialization::to_value<mf::config_t>(player{});            // another group: volume = 0.5

const std::expected<player, mf::serialization::read_failure> read = mf::serialization::from_value<player>(*tree);

player existing;
mf::serialization::update_from_value(existing, change);         // std::expected<void, read_failure>
```

Writing:


- **The properties to write and to read are named by one property group**, a template argument: `to_value(object)` and `from_value<T>(tree)` take the group `mf::save`, `to_value<mf::config_t>(object)` and `from_value<T, mf::config_t>(tree)` another one, `mf::property_t` every property. A filter cannot be given, so what is written and what is read are named by the same word and cannot drift apart; for a special set of fields declare a group and mark them. When the group selects no property it is a compile error, because an empty result is more likely a forgotten annotation.
- A `value` is one of: null, boolean, integer, unsigned integer, real, text, array, record. A record is a list of named values, called entries; it is what JSON calls an object. The kind follows the type that was given and is never converted: `value(1)`, `value(1u)` and `value(1.0)` are three different values, and `as_integer()` of a real is `value_error::another_kind`.
- A record keeps its entries in the order of adding and does not take a name twice: `record::add` returns `record_error::duplicate_name`.
- An enum is written as the name of its enumerator. A value that is not an enumerator gives `write_error::unknown_enumerator` together with the name of the property.
- Written now: `bool`, integers up to 64 bits, `float`, `double`, `std::string`, `std::string_view`, enums, objects with properties and the standard collections of these, described below. A field of any other type is a compile error that names the field.
- A property whose type is a class with properties becomes a record inside the record. The group of the call is applied inside too, and an inner object in which it selects nothing is a compile error. A class without properties is not written: the library cannot know what to take from it.
- An error carries the place as a `path`: a list of steps, each the name of an entry or the index of an element. For an error inside an object the path starts at the outer one. `to_string(path)` gives a text for a person, `antenna.state`; the list itself stays exact when a name contains a dot.
Reading:

- `from_value<T>(tree)` creates an object. The record must have an entry for every selected property that is required, and no entry that is not a selected property. A property without an entry, and a property that is not selected, keep the value the type gives them by default. The type needs a default constructor.
- **Whether a property is required is said by its group.** A configuration says everything, so `mf::config` is required; an older save does not know the newer properties, so `mf::save` is optional. `mf::property` and a group of your own are required. The answer is stored in `mf::property_t` and nowhere else: a group that declares a member `needed` of its own, and a value that is neither `required` nor `optional`, are compile errors. A field says otherwise where it is marked: `[[=mf::required_save]] int version;`, `[[=mf::optional_config]] int brightness;`. These are objects of the same types `mf::save_t` and `mf::config_t`, so the filters `mf::only<mf::save>` and `mf::only<mf::config>` select them as before; for a group of your own write `[[=network_t{ mf::presence::optional }]]` or declare such an object next to the group. A group of your own that is optional by default gives its constructor that default, as `mf::save_t` does.
- A property in two groups is asked about the group of the call: with `[[=mf::save, =mf::config]] int level`, `from_value<T>(tree)` does not need `level` and `from_value<T, mf::config_t>(tree)` does.
- An object inside follows the same rule: when it is optional and has no entry it keeps its default, and when it has an entry its own required properties must be there.
- `update_from_value(object, tree)` changes an object that exists. Every entry must be a selected property; a selected property without an entry keeps its value, required or not. **Either every entry is applied or the object is not changed**: the record is read into a copy, and only when all of it is read the properties that the record names are moved into the object, one by one. So the type needs a copy constructor; its assignment is never called and cannot fail halfway or change anything else, and a property that the record does not name is not touched even when the copy constructor does not copy it.
- **An entry that is not a selected property is an error, `read_error::unknown_entry`, and is never skipped.** The group of reading is independent of the group of writing, so it can say what a caller may change: with `[[=mf::save, =owner_write]] email` and `[[=mf::save, =admin_write]] balance`, `update_from_value<owner_write_t>(account, tree)` refuses a tree that names `balance` and leaves the account as it was. Who the caller is stays the decision of the program; the library guarantees only that nothing outside the group is read.
- The group is applied inside objects too, as in writing, so the type of an inner object carries the same groups on its fields.
- Entries are found by name, in any order.
- Nothing is converted between kinds. A boolean is read from a boolean, a text from a text, an enum from the name of an enumerator (`unknown_enumerator` otherwise), an object from a record; anything else is `another_kind`.
- An integer property takes an integer of either kind when it fits, `out_of_range` otherwise, and never a real, even `3.0`.
- A real property takes a real. It also takes an integer when the result is exactly the same number, up to 2 to the power 53, because a text format cannot tell `5` from `5.0`; a larger integer is `loses_precision`.
- A `float` property takes a real only when the `float` is exactly the same number: `0.25` is read, `0.1` written as a `double` is `loses_precision`, a number beyond the range of `float` is `out_of_range`. What `to_value` wrote from a `float` is always read back.
- A const field, a `std::string_view`, a character type and `long double` cannot be read: a compile error that names the field.

Collections:

- **A collection is an array**, and the tree has no kind of its own for any of them. `std::vector`, `std::deque`, `std::list`, `std::forward_list`, `std::array`, `std::set` and `std::multiset` are an array of their elements in the order of the collection. `std::pair` and `std::tuple` are an array of their parts. `std::map` and `std::multimap` are an array of pairs, each an array of the key and the value, so a key can be of any supported type. `std::stack` and `std::queue` are the array of the container inside, the oldest element first.
- An element can be anything that a property can be: a number, a text, an enum, an object with properties, another collection.
- A collection is read from an array and from nothing else. `std::array`, `std::pair` and `std::tuple` take exactly as many elements as they have: `read_error::another_size` otherwise.
- **An element given twice for a `std::set`, or a key given twice for a `std::map`, is `read_error::duplicate_element`** with the index of the second one; it is not dropped.
- An error inside a collection carries the index: `items[1].count`, and for a map `prices[0][1]`, the value of the first pair.
- **A collection is replaced as a whole**, in `update_from_value` too: the tree does not say which old element a new one continues. So an element is always created: its required properties must be there, and an optional property without an entry takes its default and not the value of an old element.
- **A `std::optional` that is empty is null, and one that has a value is that value.** Null is taken by a `std::optional` and by nothing else. An entry that is absent and an entry that is null are different: the first follows the rule of the group, required or not, and in `update_from_value` keeps the old value; the second makes the optional empty. A `std::optional` with a value is replaced as a whole, like a collection. A `std::optional` of a `std::optional` is a compile error: it has two ways to be empty and the tree has one null.
- `std::unordered_set`, `std::unordered_map` and `std::priority_queue` are compile errors: the order of their elements is not a part of their value, so two equal collections would give two different trees. Use `std::set`, `std::map`, `std::multiset`.
- To be read, the type of an element needs a default constructor, and `update_from_value` needs the move assignment of the type of a property to be `noexcept`, which it is for the standard collections with the standard allocator and comparison. Both are checked at compile time.

A type with a format of its own:

```cpp
struct user_id_format;

struct [[=mf::serialization::written_as<user_id_format>]] user_id
{
	std::uint64_t number = 0;
};

struct user_id_format
{
	static std::expected<mf::serialization::value, mf::serialization::write_failure> write(const user_id& id)
	{
		return mf::serialization::to_value(id.number);
	}

	static std::expected<user_id, mf::serialization::read_failure> read(const mf::serialization::value& tree)
	{
		return mf::serialization::from_value<std::uint64_t>(tree).transform([](std::uint64_t number) { return user_id{ number }; });
	}
};
```

- **A class or an enum names its format with the annotation `mf::serialization::written_as<Format>`.** The format writes the object into a `value` and reads it back; from then on the type can be a property, an element of a collection, the content of a `std::optional`, or the argument of `to_value` and `from_value` itself.
- A type that cannot be annotated, one of another library, gets its format as a specialization: `template <> struct mf::serialization::format_of<glm::vec3> { ... };` with the same two functions. The specialization must be seen before the type is first written or read; the compiler reports the other order.
- The two functions have exactly the results of `to_value` and `from_value`, so a format can call them for its parts and return what they return. Both take any supported value and not only an object: `to_value(5)`, `from_value<std::vector<int>>(tree)`.
- **A format can refuse**: `read_error::rejected` and `write_error::rejected` are for a value that the type does not accept. The path in the failure of a format is relative to its value, and the library puts the place of the value in front.
- A type with a format is one value: it is replaced as a whole in `update_from_value`, its properties, if it has any, are not asked, and the group of the call is not passed to it. It needs no default constructor. `update_from_value` of such a type itself is a compile error.
- A type that names two formats, or names one and has a specialization too, is a compile error; so is a format without the function that is needed, or with another result.
- Formats that come with the library: `std::chrono::duration` is the number of its own units, an integer or a real as its representation is; `std::filesystem::path` is a text in UTF-8 with `/` between the parts, and a text that is not UTF-8 is `rejected`; `std::complex` is an array of two reals; `std::bitset` is a text of `0` and `1` of exactly its size. `std::chrono::time_point` has no format yet: a clock and its epoch are not a part of the value.

The tree:

- `as_text()`, `as_array()`, `as_record()` and `record::entries()` return views into the value, so calling them on a temporary value is a compile error: the view would outlive it.
- A real can be infinite or not a number, and the tree keeps it. In a comparison a real that is not a number is equal to another such real, so a tree is always equal to its copy; otherwise reals compare as numbers. A format that cannot store such a real will report an error and will not replace it.
- `char`, `wchar_t` and `char8_t`, `char16_t`, `char32_t` are rejected: a character is either a text or a small number, and the library does not guess. `std::int8_t` and `std::uint8_t` are numbers.
- `long double` is rejected, because it does not fit the real number of a `value` without a loss.

## Layout

Each module is a folder in `src/` with everything that belongs to it:

```
src/
    core/
        include/multiform/core.h     the header of the module
        include/multiform/core/      its parts
        tests/                       tests; compile_fail/ holds the uses that must not compile
        demo/                        a demo program with its output
        CMakeLists.txt
    serialization/                   the same layout
third_party/            GoogleTest, downloaded by CMake
```

## Building

GCC 16 or newer (`-std=c++26 -freflection`), CMake 3.28+, Ninja.

```bash
cmake --preset debug
```

```bash
cmake --build --preset debug
```

```bash
ctest --preset debug
```

Presets: `debug`, `release`. Demo programs are in `build/<preset>/src/<module>`.

| Option | Default | Effect |
|---|---|---|
| `MULTIFORM_BUILD_TESTS` | `ON` when built on its own | builds the tests and downloads GoogleTest |
| `MULTIFORM_BUILD_DEMO` | `ON` when built on its own | builds the demo programs |

## Names

Names do not depend on anything but the declaration itself, so they are the same in every source file.

| Name of | Is | Override |
|---|---|---|
| a type | its namespaces and its own identifier joined with `.`, as written: `game::player` is `game.player` | `[[=mf::type_name("...")]]` |
| a property | the field identifier without the `m_` prefix and without leading and trailing `_`: `m_health` is `health` | `[[=mf::rename("...")]]` |
| an enumerator | its identifier as written | `[[=mf::rename("...")]]` after the enumerator name |

There is no naming policy and no name conversion in the library. A format that needs another spelling (`snake_case` keys in JSON, words in an editor) converts the names itself when it writes and reads.

## Known limitations

Misuse is reported as a compile error that names the entity, for example:

```
multiform: 'game::player::m_health': mf::properties marks a whole class; to mark one field use mf::property
```

Every rejection has a test in `tests/compile_fail` of its module: one file with one wrong use, which must fail to compile with the expected message. A file that compiles, or fails with another message, fails the test, and a file that is not listed in `CMakeLists.txt` stops the configuration.

Not supported yet, reported as a compile error:

| Case | Message ends with |
|---|---|
| a class template specialization, or a type nested in one, as a named type | `templates have no type name yet` |
| a type declared inside a function | `a type declared inside a function has no type name yet` |
| an unnamed type, a lambda | `an unnamed type has no type name` |
| a type in an unnamed namespace | `a type in an unnamed namespace has no type name` |
| a bit-field as a property | `a bit-field cannot be a property yet` |
| a property inside an anonymous union or struct, or `mf::properties` on a class that has one | `anonymous union or struct` |
| `mf::properties` on a class with a private or protected field | `mf::properties covers public fields only` |
| a class with properties inherited twice without `virtual` | `its class is a base more than once` |
| a class or enum that is only declared, not defined yet | `is only declared here` |

Rejected as mistakes:

- an annotation in the wrong place: `mf::properties` on a field, `mf::property` or a group on a class, `mf::rename` on a type, `mf::type_name` on a field, any of them on a static member or a function;
- something that is not an annotation used as one: a filter, a type derived from `mf::rename`, `mf::type_name` or `mf::properties_t`;
- `mf::rename` on a field that is not a property;
- `mf::type_name` or `mf::rename` given twice on one entity, also with the same value; an empty name, a name with a zero character, a name given as a character array without the final zero, a type name with an empty part (`.a`, `a.`, `a..b`);
- an annotation of the library on an alias, on a base class in the list of bases, or on a member of an anonymous union where it does not belong;
- two properties of one type, bases included, or two enumerators of one enum with the same name;
- `info_of`, `properties_of`, `type_name_of`, `enums::` used with a type of the wrong kind, `info_of<const T>`;
- a filter without `accepts`, a group used where a filter is needed (`!mf::save`), a visitor that cannot take one of the properties;
- `for_each_property` and `for_each_property_info` for a type that has no properties at all, such as an unmarked class or a wrapper like `std::optional<T>` passed instead of the object inside. A filter that selects nothing is not an error;
- a visitor that returns a value: the result would be ignored, so a visit cannot be stopped or report an error this way;
- `[[mf::property]]` and any other annotation of the library written without `=`, which makes it an attribute that the compiler ignores;
- a visitor that takes the property of a modifiable object by value, also a generic one (`auto value`): a change would be lost. Write `T&` or `auto&` to change the value, `const T&` or `const auto&` to read it. By value is allowed for a const object;
- a visitor whose way of taking the value cannot be checked: a parameter of another type, which would convert the value (`int` for a `double` property), further parameters, or a callable without its own `operator()` such as the result of `std::bind_front` or `std::ref`. The visitor is a lambda, a function or a function object whose second parameter is exactly the type of the property. The library calls exactly the `operator()` it has checked, so another overload of the same visitor cannot be chosen instead;
- `enums::to_string` for an enum in which two enumerators have one value: there would be two names for the value.

Annotations of a class and its members are checked when its properties or its `info_of` are used. `type_name_v` alone checks only the class itself and its namespaces.

Templates work as bases, as holders of properties and in `info_of`: `property_count<box<int>>` is fine, and `info_of<box<int>>` exists with all its bases. Only naming is missing: the `name` of such a description is empty and `type_name_v<box<int>>` is an error. The same holds for a type declared inside a function, a type in an unnamed namespace, a closure type and an unnamed class. `mf::type_name` on such a type is rejected by `info_of`, because the name could not be used. `supports_type_name(^^T)` tells them apart: it says whether the kind of type can be named at all. It does not check annotations, so for a type with two different `mf::type_name` it is `true` and `type_name_of` is still an error.

Filters are objects without data, and selection depends only on their types: `mf::only<mf::save>`, `mf::property_count<T, mf::only<mf::save>>`, `mf::for_each_property(object, visitor, mf::only<mf::save>)`. A filter or a group with data members is rejected; a filter that needs a value takes it as a template parameter (`version_filter<2>`). Passing a type where the object is expected (`mf::only<mf::save_t>`, `property_count<T, mf::all_t>`) is a plain `type/value mismatch` error from the compiler; the library cannot replace it.

Limits of the language. In these cases a program can compile and still not do what was meant, and the library has no way to detect it:

- An annotation on an alias (`using a [[=mf::type_name("x")]] = T;`) is rejected by `type_name_of(^^a)`, but it cannot be seen through a template argument or through a second alias: `type_name_v<a>` silently names `T`. Put the annotation on the type. Reason: a template argument is the type itself, and the alias is gone before the library can see it.
- An inline namespace is part of the type name: `lib::v2::item` is `lib.v2.item`, and moving `inline` to `v3` renames the types. The language does not let the library tell an inline namespace from an ordinary one. For the same reason some types of the standard library get names with internal parts, such as `std.filesystem.__cxx11.path`; give stable names with `mf::type_name`.
- **Type names are not checked for uniqueness.** Two types can be given one `mf::type_name`, and `mf::type_name("a.b")` on one type equals the name of `b` nested in a class named `a`. The identity of a type is `info_of<T>`, not its name; anything that looks types up by name must check uniqueness itself. Reason: the library sees one type at a time and has no way to list the types of a program.
- **A type is identified by the address of `info_of<T>`.** That is one object per type inside one program image. Across shared libraries each image may have its own copy, so do not compare descriptions that come from different images. `type_info` cannot be created or copied through the public interface. For the same reason `derives_from` between descriptions of different images is `false`. Reason: how a program is split into images is decided by the linker and is not visible at compile time. Do not specialize `info_of` and do not use the names in `multiform::detail`.
- **`[[mf::property]]` without `=` is an attribute, not an annotation, and the compiler would ignore it.** Every header of the library therefore turns the warning about an ignored attribute into an error for the rest of the source file, and `multiform::core` also passes `-Werror=attributes` to every target that links it; neither can be switched off. An attribute of another library that the compiler does not know becomes an error too; let it through with `-Wno-attributes=vendor::`. What remains: a declaration that comes before the first header of the library in a project built without CMake, `#pragma GCC diagnostic pop` after the header, and the compiler option `-w`. In these cases the compiler only warns, or says nothing with `-w`, and the field is silently not a property. Reason: a header can change diagnostics only from its own line on, and `-w` removes every diagnostic.
- **Annotations on a template itself are not checked.** The library sees them only on a specialization that is used; a member template with a misplaced annotation is never reported. Reason: the compiler gives no annotations for a template, only for its specializations.
- Annotations of every declaration of an entity are added together, so a second declaration with another `mf::type_name` is reported only where both are visible. A `mf::type_name` on a declaration that only some source files see gives `info_of<T>` different names in different source files, which breaks the one definition rule without a diagnostic; put the annotation on the definition of the type. Reason: the annotations of all declarations arrive merged, and other source files are not visible.
- **A view taken through `->` of a temporary `std::expected` dangles.** `to_value(x)->as_record()` compiles, although the value is gone at the end of the expression: `operator->` of `std::expected` gives a pointer, and for the language what a pointer points at is never a temporary. The library rejects the same mistake written as `to_value(x).value().as_record()` and cannot see this form. Give the result a name first.

Defined behaviour to keep in mind. Nothing here is silent; these are the rules as they are:

- **`info_of<D>.derives_from(info_of<B>)` answers one question:** is there a path of public inheritance from `D` to `B`; a type derives from itself. It does not check that the conversion is unambiguous, so for a class that reaches `B` twice without `virtual` it is `true` although `static_cast` would not compile; do not use it as a licence to cast. It follows every path, so its cost grows with the number of paths, not of classes.
- **`for_each_property` uses the static type.** Called through a reference to a base class it visits the properties of the base only.
- **A temporary object is visited as a constant one**, because a change made to it would be lost: `for_each_property(make(), visitor)` gives the visitor `const T&`. A reference to a property that the visitor keeps is valid as long as the object is, as with any reference in the language.
- `mf::type_name` on a class is also the prefix of the names of its nested types.
- A field of a struct type is a property only if the field itself is marked; marks inside the field's type do not make the field a property.
- Only public bases are listed in `type_info::bases` and seen by `derives_from`. Properties of private and protected bases are still properties of the object.
- **`mf::only` and `mf::except` select by the type of the group, not by its value.** A group used there has no data of its own, and it is named alone: `mf::only<mf::required_save>` is a compile error, because it would select the same as `mf::only<mf::save>`. A group derives from one group. A group with data can still mark a field and be read with `annotation_of`, but it is rejected in `mf::only` and `mf::except`. `mf::only<mf::property>` selects every property, also the ones made by `mf::properties` on the class. To select by a value of an annotation write a filter with `accepts`.
- Property names are unique in the whole type, bases included, whatever the filter: two properties with one name are an error even when they are in different groups and are never requested together.
- Enums are checked as far as the operation needs: `count`, `values` and `contains` check the annotations of the enum and of every enumerator; `names`, `to_string` and `from_string` also require the names to be unique, and `to_string` requires the values to be unique. `enumerator_name_of` checks the enum and the one enumerator it is given.
- A function whose result can be absent returns `std::expected`, never a default value. The error type belongs to the part that reports it: `annotation_of` gives `mf::annotation_error::not_found`, `enums::to_string` gives `mf::enums::error::unknown_value` for a value that is not an enumerator, and `enums::from_string` gives `mf::enums::error::unknown_name`. The calls chain with `and_then`, `transform` and `value_or`.
- `enums::contains<E>(number)` compares the number with the values of the enumerators as numbers, whatever the two integer types are: `contains<E>(-1)` is `false` for an enum whose largest value is `4294967295u`. `bool`, a value of another enum and a number wider than `std::uintmax_t` are rejected.
- Enumerator names are compared with each other only where `mf::rename` is used. An enum with about a thousand renamed enumerators can reach the limit of the compiler for constant evaluation; the compiler then stops with an error that names `-fconstexpr-ops-limit`.
- **`mf::properties` is for classes whose fields are all public.** A private or protected field in such a class is a compile error, so a field added later cannot become a property unnoticed. A private field is made a property one by one with `mf::property` or a group.
- **`mf::except` and `mf::all` take in every property added later.** For data that leaves the program (files, network) select with `mf::only<group>`, so a new field is not sent until it is marked.
- On a const object the values are const, except a `mutable` field and the target of a reference field, which stay writable as in the language.
- `mf::properties` covers the non-static fields of its own class only: static members are not properties, and a derived class does not inherit the mark.
- A group derived from another group belongs to both: a field marked with `quick_t : mf::save_t` is selected by `mf::only<mf::save>`.
- `mf::property_info<member>` exists only for a property that `properties_of` of its class would list; for any other member, and for a member of a class whose properties are rejected, it is a compile error.
- `annotation_of<A>` is an error when the entity has more than one annotation of the type `A`; `all_annotations_of<A>` returns every one.
- `type_info` does not say whether a type is default constructible. That answer depends on where in the program it is first asked: inside the definition of the class the compiler can still give `false` for a class that is default constructible. A module that creates objects must check it itself at the place where the type is registered.
- `type_list::operator[]` with an index out of range ends the program with `std::terminate` in every build configuration; in a constant expression it is a compile error.
- A chain of inheritance of about 250 levels reaches the constant evaluation depth of the compiler in `info_of`; the compiler stops with an error that names `-fconstexpr-depth`.
- `<multiform/core.h>` declares the alias `mf` in the global namespace; a project with its own global `mf` namespace or alias includes the individual headers instead. The messages of the library always spell the names as `mf::`, also when the alias is not declared.

Toolchain:

- Only GCC 16 is supported and tested; the build passes `-freflection`. CMake checks that the compiler has reflection and stops with a message if it does not.
- RTTI is not needed; the library builds with `-fno-rtti`.
- There are no install rules and no `find_package` support; use `add_subdirectory`.

## Using from another project

```cmake
add_subdirectory(multiform)
target_link_libraries(app PRIVATE multiform::core)            # one module
target_link_libraries(app PRIVATE multiform::multiform)       # every module
```
