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

GPERF_SRC = src/command_hash/commands.gperf
HASH_HEADER = src/command_hash/command_hash.h

CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -Isrc
SRCS   = src/main.c
HDRS   = src/global.h $(HASH_HEADER)
TARGET = inventory

all: $(TARGET)
$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) -lm

$(HASH_HEADER): $(GPERF_SRC)
	gperf -t -N lookup_command $(GPERF_SRC) > $(HASH_HEADER)
gen_hash:
	$(MAKE) -B $(HASH_HEADER)

clean:
	rm -f $(TARGET)

.PHONY: all clean gen_hash
