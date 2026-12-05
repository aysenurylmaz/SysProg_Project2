#include "file_ops.h"

#include <stdio.h>

/*
 * File and Link Operations
 * Owner: Member 3 (feature/file-link-ops)
 *
 * TODO Checklist (Section 4.5):
 *  - cmd_mylink:     mylink source target       -> link()
 *  - cmd_mysymlink:  mysymlink target link_name -> symlink()
 *  - cmd_myreadlink: myreadlink link_name       -> readlink() (null-terminate & check truncation!)
 *  - cmd_mychmod:    mychmod mode file          -> parse octal mode safely + chmod()
 *  - cmd_myumask:    myumask mask               -> parse octal mask + umask() & demonstrate effect
 *  - cmd_myunlink:   myunlink file              -> unlink()
 *  - Check every syscall return value and report errors with the associated path/operation
 */

int cmd_mylink(int argc, char **argv) {
    (void)argc;
    (void)argv;
    fprintf(stderr, "mylink: not implemented yet\n");
    return 1;
}

int cmd_mysymlink(int argc, char **argv) {
    (void)argc;
    (void)argv;
    fprintf(stderr, "mysymlink: not implemented yet\n");
    return 1;
}

int cmd_myreadlink(int argc, char **argv) {
    (void)argc;
    (void)argv;
    fprintf(stderr, "myreadlink: not implemented yet\n");
    return 1;
}

int cmd_mychmod(int argc, char **argv) {
    (void)argc;
    (void)argv;
    fprintf(stderr, "mychmod: not implemented yet\n");
    return 1;
}

int cmd_myumask(int argc, char **argv) {
    (void)argc;
    (void)argv;
    fprintf(stderr, "myumask: not implemented yet\n");
    return 1;
}

int cmd_myunlink(int argc, char **argv) {
    (void)argc;
    (void)argv;
    fprintf(stderr, "myunlink: not implemented yet\n");
    return 1;
}
