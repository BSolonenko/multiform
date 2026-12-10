# Rules for work on multiform

These rules are mandatory for every contributor, human or AI agent. They restate the "Design principles" section of `README.md`; when the two differ, fix the difference, do not pick one.

## Priorities

Highest first. A lower one never overrides a higher one.

1. Correctness — the result is right.
2. Safety — nothing dangerous happens.
3. Predictability — the result is the expected one.
4. Maintainability — the code is easy to keep correct.
5. Performance — at run time and at build time.
6. Convenience — the library is pleasant to use.
7. Flexibility — the library adapts to different needs.

When two options differ in a higher priority, take the better one there, whatever it costs in the lower ones. Do not trade correctness or safety for a nicer API, a shorter build or a more general feature.

## The review question

Ask it about every change, before proposing it and when reviewing it:

**Can this code compile, run without an error and still give a wrong result?**

If it can, do one of two things:

- remove the possibility: make the case a compile error with a message that names the entity and says what to write instead;
- if the language does not allow that, write the limit down in "Known limitations" of `README.md`.

Never leave such a case undocumented, and never hide it behind a default value, a fallback or a silent skip.

## What follows from this

- An unsupported case must not compile. Do not half-support it.
- When a request is ambiguous, reject it. Do not pick the first match or guess the intent.
- Do not drop, truncate or convert data without an explicit instruction from the user of the library.
- Results must not depend on include order, on the order of first use or on the build configuration.
- A check must not be removable by a build configuration, and an optimization must keep every guarantee.
- A construct that hides a design mistake is rejected with advice. Do not add a mode that supports a workaround.
- Every rejected case gets a test that proves it is rejected.
