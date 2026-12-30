CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
BIN = bin/sort_bench.exe
SOURCES = src/main.cpp src/sort_algorithms.cpp

.PHONY: all selftest clean

all: $(BIN)

$(BIN): $(SOURCES) src/sort_algorithms.hpp
	mkdir -p bin
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(BIN)

selftest: $(BIN)
	$(BIN) --selftest

clean:
	rm -f $(BIN)
