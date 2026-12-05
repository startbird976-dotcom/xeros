# XEROS Standard Library

This release implements a deliberately small, allowlisted set of built-in modules.

| Module | Implemented operations | Notes |
|---|---|---|
| `@core;` | `say:`, `calc:`, `let:`, `set:` | Core statements |
| `@math;` | `sqrt:`, `abs:`, `floor:`, `ceil:`, `round:` | Numeric input; domain and finite-result checks |
| `@string;` | `upper:`, `lower:`, `len:` | `len` counts bytes; case conversion is ASCII/C-locale |
| `@terminal;` | `banner:` | Writes a string followed by a newline if needed |

## Example

```xeros
@terminal;
@string;
@math;

banner: "XEROS TOOLKIT";
upper: "hello";
len: "XEROS";
sqrt: 144;
```

## Not implemented yet

File I/O, JSON, time, random, encoding, cryptography, arrays, regular expressions,
networking, HTTP, and databases are roadmap items, not available modules in this build.
The runtime rejects unknown modules rather than dynamically loading arbitrary code.
