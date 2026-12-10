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
- **Not supported means rejected.** When the library cannot guarantee that an operation is correct, the operation does not compile.
- **Explicit over implicit.** Properties are opt-in. Renaming, conversion and anything potentially unsafe happen only when asked for.
- **No guessing.** When a request can be read in more than one way, the library asks for an explicit choice instead of picking one.
- **Deterministic behaviour.** Metadata follows written rules and does not depend on include order, on the order of first use, on the build configuration or on details of the implementation.
- **Safety is not optional.** The checks are active in every supported build configuration, and an optimization must keep every guarantee.
- **Good design is the easy path.** The library is opinionated: it rewards clear, maintainable and predictable code and resists a workaround. When a construct hides a design mistake or cannot be supported safely, the library rejects it and explains the alternative. A restriction that protects correctness is a design decision, not a missing feature.

**An operation that is not supported is better than an operation that silently gives a wrong result.**

Every change to the library, by a person or by an AI agent, is reviewed with one question: **can this code compile, run without an error and still give a wrong result?** If it can, the possibility is removed, or the limit is documented.
