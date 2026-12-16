#include "dir_manager.h"

#include "inode_tracker.h"

#include <dirent.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

/*
 * Directory Listing and Recursive Size Analysis Module
 * Owner: Member 2 (feature/dir-manager)
 *
 * Implements:
 *   - myls -F [directory]   : Sorted directory listing with lstat()-based
 *                             type suffixes ('/', '@', '*').
 *   - mydu [-n] [directory] : Recursive logical size (st_size) analysis with
 *                             bounded open DIR* streams (at most 1 open at a
 *                             time), symlink cycle safety, directory inode
 *                             tracking, and optional hard-link deduplication.
 */

/* Dynamic string array used for sorting myls entries and queuing mydu subdirs */
typedef struct {
    char **items;
    size_t count;
    size_t capacity;
} StringList;

static void string_list_init(StringList *list) {
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

static void string_list_free(StringList *list) {
    if (!list) {
        return;
    }
    for (size_t i = 0; i < list->count; ++i) {
        free(list->items[i]);
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

/* Takes ownership of heap-allocated `str` on success; caller frees on error. */
static int string_list_push(StringList *list, char *str) {
    if (!list || !str) {
        return -1;
    }
    if (list->count == list->capacity) {
        size_t new_cap = (list->capacity == 0) ? 32 : list->capacity * 2;
        if (new_cap < list->capacity || new_cap > SIZE_MAX / sizeof(char *)) {
            return -1;
        }
        char **grown = (char **)realloc(list->items, new_cap * sizeof(char *));
        if (!grown) {
            return -1;
        }
        list->items = grown;
        list->capacity = new_cap;
    }
    list->items[list->count++] = str;
    return 0;
}

static char *string_list_pop(StringList *list) {
    if (!list || list->count == 0) {
        return NULL;
    }
    return list->items[--list->count];
}

static char *dup_string(const char *src) {
    if (!src) {
        return NULL;
    }
    size_t len = strlen(src);
    char *copy = (char *)malloc(len + 1);
    if (!copy) {
        return NULL;
    }
    memcpy(copy, src, len + 1);
    return copy;
}

static char *join_path(const char *dir, const char *name) {
    size_t dir_len = strlen(dir);
    size_t name_len = strlen(name);
    int needs_slash = (dir_len > 0 && dir[dir_len - 1] != '/');
    size_t total_len = dir_len + (size_t)needs_slash + name_len;

    char *out = (char *)malloc(total_len + 1);
    if (!out) {
        return NULL;
    }
    memcpy(out, dir, dir_len);
    size_t pos = dir_len;
    if (needs_slash) {
        out[pos++] = '/';
    }
    memcpy(out + pos, name, name_len + 1);
    return out;
}

static int compare_strings(const void *a, const void *b) {
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;
    return strcmp(sa, sb);
}

static char classify_suffix(const struct stat *st) {
    if (S_ISDIR(st->st_mode)) {
        return '/';
    }
    if (S_ISLNK(st->st_mode)) {
        return '@';
    }
    if (S_ISREG(st->st_mode) &&
        (st->st_mode & (S_IXUSR | S_IXGRP | S_IXOTH)) != 0) {
        return '*';
    }
    return '\0';
}

static void format_human_size(uint64_t bytes, char *buf, size_t buf_size) {
    const double kib = (double)bytes / 1024.0;
    const double mib = (double)bytes / (1024.0 * 1024.0);

    if (bytes >= 1024ULL * 1024ULL) {
        snprintf(buf, buf_size, "%.2f MiB / %.2f KiB", mib, kib);
    } else {
        snprintf(buf, buf_size, "%.2f KiB / %.4f MiB", kib, mib);
    }
}

/* =========================================================================
 * Built-in command: myls -F [directory]
 * ========================================================================= */
int cmd_myls(int argc, char **argv) {
    int classify = 0;
    const char *target = NULL;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-F") == 0) {
            classify = 1;
        } else if (argv[i][0] == '-' && argv[i][1] != '\0') {
            fprintf(stderr, "myls: unsupported option '%s'\n", argv[i]);
            fprintf(stderr, "Usage: myls -F [directory]\n");
            return 1;
        } else if (!target) {
            target = argv[i];
        } else {
            fprintf(stderr, "myls: too many arguments\n");
            fprintf(stderr, "Usage: myls -F [directory]\n");
            return 1;
        }
    }

    if (!target) {
        target = ".";
    }

    struct stat target_st;
    if (lstat(target, &target_st) != 0) {
        fprintf(stderr, "myls: cannot access '%s': %s\n", target, strerror(errno));
        return 1;
    }

    /* If target is not a directory (e.g., regular file or symlink), display it directly */
    if (!S_ISDIR(target_st.st_mode)) {
        char suffix = classify ? classify_suffix(&target_st) : '\0';
        if (suffix != '\0') {
            printf("%s%c\n", target, suffix);
        } else {
            printf("%s\n", target);
        }
        return 0;
    }

    DIR *dir = opendir(target);
    if (!dir) {
        fprintf(stderr, "myls: cannot open directory '%s': %s\n", target, strerror(errno));
        return 1;
    }

    StringList entries;
    string_list_init(&entries);
    int had_error = 0;

    for (;;) {
        errno = 0;
        struct dirent *ent = readdir(dir);
        if (!ent) {
            if (errno != 0) {
                fprintf(stderr, "myls: error reading directory '%s': %s\n",
                        target, strerror(errno));
                had_error = 1;
            }
            break;
        }

        /* Skip '.' and '..' (and hidden dotfiles, matching standard `ls -F`) */
        if (ent->d_name[0] == '.') {
            continue;
        }

        char *name_copy = dup_string(ent->d_name);
        if (!name_copy) {
            fprintf(stderr, "myls: out of memory copying entry name\n");
            had_error = 1;
            break;
        }
        if (string_list_push(&entries, name_copy) != 0) {
            free(name_copy);
            fprintf(stderr, "myls: out of memory growing entry list\n");
            had_error = 1;
            break;
        }
    }

    if (closedir(dir) != 0) {
        fprintf(stderr, "myls: error closing directory '%s': %s\n",
                target, strerror(errno));
        had_error = 1;
    }

    /* Sort entries lexicographically with strcmp() */
    if (entries.count > 1) {
        qsort(entries.items, entries.count, sizeof(char *), compare_strings);
    }

    for (size_t i = 0; i < entries.count; ++i) {
        char *full_path = join_path(target, entries.items[i]);
        if (!full_path) {
            fprintf(stderr, "myls: out of memory building path for '%s'\n",
                    entries.items[i]);
            had_error = 1;
            continue;
        }

        struct stat st;
        if (lstat(full_path, &st) != 0) {
            fprintf(stderr, "myls: cannot lstat '%s': %s\n",
                    full_path, strerror(errno));
            had_error = 1;
            free(full_path);
            continue;
        }

        char suffix = classify ? classify_suffix(&st) : '\0';
        if (suffix != '\0') {
            printf("%s%c\n", entries.items[i], suffix);
        } else {
            printf("%s\n", entries.items[i]);
        }

        free(full_path);
    }

    string_list_free(&entries);
    return had_error ? 1 : 0;
}

/* =========================================================================
 * Built-in command: mydu [-n] [directory]
 * ========================================================================= */
int cmd_mydu(int argc, char **argv) {
    int track_hardlinks = 1;
    const char *root = NULL;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-n") == 0) {
            track_hardlinks = 0;
        } else if (argv[i][0] == '-' && argv[i][1] != '\0') {
            fprintf(stderr, "mydu: unsupported option '%s'\n", argv[i]);
            fprintf(stderr, "Usage: mydu [-n] [directory]\n");
            return 1;
        } else if (!root) {
            root = argv[i];
        } else {
            fprintf(stderr, "mydu: too many arguments\n");
            fprintf(stderr, "Usage: mydu [-n] [directory]\n");
            return 1;
        }
    }

    if (!root) {
        root = ".";
    }

    struct stat root_st;
    if (lstat(root, &root_st) != 0) {
        fprintf(stderr, "mydu: cannot lstat '%s': %s\n", root, strerror(errno));
        return 1;
    }

    /* Handle non-directory roots cleanly (do not follow symlinks by default) */
    if (!S_ISDIR(root_st.st_mode)) {
        uint64_t total = 0;
        uint64_t files = 0;
        if (S_ISREG(root_st.st_mode)) {
            if (root_st.st_size > 0) {
                total = (uint64_t)root_st.st_size;
            }
            files = 1;
        }
        char human[64];
        format_human_size(total, human, sizeof(human));
        printf("Total logical size: %" PRIu64 " bytes (%s)\n", total, human);
        printf("Summary: files=%" PRIu64 ", directories=0, errors=0, hardlink_tracking=%s\n",
               files, track_hardlinks ? "enabled" : "disabled");
        return 0;
    }

    InodeSet *visited_dirs = inode_set_create(256);
    if (!visited_dirs) {
        fprintf(stderr, "mydu: out of memory allocating directory inode tracker\n");
        return 1;
    }

    InodeSet *visited_files = NULL;
    if (track_hardlinks) {
        visited_files = inode_set_create(1024);
        if (!visited_files) {
            fprintf(stderr, "mydu: out of memory allocating file inode tracker\n");
            inode_set_destroy(visited_dirs);
            return 1;
        }
    }

    StringList dir_stack;
    string_list_init(&dir_stack);

    int root_seen = inode_set_add(visited_dirs, root_st.st_dev, root_st.st_ino);
    if (root_seen < 0) {
        fprintf(stderr, "mydu: failed to record root directory inode for '%s'\n", root);
        inode_set_destroy(visited_files);
        inode_set_destroy(visited_dirs);
        return 1;
    }

    char *root_copy = dup_string(root);
    if (!root_copy || string_list_push(&dir_stack, root_copy) != 0) {
        free(root_copy);
        fprintf(stderr, "mydu: out of memory queuing root directory\n");
        string_list_free(&dir_stack);
        inode_set_destroy(visited_files);
        inode_set_destroy(visited_dirs);
        return 1;
    }

    uint64_t total_bytes = 0;
    uint64_t file_count = 0;
    uint64_t dir_count = 0;
    uint64_t error_count = 0;
    int fatal_error = 0;

    /*
     * Iterative traversal: at most ONE DIR* stream is open at any time.
     * Subdirectory paths discovered in `cur_dir` are stored in `dir_stack`
     * and opened only after `closedir(dir)` has released the current stream.
     */
    while (dir_stack.count > 0 && !fatal_error) {
        char *cur_dir = string_list_pop(&dir_stack);
        DIR *dir = opendir(cur_dir);
        if (!dir) {
            fprintf(stderr, "mydu: cannot open directory '%s': %s\n",
                    cur_dir, strerror(errno));
            error_count++;
            free(cur_dir);
            continue;
        }

        dir_count++;

        for (;;) {
            errno = 0;
            struct dirent *ent = readdir(dir);
            if (!ent) {
                if (errno != 0) {
                    fprintf(stderr, "mydu: error reading directory '%s': %s\n",
                            cur_dir, strerror(errno));
                    error_count++;
                }
                break;
            }

            if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
                continue;
            }

            char *child_path = join_path(cur_dir, ent->d_name);
            if (!child_path) {
                fprintf(stderr, "mydu: out of memory building path under '%s'\n", cur_dir);
                fatal_error = 1;
                break;
            }

            struct stat st;
            if (lstat(child_path, &st) != 0) {
                fprintf(stderr, "mydu: cannot lstat '%s': %s\n",
                        child_path, strerror(errno));
                error_count++;
                free(child_path);
                continue;
            }

            if (S_ISLNK(st.st_mode)) {
                /* Do not follow symbolic links by default */
                free(child_path);
                continue;
            }

            if (S_ISDIR(st.st_mode)) {
                int seen = inode_set_add(visited_dirs, st.st_dev, st.st_ino);
                if (seen < 0) {
                    fprintf(stderr, "mydu: out of memory tracking directory '%s'\n",
                            child_path);
                    free(child_path);
                    fatal_error = 1;
                    break;
                }
                if (seen == 0) {
                    if (string_list_push(&dir_stack, child_path) != 0) {
                        fprintf(stderr, "mydu: out of memory queuing directory '%s'\n",
                                child_path);
                        free(child_path);
                        fatal_error = 1;
                        break;
                    }
                    /* Ownership of child_path transferred to dir_stack */
                } else {
                    free(child_path);
                }
            } else if (S_ISREG(st.st_mode)) {
                int skip_duplicate = 0;
                if (track_hardlinks) {
                    int seen = inode_set_add(visited_files, st.st_dev, st.st_ino);
                    if (seen < 0) {
                        fprintf(stderr, "mydu: out of memory tracking file '%s'\n",
                                child_path);
                        free(child_path);
                        fatal_error = 1;
                        break;
                    }
                    skip_duplicate = (seen == 1);
                }
                if (!skip_duplicate) {
                    if (st.st_size > 0) {
                        total_bytes += (uint64_t)st.st_size;
                    }
                    file_count++;
                }
                free(child_path);
            } else {
                free(child_path);
            }
        }

        if (closedir(dir) != 0) {
            fprintf(stderr, "mydu: error closing directory '%s': %s\n",
                    cur_dir, strerror(errno));
            error_count++;
        }

        free(cur_dir);
    }

    string_list_free(&dir_stack);
    inode_set_destroy(visited_files);
    inode_set_destroy(visited_dirs);

    if (fatal_error) {
        return 1;
    }

    char human[64];
    format_human_size(total_bytes, human, sizeof(human));
    printf("Total logical size: %" PRIu64 " bytes (%s)\n", total_bytes, human);
    printf("Summary: files=%" PRIu64 ", directories=%" PRIu64
           ", errors=%" PRIu64 ", hardlink_tracking=%s\n",
           file_count, dir_count, error_count,
           track_hardlinks ? "enabled" : "disabled");

    return (error_count > 0) ? 1 : 0;
}

#ifdef DIR_MANAGER_STANDALONE
int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <myls|mydu> [args...]\n", argv[0]);
        return 2;
    }
    if (strcmp(argv[1], "myls") == 0) {
        return cmd_myls(argc - 1, argv + 1);
    }
    if (strcmp(argv[1], "mydu") == 0) {
        return cmd_mydu(argc - 1, argv + 1);
    }
    fprintf(stderr, "Unknown command '%s'. Expected 'myls' or 'mydu'.\n", argv[1]);
    return 2;
}
#endif
