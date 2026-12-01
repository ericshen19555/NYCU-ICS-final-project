# Makefile for the Final Project. Keep it in your project folder.
#
# 1. After SRCS, list every .c file of your program; after HDRS, every .h file.
#    Do not list checker.c: it is the test checker, not part of your program.
# 2. Build by running this command in your project folder:
#        make             (macOS / Linux)
#        mingw32-make     (Windows)
#    It creates the program "inventory" (inventory.exe on Windows).
#
# Do not change CC, CFLAGS or the command line below: the TA team builds
# every project on Linux with exactly this command.
# The command line under "inventory:" must start with a TAB, not with spaces.

TEST_LIBS = -lcriterion

GPERF_SRC = src/command_hash/commands.gperf
HASH_HEADER = src/command_hash/command_hash.h

CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -Isrc -D_GNU_SOURCE
MAIN   = src/main.c
SRCS   = $(shell find src -name "*.c")
HDRS   = $(shell find src -name "*.h")
TARGET = inventory

TEST_SRCS   = $(wildcard unit_test/test_*.c)
TEST_TARGET = run_tests

all: $(TARGET)
$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) -lm

$(TEST_TARGET): $(TEST_SRCS) $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(TEST_SRCS) $(filter-out $(MAIN), $(SRCS)) -o $(TEST_TARGET) -lm $(TEST_LIBS)
test: $(TEST_TARGET)
	./$(TEST_TARGET) --verbose

$(HASH_HEADER): $(GPERF_SRC)
	gperf -t -N lookup_command $(GPERF_SRC) > $(HASH_HEADER)
gen_hash:
	$(MAKE) -B $(HASH_HEADER)

clean:
	rm -f $(TARGET) $(TEST_TARGET)

.PHONY: all clean gen_hash test
