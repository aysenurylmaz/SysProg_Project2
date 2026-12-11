#!/usr/bin/env bash
# Automated Test Suite for SysProg Project 2 (minishell)
# Owner: Member 4 (scaffold & integration); each member implements their scenarios.
#
# Requirements (Section 7):
#   - Runs inside a temporary directory (mktemp -d)
#   - Never modifies user files and never requires root privileges
#   - Produces automatic PASS/FAIL results and identifies failing scenarios
#   - NEVER uses the same file simultaneously as source and target (e.g., `cat out.txt >> out.txt`)

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)" || exit 1
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)" || exit 1
MINISHELL="${PROJECT_ROOT}/minishell"
BENCHMARK_TOOL="${PROJECT_ROOT}/tests/testdata/mycat_bench"

if (( $# == 0 )); then
    TEST_PROGRAM="${MINISHELL}"
elif (( $# == 1 )) && [[ "$1" == --benchmark-only ]]; then
    TEST_PROGRAM="${BENCHMARK_TOOL}"
else
    echo "Usage: $0 [--benchmark-only]" >&2
    exit 2
fi

if [[ ! -x "${TEST_PROGRAM}" ]]; then
    echo "Error: ${TEST_PROGRAM} is missing. Run 'make' or 'make benchmark-tool'." >&2
    exit 1
fi

TMP_DIR="$(mktemp -d)" || exit 1
cleanup() {
    rm -rf "${TMP_DIR}"
}
trap cleanup EXIT

PASS_COUNT=0
FAIL_COUNT=0

report_pass() {
    echo "[PASS] $1"
    PASS_COUNT=$((PASS_COUNT + 1))
}

report_fail() {
    echo "[FAIL] $1"
    FAIL_COUNT=$((FAIL_COUNT + 1))
}

cd "${TMP_DIR}" || exit 1

echo "Running test suite in temporary directory: ${TMP_DIR}"
echo "--------------------------------------------------------"

# TODO(Member 1): Scenario 1 - External command execution & waiting for child
# TODO(Member 1): Scenario 2 - echo test > out.txt and echo more >> out.txt
# TODO(Member 1): Scenario 3 - Standard input redirection with cat < input.txt
# TODO(Member 1): Scenario 4 - Redirection order: > out.txt 2>&1 vs 2>&1 > out.txt
# TODO(Member 1): Scenario 5 - Custom fd redirection (3> / 9>) with tests/fd_writer
# TODO(Member 2): Scenario 6 - myls -F classification (regular, dir '/', symlink '@', exec '*')
# TODO(Member 2 & 3): Scenario 7 - mydu & mydu -n on nested tree with hard links
# TODO(Member 3): Scenario 8 - mylink, mysymlink, myreadlink, mychmod, myumask
# TODO(Member 3): Scenario 9 - unlink() on an open file descriptor (tests/unlink_open_test)
# Scenario 10: Use a binary fixture containing NUL and 0xff and a partial final block.
run_benchmark() {
    if [[ "${TEST_PROGRAM}" == "${BENCHMARK_TOOL}" ]]; then
        "${BENCHMARK_TOOL}" "$@"
    else
        # The scenario supplies fixed, whitespace-free arguments in the temporary directory.
        printf 'mycat_bench %s\nexit\n' "$*" | "${MINISHELL}"
    fi
}

scenario_10() {
    dd if=/dev/zero of=source.bin bs=1048576 count=20 status=none &&
        printf '\377\000\200' >> source.bin &&
        printf 'existing target bytes' > result.C || return 1

    run_benchmark source.bin result > benchmark.log 2>&1 || return 1
    local spec method size target
    for spec in A:1 B:128 B:1024 B:8192 B:65536 C:0 D:128 D:1024 D:8192 D:65536; do
        method="${spec%:*}"
        size="${spec#*:}"
        target="result.${method}"
        if [[ "${method}" == B || "${method}" == D ]]; then
            target+="-${size}"
        fi
        cmp -s source.bin "${target}" &&
            grep -Eq "${method} buffer=${size} bytes=20971523 real=[0-9]+\.[0-9]+ user=[0-9]+\.[0-9]+ sys=[0-9]+\.[0-9]+ verified$" benchmark.log ||
            { echo "Missing or incorrect output for ${spec}" >&2; return 1; }
    done

    # Also exercise -m, -b, truncation, the same-inode guard and minimum source size.
    dd if=/dev/zero of=single.bin bs=1048576 count=21 status=none || return 1
    run_benchmark -m D -b 1024 source.bin single.bin > single.log 2>&1 &&
        cmp -s source.bin single.bin &&
        grep -q 'D buffer=1024 bytes=20971523 .*verified$' single.log || return 1

    ln source.bin hard.bin && ln -s source.bin sym.bin || return 1
    for target in source.bin hard.bin sym.bin; do
        run_benchmark -m B source.bin "${target}" > rejected.log 2>&1
        grep -q 'source and target refer to the same file' rejected.log &&
            cmp -s result.C source.bin || return 1
    done

    printf 'small' > small.bin || return 1
    run_benchmark -m C small.bin too-small.bin > small.log 2>&1
    grep -q 'at least 20 MiB' small.log && [[ ! -e too-small.bin ]]
}

if scenario_10; then
    report_pass "Scenario 10: mycat_bench methods, measurements and byte verification"
else
    report_fail "Scenario 10: mycat_bench"
    for log in benchmark.log single.log rejected.log small.log; do
        if [[ -f "${log}" ]]; then
            cat "${log}" >&2
        fi
    done
fi

echo "--------------------------------------------------------"
if [[ "${TEST_PROGRAM}" == "${MINISHELL}" ]]; then
    echo "[SKIP] Scenarios 1-9: pending team integration"
fi
echo "Summary: ${PASS_COUNT} passed, ${FAIL_COUNT} failed"

if [[ "${FAIL_COUNT}" -ne 0 ]]; then
    exit 1
fi
exit 0
