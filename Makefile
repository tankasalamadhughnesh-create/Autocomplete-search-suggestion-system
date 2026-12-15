CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude
BUILD    := build

LIB_SRC  := src/TextUtils.cpp src/Graph.cpp src/Predictor.cpp
LIB_OBJ  := $(LIB_SRC:src/%.cpp=$(BUILD)/%.o)

all: $(BUILD)/autocomplete

$(BUILD)/autocomplete: $(LIB_OBJ) $(BUILD)/main.o
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD)/test_basic: $(LIB_OBJ) $(BUILD)/test_basic.o
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD)/%.o: src/%.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/test_basic.o: tests/test_basic.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

test: $(BUILD)/test_basic
	./$(BUILD)/test_basic

run: all
	./$(BUILD)/autocomplete

clean:
	rm -rf $(BUILD)

.PHONY: all test run clean
