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
HEADERS = $(wildcard include/*.h)

TEST_HELPERS = tests/fd_writer tests/unlink_open_test
BENCHMARK_TOOL = tests/testdata/mycat_bench

.PHONY: all clean test-helpers benchmark-tool test test-benchmark

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

src/%.o: src/%.c $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

test-helpers: $(TEST_HELPERS)

tests/fd_writer: tests/fd_writer.c
	$(CC) $(CFLAGS) -o $@ $<

tests/unlink_open_test: tests/unlink_open_test.c
	$(CC) $(CFLAGS) -o $@ $<

benchmark-tool: $(BENCHMARK_TOOL)

$(BENCHMARK_TOOL): src/benchmark.c include/benchmark.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DBENCHMARK_STANDALONE $(LDFLAGS) -o $@ $< $(LDLIBS)

test: all test-helpers
	bash tests/test_suite.sh

test-benchmark: benchmark-tool
	bash tests/test_suite.sh --benchmark-only

clean:
	rm -f $(OBJS) $(TARGET) $(TEST_HELPERS) $(BENCHMARK_TOOL)
