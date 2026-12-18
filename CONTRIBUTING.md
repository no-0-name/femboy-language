# Contributing to Femboy

Thank you for your interest in contributing to Femboy! This document will help you get started.

## Code of Conduct

We are committed to providing a welcoming and inclusive environment for everyone. Please be respectful and kind to others. Harassment, discrimination, or offensive behavior will not be tolerated.


### Prerequisites

- A C compiler (GCC, Clang, or MSVC)
- Make (optional, but recommended)
- Git

### Building the Project

```bash
# Clone the repository
git clone https://github.com/no-0-name/femboy-language.git
cd femboy-language

# Build with Make
make

# Or manually
gcc -O2 -std=c11 -Wall -Wextra -Iinclude src/*.c -o femboy -lm

# Run a test program
./femboy examples/hello.fmb

```

Run `make test` (Python 3 required) and `make sanitize` before submitting changes.
