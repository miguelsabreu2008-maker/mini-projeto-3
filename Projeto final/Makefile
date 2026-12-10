CC      ?= gcc
CFLAGS  ?= -std=gnu11 -Wall -Wextra -Wpedantic -O2 -g

SRC     := $(wildcard *.c)
OBJ     := $(SRC:.c=.o)
HEADERS := $(wildcard *.h)
BIN     := financas

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(BIN)

clean:
	rm -f $(OBJ) $(BIN) dados/*.tmp

.PHONY: all run clean