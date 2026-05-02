CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -O2

SRCS = *.c
TARGET = mylexer
DOT_TARGETS = nfa.dot dfa.dot min.dot

all:
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET) $(DOT_TARGETS) *.png

.PHONY: all clean
