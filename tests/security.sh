#!/usr/bin/env bash
set -euo pipefail
BIN="${1:-build/xeros}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
expect_fail() {
  name="$1"; expected="$2"
  if "$BIN" "$tmp/$name.xrs" >"$tmp/out" 2>"$tmp/err"; then
    echo "FAIL: $name unexpectedly succeeded" >&2; exit 1
  fi
  if ! grep -Fq "$expected" "$tmp/err"; then
    echo "FAIL: $name did not report expected error: $expected" >&2
    cat "$tmp/err" >&2; exit 1
  fi
  echo "PASS: $name"
}
cat >"$tmp/no_module.xrs" <<'XRS'
sqrt: 9;
XRS
expect_fail no_module "module @math is not loaded"
cat >"$tmp/unknown_module.xrs" <<'XRS'
@process;
say: "should not run";
XRS
expect_fail unknown_module "unknown or unavailable module @process"
cat >"$tmp/div_zero.xrs" <<'XRS'
calc: 10 / 0;
XRS
expect_fail div_zero "division by zero"
cat >"$tmp/negative_sqrt.xrs" <<'XRS'
@math;
sqrt: 0 - 9;
XRS
expect_fail negative_sqrt "sqrt domain error"
cat >"$tmp/duplicate.xrs" <<'XRS'
let: $x = 1;
let: $x = 2;
XRS
expect_fail duplicate "already exists"
cat >"$tmp/no_shell.xrs" <<'XRS'
@system;
exec: "echo unsafe";
XRS
expect_fail no_shell "unknown or unavailable module @system"
cat >"$tmp/bad_char.xrs" <<'XRS'
say: "valid";
@bad!;
XRS
expect_fail bad_char "$tmp/bad_char.xrs:2:5: lexer error"
cat >"$tmp/unterminated.xrs" <<'XRS'
say: "not closed
XRS
expect_fail unterminated "$tmp/unterminated.xrs:1:17: lexer error"
echo "Security regression checks passed."
