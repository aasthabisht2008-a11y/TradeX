# Build with:  make          (Windows: run from an MSYS2 or Git Bash terminal, or use CMake)
#   make test     run all tests        make bench   latency + RAM benchmark        make run   start the server
CC  ?= gcc
CXX ?= g++
CFLAGS   = -O2 -Wall -Wextra -Ic_ds
# third_party/ = cpp-httplib (HTTP server) and nlohmann/json, both single-header and MIT licensed
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Ic_ds -Isrc -isystem third_party -pthread -MMD -MP   # -MMD: rebuild when a header changes
LDLIBS   = -pthread -lsqlite3
EXE =
ifeq ($(OS),Windows_NT)
  LDLIBS += -lws2_32 -lpsapi
  CXXFLAGS += -D_WIN32_WINNT=0x0A00
  EXE = .exe
endif

C_OBJ   := $(patsubst c_ds/%.c,build/c_ds/%.o,$(wildcard c_ds/*.c))
LIB_SRC := $(wildcard src/book/*.cpp src/engine/*.cpp src/auth/*.cpp src/bots/*.cpp src/persistence/*.cpp src/api/*.cpp)
LIB_OBJ := $(patsubst src/%.cpp,build/%.o,$(LIB_SRC))
CORE_OBJ := build/book/OrderBook.o build/engine/TradingEngine.o

all: build/tradex$(EXE)

build/tradex$(EXE): $(C_OBJ) $(LIB_OBJ) build/main.o
	$(CXX) $^ -o $@ $(LDLIBS)

build/c_ds/%.o: c_ds/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/test_%$(EXE): tests/test_%.cpp $(C_OBJ) $(LIB_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

build/bench$(EXE): tests/bench.cpp $(C_OBJ) $(LIB_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

test: build/test_ds$(EXE) build/test_engine$(EXE) build/test_services$(EXE)
	./build/test_ds$(EXE) && ./build/test_engine$(EXE) && ./build/test_services$(EXE)

bench: build/bench$(EXE)
	./build/bench$(EXE)

run: build/tradex$(EXE)
	./build/tradex$(EXE) --web ../frontend --data ./data

clean:
	rm -rf build

.PHONY: all test bench run clean

-include $(LIB_OBJ:.o=.d) build/main.d
