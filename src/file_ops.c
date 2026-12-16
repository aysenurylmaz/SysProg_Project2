#include "file_ops.h"

#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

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

 static int parse_octal_mode(const char *str, mode_t max_mode, mode_t *out_mode) {
    if (!str || str[0] < '0' || str[0] > '7') {
        return -1;
    }

    errno = 0;
    char *endptr = NULL;
    unsigned long val = strtoul(str, &endptr, 8);
    if (errno != 0 || *endptr != '\0' || val > (unsigned long)max_mode) {
        return -1;
    }

    *out_mode = (mode_t)val;
    return 0;
}

int cmd_mylink(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: mylink <source> <target>\n");
        return 1;
    }
    if (link(argv[1], argv[2]) != 0) {
        fprintf(stderr, "mylink: '%s' -> '%s': %s\n", argv[1], argv[2], strerror(errno));
        return 1;
    }
    return 0;
}

int cmd_mysymlink(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: mysymlink <target> <link_name>\n");
        return 1;
    }
    if (symlink(argv[1], argv[2]) != 0) {
        fprintf(stderr, "mysymlink: '%s' -> '%s': %s\n", argv[2], argv[1], strerror(errno));
        return 1;
    }
    return 0;
}

int cmd_myreadlink(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: myreadlink <link_name>\n");
        return 1;
    }
    char buf[4096];
    ssize_t len = readlink(argv[1], buf, sizeof(buf));
    if (len < 0) {
        fprintf(stderr, "myreadlink: '%s': %s\n", argv[1], strerror(errno));
        return 1;
    }
    if ((size_t)len >= sizeof(buf)) {
        fprintf(stderr, "myreadlink: '%s': link target truncated\n", argv[1]);
        return 1;
    }

    buf[len] = '\0';
    printf("%s\n", buf);
    return 0;
}

int cmd_mychmod(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: mychmod <octal_mode> <file>\n");
        return 1;
    }

    mode_t mode = 0;
    if (parse_octal_mode(argv[1], 07777, &mode) != 0) {
        fprintf(stderr, "mychmod: invalid octal mode '%s'\n", argv[1]);
        return 1;
    }

    if (chmod(argv[2], mode) != 0) {
        fprintf(stderr, "mychmod: '%s': %s\n", argv[2], strerror(errno));
        return 1;
    }
    return 0;
}

int cmd_myumask(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: myumask <octal_mask>\n");
        return 1;
    }

    mode_t new_mask = 0;
    if (parse_octal_mode(argv[1], 0777, &new_mask) != 0) {
        fprintf(stderr, "myumask: invalid octal mask '%s'\n", argv[1]);
        return 1;
    }

    mode_t old_mask = umask(new_mask);

    char tmp_path[128];
    snprintf(tmp_path, sizeof(tmp_path), "/tmp/minishell_umask_%ld", (long)getpid());
    unlink(tmp_path);

    int fd = open(tmp_path, O_CREAT | O_EXCL | O_WRONLY, 0666);
    if (fd < 0) {
        fprintf(stderr, "myumask: demo file '%s': %s\n", tmp_path, strerror(errno));
        return 1;
    }

    struct stat st;
    if (fstat(fd, &st) != 0) {
        fprintf(stderr, "myumask: fstat '%s': %s\n", tmp_path, strerror(errno));
        close(fd);
        unlink(tmp_path);
        return 1;
    }

    close(fd);
    unlink(tmp_path);

    printf("old umask: %04o\n", (unsigned int)old_mask);
    printf("new umask: %04o\n", (unsigned int)new_mask);
    printf("demo file mode (0666 & ~%04o): %04o\n",
           (unsigned int)new_mask, (unsigned int)(st.st_mode & 0777));
    return 0;
}

int cmd_myunlink(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: myunlink <file>\n");
        return 1;
    }
    if (unlink(argv[1]) != 0) {
        fprintf(stderr, "myunlink: '%s': %s\n", argv[1], strerror(errno));
        return 1;
    }
    return 0;
}
