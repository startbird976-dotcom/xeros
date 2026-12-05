# XEROS 0.3.1-dev Release Notes

This is a source-code release of the experimental XEROS interpreter.

## Included
- C lexer with bounded token storage and source-positioned lexer errors.
- C++17 interpreter with numeric/string variables and arithmetic expressions.
- Allowlisted `core`, `math`, `string`, and `terminal` built-ins.
- Go CLI launcher with run/check/help/version commands.
- Functional, CLI, check-mode, and security regression tests.
- Build instructions and explicit security/feature limitations.

## Verification performed for this archive
- `make clean all test`
- `go vet ./...`
- Clang C and C++ builds with `-Wall -Wextra -Wpedantic -Werror`
- AddressSanitizer + UndefinedBehaviorSanitizer runs across all `.xrs` test and example programs

These checks cover the included tests and sample programs only. They are not a formal verification or independent security audit.

## Not a complete language
User-defined functions, conditional statements, loops, arrays, structs, a static type checker, bytecode VM, package manager, FFI, file/network/database/crypto APIs, JSON, concurrency, and GUI are not implemented in this release.
