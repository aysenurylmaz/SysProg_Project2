# SysProg Project 2 — Custom Mini-Shell & File System Analysis Tool (`minishell`)

Sakarya University, Department of Software Engineering — **SWE301 System Programming Term Project 2 (2026–2027 Fall)**

A modular C11/POSIX application combining a custom mini-shell with left-to-right file descriptor redirection, directory traversal and inode analysis tools, file/link system call utilities, and a four-method I/O buffering benchmark suite.

---

## Directory Structure

```text
SysProg_Project2/
├── Makefile
├── README.md
├── doc/
│   └── Project_Report.pdf
├── include/
│   ├── shell.h
│   ├── redirection.h
│   ├── dir_manager.h
│   ├── inode_tracker.h
│   ├── file_ops.h
│   └── benchmark.h
├── src/
│   ├── main.c
│   ├── shell.c
│   ├── redirection.c
│   ├── dir_manager.c
│   ├── inode_tracker.c
│   ├── file_ops.c
│   └── benchmark.c
└── tests/
    ├── test_suite.sh
    ├── fd_writer.c
    ├── unlink_open_test.c
    ├── testdata/
    └── expected/
```

---

## Build and Run (Linux / WSL)

Build `minishell` from the top-level directory (`-Wall -Wextra -Wpedantic -std=c11 -D_POSIX_C_SOURCE=200809L`, **0 warnings**):

```bash
make
./minishell
```

Additional `Makefile` targets:

```bash
make all             # Build minishell
make test-helpers    # Build tests/fd_writer and tests/unlink_open_test
make benchmark-tool  # Build standalone benchmark binary (tests/testdata/mycat_bench)
make test            # Build all + test helpers and run all 10 automated test scenarios
make test-benchmark  # Run Scenario 10 via standalone benchmark binary
make clean           # Remove object files, minishell, test helpers, and benchmark binary
```

---

## Supported Commands

### External Commands & Built-in Shell Control
- Executes external commands via `fork()`, `execvp()`, and `waitpid()`, supporting whitespace splitting as well as single (`'...'`) and double (`"..."`) quoted arguments.
- Empty/whitespace lines are ignored without error; syntax errors (unclosed quotes, missing redirection targets, invalid FDs) are reported to `stderr` while the shell keeps running.
- Exit cleanly with `exit [code]` or `Ctrl+D` (`EOF`).

### Directory & Inode Analysis (`dir_manager.c`, `inode_tracker.c`)
- `myls -F [directory]` — Lists directory entries in sorted order using `lstat()` and appends type suffixes: `/` (directory), `@` (symbolic link), `*` (executable regular file).
- `mydu [directory]` — Recursively sums logical sizes (`st_size`) of regular files in bytes and human-readable units (`KiB` / `MiB`), skipping `.` and `..`, not following symlinks by default, bounding open `DIR*` streams to at most 1 at any time, and deduplicating hard links via `(st_dev, st_ino)`.
- `mydu -n [directory]` — Disables hard-link deduplication for regular files while retaining directory cycle protection (used in Experiment E3).

### File & Link Operations (`file_ops.c`)
- `mylink <source> <target>` — Creates a hard link (`link()`).
- `mysymlink <target> <link_name>` — Creates a symbolic link (`symlink()`).
- `myreadlink <link_name>` — Reads and prints a symbolic link target (`readlink()`).
- `mychmod <octal_mode> <file>` — Updates permission bits (`chmod()`), e.g., `mychmod 0640 file.txt`.
- `myumask <octal_mask>` — Updates the shell's file creation mask (`umask()`) and demonstrates its effect on a temporary `0666` file.
- `myunlink <file>` — Removes a directory entry (`unlink()`).

### I/O Buffering Benchmark (`benchmark.c`)
- `mycat_bench <source> <target_prefix>` — Runs all 10 method/buffer configurations on a regular file of at least **20 MiB** (20,971,520 bytes), writing separate freshly truncated target files (`prefix.A`, `prefix.B-<bytes>`, `prefix.C`, `prefix.D-<bytes>`) and verifying byte-for-byte equality.
- `mycat_bench -m <A|B|C|D> [-b <bytes>] <source> <target>` — Runs a single method/buffer combination (`-b` applies to B and D; default `8192`).

| Method | Implementation | Buffer Sizes |
|---|---|---|
| **A** | Byte-level syscalls (`read`/`write`, 1 B) | 1 B |
| **B** | Buffered syscalls (`read`/`write`) | 128 B, 1 KiB, 8 KiB, 64 KiB |
| **C** | Character-level `stdio` (`fgetc`/`fputc`, `int` return) | `stdio` default |
| **D** | Buffered `stdio` (`fread`/`fwrite`) | 128 B, 1 KiB, 8 KiB, 64 KiB |

> **Safety guard:** Same-file copy attempts (same `(st_dev, st_ino)`, including via hard links or symbolic links) are rejected without modifying the source. Never test with `cat out.txt >> out.txt`.

---

## Redirection Examples (Evaluated Left to Right)

Supported mandatory operators: `>`, `>>`, `<`, `2>`, `2>&1`, and `N>` (e.g., `3>`, `9>`).

```text
# Output truncation and append
minishell> echo test > out.txt
minishell> echo more >> out.txt

# Standard input redirection
minishell> cat < input.txt

# Left-to-right redirection order (Experiment E1 / RQ1 / H4)
minishell> ./tests/fd_writer > both.txt 2>&1      # stdout and stderr both go to both.txt
minishell> ./tests/fd_writer 2>&1 > only_out.txt  # stdout goes to file; stderr stays on terminal

# Custom file descriptor redirection (3> and 9>)
minishell> ./tests/fd_writer 3 3> fd3.txt > out.txt 2> err.txt
minishell> ./tests/fd_writer 9 9> fd9.txt > out.txt 2> err.txt

# Built-in output redirection (shell standard FDs are saved and restored)
minishell> myls -F . > listing.txt
```

---

## Automated Tests & Benchmark Measurement

Run all **10 mandatory test scenarios** (isolated in a temporary `mktemp -d` directory, without root privileges, automatic `PASS`/`FAIL` summary):

```bash
make test
```

Covered scenarios:
1. External command execution, quoting (`'...'`, `"..."`), blank lines, and error recovery
2. Output truncation (`>`) and append (`>>`) redirection
3. Standard input redirection (`<`)
4. Left-to-right redirection order (`> out.txt 2>&1` vs. `2>&1 > out.txt`)
5. Custom file descriptor redirection (`3>` and `9>` via `tests/fd_writer`)
6. `myls -F` classification (`/`, `@`, `*`) and alphabetical sorting
7. `mydu` vs. `mydu -n` on nested trees with hard links, symlink cycles, bounded `DIR*` (`ulimit -n 32`), and `chmod 000` error resilience
8. `mylink`, `mysymlink`, `myreadlink`, `mychmod`, `myumask`, `myunlink`
9. Open-FD `unlink()` persistence and cleanup (`tests/unlink_open_test`)
10. `mycat_bench` across all 10 configurations, byte-by-byte `cmp` verification, minimum 20 MiB guard, and same-inode guard

Example external GNU `time` measurement command for Experiment E4:

```bash
make benchmark-tool
/usr/bin/time -f "%e %U %S" ./tests/testdata/mycat_bench -m B -b 8192 source.bin result.bin
cmp source.bin result.bin
```

---

## Team Module Allocation

| Student | Branch | Owned Files | Experiment / RQ |
|---|---|---|---|
| **Elif Gül Arslan** (`b231202061`) | `feature/shell-redirection` | `src/main.c`, `src/shell.c`, `include/shell.h`, `src/redirection.c`, `include/redirection.h`, `tests/fd_writer.c` | RQ1, H4, E1 |
| **Ayşenur Yılmaz** (`b231202019`) | `feature/dir-manager` | `src/dir_manager.c`, `include/dir_manager.h` | RQ2, E2 |
| **Rana İrem Özen** (`b241202002`) | `feature/file-link-ops` | `src/inode_tracker.c`, `include/inode_tracker.h`, `src/file_ops.c`, `include/file_ops.h`, `tests/unlink_open_test.c` | RQ3, H3, E3 |
| **Vildan Karaca** (`b2312092027`) | `feature/io-benchmark` | `src/benchmark.c`, `include/benchmark.h`, `Makefile`, `tests/test_suite.sh`, `README.md` | RQ4, H1–H2, E4 |

---

## Technical Report

The complete technical report (7 pages, English) covering architecture, design decisions, experimental methodology, repeated measurements, charts, and hypothesis evaluations is located at `doc/Project_Report.pdf`.

## Known Limitations (Out of Mandatory Scope)

- Pipelines (`|`), background execution (`&`), job control, environment variable expansion (`$VAR`), and extended operators such as `N>>` are outside the mandatory scope.
- `mydu` sums logical file sizes (`st_size`) rather than allocated disk blocks (`st_blocks`), does not follow symbolic links by default, and deduplicates hard links within the traversed subtree only.
- Deep traversal avoids `EMFILE` by bounding open `DIR*` streams to at most 1, subject to system path-length and available memory limits.
