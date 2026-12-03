CXXFLAGS = -std=c++20 -O2 -Wall -Wextra -Wpedantic
LDLIBS = -lzmq -pthread

all: controller worker

controller worker: %: %.cpp ipc.hpp
	$(CXX) $(CXXFLAGS) $< $(LDLIBS) -o $@

test: all
	python3 test.py

clean:
	rm -f controller worker

.PHONY: all test clean
