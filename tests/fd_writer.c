#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/*
 * Helper program for testing stdout/stderr and custom fd (3>, 9>) redirections.
 * Owner: Member 1 (feature/shell-redirection)
 *
 * TODO(Member 1):
 *   - Usage: ./tests/fd_writer [fd_num]
 *   - Write distinct lines to stdout (fd 1) and stderr (fd 2) for E1 / Scenario 4
 *   - If fd_num is provided (e.g., 3 or 9), write a message to fd_num using write() for Scenario 5
 */
int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    const char *msg = "fd_writer scaffold (implement in tests/fd_writer.c)\n";
    if (write(STDOUT_FILENO, msg, strlen(msg)) < 0) {
        perror("write");
        return 1;
    }
    return 0;
}
