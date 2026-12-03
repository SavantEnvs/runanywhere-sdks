#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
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

# Upstream's own CTest unit tests for the code the harnesses fuzz (tool calling, structured output,
# thinking tags, CUA, registry/model-artifact copy, extraction, solutions, ...), built by
# mayhem/build.sh with normal flags into build/mayhem-tests. Each binary asserts known outputs.
TESTS_DIR="$SRC/build/mayhem-tests"
[ -f "$TESTS_DIR/CTestTestfile.cmake" ] || { echo "missing $TESTS_DIR — run mayhem/build.sh first" >&2; emit_ctrf cmake-ctest 0 1; exit 1; }
SEL='^(cua_tests|llm_thinking_tests|tool_calling_tests|tool_value_json_tests|structured_output_tests|json_schema_to_gbnf_tests|schema_to_json_tests|model_registry_proto_tests|model_artifact_copy_tests|extraction_tests|model_id_from_url_tests|telemetry_extraction_tests|proto_buffer_tests|solution_runner_tests|register_model_from_url_tests|model_assignment_proto_tests)$'
log=$(mktemp)
ctest --test-dir "$TESTS_DIR" -R "$SEL" -V -j1 2>&1 | tee "$log"
total=$(sed -nE 's/.*tests passed, ([0-9]+) tests? failed out of ([0-9]+).*/\2/p' "$log" | tail -1)
failed=$(sed -nE 's/.*tests passed, ([0-9]+) tests? failed out of ([0-9]+).*/\1/p' "$log" | tail -1)
# A test only counts as passed if its own binary printed a pass verdict (ctest -V prefixes test
# output with "<n>: "); a binary that exits 0 without running its assertions prints none.
verdicts=$(grep -E '^[0-9]+: ' "$log" | grep -vE '^[0-9]+: (Test command|Working Directory|Environment variables|Test timeout)' \
  | grep -iE 'pass|\bok\b|success|checks, 0 failures' | cut -d: -f1 | sort -u | wc -l)
rm -f "$log"
expected=16
if [ -z "$total" ] || [ "$total" -ne "$expected" ]; then
  echo "expected $expected tests, ctest ran ${total:-none}" >&2
  emit_ctrf cmake-ctest 0 "$expected"; exit 1
fi
silent=$(( total - failed - verdicts )); [ "$silent" -gt 0 ] || silent=0
echo "ctest: $total run, $failed failed, $verdicts printed a pass verdict"
emit_ctrf cmake-ctest $(( total - failed - silent )) $(( failed + silent ))
