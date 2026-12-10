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

Every change to the library, by a person or by an AI agent, is reviewed with one question: **can this code compile, run without an error and still give a wrong result?** If it can, the possibility is removed, or the limit is written down in Known limitations.

What the library cannot check is listed under Known limitations, "Behaviour to keep in mind".

## Modules

| Module | Header | Contents |
|---|---|---|
| Core | `<multiform/core.h>` | annotations, property lists with bases, names, enums, `type_info` with base types |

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

	std::cout << *mf::enums::to_string(game::team::blue) << '\n';     // blue; to_string returns an optional
	if (const auto parsed = mf::enums::from_string<game::team>("red"))   // optional<team>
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
| select properties | `mf::all`, `mf::only<group>`, `mf::except<group>`, combined with `&&`, `\|\|`, `!` |
| your own filter | a type derived from `mf::property_filter` with `static consteval bool accepts(std::meta::info)` |
| visit with the description of the property | `mf::for_each_property_info(object, [](auto property, auto& value) {...})` |
| the list itself | `mf::properties_of<T>()`, `mf::property_count<T, filter>` |
| enums | `mf::enums::values<E>`, `names<E>`, `count<E>`, `to_string`, `from_string<E>`, `contains`, `enumerator_name_of` |
| types | `mf::info_of<T>` (name, abstract, default constructible, bases, `derives_from`), `mf::type_name_v<T>` |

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
- `mf::type_name` or `mf::rename` given twice on one entity, also with the same value; an empty name, a name with a zero character, a type name with an empty part (`.a`, `a.`, `a..b`);
- an annotation of the library on an alias, on a base class in the list of bases, or on a member of an anonymous union where it does not belong;
- two properties of one type, bases included, or two enumerators of one enum with the same name;
- `info_of`, `properties_of`, `type_name_of`, `enums::` used with a type of the wrong kind, `info_of<const T>`;
- a filter without `accepts`, a group used where a filter is needed (`!mf::save`), a visitor that cannot take one of the properties.

Annotations of a class and its members are checked when its properties or its `info_of` are used. `type_name_v` alone checks only the class itself and its namespaces.

Templates work as bases, as holders of properties and in `info_of`: `property_count<box<int>>` is fine, and `info_of<box<int>>` exists with all its bases. Only naming is missing: the `name` of such a description is empty and `type_name_v<box<int>>` is an error. The same holds for a type declared inside a function, a type in an unnamed namespace, a closure type and an unnamed class. `mf::type_name` on such a type is rejected by `info_of`, because the name could not be used. `supports_type_name(^^T)` tells them apart: it says whether the kind of type can be named at all. It does not check annotations, so for a type with two different `mf::type_name` it is `true` and `type_name_of` is still an error.

Filters are objects without data, and selection depends only on their types: `mf::only<mf::save>`, `mf::property_count<T, mf::only<mf::save>>`, `mf::for_each_property(object, visitor, mf::only<mf::save>)`. A filter or a group with data members is rejected; a filter that needs a value takes it as a template parameter (`version_filter<2>`). Passing a type where the object is expected (`mf::only<mf::save_t>`, `property_count<T, mf::all_t>`) is a plain `type/value mismatch` error from the compiler; the library cannot replace it.

Behaviour to keep in mind:

- **`info_of<D>.derives_from(info_of<B>)` answers one question:** is there a path of public inheritance from `D` to `B`; a type derives from itself. It does not check that the conversion is unambiguous, so for a class that reaches `B` twice without `virtual` it is `true` although `static_cast` would not compile; do not use it as a licence to cast. It follows every path, so its cost grows with the number of paths, not of classes.
- **`for_each_property` uses the static type.** Called through a reference to a base class it visits the properties of the base only. The visitor always gets the property as an lvalue, also when the object was passed as a temporary.
- `mf::type_name` on a class is also the prefix of the names of its nested types.
- An annotation on an alias (`using a [[=mf::type_name("x")]] = T;`) is rejected by `type_name_of(^^a)`, but it cannot be seen through a template argument or through a second alias: `type_name_v<a>` silently names `T`. Put the annotation on the type.
- A field of a struct type is a property only if the field itself is marked; marks inside the field's type do not make the field a property.
- Only public bases are listed in `type_info::bases` and seen by `derives_from`. Properties of private and protected bases are still properties of the object.
- **`mf::only` and `mf::except` select by the type of the group, not by its value.** A group used there must be an empty type. A group with data can still mark a field and be read with `annotation_of`, but it is rejected in `mf::only` and `mf::except`. `mf::only<mf::property>` selects every property, also the ones made by `mf::properties` on the class. To select by a value of an annotation write a filter with `accepts`.
- Property names are unique in the whole type, bases included, whatever the filter: two properties with one name are an error even when they are in different groups and are never requested together.
- Enums are checked as far as the operation needs: `count`, `values` and `contains` check the annotations of the enum and of every enumerator, and only `names`, `to_string` and `from_string` also require the names to be unique. `enumerator_name_of` checks the enum and the one enumerator it is given.
- `enums::to_string` returns `std::optional<std::string_view>`: it is empty for a value that is not an enumerator. When two enumerators have one value it returns the name of the first, so `from_string` followed by `to_string` can give another name than the one that was read.
- `enums::contains<E>(number)` compares the number with the values of the enumerators as numbers, whatever the two integer types are: `contains<E>(-1)` is `false` for an enum whose largest value is `4294967295u`. `bool`, a value of another enum and a number wider than `std::uintmax_t` are rejected.
- Enumerator names are compared with each other only where `mf::rename` is used. An enum with about a thousand renamed enumerators can reach the limit of the compiler for constant evaluation; the compiler then stops with an error that names `-fconstexpr-ops-limit`.
- An inline namespace is part of the type name: `lib::v2::item` is `lib.v2.item`, and moving `inline` to `v3` renames the types. The language does not let the library tell an inline namespace from an ordinary one. For the same reason some types of the standard library get names with internal parts, such as `std.filesystem.__cxx11.path`; give stable names with `mf::type_name`.
- **Type names are not checked for uniqueness.** Two types can be given one `mf::type_name`, and `mf::type_name("a.b")` on one type equals the name of `b` nested in a class named `a`. The identity of a type is `info_of<T>`, not its name; anything that looks types up by name must check uniqueness itself.
- **`mf::properties` is for classes whose fields are all public.** A private or protected field in such a class is a compile error, so a field added later cannot become a property unnoticed. A private field is made a property one by one with `mf::property` or a group.
- **`mf::except` and `mf::all` take in every property added later.** For data that leaves the program (files, network) select with `mf::only<group>`, so a new field is not sent until it is marked.
- **The visitor takes the value by reference.** A visitor with a fixed parameter type must name the type of the property: `int` for a `double` property is a compile error, because the value would be converted. A generic visitor cannot be checked this way: `auto value` compiles and gets a copy, so write `auto&` or `const auto&`.
- The value returned by the visitor is ignored; `return false` does not stop the visit.
- **A class without properties is visited as nothing.** `for_each_property` on an unmarked class, or on a wrapper such as `std::optional<T>` instead of the object inside, calls the visitor zero times and is not an error.
- On a const object the values are const, except a `mutable` field and the target of a reference field, which stay writable as in the language.
- `mf::properties` covers the non-static fields of its own class only: static members are not properties, and a derived class does not inherit the mark.
- A group derived from another group belongs to both: a field marked with `quick_t : mf::save_t` is selected by `mf::only<mf::save>`.
- `mf::property_info<member>` exists only for a property; for any other member it is a compile error.
- `annotation_of<A>` is an error when the entity has more than one annotation of the type `A`; `all_annotations_of<A>` returns every one.
- A type whose default constructor or destructor is private is described as not default constructible, even if a friend could create it.
- **Do not use `info_of<T>` inside the definition of `T`.** In a default member initializer, a default argument or a `noexcept` of `T` itself the class is complete for the compiler, but its default member initializers are not read yet, so `default_constructible` is silently `false` for a class that is default constructible, for the whole program. The library cannot detect this place. It does reject `info_of` of a nested class used before the end of the enclosing class. Inside the body of a member function `info_of<T>` is correct.
- `type_list::operator[]` with an index out of range ends the program with `std::terminate` in every build configuration; in a constant expression it is a compile error.
- A chain of inheritance of about 250 levels reaches the constant evaluation depth of the compiler in `info_of`; the compiler stops with an error that names `-fconstexpr-depth`.
- **A type is identified by the address of `info_of<T>`.** That is one object per type inside one program image. Across shared libraries each image may have its own copy, so do not compare descriptions that come from different images. `type_info` cannot be created or copied through the public interface. Do not specialize `info_of` and do not use the names in `multiform::detail`.
- **`[[mf::property]]` without `=` is an attribute, not an annotation, and the compiler ignores it.** Built through CMake this is a compile error: `multiform::core` passes `-Werror=attributes` to every target that links it. The option `MULTIFORM_STRICT_ATTRIBUTES=OFF` turns that off, and a project that does not use CMake must pass the flag itself; without it the compiler only warns and the field is silently not a property. Vendor attributes of other libraries are let through with `-Wno-attributes=vendor::`.
- **Annotations on a template itself are not checked.** The library sees them only on a specialization that is used; a member template with a misplaced annotation is never reported.
- Annotations of every declaration of an entity are added together, so a second declaration with another `mf::type_name` is reported only where both are visible. A `mf::type_name` on a declaration that only some source files see gives `info_of<T>` different names in different source files, which breaks the one definition rule without a diagnostic; put the annotation on the definition of the type.
- `<multiform/core.h>` declares the alias `mf` in the global namespace; a project with its own global `mf` namespace or alias includes the individual headers instead. The messages of the library always spell the names as `mf::`, also when the alias is not declared.

Toolchain:

- Only GCC 16 is supported and tested; the build passes `-freflection`. CMake checks that the compiler has reflection and stops with a message if it does not.
- RTTI is not needed; the library builds with `-fno-rtti`.
- There are no install rules and no `find_package` support; use `add_subdirectory`.
