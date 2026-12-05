#ifndef SHELL_H
#define SHELL_H

#include "redirection.h"

typedef struct {
    char **argv;
    int argc;
    RedirList redirs;
} Command;

void command_init(Command *cmd);
void command_free(Command *cmd);

/*
 * Parses a command line into argv (handling whitespace and single/double quotes)
 * and extracts redirection tokens into cmd->redirs in left-to-right order.
 *
 * Returns:
 *   1  if a valid command was parsed
 *   0  if the line is empty or whitespace-only
 *  -1  on syntax or memory error (error message printed; shell keeps running)
 */
int parse_command_line(const char *line, Command *cmd);

/*
 * Executes a parsed command (built-in or external via fork/execvp/waitpid).
 * Returns 0 on normal completion, or non-zero exit/error status.
 */
int execute_command(const Command *cmd);

/*
 * Runs the main interactive (and non-interactive stdin) shell loop.
 * Returns the shell's exit code.
 */
int shell_run(void);

#endif /* SHELL_H */
