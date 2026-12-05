# XEROS Security Notes (development build)

## Current defensive measures (0.3.1-dev)

- Source input is capped at 1 MiB.
- Lexer token storage is capped at 100,000 tokens.
- Token text is bounded by the lexer's fixed token buffer.
- Runtime variable count is capped at 4,096.
- String values are capped at 64 KiB.
- Numeric parsing checks conversion errors and rejects non-finite values.
- Arithmetic checks division by zero and non-finite results.
- `sqrt` rejects negative inputs.
- Built-in modules are explicitly allowlisted (`core`, `math`, `string`, `terminal`).
- No language feature exists for shell execution, process spawning, dynamic library loading, or arbitrary native extensions.

## Important limitations

This is not a security sandbox. The interpreter is a native executable and inherits the operating-system permissions of the user running it. Do not run untrusted `.xrs` programs. The source has not undergone an independent security audit, and these controls do not establish that it is vulnerability-free.

## Safe deployment recommendations

Run tools as an unprivileged user, keep the runtime updated, avoid processing untrusted source files, and use OS-level sandboxing/containers if evaluating third-party programs. Network, file, process, and database modules must remain unavailable until their permission model and tests are implemented.
