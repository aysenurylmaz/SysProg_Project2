#include "benchmark.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

enum { MIN_INPUT_SIZE = 20 * 1024 * 1024, MAX_BUFFER_SIZE = 64 * 1024 };

static const size_t buffer_sizes[] = {128, 1024, 8192, 65536};

static int report_error(const char *operation, const char *path) {
    fprintf(stderr, "mycat_bench: %s (%s): %s\n", operation, path, strerror(errno));
    return -1;
}

static ssize_t read_retry(int fd, void *buffer, size_t size) {
    ssize_t count;
    do {
        count = read(fd, buffer, size);
    } while (count < 0 && errno == EINTR);
    return count;
}

static int copy_syscall(int input, int output, size_t size) {
    unsigned char buffer[MAX_BUFFER_SIZE];
    ssize_t count;

    while ((count = read_retry(input, buffer, size)) > 0) {
        size_t written = 0;
        while (written < (size_t)count) {
            ssize_t step = write(output, buffer + written, (size_t)count - written);
            if (step < 0 && errno == EINTR) {
                continue;
            }
            if (step < 0) {
                return -1;
            }
            if (step == 0) {
                errno = EIO;
                return -1;
            }
            written += (size_t)step;
        }
    }
    return count < 0 ? -1 : 0;
}

static void copy_stdio_chars(FILE *input, FILE *output) {
    int byte;
    while ((byte = fgetc(input)) != EOF) {
        if (fputc(byte, output) == EOF) {
            break;
        }
    }
}

static void copy_stdio_blocks(FILE *input, FILE *output, size_t size) {
    unsigned char buffer[MAX_BUFFER_SIZE];
    size_t count;
    while ((count = fread(buffer, 1, size, input)) > 0) {
        if (fwrite(buffer, 1, count, output) != count) {
            break;
        }
    }
}

/* Keep the original descriptors open so verification uses the same files. */
static FILE *open_stream(int fd, const char *mode) {
    int stream_fd = dup(fd);
    if (stream_fd < 0) {
        return NULL;
    }
    FILE *stream = fdopen(stream_fd, mode);
    if (stream == NULL) {
        int saved_errno = errno;
        close(stream_fd);
        errno = saved_errno;
    }
    return stream;
}

static int copy_stdio(int input_fd, int output_fd, char method, size_t size,
                      const char *source, const char *target) {
    FILE *input = open_stream(input_fd, "rb");
    if (input == NULL) {
        return report_error("fdopen", source);
    }
    FILE *output = open_stream(output_fd, "wb");
    if (output == NULL) {
        report_error("fdopen", target);
        fclose(input);
        return -1;
    }

    if (method == 'C') {
        copy_stdio_chars(input, output);
    } else {
        copy_stdio_blocks(input, output, size);
    }

    int result = 0;
    if (ferror(input)) {
        fprintf(stderr, "mycat_bench: stdio read failed (%s)\n", source);
        result = -1;
    }
    if (ferror(output)) {
        fprintf(stderr, "mycat_bench: stdio write failed (%s)\n", target);
        result = -1;
    }
    if (fflush(output) == EOF) {
        result = report_error("fflush", target);
    }
    if (fclose(output) == EOF) {
        result = report_error("fclose", target);
    }
    if (fclose(input) == EOF) {
        result = report_error("fclose", source);
    }
    return result;
}

static int read_block(int fd, unsigned char *buffer, size_t size) {
    size_t offset = 0;
    while (offset < size) {
        ssize_t count = read_retry(fd, buffer + offset, size - offset);
        if (count <= 0) {
            if (count == 0) {
                errno = EIO;
            }
            return -1;
        }
        offset += (size_t)count;
    }
    return 0;
}

static int verify_copy(int input, int output, off_t expected_size,
                       const char *source, const char *target) {
    struct stat input_info, output_info;
    if (fstat(input, &input_info) < 0 || lseek(input, 0, SEEK_SET) < 0) {
        return report_error("prepare verification", source);
    }
    if (fstat(output, &output_info) < 0 || lseek(output, 0, SEEK_SET) < 0) {
        return report_error("prepare verification", target);
    }
    if (input_info.st_size != expected_size || output_info.st_size != expected_size) {
        fprintf(stderr, "mycat_bench: file size changed or copy has a different size (%s)\n", target);
        return -1;
    }

    unsigned char original[MAX_BUFFER_SIZE], copied[MAX_BUFFER_SIZE];
    for (off_t remaining = expected_size; remaining > 0;) {
        size_t size = remaining < MAX_BUFFER_SIZE ? (size_t)remaining : MAX_BUFFER_SIZE;
        if (read_block(input, original, size) < 0) {
            return report_error("read during verification", source);
        }
        if (read_block(output, copied, size) < 0) {
            return report_error("read during verification", target);
        }
        if (memcmp(original, copied, size) != 0) {
            fprintf(stderr, "mycat_bench: byte verification failed (%s)\n", target);
            return -1;
        }
        remaining -= (off_t)size;
    }
    return 0;
}

static double cpu_elapsed(struct timeval start, struct timeval end) {
    return (double)(end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1e6;
}

static int run_copy(int input, int output, char method, size_t size,
                    const struct stat *input_info, const char *source, const char *target) {
    struct stat output_info;
    if (fstat(output, &output_info) < 0) {
        return report_error("fstat", target);
    }
    if (input_info->st_dev == output_info.st_dev && input_info->st_ino == output_info.st_ino) {
        fprintf(stderr, "mycat_bench: source and target refer to the same file (%s)\n", target);
        return -1;
    }
    if (!S_ISREG(output_info.st_mode)) {
        fprintf(stderr, "mycat_bench: target must be a regular file (%s)\n", target);
        return -1;
    }

    struct timespec start, end;
    struct rusage usage_start, usage_end;
    if (getrusage(RUSAGE_SELF, &usage_start) < 0 || clock_gettime(CLOCK_MONOTONIC, &start) < 0) {
        return report_error("start timing", target);
    }
    if (ftruncate(output, 0) < 0) {
        return report_error("truncate", target);
    }
    if (method == 'A' || method == 'B') {
        if (copy_syscall(input, output, size) < 0) {
            return report_error("copy", target);
        }
    } else if (copy_stdio(input, output, method, size, source, target) < 0) {
        return -1;
    }
    if (clock_gettime(CLOCK_MONOTONIC, &end) < 0 || getrusage(RUSAGE_SELF, &usage_end) < 0) {
        return report_error("end timing", target);
    }
    if (verify_copy(input, output, input_info->st_size, source, target) < 0) {
        return -1;
    }

    double real = (double)(end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("%c buffer=%zu bytes=%jd real=%.6f user=%.6f sys=%.6f verified\n",
           method, size, (intmax_t)input_info->st_size, real,
           cpu_elapsed(usage_start.ru_utime, usage_end.ru_utime),
           cpu_elapsed(usage_start.ru_stime, usage_end.ru_stime));
    return 0;
}

static int benchmark(char method, size_t size, const char *source, const char *target) {
    int input = open(source, O_RDONLY | O_NONBLOCK);
    if (input < 0) {
        return report_error("open source", source);
    }

    struct stat input_info;
    int result = -1;
    if (fstat(input, &input_info) < 0) {
        report_error("fstat", source);
    } else if (!S_ISREG(input_info.st_mode) || input_info.st_size < MIN_INPUT_SIZE) {
        fprintf(stderr, "mycat_bench: source must be a regular file of at least 20 MiB (%s)\n",
                source);
    } else {
        /* Fstat the opened file before allowing truncation, including for symlinks. */
        int output = open(target, O_CREAT | O_RDWR | O_NONBLOCK, 0666);
        if (output < 0) {
            report_error("open target", target);
        } else {
            result = run_copy(input, output, method, size, &input_info, source, target);
            if (close(output) < 0) {
                result = report_error("close", target);
            }
        }
    }
    if (close(input) < 0) {
        result = report_error("close", source);
    }
    return result;
}

static int run_suite(const char *source, const char *prefix) {
    /* The longest suffix is ".X-65536". */
    size_t capacity = strlen(prefix) + sizeof(".X-65536");
    char *target = malloc(capacity);
    if (target == NULL) {
        return report_error("allocate target name", prefix);
    }

    int result = 0;
    for (char method = 'A'; method <= 'D' && result == 0; ++method) {
        if (method == 'A' || method == 'C') {
            snprintf(target, capacity, "%s.%c", prefix, method);
            result = benchmark(method, method == 'A' ? 1 : 0, source, target);
            continue;
        }
        for (size_t i = 0; i < sizeof(buffer_sizes) / sizeof(buffer_sizes[0]); ++i) {
            size_t size = buffer_sizes[i];
            snprintf(target, capacity, "%s.%c-%zu", prefix, method, size);
            result = benchmark(method, size, source, target);
            if (result < 0) {
                break;
            }
        }
    }
    free(target);
    return result;
}

static int usage(void) {
    fprintf(stderr, "Usage: mycat_bench source target_prefix\n"
                    "       mycat_bench -m <A|B|C|D> [-b <128|1024|8192|65536>] source target\n"
                    "       -b applies to B and D only (default: 8192).\n");
    return 1;
}

int cmd_mycat_bench(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "-m") != 0) {
        return run_suite(argv[1], argv[2]) != 0;
    }
    if ((argc != 5 && argc != 7) || strcmp(argv[1], "-m") != 0 ||
        strlen(argv[2]) != 1 || strchr("ABCD", argv[2][0]) == NULL) {
        return usage();
    }

    char method = argv[2][0];
    size_t size = method == 'A' ? 1 : method == 'C' ? 0 : 8192;
    if (argc == 7) {
        if (strcmp(argv[3], "-b") != 0 || method == 'A' || method == 'C') {
            return usage();
        }
        char *end;
        errno = 0;
        unsigned long requested = strtoul(argv[4], &end, 10);
        if (errno != 0 || argv[4][0] < '0' || argv[4][0] > '9' || *end != '\0' ||
            (requested != 128 && requested != 1024 && requested != 8192 && requested != 65536)) {
            return usage();
        }
        size = (size_t)requested;
    }
    return benchmark(method, size, argv[argc - 2], argv[argc - 1]) != 0;
}

#ifdef BENCHMARK_STANDALONE
int main(int argc, char **argv) {
    return cmd_mycat_bench(argc, argv);
}
#endif
