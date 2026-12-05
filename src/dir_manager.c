#include "dir_manager.h"

#include "inode_tracker.h"

#include <stdio.h>

/*
 * Directory Listing & Recursive Size Analysis
 * Owner: Member 2 (feature/dir-manager)
 *
 * TODO Checklist (Sections 4.3 & 4.4):
 *  - cmd_myls:
 *      * Support `myls -F [directory]` (default ".")
 *      * Use opendir()/readdir()/closedir() and lstat() (NOT stat()!)
 *      * Append '/' for directories, '@' for symlinks, '*' for executable regular files
 *      * Copy entry names from readdir(), sort with qsort(), print, and free() all memory
 *  - cmd_mydu:
 *      * Support `mydu [-n] [directory]` (default ".")
 *      * Sum logical size (st_size) of regular files only (NOT st_blocks)
 *      * Skip "." and ".." in every directory
 *      * Do NOT follow symbolic links by default (use lstat())
 *      * Track visited directories via InodeSet to prevent cycles
 *      * Track visited regular files via InodeSet unless `-n` is passed (Experiment E3)
 *      * Bound open DIR* streams: collect subdirectory paths, call closedir() BEFORE descending
 *      * Report errors with path and continue traversal wherever possible
 *      * Output total logical size in bytes and human-readable units (KiB / MiB)
 */

int cmd_myls(int argc, char **argv) {
    (void)argc;
    (void)argv;
    fprintf(stderr, "myls: not implemented yet\n");
    return 1;
}

int cmd_mydu(int argc, char **argv) {
    (void)argc;
    (void)argv;
    /* Link-check reference to InodeSet API (Member 3) */
    InodeSet *set = inode_set_create(16);
    inode_set_destroy(set);
    fprintf(stderr, "mydu: not implemented yet\n");
    return 1;
}
