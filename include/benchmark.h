#ifndef BENCHMARK_H
#define BENCHMARK_H

/*
 * Built-in command:
 *   mycat_bench source target_prefix
 *   mycat_bench -m <A|B|C|D> [-b <buf_size>] source target
 *
 * Compares 4 file-copying methods on a >= 20 MiB source file:
 *   A - Byte-level syscalls: read/write (1 byte)
 *   B - Buffered syscalls:   read/write (128 B, 1 KiB, 8 KiB, 64 KiB)
 *   C - Char-level stdio:    fgetc/fputc (using int)
 *   D - Buffered stdio:      fread/fwrite (128 B, 1 KiB, 8 KiB, 64 KiB)
 *
 * Full mode writes prefix.A, prefix.C, and prefix.<B|D>-<bytes>.
 * Single mode defaults to 8192 bytes for B/D; A and C do not accept -b.
 * Each copy reports real/user/sys seconds, excluding verification, and must
 * match the source byte for byte.
 * Returns 0 on success, non-zero on error.
 */
int cmd_mycat_bench(int argc, char **argv);

#endif /* BENCHMARK_H */
