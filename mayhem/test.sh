#!/usr/bin/env bash
# mayhem/test.sh — runs the known-answer selftest that build.sh built with normal flags
# (mayhem/test/selftest.cc: Markdown2Html, glens_parse_response, MeCab tokenization, levenshtein,
# LunaHook RPC encode/decode) and reports CTRF counts.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"
cd "$SRC"
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

BIN=mayhem/build-test/luna_selftest
[ -x "$BIN" ] || { echo "missing $BIN — run mayhem/build.sh first" >&2; emit_ctrf luna-selftest 0 1; exit 1; }
EXPECTED=10
out="$("$BIN" mayhem/test/glens_response.bin /var/lib/mecab/dic/ipadic-utf8 2>&1)"; rc=$?
echo "$out"
passed=$(grep -c '^PASS ' <<<"$out" || true)
failed=$(grep -c '^FAIL ' <<<"$out" || true)
# every expected check must have reported; a missing line (crash, early exit) counts as a failure
missing=$(( EXPECTED - passed - failed )); [ "$missing" -gt 0 ] || missing=0
[ "$rc" -eq 0 ] || [ "$failed" -gt 0 ] || [ "$missing" -gt 0 ] || failed=1
emit_ctrf luna-selftest "$passed" "$(( failed + missing ))"
