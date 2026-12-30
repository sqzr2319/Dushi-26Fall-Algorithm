CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter
INCLUDES = -Isrc
BIN = bin

MATRIX_SRC = src/matrix/main_bench.cpp src/matrix/matrix.cpp
CP_SRC = src/closestpair/main_closestpair.cpp src/closestpair/closestpair.cpp

.PHONY: all matrix cp selftest clean dirs

all: matrix cp

dirs:
	@mkdir -p $(BIN)

matrix: dirs
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(MATRIX_SRC) -o $(BIN)/matrix_bench.exe

cp: dirs
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(CP_SRC) -o $(BIN)/closestpair.exe

selftest: matrix cp
	$(BIN)/matrix_bench.exe --selftest
	$(BIN)/closestpair.exe --gen 2000 --algo dc,brute --verify

clean:
	@rm -f $(BIN)/matrix_bench.exe $(BIN)/closestpair.exe $(BIN)/cp_selftest.exe
