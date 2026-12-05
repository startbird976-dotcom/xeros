# XEROS 0.3.1-dev — Verified Build Status

This archive contains the source for the implemented XEROS interpreter subset.
It is not a claim that the originally discussed full language design is complete.

## Verified in this build environment

- `make clean all test` — passed
- `go vet ./...` — passed
- C lexer compiled with `-Wall -Wextra -Wpedantic`
- C++17 runtime compiled with `-Wall -Wextra -Wpedantic`
- Functional, CLI, check-mode, and security regression scripts passed

## Supported now

- `say`, `calc`, `let`, `set`
- Numeric arithmetic: `+ - * /` and parentheses
- String literals and variables
- Comments with `//`
- Module declarations: `@core`, `@math`, `@string`, `@terminal`
- Math built-ins: `sqrt`, `abs`, `floor`, `ceil`, `round`
- String built-ins: `upper`, `lower`, `len`
- Terminal built-in: `banner`
- CLI: direct run, `run`, `check`, `--version`, `--help`

## Not implemented

User-defined functions, conditionals, loops, arrays, structs, custom types, bytecode,
static type checking, package manager, file I/O, networking, HTTP, database, JSON,
cryptographic APIs, concurrency, and FFI are not implemented in this release.

## Security notes

The runtime does not expose shell, process, filesystem, or network APIs. It is not a
sandbox and must not be used to execute untrusted source files. Passing regression
tests is not proof of vulnerability absence. No independent audit has been performed.

## Build

```sh
pkg install clang make golang   # Termux
make clean all test
make install PREFIX="$PREFIX"
```
