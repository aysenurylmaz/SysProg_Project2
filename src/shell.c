#include "shell.h"

#include "benchmark.h"
#include "dir_manager.h"
#include "file_ops.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Mini-Shell Core
 * Owner: Member 1 (feature/shell-redirection)
 *
 * TODO Checklist (Section 4.1):
 *  - Interactive prompt loop (handle EOF / "exit", ignore empty/whitespace lines)
 *  - Tokenizer supporting whitespace splitting + single ('...') and double ("...") quotes
 *  - Separate redirection tokens (>, >>, <, 2>, 2>&1, N>) into cmd->redirs in left-to-right order
 *  - Report descriptive syntax errors (unclosed quotes, missing redir target) without crashing
 *  - Dispatch built-ins (preserve shell fds if redirected; myumask runs in parent process)
 *  - Execute external commands with fork() + apply_redirections() + execvp() + waitpid()
 *  - Report command not found / permission denied / open failures via perror()
 */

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

int parse_command_line(const char *line, Command *cmd) {
    if (!line || !cmd) {
        return -1;
    }
    /* TODO(Member 1): Implement quote-aware tokenizer & redirection extraction. */
    (void)line;
    return 0;
}

int execute_command(const Command *cmd) {
    if (!cmd || cmd->argc == 0 || !cmd->argv || !cmd->argv[0]) {
        return 0;
    }

    for (size_t i = 0; kBuiltins[i].name != NULL; ++i) {
        if (strcmp(cmd->argv[0], kBuiltins[i].name) == 0) {
            /* TODO(Member 1): Support redirections on built-ins without mutating shell fds. */
            return kBuiltins[i].handler(cmd->argc, cmd->argv);
        }
    }

    /* TODO(Member 1): fork() -> apply_redirections(&cmd->redirs) -> execvp() -> waitpid(). */
    (void)apply_redirections;
    fprintf(stderr, "minishell: external execution not implemented yet (%s)\n", cmd->argv[0]);
    return 1;
}

int shell_run(void) {
    /* TODO(Member 1): Replace stub with full interactive/stdin command loop. */
    printf("minishell scaffold ready (implement shell_run in src/shell.c)\n");
    return 0;
}
