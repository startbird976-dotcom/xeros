# XEROS 0.3.1-dev — Source Release

XEROS is an experimental, interpreted programming-language prototype with a C lexer, C++ runtime, and Go command-line launcher. This is a real source release, but **not an industrial-ready language**. The implemented subset and known limitations are listed precisely below.

## Implemented syntax

```xeros
@math;
@string;
@terminal;

banner: "XEROS / TOOLKIT\nRuntime 0.3.1";
let: $name = "XEROS";
let: $base = 40;
set: $base = $base + 2;
say: $name;
say: $base;
calc: (10 + 20) * 5;
upper: "hello";
lower: "NETWORK";
len: "XEROS";
sqrt: 144;
abs: 0 - 20;
floor: 3.9;
ceil: 3.1;
round: 3.6;
```

### Language features currently implemented

- `say:` output for string, number, and variables.
- `calc:` arithmetic expression evaluation.
- `let:` create numeric or string variables; duplicate names are rejected.
- `set:` update an existing variable without changing its type.
- Arithmetic `+`, `-`, `*`, `/` and grouping with parentheses.
- `//` line comments.
- Module declarations `@core;`, `@math;`, `@string;`, `@terminal;`.
- `@math`: `sqrt:`, `abs:`, `floor:`, `ceil:`, `round:`.
- `@string`: `upper:`, `lower:`, `len:` (length is measured in UTF-8 bytes, not Unicode characters).
- `@terminal`: `banner:`.
- String escapes: `\\`, `\"`, `\n`, `\r`, `\t`.
- CLI: `xeros file.xrs`, `xeros run file.xrs`, `xeros check file.xrs`, `xeros --version`, `xeros --help`.

## Build and test

Dependencies: C compiler, C++17 compiler, Go toolchain, and Make.

```sh
make clean all
make test
./build/xeros --version
./build/xeros check examples/hello.xrs
./build/xeros run examples/hello.xrs
```

Install to a prefix:

```sh
make install PREFIX="$PREFIX"   # Termux
sudo make install                 # Debian/Kali/Ubuntu, default /usr/local
```

Termux dependencies:

```sh
pkg update
pkg install clang make golang
```

Debian/Kali/Ubuntu dependencies:

```sh
sudo apt update
sudo apt install build-essential make golang-go
```

## Explicitly not implemented

This release does not implement user-defined functions (`#`/`&`), conditionals, loops, arrays, structs, user-defined types, a static type checker, bytecode compiler/VM, package manager, FFI, file I/O, network/HTTP, database, cryptographic APIs, JSON, concurrency, or GUI. These are future work, not working features in this archive.

## Security model and limits

- Source input is capped at 1 MiB; token count is capped at 100,000; variable count at 4,096; decoded string size at 64 KiB.
- Numeric values are checked for non-finite results and division by zero.
- Module names are allowlisted; unavailable modules are rejected.
- The runtime does not expose shell, process, file, or network APIs.
- `check` parses and evaluates the implemented subset while suppressing program output; it is not a separate compiler or formal verifier.
- This interpreter is **not a sandbox**. It inherits the operating-system permissions of the process. Do not run untrusted `.xrs` files.
- Tests and compiler warnings do not prove the absence of vulnerabilities. No independent security audit has been performed.

## License

No license is granted by this prototype archive. Add an explicit license before redistributing it as an open-source project.
