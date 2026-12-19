<p align="center">
  <img src="assets/logo.png" alt="Femboy Language logo" width="180">
</p>

[![Made with: ❤️](https://img.shields.io/badge/Made%20with-❤️-red.svg)]()
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Language: C11](https://img.shields.io/badge/Language-C-blue.svg)](https://en.wikipedia.org/wiki/C)

# Femboy

Femboy is a small dynamically-typed scripting language with its own bytecode
compiler and stack-based virtual machine, written in portable C. The project was created purely as a joke.

> **Language Model:** Femboy speaks its own dialect — all keywords are replaced
> with Femboy-themed slang. `let` → `insert_into`, `fn` → `roleplay`, `print` → `moan`,
> `if` → `harder_if`, `else` → `or_im_gonna_cum`, `while` → `ride_until`, etc.
> It's the same powerful language, just with a lot more personality.

```femboy
roleplay fib(n) {
    harder_if (n < 2) { cuming n; }
    cuming fib(n - 1) + fib(n - 2);
}

insert_into numbers = [1, 2, 3];
push(numbers, fib(10));
moan(numbers);

try_me {
    throw_me "oops!";
} catch_me (e) {
    moan("caught: " + e);
}
```

Every stage is a separate, documented module. Error handling never calls
`exit()` from inside the pipeline — every function returns a status code and
fills in a `FemboyError`, so the whole thing can be embedded, tested, or have
its error paths fuzzed without the process dying unexpectedly. The codebase is
deliberately kept small so a newcomer can read it start to finish in an
afternoon.

## Features

- Types: numbers (`double`), strings, booleans, `nil` (`empty_balls`), arrays
- Variables: `insert_into x = 10;`
- Arithmetic and logic: `+ - * / % ++ --`, `== != < > <= >=`, `&& || !`
- Control flow: `harder_if`/`or_im_gonna_cum`, `ride_until`, `femboy_hours (init; cond; step) { ... }`, `stop_riding`, `keep_riding`
- Functions with recursion: `roleplay name(a, b) { ... cuming ...; }`
- Arrays: literals `[1, 2, 3]`, indexing `a[i]`, `a[i] = x`, `len(a)`, `push(a, x)`
  (arrays are reference types — assigning or passing one shares the same
  underlying object, just like in Python or JavaScript)
- Maps (hash tables): literals `{"key": value, ...}`, indexing `m["key"]`,
  `m["key"] = value`, `len(m)`, `has(m, key)`, `keys(m)`, `delete(m, key)`.
  Keys are always strings; maps are reference types, same as arrays.
- Exceptions: `try_me { ... } catch_me (e) { ... }`, `throw_me expr;`
- Math built-ins: `abs`, `sqrt`, `pow`, `floor`, `ceil`, `round`, `min`, `max`, `random`
- String built-ins: `substr`, `indexOf`, `toUpperCase`, `toLowerCase`, `trim`,
  `split`, `charAt`, `replace` (all operate on bytes, so non-ASCII text like
  Cyrillic is preserved correctly by length/copy operations, but case
  conversion only affects ASCII letters)
- A real garbage collector: mark-and-sweep, runs automatically when the heap
  grows past a threshold, correctly handles cycles (an array can contain
  itself without leaking or crashing)
- `moan(expr);` for output, `// line comments`, `/* block comments */`
- String escapes: `\n`, `\t`, `\r`, `\"`, `\\` inside string literals (an
  unrecognized escape like `\d` is a lexer error, not silently dropped)
- Multi-file programs: `import "path/to/file.femboy";` — expanded at the text
  level before lexing (like C's `#include`, not like Python's `import`):
  every function and global from the imported file becomes visible with
  no namespacing. The path resolves relative to the importing file. The
  same file imported more than once (directly or transitively) is only
  included once; a cyclic import is a clean error, not a hang.

## The Femboy Dialect

| Standard Syntax | Femboy Slang | Meaning |
|-----------------|--------------|---------|
| `let` | `insert_into` | Declare a variable |
| `fn` | `roleplay` | Declare a function |
| `if` | `harder_if` | Conditional |
| `else` | `or_im_gonna_cum` | Else branch |
| `while` | `ride_until` | While loop |
| `for` | `femboy_hours` | For loop |
| `break` | `stop_riding` | Break out of loop |
| `continue` | `keep_riding` | Continue loop |
| `return` | `cuming` | Return from function |
| `print` | `moan` | Print to console |
| `try` | `try_me` | Try block |
| `catch` | `catch_me` | Catch exception |
| `throw` | `throw_me` | Throw exception |
| `true` | `oh_yes` | Boolean true |
| `false` | `not_there` | Boolean false |
| `null` | `empty_balls` | Null/nothing |

## Building

Femboy has no dependencies beyond a C compiler and libm.

```sh
gcc -O2 -Iinclude src/*.c -o femboy -lm
./femboy examples/hello.fmb
```

A `Makefile` is also provided:

```sh
make        # builds ./femboy
make clean
```

### Debugging

Run with `--dump` to print the disassembled bytecode before execution:

```sh
./femboy examples/test_ok.fmb --dump
```

Set `FEMBOY_GC_LOG=1` to print a line every time the garbage collector runs:

```sh
FEMBOY_GC_LOG=1 ./femboy examples/test_gc_references.fmb
```

## Exit codes

Femboy never crashes or calls `exit()` from inside the lexer, parser,
compiler, or VM for ordinary user errors — every failure produces a specific
exit code and a message with the line/column where possible:

| Code | Meaning                                                    |
|------|-------------------------------------------------------------|
| 0    | Success                                                    |
| 1    | Usage error (bad command-line arguments)                   |
| 2    | Out of memory (fatal, cannot be recovered from)             |
| 3    | I/O error (couldn't read the source file)                  |
| 4    | Lexical error (invalid token)                               |
| 5    | Parse error (invalid syntax)                                 |
| 6    | Compile error (e.g. calling an undefined function)           |
| 7    | Runtime error (e.g. division by zero, uncaught exception)    |

## Contributing

Contributions are welcome — see [CONTRIBUTING.md](CONTRIBUTING.md) for the
workflow, coding style, and how to run the test suite locally.

## License

Femboy is released under the [MIT License](LICENSE).

## Additional built-ins

- `type(value)` returns the type name.
- `toString(value)` converts a value to its textual representation.
- `toNumber(string)` parses a finite number; invalid strings raise a runtime error. Numbers are returned unchanged.
- `sin(number)` and `cos(number)` use radians.
- `input()` reads one line from standard input without its line ending, or returns `empty_balls` at EOF.

Array indices must be representable integers. Both `.fmb` and `.femboy` filenames remain supported; examples use `.fmb`.

## Testing

Run `make test` with Python 3 installed. Run `make sanitize CC=clang` for AddressSanitizer and UndefinedBehaviorSanitizer checks. See [the roadmap](ROADMAP.md) for planned features.

## Themed standard-library names

The original function names are still accepted. The themed names are aliases
of the same operations, with the same argument counts and return values.
New built-in names are reserved for function definitions.

| Original name | Themed name |
|---|---|
| `import "file.fmb";` | `come_inside "file.fmb";` |
| `input()` | `beg_for_it()` |
| `len(x)` | `how_big(x)` |
| `push(array, item)` | `push_deeper(array, item)`, `give_me_more(array, item)` |
| `type(x)` | `whats_your_type(x)` |
| `toString(x)` | `dress_as_string(x)` |
| `toNumber(x)` | `dress_as_number(x)` |
| `random()` | `be_naughty()` |
| `min(a, b)` | `smol(a, b)` |
| `max(a, b)` | `thicc(a, b)` |
| `split(text, sep)` | `spread(text, sep)` |
| `replace(text, from, to)` | `swap(text, from, to)` |
| `substr(text, start, length)` | `slice(text, start, length)` |
| `indexOf(text, search)` | `seek_inside(text, search)` |
| `charAt(text, index)` | `touch_at(text, index)` |
| `toUpperCase(text)` | `shout(text)` |
| `toLowerCase(text)` | `murmur(text)` |
| `trim(text)` | `clean_the_edges(text)` |
| `has(map, key)` | `owns(map, key)` |
| `keys(map)` | `show_keys(map)` |
| `delete(map, key)` | `discard(map, key)` |

### New built-ins

These functions are available under both their conventional and themed names.

| Original name | Themed name | Behavior |
|---|---|---|
| `pop(array)` | `pull_out(array)` | Removes and returns the last item; error if empty. |
| `remove(array, index)` | `take_it_off(array, index)` | Removes and returns the item at an integer index. |
| `clear(array)` | `clean_the_mess(array)` | Clears in place and returns the array. |
| `reverse(array)` | `turn_over(array)` | Reverses in place and returns the array. |
| `sort(array)` | `get_in_position(array)` | Sorts in place and returns the array; finite numbers or strings of one type only. |
| `shuffle(array)` | `mix_up(array)` | Shuffles in place and returns the array (not cryptographically secure). |
| `join(array, sep)` | `get_together(array, sep)` | Joins an array of strings. |
| `repeat(text, count)` | `one_more_time(text, count)` | Repeats a string a nonnegative integer number of times. |
| `assert(condition)` | `be_a_good_boy(condition)` | Returns true or raises a runtime error if the value is falsey. |
| `readFile(path)` | `peek_inside(path)` | Reads a text file; embedded NUL bytes are rejected. |
| `writeFile(path, text)` | `leave_a_mark(path, text)` | Creates or overwrites a file; returns true on success. |
| `sleep(seconds)` | `exhausted(seconds)` | Pauses execution for 0–86400 seconds. |
| `debug(value)` | `expose(value)` | Prints type and value to stderr, returns the original value. |
| `exit()` | `im_done()` | Stops the VM successfully without exiting the host process. |

The file functions use paths relative to the process working directory and
the host's file permissions; only run trusted scripts. Writes overwrite files.
String operations and string sorting are byte-based. `come_inside` uses the
same textual inclusion as `import`; module namespaces and export declarations
are not implemented yet.

Try `./femboy examples/themed.fmb` after building.
