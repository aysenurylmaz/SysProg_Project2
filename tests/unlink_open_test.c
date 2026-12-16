#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/*
 * Standalone verification program for unlink() on an open file descriptor.
 * Owner: Member 3 (feature/file-link-ops)
 *
 */
int main(int argc, char **argv) {
    if (argc > 2) {
        fprintf(stderr, "Usage: %s [target_path_or_dir]\n", argv[0]);
        return 1;
    }

    char path[512];
    if (argc == 2) {
        struct stat arg_st;
        if (stat(argv[1], &arg_st) == 0 && S_ISDIR(arg_st.st_mode)) {
            int n = snprintf(path, sizeof(path), "%s/unlink_open_%ld.tmp",
                             argv[1], (long)getpid());
            if (n < 0 || (size_t)n >= sizeof(path)) {
                fprintf(stderr, "unlink_open_test: path too long\n");
                return 1;
            }
        } else {
            int n = snprintf(path, sizeof(path), "%s", argv[1]);
            if (n < 0 || (size_t)n >= sizeof(path)) {
                fprintf(stderr, "unlink_open_test: path too long\n");
                return 1;
            }
        }
    } else {
        int n = snprintf(path, sizeof(path), "/tmp/unlink_open_%ld.tmp", (long)getpid());
        if (n < 0 || (size_t)n >= sizeof(path)) {
            fprintf(stderr, "unlink_open_test: path too long\n");
            return 1;
        }
    }

    const char payload[] = "Open-fd unlink verification payload: inode stays alive until close().\n";
    const size_t payload_len = sizeof(payload) - 1;

    int fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        fprintf(stderr, "unlink_open_test: open '%s': %s\n", path, strerror(errno));
        return 1;
    }

    size_t written = 0;
    while (written < payload_len) {
        ssize_t w = write(fd, payload + written, payload_len - written);
        if (w < 0) {
            fprintf(stderr, "unlink_open_test: write '%s': %s\n", path, strerror(errno));
            close(fd);
            unlink(path);
            return 1;
        }
        written += (size_t)w;
    }

    if (unlink(path) != 0) {
        fprintf(stderr, "unlink_open_test: unlink '%s': %s\n", path, strerror(errno));
        close(fd);
        return 1;
    }

    struct stat path_st;
    if (stat(path, &path_st) == 0 || errno != ENOENT) {
        fprintf(stderr, "unlink_open_test: expected ENOENT after unlink on '%s'\n", path);
        close(fd);
        return 1;
    }
    if (access(path, F_OK) == 0 || errno != ENOENT) {
        fprintf(stderr, "unlink_open_test: access() still sees '%s'\n", path);
        close(fd);
        return 1;
    }

    struct stat fd_st;
    if (fstat(fd, &fd_st) != 0) {
        fprintf(stderr, "unlink_open_test: fstat(fd): %s\n", strerror(errno));
        close(fd);
        return 1;
    }
    if (fd_st.st_nlink != 0) {
        fprintf(stderr, "unlink_open_test: expected st_nlink == 0, got %lu\n",
                (unsigned long)fd_st.st_nlink);
        close(fd);
        return 1;
    }

    if (lseek(fd, 0, SEEK_SET) == (off_t)-1) {
        fprintf(stderr, "unlink_open_test: lseek: %s\n", strerror(errno));
        close(fd);
        return 1;
    }

    char read_buf[256];
    size_t total_read = 0;
    while (total_read < payload_len) {
        ssize_t r = read(fd, read_buf + total_read, payload_len - total_read);
        if (r < 0) {
            fprintf(stderr, "unlink_open_test: read: %s\n", strerror(errno));
            close(fd);
            return 1;
        }
        if (r == 0) {
            break;
        }
        total_read += (size_t)r;
    }

    if (total_read != payload_len || memcmp(read_buf, payload, payload_len) != 0) {
        fprintf(stderr, "unlink_open_test: data mismatch after unlink (read %zu/%zu bytes)\n",
                total_read, payload_len);
        close(fd);
        return 1;
    }

    if (close(fd) != 0) {
        fprintf(stderr, "unlink_open_test: close: %s\n", strerror(errno));
        return 1;
    }

    printf("PASS: '%s' unlinked (ENOENT, st_nlink=0), %zu bytes read via open fd, inode released on close()\n",
           path, total_read);
    return 0;
}
