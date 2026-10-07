CC = cc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic
all: lab2 worker
lab2: src/main.c
	$(CC) $(CFLAGS) $< -o $@
worker: src/worker.c
	$(CC) $(CFLAGS) $< -o $@
clean:
	rm -f lab2 worker
test: all
	python3 test.py
	python3 tests/test_close_failure.py
.PHONY: all clean test
