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
CFLAGS = -std=c11 -Wall -Wextra -Isrc
MAIN   = src/main.c
SRCS   = $(shell find src -name "*.c")
HDRS   = $(shell find src -name "*.h")
TARGET = inventory

TEST_SRCS   = $(wildcard unit_test/test_*.c)
TEST_TARGETS = $(TEST_SRCS:.c=.bin)
TEST_SUPPORT = unit_test/fail_alloc.c
TEST_WRAP = -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc
TEST_CFLAGS = -g -O0 -DNDEBUG --coverage

all: $(TARGET)
$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) -lm

unit_test/%.bin: unit_test/%.c $(TEST_SUPPORT) $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(TEST_CFLAGS) $< $(TEST_SUPPORT) $(filter-out $(MAIN), $(SRCS)) -o $@ -lm $(TEST_LIBS) $(TEST_WRAP)
unit_test/test_command_internal.bin: unit_test/test_command_internal.c $(TEST_SUPPORT) $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(TEST_CFLAGS) $< $(TEST_SUPPORT) $(filter-out $(MAIN) src/command.c, $(SRCS)) -o $@ -lm $(TEST_LIBS) $(TEST_WRAP)
unit_test/test_linked_list_internal.bin: unit_test/test_linked_list_internal.c $(TEST_SUPPORT) $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(TEST_CFLAGS) $< $(TEST_SUPPORT) $(filter-out $(MAIN) src/data_struct/linked_list.c, $(SRCS)) -o $@ -lm $(TEST_LIBS) $(TEST_WRAP)
test: $(TEST_TARGETS)
	@for test_bin in $(TEST_TARGETS); do ./$$test_bin --verbose -j1 || exit $$?; done
coverage: test
	gcovr -r . --filter 'src/' --exclude-unreachable-branches --txt
	gcovr -r . --filter 'src/' --exclude-unreachable-branches --txt-metric branch
	gcovr -r . --filter 'src/' --exclude-unreachable-branches --html-details unit_test/coverage_unit_test.html --html-title "Inventory Unit Test Coverage"

$(HASH_HEADER):
	gperf -t -N lookup_command $(GPERF_SRC) > $(HASH_HEADER)
gen_hash:
	$(MAKE) -B $(HASH_HEADER)

clean:
	rm -f $(TARGET) $(TEST_TARGETS) run_tests
	rm -f unit_test/*.gcda unit_test/*.gcno
	rm -f unit_test/coverage*

.PHONY: all clean gen_hash test coverage
