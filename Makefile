# tarsau — Makefile

CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=c99
TARGET  = tarsau
SRCDIR  = src
SOURCES = $(wildcard $(SRCDIR)/*.c)
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

$(SRCDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

test: $(TARGET)
	@cd test && ./test.sh

clean:
	rm -f $(OBJECTS) $(TARGET)
	rm -rf test/workspace

debug: CFLAGS += -g -DDEBUG
debug: clean all
