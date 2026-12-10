CC      ?= gcc
CFLAGS  ?= -std=gnu11 -Wall -Wextra -Wpedantic -O2 -g

SRC_DIR := src
SRC     := $(wildcard $(SRC_DIR)/*.c)
OBJ     := $(SRC:.c=.o)
HEADERS := $(wildcard $(SRC_DIR)/*.h)
BIN     := financas

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

$(SRC_DIR)/%.o: $(SRC_DIR)/%.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(BIN)

clean:
	rm -f $(OBJ) $(BIN) dados/*.tmp

.PHONY: all run clean