#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-build/xeros}"

"$BIN" --version | grep -Eq '^XEROS [0-9]+\.[0-9]+\.[0-9]+(-[A-Za-z0-9.]+)?$'
"$BIN" --help | grep -Fq 'xeros check <file.xrs>'
"$BIN" check tests/stdlib.xrs | grep -Fq 'passed validation'
"$BIN" run tests/hello.xrs | grep -Fxq 'Hello World'

if "$BIN" check tests/does-not-exist.xrs >/dev/null 2>&1; then
    echo 'FAIL: missing file accepted' >&2
    exit 1
fi

echo 'CLI regression checks passed.'
