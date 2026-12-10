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

## Known limitations

Misuse is reported as a compile error that names the entity, for example:

```
multiform: 'game::player::m_health': mf::properties marks a whole class; to mark one field use mf::property
```

Rejected as mistakes:

- an annotation in the wrong place: `mf::properties` on a field, `mf::property` or a group on a class, `mf::rename` on a type, `mf::type_name` on a field, any of them on a static member or a function;
- something that is not an annotation used as one: a filter, a type derived from `mf::rename`, `mf::type_name` or `mf::properties_t`;
- `mf::rename` on a field that is not a property;
- `mf::type_name` or `mf::rename` given twice on one entity, also with the same value; an empty name, a name with a zero character;
- an annotation of the library on an alias, on a base class in the list of bases, or on a member of an anonymous union where it does not belong.

Behaviour to keep in mind:

- `annotation_of<A>` is an error when the entity has more than one annotation of the type `A`; `all_annotations_of<A>` returns every one.
- **`[[mf::property]]` without `=` is an attribute, not an annotation, and the compiler ignores it.** Built through CMake this is a compile error: `multiform::core` passes `-Werror=attributes` to every target that links it. The option `MULTIFORM_STRICT_ATTRIBUTES=OFF` turns that off, and a project that does not use CMake must pass the flag itself; without it the compiler only warns and the field is silently not a property. Vendor attributes of other libraries are let through with `-Wno-attributes=vendor::`.
- **Annotations on a template itself are not checked.** The library sees them only on a specialization that is used; a member template with a misplaced annotation is never reported.
- Annotations of every declaration of an entity are added together, so a second declaration with another `mf::type_name` is reported only where both are visible.

Toolchain:

- Only GCC 16 is supported and tested; the build passes `-freflection`. CMake checks that the compiler has reflection and stops with a message if it does not.
- RTTI is not needed; the library builds with `-fno-rtti`.
- There are no install rules and no `find_package` support; use `add_subdirectory`.
