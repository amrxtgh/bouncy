CXX        ?= g++
CC         ?= gcc
CORE_FLAGS ?= -std=c++23 -Wall -Wextra -O2 -g -I.
SIM_FLAGS  := $(CORE_FLAGS) -Iglad-build/include $(shell pkg-config --cflags sdl3)
C_FLAGS    ?= -std=c11 -Wall -Wextra -O2 -g -Iglad-build/include
LDLIBS     := -lGL -ldl $(shell pkg-config --libs sdl3)

BUILD    := build
SIM_SRC  := $(wildcard sim/*.cpp)
SIM_OBJ  := $(patsubst sim/%.cpp,$(BUILD)/%.o,$(SIM_SRC))
TEST_SRC := $(wildcard tests/test_*.cpp)
TEST_BIN := $(patsubst tests/%.cpp,$(BUILD)/%,$(TEST_SRC))

all: $(BUILD)/bouncy

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/glad.o: glad-build/src/gl.c | $(BUILD)
	$(CC) $(C_FLAGS) -c $< -o $@

$(BUILD)/%.o: sim/%.cpp | $(BUILD)
	$(CXX) $(SIM_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/main.o: main.cpp | $(BUILD)
	$(CXX) $(SIM_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/bouncy: $(BUILD)/main.o $(SIM_OBJ) $(BUILD)/glad.o
	$(CXX) $(SIM_FLAGS) $^ -o $@ $(LDLIBS)

tests: $(TEST_BIN)

$(BUILD)/test_%: tests/test_%.cpp core/math/*.h | $(BUILD)
	$(CXX) $(CORE_FLAGS) $< -o $@

test: tests
	@for t in $(TEST_BIN); do echo "== $$t"; $$t || exit 1; done

run: all
	./$(BUILD)/bouncy

clean:
	rm -rf $(BUILD)

.PHONY: all tests test run clean
-include $(wildcard $(BUILD)/*.d)
