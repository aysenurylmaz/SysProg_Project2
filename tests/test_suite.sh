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
    chmod -R u+rwx "${TMP_DIR}" 2>/dev/null || true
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

# ELİF GÜL ARSLAN - member 1
# Scenario 1 - External command execution & waiting for child
# Scenario 2 - echo test > out.txt and echo more >> out.txt
# Scenario 3 - Standard input redirection with cat < input.txt
# Scenario 4 - Redirection order: > out.txt 2>&1 vs 2>&1 > out.txt
# Scenario 5 - Custom fd redirection (3> / 9>) with tests/fd_writer

FD_WRITER="${PROJECT_ROOT}/tests/fd_writer"

scenario_1() {
    local out
    out="$(printf '\n   \necho "hello   world" '\''single quoted'\''\nnonexistent_cmd_xyz\necho alive\nexit\n' | "${MINISHELL}" 2>s1.err)" || return 1
    [[ "${out}" == $'hello   world single quoted\nalive' ]] &&
        grep -q 'nonexistent_cmd_xyz' s1.err
}

scenario_2() {
    printf 'echo test > out.txt\necho more >> out.txt\nexit\n' | "${MINISHELL}" >/dev/null 2>&1 || return 1
    [[ "$(cat out.txt)" == $'test\nmore' ]]
}

scenario_3() {
    printf 'line one\nline two\n' > input.txt || return 1
    local out
    out="$(printf 'cat < input.txt\nexit\n' | "${MINISHELL}" 2>/dev/null)" || return 1
    [[ "${out}" == $'line one\nline two' ]]
}

scenario_4() {
    [[ -x "${FD_WRITER}" ]] || return 1
    local cap4a cap4b
    cap4a="$(printf '%s > out4a.txt 2>&1\nexit\n' "${FD_WRITER}" | "${MINISHELL}" 2>&1)" || return 1
    [[ -z "${cap4a}" ]] &&
        grep -q '^STDOUT_LINE$' out4a.txt &&
        grep -q '^STDERR_LINE$' out4a.txt || return 1

    cap4b="$(printf '%s 2>&1 > out4b.txt\nexit\n' "${FD_WRITER}" | "${MINISHELL}" 2>/dev/null)" || return 1
    [[ "${cap4b}" == "STDERR_LINE" ]] &&
        [[ "$(cat out4b.txt)" == "STDOUT_LINE" ]]
}

scenario_5() {
    [[ -x "${FD_WRITER}" ]] || return 1
    printf '%s 3 3> fd3.txt > fd3_out.txt 2> fd3_err.txt\nexit\n' "${FD_WRITER}" | "${MINISHELL}" || return 1
    printf '%s 9 9> fd9.txt > fd9_out.txt 2> fd9_err.txt\nexit\n' "${FD_WRITER}" | "${MINISHELL}" || return 1

    [[ "$(cat fd3.txt)" == "FD_3_LINE" ]] &&
        [[ "$(cat fd3_out.txt)" == "STDOUT_LINE" ]] &&
        [[ "$(cat fd3_err.txt)" == "STDERR_LINE" ]] &&
        [[ "$(cat fd9.txt)" == "FD_9_LINE" ]] &&
        [[ "$(cat fd9_out.txt)" == "STDOUT_LINE" ]] &&
        [[ "$(cat fd9_err.txt)" == "STDERR_LINE" ]]
}

if [[ "${TEST_PROGRAM}" == "${MINISHELL}" ]]; then
    if scenario_1; then report_pass "Scenario 1: external command execution & quotes"; else report_fail "Scenario 1"; fi
    if scenario_2; then report_pass "Scenario 2: > and >> redirection"; else report_fail "Scenario 2"; fi
    if scenario_3; then report_pass "Scenario 3: < stdin redirection"; else report_fail "Scenario 3"; fi
    if scenario_4; then report_pass "Scenario 4: > out 2>&1 vs 2>&1 > out order"; else report_fail "Scenario 4"; fi
    if scenario_5; then report_pass "Scenario 5: custom fd redirection (3>, 9>)"; else report_fail "Scenario 5"; fi
fi

# AYSENUR YILMAZ - member 2
# Scenario 6 - myls -F classification (regular, dir '/', symlink '@', exec '*')
# Scenario 7 - mydu & mydu -n on nested tree with hard links, symlink cycle, deep DIR* bound & error resilience

scenario_6() {
    mkdir -p s6_dir/z_dir s6_dir/a_dir || return 1
    printf 'hello' > s6_dir/b_reg.txt || return 1
    printf '#!/bin/sh\necho hi\n' > s6_dir/c_exec.sh || return 1
    chmod +x s6_dir/c_exec.sh || return 1
    ln -s b_reg.txt s6_dir/d_sym_file || return 1
    ln -s z_dir s6_dir/e_sym_dir || return 1
    ln -s nonexistent s6_dir/f_broken_sym || return 1

    local out expected
    expected=$'a_dir/\nb_reg.txt\nc_exec.sh*\nd_sym_file@\ne_sym_dir@\nf_broken_sym@\nz_dir/'
    out="$(printf 'myls -F s6_dir\nexit\n' | "${MINISHELL}" 2>/dev/null)" || return 1
    [[ "${out}" == "${expected}" ]] || return 1

    # Also verify built-in stdout redirection works cleanly
    printf 'myls -F s6_dir > s6_out.txt\nexit\n' | "${MINISHELL}" >/dev/null 2>&1 || return 1
    [[ "$(cat s6_out.txt)" == "${expected}" ]]
}

scenario_7() {
    mkdir -p s7_dir/sub1/sub2 || return 1
    dd if=/dev/zero of=s7_dir/f1.bin bs=1 count=1000 status=none || return 1
    dd if=/dev/zero of=s7_dir/sub1/f2.bin bs=1 count=2500 status=none || return 1
    ln s7_dir/f1.bin s7_dir/sub1/f1_hl1.bin || return 1
    ln s7_dir/f1.bin s7_dir/sub1/sub2/f1_hl2.bin || return 1
    ln -s "${TMP_DIR}/s7_dir" s7_dir/sub1/sub2/cycle_to_root || return 1

    local out_track out_notrack
    out_track="$(printf 'mydu s7_dir\nexit\n' | "${MINISHELL}" 2>/dev/null)" || return 1
    grep -q 'Total logical size: 3500 bytes' <<< "${out_track}" &&
        grep -q 'KiB' <<< "${out_track}" &&
        grep -q 'files=2, directories=3, errors=0, hardlink_tracking=enabled' <<< "${out_track}" || return 1

    out_notrack="$(printf 'mydu -n s7_dir\nexit\n' | "${MINISHELL}" 2>/dev/null)" || return 1
    grep -q 'Total logical size: 5500 bytes' <<< "${out_notrack}" &&
        grep -q 'files=4, directories=3, errors=0, hardlink_tracking=disabled' <<< "${out_notrack}" || return 1

    # Bounded open DIR* check: 60 nested directories under strict fd limit
    local deep_cur="s7_deep"
    local i
    for (( i = 1; i <= 60; i++ )); do
        deep_cur="${deep_cur}/d${i}"
    done
    mkdir -p "${deep_cur}" || return 1
    printf '0123456789' > "${deep_cur}/leaf.txt" || return 1

    local out_deep
    out_deep="$(bash -c "ulimit -n 32 && printf 'mydu s7_deep\nexit\n' | '${MINISHELL}'" 2>/dev/null)" || return 1
    grep -q 'Total logical size: 10 bytes' <<< "${out_deep}" &&
        grep -q 'files=1, directories=61, errors=0' <<< "${out_deep}" || return 1

    # Error resilience: unreadable subdir reported while sibling dir is still counted
    mkdir -p s7_err/ok_dir s7_err/no_access || return 1
    printf '123456' > s7_err/ok_dir/a.txt || return 1
    printf '999999' > s7_err/no_access/secret.txt || return 1
    chmod 000 s7_err/no_access || return 1

    local out_err
    out_err="$(printf 'mydu s7_err\nexit 0\n' | "${MINISHELL}" 2>s7.err)"
    chmod 755 s7_err/no_access || return 1
    grep -q 'no_access' s7.err &&
        grep -q 'Total logical size: 6 bytes' <<< "${out_err}" &&
        grep -q 'errors=1' <<< "${out_err}"
}

if [[ "${TEST_PROGRAM}" == "${MINISHELL}" ]]; then
    if scenario_6; then report_pass "Scenario 6: myls -F classification & sorting"; else report_fail "Scenario 6: myls -F"; fi
    if scenario_7; then report_pass "Scenario 7: mydu & mydu -n (hard links, cycles, DIR* bound, errors)"; else report_fail "Scenario 7: mydu"; fi
fi

# RANA İREM ÖZEN - member 3
# Scenario 8 - mylink, mysymlink, myreadlink, mychmod, myumask, myunlink
# Scenario 9 - unlink() on an open file descriptor (tests/unlink_open_test)

UNLINK_TEST="${PROJECT_ROOT}/tests/unlink_open_test"

scenario_8() {
    printf 'link-test-content\n' > s8_orig.txt || return 1

    printf 'mylink s8_orig.txt s8_hard.txt\nmysymlink s8_orig.txt s8_sym.txt\nmychmod 0640 s8_orig.txt\nexit\n' | "${MINISHELL}" >/dev/null 2>s8.err || return 1

    local ino_orig ino_hard nlink_before nlink_after perm target umask_out
    ino_orig="$(stat -c '%i' s8_orig.txt)" || return 1
    ino_hard="$(stat -c '%i' s8_hard.txt)" || return 1
    nlink_before="$(stat -c '%h' s8_orig.txt)" || return 1
    perm="$(stat -c '%a' s8_orig.txt)" || return 1

    [[ "${ino_orig}" == "${ino_hard}" ]] &&
        [[ "${nlink_before}" -eq 2 ]] &&
        [[ -L s8_sym.txt ]] &&
        [[ "${perm}" == "640" ]] || return 1

    target="$(printf 'myreadlink s8_sym.txt\nexit\n' | "${MINISHELL}" 2>/dev/null)" || return 1
    [[ "${target}" == "s8_orig.txt" ]] || return 1

    umask_out="$(printf 'myumask 0027\nexit\n' | "${MINISHELL}" 2>/dev/null)" || return 1
    grep -q 'new umask: 0027' <<< "${umask_out}" &&
        grep -q '0640' <<< "${umask_out}" || return 1

    printf 'myunlink s8_hard.txt\nexit\n' | "${MINISHELL}" >/dev/null 2>>s8.err || return 1
    nlink_after="$(stat -c '%h' s8_orig.txt)" || return 1
    [[ ! -e s8_hard.txt ]] && [[ -f s8_orig.txt ]] && [[ "${nlink_after}" -eq 1 ]]
}

scenario_9() {
    [[ -x "${UNLINK_TEST}" ]] || return 1
    local out
    out="$(printf '%s %s\nexit\n' "${UNLINK_TEST}" "${TMP_DIR}" | "${MINISHELL}" 2>s9.err)" || return 1
    grep -q '^PASS:' <<< "${out}"
}

if [[ "${TEST_PROGRAM}" == "${MINISHELL}" ]]; then
    if scenario_8; then report_pass "Scenario 8: mylink, mysymlink, myreadlink, mychmod, myumask, myunlink"; else report_fail "Scenario 8"; fi
    if scenario_9; then report_pass "Scenario 9: unlink() on open file descriptor"; else report_fail "Scenario 9"; fi
fi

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

echo "Summary: ${PASS_COUNT} passed, ${FAIL_COUNT} failed"

if [[ "${FAIL_COUNT}" -ne 0 ]]; then
    exit 1
fi
exit 0
