#include "redirection.h"

#include <stdio.h>
#include <stdlib.h>

/*
 * Mandatory Redirection Operators
 * Owner: Member 1 (feature/shell-redirection)
 *
 * TODO Checklist (Section 4.2):
 *  - Implement redir_list_add() with dynamic array growth and target string copy
 *  - Implement apply_redirections() applying list->items strictly left-to-right:
 *      >    : open(O_WRONLY | O_CREAT | O_TRUNC, 0644) -> dup2(fd, STDOUT_FILENO)
 *      >>   : open(O_WRONLY | O_CREAT | O_APPEND, 0644) -> dup2(fd, STDOUT_FILENO)
 *      <    : open(O_RDONLY) -> dup2(fd, STDIN_FILENO)
 *      2>   : open(O_WRONLY | O_CREAT | O_TRUNC, 0644) -> dup2(fd, STDERR_FILENO)
 *      2>&1 : dup2(STDOUT_FILENO, STDERR_FILENO)
 *      N>   : open(O_WRONLY | O_CREAT | O_TRUNC, 0644) -> dup2(fd, src_fd)
 *  - Close temporary fd after dup2() when fd != target_fd
 *  - Report errors via perror() and return -1 (child must exit with non-zero code)
 */

void redir_list_init(RedirList *list) {
    if (!list) {
        return;
    }
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

int redir_list_add(RedirList *list, RedirType type, int src_fd, const char *target) {
    (void)list;
    (void)type;
    (void)src_fd;
    (void)target;
    /* TODO(Member 1): Append redirection entry to dynamic array. */
    return -1;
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

int apply_redirections(const RedirList *list) {
    if (!list) {
        return 0;
    }
    /* TODO(Member 1): Apply redirections left-to-right with open()/dup2()/close(). */
    fprintf(stderr, "redirection: apply_redirections not implemented yet\n");
    return -1;
}
