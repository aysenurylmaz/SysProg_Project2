CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -D_POSIX_C_SOURCE=200809L -Iinclude
TARGET = minishell

SRCS = src/main.c \
       src/shell.c \
       src/redirection.c \
       src/dir_manager.c \
       src/inode_tracker.c \
       src/file_ops.c \
       src/benchmark.c

OBJS = $(SRCS:.c=.o)

TEST_HELPERS = tests/fd_writer tests/unlink_open_test

.PHONY: all clean test-helpers

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

test-helpers: $(TEST_HELPERS)

tests/fd_writer: tests/fd_writer.c
	$(CC) $(CFLAGS) -o $@ $<

tests/unlink_open_test: tests/unlink_open_test.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET) $(TEST_HELPERS)
