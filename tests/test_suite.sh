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

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
MINISHELL="${PROJECT_ROOT}/minishell"

TMP_DIR="$(mktemp -d /tmp/sysprog_p2_test_XXXXXX)"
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

if [[ ! -x "${MINISHELL}" ]]; then
    echo "Error: ${MINISHELL} not found or not executable. Run 'make' first." >&2
    exit 1
fi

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
# TODO(Member 4): Scenario 10 - mycat_bench identical output verification & measurement run

report_fail "Scaffold placeholder: implement Scenarios 1-10"

echo "--------------------------------------------------------"
echo "Summary: ${PASS_COUNT} passed, ${FAIL_COUNT} failed"

if [[ "${FAIL_COUNT}" -ne 0 ]]; then
    exit 1
fi
exit 0
