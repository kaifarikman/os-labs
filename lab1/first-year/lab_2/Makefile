CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -Iinclude

TARGET = app
SRC = src/main.c src/io.c src/table.c src/sort.c src/cli.c src/search.c
OBJ = $(SRC:.c=.o)

TEST_TABLE_TARGET = test_table
TEST_SORT_TARGET = test_sort
TEST_SEARCH_TARGET = test_search

TEST_TABLE_SRC = tests/test_table.c src/table.c
TEST_SORT_SRC = tests/test_sort.c src/table.c src/sort.c
TEST_SEARCH_SRC = tests/test_search.c src/table.c src/search.c

FILE ?= data/input.txt
.PHONY: all build run clean test

%.o : %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $(TARGET)

$(TEST_TABLE_TARGET): $(TEST_TABLE_SRC)
	$(CC) $(CFLAGS) $(TEST_TABLE_SRC) -o $(TEST_TABLE_TARGET)

$(TEST_SORT_TARGET): $(TEST_SORT_SRC)
	$(CC) $(CFLAGS) $(TEST_SORT_SRC) -o $(TEST_SORT_TARGET)

$(TEST_SEARCH_TARGET): $(TEST_SEARCH_SRC)
	$(CC) $(CFLAGS) $(TEST_SEARCH_SRC) -o $(TEST_SEARCH_TARGET)

build: $(TARGET)

run: $(TARGET)
	./$(TARGET) $(FILE)

clean:
	rm -f src/*.o $(TARGET) $(TEST_TABLE_TARGET) $(TEST_SORT_TARGET) $(TEST_SEARCH_TARGET)

test: $(TEST_TABLE_TARGET) $(TEST_SORT_TARGET) $(TEST_SEARCH_TARGET)
	./$(TEST_TABLE_TARGET)
	./$(TEST_SORT_TARGET)
	./$(TEST_SEARCH_TARGET)