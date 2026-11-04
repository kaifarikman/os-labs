CC = cc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic
all: lab4 worker
lab4: src/main.c src/shared.h
	$(CC) $(CFLAGS) -pthread src/main.c -o $@
worker: src/worker.c src/shared.h
	$(CC) $(CFLAGS) -pthread src/worker.c -o $@
clean:
	rm -f worker lab4
test: all
	$(MAKE) -C ../lab2 all
	python3 test.py
.PHONY: all clean test
