#include <stdio.h>

/*
 * Standalone verification program for unlink() on an open file descriptor.
 * Owner: Member 3 (feature/file-link-ops)
 *
 * TODO(Member 3) — Section 4.5 & Scenario 9:
 *   1. Create and open() a file inside a given directory/path and write known bytes
 *   2. Call unlink() on the file path while the descriptor remains open
 *   3. Verify via stat()/access() that the filename is gone from the directory (ENOENT)
 *   4. Seek to offset 0 with lseek() and read() through the still-open fd to prove data is intact
 *   5. Call close(fd) so the kernel releases the inode/data blocks
 *   6. Return 0 on pass, non-zero on failure
 */
int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    fprintf(stderr, "unlink_open_test: not implemented yet\n");
    return 1;
}
