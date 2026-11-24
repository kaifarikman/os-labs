CC = cc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic
LDFLAGS =
all: libimpl1.so libimpl2.so program1 program2
libimpl%.so: src/impl%.c src/api.h
	$(CC) $(CFLAGS) -fPIC -shared $< -Wl,-soname,$@ $(LDFLAGS) -lm -o $@
program1: src/program1.c src/cli.c src/cli.h src/api.h libimpl1.so
	$(CC) $(CFLAGS) src/program1.c src/cli.c -L. -limpl1 -Wl,-rpath,'$$ORIGIN' $(LDFLAGS) -o $@
program2: src/program2.c src/cli.c src/cli.h
	$(CC) $(CFLAGS) src/program2.c src/cli.c $(LDFLAGS) -ldl -o $@
test: all
	python3 tests/test_lab5.py
clean:
	rm -f program1 program2 libimpl1.so libimpl2.so
.PHONY: all test clean
