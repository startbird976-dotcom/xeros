#!/usr/bin/env bash
set -euo pipefail
BIN="${1:-build/xeros}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cat > "$tmp/good.xrs" <<'XRS'
@math;
let: $n = 12;
say: "this output must be suppressed";
sqrt: $n * $n;
XRS
out="$("$BIN" check "$tmp/good.xrs")"
if grep -q 'this output must be suppressed' <<<"$out"; then
  echo 'FAIL: check mode executed program output' >&2; exit 1
fi
grep -Fq 'passed validation' <<<"$out"
echo 'Check-mode regression checks passed.'
