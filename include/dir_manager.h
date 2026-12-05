#ifndef DIR_MANAGER_H
#define DIR_MANAGER_H

/*
 * Built-in command: myls -F [directory]
 * Lists directory entries in sorted order with type suffixes:
 *   '/' directory, '@' symbolic link (via lstat), '*' executable regular file.
 * Returns 0 on success, non-zero on error.
 */
int cmd_myls(int argc, char **argv);

/*
 * Built-in command: mydu [-n] [directory]
 * Computes total logical size (st_size) of regular files recursively.
 *   - Skips '.' and '..'
 *   - Does not follow symlinks by default
 *   - Bounds open DIR* streams in deep trees (closes current DIR* before descending)
 *   - Uses InodeSet for directory cycle prevention and (unless -n) hard-link deduplication
 *   - Prints total size in bytes and human-readable units (KiB/MiB)
 * Returns 0 on success, non-zero on fatal error.
 */
int cmd_mydu(int argc, char **argv);

#endif /* DIR_MANAGER_H */
