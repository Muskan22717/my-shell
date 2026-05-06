# ─────────────────────────────────────────────
#  Makefile for myshell
#  Usage:
#    make          → build
#    make clean    → remove binaries
#    make run      → build and run
#    make debug    → build with AddressSanitizer
# ─────────────────────────────────────────────

CC      = gcc
CFLAGS  = -Wall -Wextra -Wpedantic -std=c11 -g
TARGET  = myshell

SRCS    = main.c parser.c builtins.c executor.c history.c utils.c
OBJS    = $(SRCS:.c=.o)

# ── Default target ─────────────────────────────
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "✓ Built $(TARGET)"

# ── Compile each .c to .o ──────────────────────
# Any .h change triggers recompile of all objects
%.o: %.c shell.h
	$(CC) $(CFLAGS) -c -o $@ $<

# ── Debug build (AddressSanitizer + UBSan) ──────
debug: CFLAGS += -fsanitize=address,undefined -O1
debug: clean $(TARGET)
	@echo "✓ Debug build (ASAN + UBSan enabled)"

# ── Run ────────────────────────────────────────
run: all
	./$(TARGET)

# ── Clean ──────────────────────────────────────
clean:
	rm -f $(OBJS) $(TARGET)
	@echo "✓ Cleaned"

# ── Show dependency info ────────────────────────
info:
	@echo "Sources : $(SRCS)"
	@echo "Objects : $(OBJS)"
	@echo "Target  : $(TARGET)"

.PHONY: all debug run clean info