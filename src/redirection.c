#include "redirection.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void redir_list_init(RedirList *list) {
    if (!list) {
        return;
    }
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

int redir_list_add(RedirList *list, RedirType type, int src_fd, const char *target) {
    if (!list) {
        return -1;
    }

    if (list->count == list->capacity) {
        size_t new_cap = (list->capacity == 0) ? 4 : list->capacity * 2;
        Redirection *new_items = realloc(list->items, new_cap * sizeof(Redirection));
        if (!new_items) {
            perror("realloc");
            return -1;
        }
        list->items = new_items;
        list->capacity = new_cap;
    }

    char *target_copy = NULL;
    if (target != NULL) {
        target_copy = strdup(target);
        if (!target_copy) {
            perror("strdup");
            return -1;
        }
    }

    list->items[list->count].type = type;
    list->items[list->count].src_fd = src_fd;
    list->items[list->count].target = target_copy;
    list->count++;
    return 0;
}

void redir_list_free(RedirList *list) {
    if (!list) {
        return;
    }
    for (size_t i = 0; i < list->count; ++i) {
        free(list->items[i].target);
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

static int redirect_fd_to_file(int target_fd, const char *path, int flags, mode_t mode) {
    if (!path || target_fd < 0) {
        fprintf(stderr, "minishell: invalid redirection parameters\n");
        return -1;
    }

    int fd = open(path, flags, mode);
    if (fd < 0) {
        perror(path);
        return -1;
    }

    if (dup2(fd, target_fd) < 0) {
        perror("dup2");
        close(fd);
        return -1;
    }

    if (fd != target_fd) {
        close(fd);
    }
    return 0;
}

int apply_redirections(const RedirList *list) {
    if (!list) {
        return 0;
    }

    for (size_t i = 0; i < list->count; ++i) {
        const Redirection *r = &list->items[i];
        int rc = 0;

        switch (r->type) {
            case REDIR_OUT:
                rc = redirect_fd_to_file(STDOUT_FILENO, r->target,
                                         O_WRONLY | O_CREAT | O_TRUNC, 0644);
                break;
            case REDIR_APPEND:
                rc = redirect_fd_to_file(STDOUT_FILENO, r->target,
                                         O_WRONLY | O_CREAT | O_APPEND, 0644);
                break;
            case REDIR_IN:
                rc = redirect_fd_to_file(STDIN_FILENO, r->target, O_RDONLY, 0);
                break;
            case REDIR_ERR:
                rc = redirect_fd_to_file(STDERR_FILENO, r->target,
                                         O_WRONLY | O_CREAT | O_TRUNC, 0644);
                break;
            case REDIR_ERR_TO_OUT:
                if (dup2(STDOUT_FILENO, STDERR_FILENO) < 0) {
                    perror("dup2");
                    rc = -1;
                }
                break;
            case REDIR_FD_OUT:
                rc = redirect_fd_to_file(r->src_fd, r->target,
                                         O_WRONLY | O_CREAT | O_TRUNC, 0644);
                break;
            default:
                fprintf(stderr, "minishell: unknown redirection type\n");
                rc = -1;
                break;
        }

        if (rc != 0) {
            return -1;
        }
    }

    return 0;
}