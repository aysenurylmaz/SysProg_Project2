# Custom Mini-Shell and File System Analysis Tool (`minishell`)

**Sakarya University — Department of Software Engineering**  
**2026–2027 Systems Programming — Project 2**

---

## 1. Problem Definition and Objective

In modern operating systems, command parsing, process creation, I/O stream redirection, file system metadata analysis, and buffering strategies form the foundation of systems programming. Because high-level libraries abstract away these mechanisms, the behavior of file descriptors, inodes, and system call overhead is often hidden from developers.

The objective of this project is to design and implement a modular **custom mini-shell (`minishell`) and file system analysis tool** in standard C (C11) using only POSIX system calls (without external libraries), and to evaluate core operating system behaviors through controlled experiments (E1–E4). Specifically, the project aims to:

1. Build a shell core that operates reliably in both interactive (terminal) and non-interactive (pipe/file) modes, featuring a quote-aware parser and `fork()`/`execvp()`/`waitpid()` process management.
2. Implement standard and custom file descriptor redirection operators (`>`, `>>`, `<`, `2>`, `2>&1`, `N>`) strictly from left to right and experimentally investigate how redirection order affects output streams (**RQ1 / H4 / E1**).
3. Perform directory traversal (`myls -F`, `mydu`, `mydu -n`) while bounding open `DIR*` streams, avoiding symbolic link cycles, and accurately computing logical file sizes (**RQ2 / E2**).
4. Prevent hard-link double counting via `(st_dev, st_ino)` tracking and verify hard/symbolic links, permissions, `umask`, and `unlink()` behavior on open file descriptors (**RQ3 / H3 / E3**).
5. Compare four syscall-based and `stdio`-based file copying methods across multiple buffer sizes by measuring `real`, `user`, and `sys` times (**RQ4 / H1–H2 / E4**).

---

## 2. Technical Background

All functionality in this project is built directly on POSIX system calls and the standard C library.

### 2.1. Process Management and File Descriptors
- **`fork()`, `execvp()`, `waitpid()`, `_exit()`:** For external commands, `fork()` creates a child process. After applying redirections in the child, `execvp()` loads the target executable. On failure, the child terminates via `_exit()` (avoiding duplicate `stdio` buffer flushes) with an appropriate exit status (`127` for command not found, `126` for execution/permission error, `1` for redirection failure). The parent waits for completion using `waitpid()` in an `EINTR`-safe loop.
- **`open()`, `dup2()`, `close()`, `fcntl()`:** Each process maintains a per-process file descriptor table with standard streams `0` (`stdin`), `1` (`stdout`), and `2` (`stderr`). `open()` opens target files with the appropriate flags (`O_RDONLY`, `O_WRONLY | O_CREAT | O_TRUNC`, `O_WRONLY | O_CREAT | O_APPEND`, mode `0644`). `dup2(fd, target_fd)` duplicates the open file description referenced by `fd` onto `target_fd`, after which the temporary descriptor is closed (`if (fd != target_fd) close(fd)`).
- **`getline()`, `isatty()`, `write()`:** `getline()` dynamically reads arbitrarily long command lines; `isatty(STDIN_FILENO)` ensures the `minishell> ` prompt is printed only in interactive sessions. Low-level `write()` with short-write and `EINTR` handling is used in `tests/fd_writer.c`.

<!-- Directory traversal (opendir/readdir/lstat), Inode/File operations (link/symlink/readlink/chmod/umask/unlink), and I/O Benchmark (read/write/fgetc/fread) background subsections will be added here. -->

---

## 3. System Architecture

As illustrated in **Figure 1** and summarized in **Table 1**, the application is structured around four loosely coupled modules communicating through shared header contracts (`include/*.h`). Commands enter through `main.c` into the main shell loop, where they are parsed into a `Command` structure and dispatched either to built-in modules or to the external `fork()`/`execvp()` pipeline.

![minishell System Architecture](image.png)

**Figure 1.** Overall `minishell` system architecture and command execution flow.

### Table 1. Module Architecture and Responsibilities

| Module | Source and Header Files | Core Responsibility | Experiment |
|---|---|---|---|
| Shell Core & Redirection | `main.c`, `shell.h/c`, `redirection.h/c`, `fd_writer.c` | Parsing, process control, `>`, `>>`, `<`, `2>`, `2>&1`, `N>` | RQ1, H4, E1 |
| Directory Manager | `dir_manager.h/c` | `myls -F`, `mydu`, `mydu -n`, bounded `DIR*` traversal | RQ2, E2 |
| Inode Tracker & File Ops | `inode_tracker.h/c`, `file_ops.h/c`, `unlink_open_test.c` | `(st_dev, st_ino)` hash set, links, permissions, `umask`, `unlink` | RQ3, H3, E3 |
| I/O Buffering Benchmark | `benchmark.h/c`, `Makefile`, `test_suite.sh` | `mycat_bench` (Methods A–D), build & test automation | RQ4, H1–H2, E4 |

---

## 4. Design Decisions

### 4.1. Command Parsing and Redirection Handling
- **Quote-Aware Parsing and Fault Tolerance:** Whitespace and redirection characters inside single (`'...'`) or double (`"..."`) quotes are preserved as literal text. Syntax errors such as unclosed quotes, missing redirection targets (`echo hi >`), or invalid file descriptor numbers print descriptive messages to `stderr`, release all allocated memory via `command_free()`, and allow the shell to continue running.
- **Strict Left-to-Right Evaluation:** The parser appends all redirections into a dynamic `RedirList` in the exact order they appear on the command line; `apply_redirections()` executes them sequentially from index `0`.
- **Preserving Shell FDs for Built-ins and `myumask`:** Because `myumask` modifies the shell's process-level file mode creation mask, it must execute in the parent process. Whenever redirections are attached to any built-in, each affected descriptor is backed up using `fcntl(fd, F_DUPFD_CLOEXEC, 10)`, `stdout`/`stderr` are flushed before and after execution, and original descriptors are restored with `dup2()` (while descriptors that were initially closed are closed again).
- **Preventing Duplicate Output and Resource Leaks:** `fflush(stdout)` and `fflush(stderr)` are called prior to `fork()` so buffered data is not duplicated in the child, and every temporary descriptor returned by `open()` is closed immediately after `dup2()`.

<!-- 4.2. Directory Traversal & DIR* Bounding, 4.3. Inode Tracking & unlink() Design, and 4.4. Short I/O & Stdio Error Handling subsections will be added here. -->

---

## 5. Experimental Method

The experimental evaluation is organized around four research questions (RQ1–RQ4) and hypotheses (H1–H4) across Experiments E1–E4.

### 5.1. Research Question and Hypothesis (RQ1 / H4 — Redirection Order)

**Research Question RQ1:** How do the left-to-right order of redirection operators (`> file 2>&1` versus `2>&1 > file`) and custom file descriptor redirections (`3>`, `9>`, and `>>`) affect `stdout`, `stderr`, and the contents of the target files?

**Hypothesis H4:** Since redirection operators are applied sequentially from left to right, the command `> file 2>&1` is expected to send both `stdout` and `stderr` to the target file. In contrast, `2>&1 > file` is expected to leave `stderr` connected to the original `stdout` destination (the terminal) while redirecting only `stdout` to the target file.

### 5.2. Experiment E1 Setup and Controlled Conditions

Experiment E1 examines how the order and type of redirection operators affect output destinations and file contents.

- **Independent variable:** The order and type of redirection operators: `> file 2>&1`, `2>&1 > file`, `>>`, and the custom descriptors `3>` and `9>`.
- **Measured outcomes:** The effective destinations of `stdout` and `stderr`, the output displayed in the terminal, and the resulting contents of the target files.
- **Verification helper:** The test program `tests/fd_writer.c` writes `STDOUT_LINE` to file descriptor `1` and `STDERR_LINE` to file descriptor `2`. When an optional descriptor `N` is supplied, it also writes `FD_<N>_LINE` to descriptor `N`, using `write()`.

The conditions held constant during Experiment E1 are summarized in **Table 2**.

### Table 2. Constant Experimental Conditions for Experiment E1

| Condition | Configuration |
|---|---|
| Operating system / kernel | `Linux 5.15.153.1-microsoft-standard-WSL2 (x86_64 GNU/Linux)` |
| Compiler | `gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0` |
| Compiler flags | `-Wall -Wextra -Wpedantic -std=c11 -D_POSIX_C_SOURCE=200809L` |
| Build result | **0 warnings, 0 errors** |
| Memory and file descriptor verification | `Valgrind 3.22.0` with `--leak-check=full --show-leak-kinds=all --track-fds=yes` |
| Test isolation | Identical `minishell` and `fd_writer` binaries were executed in a fresh `mktemp -d` temporary directory, without root privileges and with separate source and target files. |

<!-- 5.3. Experiment E2 (Directory Traversal), 5.4. Experiment E3 (Inode Effect), and 5.5. Experiment E4 (Copy Performance) subsections will be added here. -->

---

## 6. Results

### 6.1. Experiment E1 — Redirection Order, Operators, and Resource Verification

The results of Experiment E1 are presented in **Table 3**, which shows the observed destinations of `stdout` and `stderr` along with the resulting target-file contents for each test case. **Table 4** summarizes the automated functional checks for Scenarios 1–5 and the Valgrind resource-verification results.

### Table 3. Experiment E1 Redirection Order and Target Verification

| Case | Command | `stdout` Target | `stderr` Target | File Contents |
|---|---|---|---|---|
| **E1-a** | `./tests/fd_writer > e1_a.txt 2>&1` | `e1_a.txt` | `e1_a.txt` | `e1_a.txt`: `STDOUT_LINE`, `STDERR_LINE` *(Terminal: empty)* |
| **E1-b** | `./tests/fd_writer 2>&1 > e1_b.txt` | `e1_b.txt` | Terminal | `e1_b.txt`: `STDOUT_LINE` *(Terminal: `STDERR_LINE`)* |
| **E1-c** | `echo line1 > e1_c.txt` followed by `echo line2 >> e1_c.txt` | `e1_c.txt` (truncate / append) | Terminal | `e1_c.txt`: `line1`, `line2` |
| **E1-d (3>)** | `./tests/fd_writer 3 3> e1_fd3.txt > e1_fd3_out.txt 2> e1_fd3_err.txt` | `e1_fd3_out.txt` | `e1_fd3_err.txt` | `e1_fd3.txt`: `FD_3_LINE` (`out`: `STDOUT_LINE`, `err`: `STDERR_LINE`) |
| **E1-d (9>)** | `./tests/fd_writer 9 9> e1_fd9.txt > e1_fd9_out.txt 2> e1_fd9_err.txt` | `e1_fd9_out.txt` | `e1_fd9_err.txt` | `e1_fd9.txt`: `FD_9_LINE` (`out`: `STDOUT_LINE`, `err`: `STDERR_LINE`) |

The first two cases demonstrate the effect of changing the order of the redirection operators. In E1-a, both standard output and standard error are written to `e1_a.txt`. In E1-b, standard output is written to `e1_b.txt`, while standard error remains directed to the terminal. Case E1-c verifies both output truncation and append behavior. The two E1-d cases verify that custom descriptors `3` and `9` can be redirected independently of the standard output and standard error streams.

### Table 4. Automated Shell Core Verification (Scenarios 1–5) and Valgrind Summary

| Test / Check | Verified Behavior | Result |
|---|---|---|
| Scenario 1 | External command execution, single/double quotes, blank lines, and recovery after an invalid command | **PASS** |
| Scenario 2 | Output truncation (`>`) and append (`>>`) redirection | **PASS** |
| Scenario 3 | Standard input redirection (`cat < input.txt`) | **PASS** |
| Scenario 4 | Left-to-right redirection order (`> out.txt 2>&1` versus `2>&1 > out.txt`) | **PASS** |
| Scenario 5 | Custom file descriptor redirection (`3>` and `9>`) | **PASS** |
| Syntax Error Test | Unclosed quotes and a missing redirection target are handled without a crash | **PASS** |
| Valgrind Memcheck + FD | `24 allocs, 24 frees` (5,076 B), `0 bytes in 0 blocks` at exit, `3 open (3 std) fds`, `0 errors` | **PASS** |

All listed functional checks passed. The Valgrind result also reports that all 24 allocations were freed, no memory remained allocated at program exit, and only the three standard file descriptors (`0`, `1`, and `2`) remained open. No Valgrind errors were reported.

<!-- 6.2. Experiment E2 Results, 6.3. Experiment E3 Results, and 6.4. Experiment E4 Results will be added here. -->

---

## 7. Discussion

### 7.1. Evaluation of Hypothesis H4 and Limitations

**Hypothesis H4 is supported by the E1 results.** As shown in **Table 3**, cases E1-a and E1-b demonstrate that `dup2(STDOUT_FILENO, STDERR_FILENO)` duplicates the **open file description** currently referenced by file descriptor `1`. It does not create a symbolic alias to the descriptor number itself. Therefore, changing the order of the redirection operators changes the destination to which `stderr` is written.

The resource-verification results in **Table 4** provide further evidence about the shell's resource management. Valgrind reported that all `24/24` memory allocations were freed and that no memory leaks remained. It also reported no leaked file descriptors: only the three standard descriptors (`0`, `1`, and `2`) were open when the program exited. These results support the correctness of temporary file descriptor cleanup and memory deallocation in the tested scenarios.

The implementation intentionally excludes several features that are outside the project's defined scope. These include pipelines (`|`), background execution (`&`), job control, environment variable expansion (`$VAR`), and extended redirection operators such as `N>>`.

<!-- 7.2. Discussion of E2, 7.3. Evaluation of H3 / E3, and 7.4. Evaluation of H1–H2 / E4 will be added here. -->

---

## 8. Conclusion and Future Work

<!-- The final conclusion will be prepared jointly after the results of all four experiments (E1–E4) have been integrated. It will summarize the findings, relate them to the original research questions and hypotheses, and identify possible future extensions without going beyond what is supported by the completed experiments. -->