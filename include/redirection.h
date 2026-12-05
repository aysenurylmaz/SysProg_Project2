#ifndef REDIRECTION_H
#define REDIRECTION_H

#include <stddef.h>

typedef enum {
    REDIR_OUT,        /* >    : redirect stdout (truncate/create) */
    REDIR_APPEND,     /* >>   : redirect stdout (append/create)   */
    REDIR_IN,         /* <    : redirect stdin from file          */
    REDIR_ERR,        /* 2>   : redirect stderr (truncate/create) */
    REDIR_ERR_TO_OUT, /* 2>&1 : redirect stderr to current stdout */
    REDIR_FD_OUT      /* N>   : redirect fd N to file             */
} RedirType;

typedef struct {
    RedirType type;
    int src_fd;       /* N for N>, 2 for 2>, 1 for >/>>, 0 for <  */
    char *target;     /* File path (NULL for 2>&1)                */
} Redirection;

typedef struct {
    Redirection *items;
    size_t count;
    size_t capacity;
} RedirList;

void redir_list_init(RedirList *list);
int redir_list_add(RedirList *list, RedirType type, int src_fd, const char *target);
void redir_list_free(RedirList *list);

/*
 * Applies all redirections strictly from left to right using open()/dup2().
 * Closes temporary file descriptors after dup2().
 * Returns 0 on success, -1 on error (with descriptive error reported).
 */
int apply_redirections(const RedirList *list);

#endif /* REDIRECTION_H */
