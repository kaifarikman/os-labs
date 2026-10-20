CC = cc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic
all: lab3
lab3: src/main.c src/filter.c src/filter.h
	$(CC) $(CFLAGS) -pthread src/main.c src/filter.c -o $@
clean:
	rm -f lab3
test: all test-thread-failure test-allocation-failure
	python3 tests/test_filter.py
	python3 tests/check_benchmark.py

test-thread-failure:
	@tmp=$$(mktemp); trap 'rm -f "$$tmp"' EXIT HUP INT TERM; \
	$(CC) $(CFLAGS) -pthread tests/test_thread_failure.c src/filter.c -Wl,--wrap=pthread_create -Wl,--wrap=pthread_join -o "$$tmp" && "$$tmp"

test-allocation-failure:
	@tmp=$$(mktemp); trap 'rm -f "$$tmp"' EXIT HUP INT TERM; \
	$(CC) $(CFLAGS) -pthread tests/test_allocation_failure.c src/filter.c -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=aligned_alloc -Wl,--wrap=free -o "$$tmp" && "$$tmp"

.PHONY: all clean test test-thread-failure test-allocation-failure
