# Changelog

## Unreleased

- Add regression tests, runnable examples and GitHub Actions CI.
- Track header dependencies in Make and provide sanitizer builds.
- Reject fractional, non-finite and out-of-range array indices before integer conversion.
- Guard string index conversions and substring length arithmetic.
- Add type, toString, toNumber, sin, cos and input built-ins.
- Correct contributor instructions.
- Add themed standard-library aliases, including `come_inside` for imports.
- Add array mutation, sorting, shuffling, assertions, string joining/repetition,
  text file I/O and graceful VM termination with conventional and themed names.
- Extend regression tests and allow the Python runner to locate the interpreter
  automatically when no command-line argument is provided.
