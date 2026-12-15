#include "shell.h"

#include "benchmark.h"
#include "dir_manager.h"
#include "file_ops.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct {
    const char *name;
    int (*handler)(int argc, char **argv);
} BuiltinEntry;

static const BuiltinEntry kBuiltins[] = {
    {"myls",        cmd_myls},
    {"mydu",        cmd_mydu},
    {"mylink",      cmd_mylink},
    {"mysymlink",   cmd_mysymlink},
    {"myreadlink",  cmd_myreadlink},
    {"mychmod",     cmd_mychmod},
    {"myumask",     cmd_myumask},
    {"myunlink",    cmd_myunlink},
    {"mycat_bench", cmd_mycat_bench},
    {NULL,          NULL}
};

void command_init(Command *cmd) {
    if (!cmd) {
        return;
    }
    cmd->argv = NULL;
    cmd->argc = 0;
    redir_list_init(&cmd->redirs);
}

void command_free(Command *cmd) {
    if (!cmd) {
        return;
    }
    if (cmd->argv) {
        for (int i = 0; i < cmd->argc; ++i) {
            free(cmd->argv[i]);
        }
        free(cmd->argv);
        cmd->argv = NULL;
    }
    cmd->argc = 0;
    redir_list_free(&cmd->redirs);
}

/* ---------- Tokenizer & Parser Yardımcıları ---------- */

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} StrBuf;

static int strbuf_push(StrBuf *sb, char c) {
    if (sb->len + 1 >= sb->cap) {
        size_t new_cap = (sb->cap == 0) ? 32 : sb->cap * 2;
        char *new_data = realloc(sb->data, new_cap);
        if (!new_data) {
            perror("realloc");
            return -1;
        }
        sb->data = new_data;
        sb->cap = new_cap;
    }
    sb->data[sb->len++] = c;
    sb->data[sb->len] = '\0';
    return 0;
}

static int argv_push(char ***argv, int *argc, int *cap, char *arg) {
    if (*argc + 1 >= *cap) {
        int new_cap = (*cap == 0) ? 8 : (*cap * 2);
        char **new_argv = realloc(*argv, (size_t)new_cap * sizeof(char *));
        if (!new_argv) {
            perror("realloc");
            return -1;
        }
        *argv = new_argv;
        *cap = new_cap;
    }
    (*argv)[*argc] = arg;
    (*argc)++;
    (*argv)[*argc] = NULL;
    return 0;
}

static int read_word(const char **pp, char **out_word) {
    const char *p = *pp;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (*p == '\0' || *p == '>' || *p == '<') {
        *pp = p;
        *out_word = NULL;
        return 0;
    }

    StrBuf sb = {NULL, 0, 0};
    int started = 0;

    while (*p != '\0' && !isspace((unsigned char)*p) && *p != '>' && *p != '<') {
        if (*p == '\'' || *p == '"') {
            char quote = *p++;
            started = 1;
            while (*p != '\0' && *p != quote) {
                if (strbuf_push(&sb, *p++) != 0) {
                    free(sb.data);
                    return -1;
                }
            }
            if (*p != quote) {
                fprintf(stderr, "minishell: syntax error: unclosed %c quote\n", quote);
                free(sb.data);
                return -1;
            }
            p++;
        } else {
            started = 1;
            if (strbuf_push(&sb, *p++) != 0) {
                free(sb.data);
                return -1;
            }
        }
    }

    if (!started) {
        free(sb.data);
        *out_word = NULL;
        *pp = p;
        return 0;
    }

    if (!sb.data) {
        sb.data = strdup("");
        if (!sb.data) {
            perror("strdup");
            return -1;
        }
    }

    *out_word = sb.data;
    *pp = p;
    return 1;
}

static int match_fd_prefix(const char *p, int *out_fd, const char **after_digits) {
    const char *q = p;
    if (!isdigit((unsigned char)*q)) {
        return 0;
    }
    while (isdigit((unsigned char)*q)) {
        q++;
    }
    if (*q != '>') {
        return 0;
    }

    errno = 0;
    char *endptr = NULL;
    long val = strtol(p, &endptr, 10);
    if (errno == ERANGE || endptr != q || val < 0 || val > 1024) {
        fprintf(stderr, "minishell: syntax error: invalid file descriptor number\n");
        return -1;
    }

    *out_fd = (int)val;
    *after_digits = q;
    return 1;
}

int parse_command_line(const char *line, Command *cmd) {
    if (!line || !cmd) {
        return -1;
    }

    command_free(cmd);
    command_init(cmd);

    int argv_cap = 0;
    const char *p = line;

    while (1) {
        while (*p != '\0' && isspace((unsigned char)*p)) {
            p++;
        }
        if (*p == '\0') {
            break;
        }

        int prefix_fd = -1;
        const char *after_digits = NULL;
        int fd_match = match_fd_prefix(p, &prefix_fd, &after_digits);
        if (fd_match < 0) {
            command_free(cmd);
            return -1;
        }
        if (fd_match == 1) {
            p = after_digits;
            if (prefix_fd == 2 && strncmp(p, ">&1", 3) == 0 &&
                (p[3] == '\0' || isspace((unsigned char)p[3]) || p[3] == '>' || p[3] == '<')) {
                p += 3;
                if (redir_list_add(&cmd->redirs, REDIR_ERR_TO_OUT, STDERR_FILENO, NULL) != 0) {
                    command_free(cmd);
                    return -1;
                }
                continue;
            }
            if (p[1] == '>') {
                fprintf(stderr, "minishell: syntax error: unsupported operator '%d>>'\n", prefix_fd);
                command_free(cmd);
                return -1;
            }
            p++;
            char *target = NULL;
            int wrc = read_word(&p, &target);
            if (wrc < 0) {
                command_free(cmd);
                return -1;
            }
            if (wrc == 0 || !target) {
                fprintf(stderr, "minishell: syntax error: missing redirection target after '%d>'\n",
                        prefix_fd);
                free(target);
                command_free(cmd);
                return -1;
            }
            RedirType rtype = (prefix_fd == STDERR_FILENO) ? REDIR_ERR : REDIR_FD_OUT;
            int add_rc = redir_list_add(&cmd->redirs, rtype, prefix_fd, target);
            free(target);
            if (add_rc != 0) {
                command_free(cmd);
                return -1;
            }
            continue;
        }

        if (*p == '>' || *p == '<') {
            RedirType rtype;
            int src_fd;
            const char *op_str;

            if (*p == '>' && *(p + 1) == '>') {
                rtype = REDIR_APPEND;
                src_fd = STDOUT_FILENO;
                op_str = ">>";
                p += 2;
            } else if (*p == '>') {
                rtype = REDIR_OUT;
                src_fd = STDOUT_FILENO;
                op_str = ">";
                p += 1;
            } else {
                rtype = REDIR_IN;
                src_fd = STDIN_FILENO;
                op_str = "<";
                p += 1;
            }

            char *target = NULL;
            int wrc = read_word(&p, &target);
            if (wrc < 0) {
                command_free(cmd);
                return -1;
            }
            if (wrc == 0 || !target) {
                fprintf(stderr, "minishell: syntax error: missing redirection target after '%s'\n",
                        op_str);
                free(target);
                command_free(cmd);
                return -1;
            }

            int add_rc = redir_list_add(&cmd->redirs, rtype, src_fd, target);
            free(target);
            if (add_rc != 0) {
                command_free(cmd);
                return -1;
            }
            continue;
        }

        char *word = NULL;
        int wrc = read_word(&p, &word);
        if (wrc < 0) {
            command_free(cmd);
            return -1;
        }
        if (wrc == 1 && word != NULL) {
            if (argv_push(&cmd->argv, &cmd->argc, &argv_cap, word) != 0) {
                free(word);
                command_free(cmd);
                return -1;
            }
        }
    }

    if (cmd->argc == 0) {
        if (cmd->redirs.count > 0) {
            fprintf(stderr, "minishell: syntax error: missing command before redirection\n");
            command_free(cmd);
            return -1;
        }
        return 0;
    }

    return 1;
}

/* ---------- Built-in için FD Yedekleme / Geri Yükleme ---------- */

typedef struct {
    int orig_fd;
    int saved_fd;
} SavedFd;

static int find_saved_fd(const SavedFd *saved, size_t count, int orig_fd) {
    for (size_t i = 0; i < count; ++i) {
        if (saved[i].orig_fd == orig_fd) {
            return 1;
        }
    }
    return 0;
}

static int save_redirection_fds(const RedirList *list, SavedFd **out_saved, size_t *out_count) {
    *out_saved = NULL;
    *out_count = 0;

    if (!list || list->count == 0) {
        return 0;
    }

    SavedFd *saved = malloc(list->count * sizeof(SavedFd));
    if (!saved) {
        perror("malloc");
        return -1;
    }

    size_t count = 0;
    for (size_t i = 0; i < list->count; ++i) {
        int fd = list->items[i].src_fd;
        if (fd < 0 || find_saved_fd(saved, count, fd)) {
            continue;
        }

        int dup_fd = fcntl(fd, F_DUPFD_CLOEXEC, 10);
        if (dup_fd < 0) {
            if (errno == EBADF) {
                saved[count].orig_fd = fd;
                saved[count].saved_fd = -1;
                count++;
                continue;
            }
            perror("fcntl");
            for (size_t j = 0; j < count; ++j) {
                if (saved[j].saved_fd >= 0) {
                    close(saved[j].saved_fd);
                }
            }
            free(saved);
            return -1;
        }

        saved[count].orig_fd = fd;
        saved[count].saved_fd = dup_fd;
        count++;
    }

    *out_saved = saved;
    *out_count = count;
    return 0;
}

static void restore_redirection_fds(SavedFd *saved, size_t count) {
    if (!saved) {
        return;
    }
    for (size_t i = 0; i < count; ++i) {
        if (saved[i].saved_fd >= 0) {
            if (dup2(saved[i].saved_fd, saved[i].orig_fd) < 0) {
                perror("dup2");
            }
            close(saved[i].saved_fd);
        } else {
            close(saved[i].orig_fd);
        }
    }
    free(saved);
}

/* ---------- Komut Çalıştırma ---------- */

int execute_command(const Command *cmd) {
    if (!cmd || cmd->argc == 0 || !cmd->argv || !cmd->argv[0]) {
        return 0;
    }

    for (size_t i = 0; kBuiltins[i].name != NULL; ++i) {
        if (strcmp(cmd->argv[0], kBuiltins[i].name) == 0) {
            SavedFd *saved = NULL;
            size_t saved_count = 0;

            fflush(stdout);
            fflush(stderr);

            if (cmd->redirs.count > 0) {
                if (save_redirection_fds(&cmd->redirs, &saved, &saved_count) != 0) {
                    return 1;
                }
                if (apply_redirections(&cmd->redirs) != 0) {
                    restore_redirection_fds(saved, saved_count);
                    return 1;
                }
            }

            int rc = kBuiltins[i].handler(cmd->argc, cmd->argv);
            fflush(stdout);
            fflush(stderr);

            if (saved) {
                restore_redirection_fds(saved, saved_count);
            }
            return rc;
        }
    }

    fflush(stdout);
    fflush(stderr);

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        if (apply_redirections(&cmd->redirs) != 0) {
            _exit(1);
        }
        execvp(cmd->argv[0], cmd->argv);
        perror(cmd->argv[0]);
        _exit((errno == ENOENT) ? 127 : 126);
    }

    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno == EINTR) {
            continue;
        }
        perror("waitpid");
        return 1;
    }

    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }
    return 1;
}

/* ---------- Ana Shell Döngüsü ---------- */

int shell_run(void) {
    char *line = NULL;
    size_t line_cap = 0;
    int last_status = 0;
    int interactive = isatty(STDIN_FILENO);

    while (1) {
        if (interactive) {
            fputs("minishell> ", stdout);
            fflush(stdout);
        }

        ssize_t nread = getline(&line, &line_cap, stdin);
        if (nread < 0) {
            if (interactive) {
                fputc('\n', stdout);
            }
            break;
        }

        Command cmd;
        command_init(&cmd);

        int prc = parse_command_line(line, &cmd);
        if (prc < 0) {
            last_status = 2;
            command_free(&cmd);
            continue;
        }
        if (prc == 0) {
            command_free(&cmd);
            continue;
        }

        if (strcmp(cmd.argv[0], "exit") == 0) {
            int exit_code = last_status;
            if (cmd.argc >= 2) {
                char *endptr = NULL;
                errno = 0;
                long val = strtol(cmd.argv[1], &endptr, 10);
                if (errno == 0 && endptr != cmd.argv[1] && *endptr == '\0') {
                    exit_code = (int)(val & 0xFF);
                } else {
                    fprintf(stderr, "minishell: exit: %s: numeric argument required\n",
                            cmd.argv[1]);
                    exit_code = 2;
                }
            }
            command_free(&cmd);
            free(line);
            return exit_code;
        }

        last_status = execute_command(&cmd);
        command_free(&cmd);
    }

    free(line);
    return last_status;
}