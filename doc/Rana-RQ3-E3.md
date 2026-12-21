# Experiment E3, RQ3 & H3 Analysis — Inode Tracking and File/Link Operations

**Owner:** Rana İrem Özen (`feature/file-link-ops`)  
**Modules:** `include/inode_tracker.h`, `src/inode_tracker.c`, `include/file_ops.h`, `src/file_ops.c`, `tests/unlink_open_test.c`

---

## 1. Research Question and Hypothesis

- **RQ3:** *What deviation arises in the computed total file size when hard links are not tracked?*
- **H3:** *The total logical file size computed without hard link tracking may be inflated by double counting when the same file has more than one directory entry.*

- **Independent Variable:** Hard-link tracking mode (`mydu` with `(st_dev, st_ino)` tracking enabled vs. `mydu -n` with tracking disabled) across six controlled directory trees with varying hard-link densities, file-size distributions, and symbolic links.
- **Measured Outcomes:** Computed total logical file size in bytes (`st_size`), counted regular files, absolute inflation (bytes), relative inflation (%), and functional/resource verification of file and link operations (Scenarios 7–9).

---

## 2. Design Decisions (Section 4.4 & 4.5)

### 2.1. Dynamic `(st_dev, st_ino)` Inode Set (`inode_tracker.c`)
- **Composite Key `(st_dev, st_ino)`:** An inode number (`st_ino`) is unique only within its own filesystem (`st_dev`). Tracking both fields together prevents false collisions across mount points and uniquely identifies both hard-linked regular files and already-visited directories.
- **Open-Addressed Hash Table:** Uses power-of-two capacities with linear probing and a 64-bit mixing hash over `(dev, ino)`. The table rehashes at a 70% load factor to preserve $O(1)$ average lookup/insertion time. Because all entries live in a single contiguous array, `inode_set_destroy()` frees all memory deterministically with zero leaks.

### 2.2. Built-in File & Link Commands (`file_ops.c`) and Open-FD `unlink()` (`unlink_open_test.c`)
- **POSIX System Calls & Error Reporting:** `mylink` (`link()`), `mysymlink` (`symlink()`), `myreadlink` (`readlink()`), `mychmod` (`chmod()`), `myumask` (`umask()`), and `myunlink` (`unlink()`) validate argument counts, check every return value, and report failures to `stderr` with the relevant path and `strerror(errno)`.
- **Safe String and Octal Handling:** `myreadlink` explicitly null-terminates the buffer and detects path truncation (`len >= sizeof(buf)`). `mychmod` and `myumask` parse permissions strictly in base 8 via `strtoul(..., 8)`, rejecting negative or non-octal inputs. `myumask` demonstrates the active mask by creating a temporary file with `open(..., O_CREAT | O_EXCL | O_WRONLY, 0666)` and reporting the resulting mode (`0666 & ~mask`) via `fstat()`.
- **Open-FD `unlink()` Semantics:** `tests/unlink_open_test.c` creates and writes 70 bytes to a temporary file, calls `unlink()` while the descriptor remains open, confirms directory removal (`stat()` and `access()` both fail with `ENOENT`) and `fstat(fd)` reports `st_nlink == 0`, seeks back to offset `0` with `lseek()`, reads and verifies all 70 bytes through the open descriptor, and finally calls `close(fd)` so the kernel reclaims the inode and data blocks.

---

## 3. Experimental Environment and Controlled Conditions

| Parameter | Value |
|---|---|
| Operating System / Kernel | `Linux 6.18.58.1-microsoft-standard-WSL2 x86_64 GNU/Linux` |
| CPU / Memory | `12th Gen Intel(R) Core(TM) i7-12700H`, `7.6 GiB RAM` |
| Filesystem | `tmpfs` mounted at `/tmp` |
| Compiler & Flags | `gcc (Ubuntu 15.2.0-16ubuntu1) 15.2.0`, `-Wall -Wextra -Wpedantic -std=c11 -D_POSIX_C_SOURCE=200809L` |
| Build & Test Isolation | 0 compiler warnings; all trees generated in fresh `mktemp -d` directories without root privileges |
| Measurement Metric | Logical regular-file size (`st_size`, not allocated disk blocks `st_blocks`) |

All six test trees contain exactly **10 unique regular files** across nested subdirectories; only the number of additional hard links, file-size skew, and presence of symbolic links are varied. Raw measurements are stored in `doc/E3-olcumler.csv`.

---

## 4. Results

### Table E3-1. Logical Size Comparison With and Without Hard-Link Tracking

| ID | Scenario Description | Unique Files | Extra Hard Links | Symlinks | Expected Unique Size (B / KiB) | `mydu` Tracking ON (B) | `mydu` Files | `mydu -n` Tracking OFF (B) | `mydu -n` Files | Inflation (B) | Inflation (%) |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| **E3-1** | No hard links (baseline: 10 × 10 KiB) | 10 | 0 | 0 | 102,400 (100.00 KiB) | 102,400 | 10 | 102,400 | 10 | 0 | **0.00%** |
| **E3-2** | 1 hard link (10% extra entries) | 10 | 1 | 0 | 102,400 (100.00 KiB) | 102,400 | 10 | 112,640 | 11 | +10,240 | **+10.00%** |
| **E3-3** | 2× links/file (10 extra entries) | 10 | 10 | 0 | 102,400 (100.00 KiB) | 102,400 | 10 | 204,800 | 20 | +102,400 | **+100.00%** |
| **E3-4** | 5× links/file (40 extra entries) | 10 | 40 | 0 | 102,400 (100.00 KiB) | 102,400 | 10 | 512,000 | 50 | +409,600 | **+400.00%** |
| **E3-5** | Skewed (9 × 1 KiB + 1 × 100 KiB, 4 extra links on large file) | 10 | 4 | 0 | 111,616 (109.00 KiB) | 111,616 | 10 | 521,216 | 14 | +409,600 | **+366.97%** |
| **E3-6** | 2× links/file + 5 symbolic links | 10 | 10 | 5 | 102,400 (100.00 KiB) | 102,400 | 10 | 204,800 | 20 | +102,400 | **+100.00%** |

![Experiment E3: Effect of Hard-Link Inode Tracking on Logical Size](E3-inode-chart.svg)

**Figure E3-1.** Comparison of expected unique logical size, `mydu` (inode tracking enabled), and `mydu -n` (inode tracking disabled) across scenarios E3-1 through E3-6.

### Table E3-2. Functional and Resource Verification (Scenarios 7–9 & Valgrind)

| Check | Description | Result |
|---|---|---|
| Scenario 7 (`make test`) | `mydu` & `mydu -n` on nested tree with hard links, cycles, `DIR*` bound, error handling | **PASS** |
| Scenario 8 (`make test`) | `mylink`, `mysymlink`, `myreadlink`, `mychmod`, `myumask`, `myunlink` end-to-end checks | **PASS** |
| Scenario 9 (`make test`) | `tests/unlink_open_test`: `ENOENT` after `unlink()`, `st_nlink=0`, 70 B read via open fd, released on `close()` | **PASS** |
| Valgrind (`unlink_open_test`) | `1 allocs, 1 frees` (4,096 B), `0 bytes in 0 blocks` at exit, `0 errors` | **PASS** |
| Valgrind (`minishell`: `mydu`, `mydu -n`, `myumask`) | `55 allocs, 55 frees` (109,280 B), `0 bytes in 0 blocks` at exit, `0 errors` | **PASS** |

---

## 5. Discussion and Limitations

1. **Evaluation of Hypothesis H3:** **Hypothesis H3 is supported.** In the baseline without hard links (`E3-1`), both modes match the expected 102,400 bytes exactly (0.00% deviation). As soon as multiple directory entries reference the same inode (`E3-2`–`E3-6`), disabling tracking (`mydu -n`) counts the shared file's `st_size` once per directory entry, inflating the reported total from **+10.00%** (1 extra link) up to **+400.00%** (5 links per file). With `(st_dev, st_ino)` tracking enabled, `mydu` matched the exact unique logical size with 0 errors in every scenario.
2. **Effect of File-Size Skew (`E3-5`):** Inflation depends not only on the number of extra hard links, but also on the size of the linked files. Adding just 4 extra hard links (40% more directory entries) to a single 100 KiB file inflated the total by **+366.97%** (+409,600 bytes), showing that even a small number of hard links on large files (e.g., deduplicated backups or package caches) can severely distort size estimates without inode tracking.
3. **Symbolic Link Handling (`E3-6`):** Adding 5 symbolic links to `E3-3` produced identical totals (102,400 B with tracking, 204,800 B without tracking), confirming that `lstat()` identifies symbolic links without following their targets or double-counting linked files.
4. **Logical Size vs. Physical Allocation & Limitations:** The measurement intentionally sums `st_size` (logical bytes) rather than `st_blocks * 512` (physical disk blocks); therefore, sparse files or filesystem block rounding/tail-packing differences are not reflected. Additionally, hard links pointing outside the traversed root directory are only deduplicated within the scanned tree, and memory usage of the `InodeSet` grows linearly ($O(U)$) with the number of unique visited files and directories.
