#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int write_all(int fd, const char *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = write(fd, buf + total, len - total);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        total += (size_t)n;
    }
    return 0;
}

/*
 * Kullanım:
 *   ./tests/fd_writer          -> fd 1 (stdout) ve fd 2 (stderr) üzerine yazar
 *   ./tests/fd_writer <fd_num> -> ek olarak belirtilen fd_num (ör. 3 veya 9) üzerine yazar
 */
int main(int argc, char **argv) {
    const char *out_msg = "STDOUT_LINE\n";
    const char *err_msg = "STDERR_LINE\n";

    if (write_all(STDOUT_FILENO, out_msg, strlen(out_msg)) != 0) {
        perror("write stdout");
        return 1;
    }

    if (write_all(STDERR_FILENO, err_msg, strlen(err_msg)) != 0) {
        perror("write stderr");
        return 1;
    }

    if (argc >= 2) {
        errno = 0;
        char *endptr = NULL;
        long fd_val = strtol(argv[1], &endptr, 10);
        if (errno != 0 || endptr == argv[1] || *endptr != '\0' || fd_val < 0 || fd_val > INT_MAX) {
            fprintf(stderr, "fd_writer: invalid fd number: %s\n", argv[1]);
            return 2;
        }

        char fd_msg[64];
        int len = snprintf(fd_msg, sizeof(fd_msg), "FD_%ld_LINE\n", fd_val);
        if (len < 0 || (size_t)len >= sizeof(fd_msg)) {
            fprintf(stderr, "fd_writer: message formatting error\n");
            return 1;
        }

        if (write_all((int)fd_val, fd_msg, (size_t)len) != 0) {
            perror("write custom fd");
            return 1;
        }
    }

    return 0;
}