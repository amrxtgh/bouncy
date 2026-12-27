CXX        ?= g++
CC         ?= gcc
CORE_FLAGS ?= -std=c++23 -Wall -Wextra -O2 -g -I.
SIM_FLAGS  := $(CORE_FLAGS) -Iglad-build/include $(shell pkg-config --cflags sdl3)
C_FLAGS    ?= -std=c11 -Wall -Wextra -O2 -g -Iglad-build/include
LDLIBS     := -lGL -ldl $(shell pkg-config --libs sdl3)

BUILD    := build
# sim/ files used by the rotation lab. The physics program is a unity build from main.cpp.
LAB_OBJ  := $(addprefix $(BUILD)/,input.o renderer.o scene.o window.o)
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

$(BUILD)/bouncy: $(BUILD)/main.o $(BUILD)/glad.o
	$(CXX) $(SIM_FLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/lab_main.o: lab_main.cpp | $(BUILD)
	$(CXX) $(SIM_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/rotation_lab: $(BUILD)/lab_main.o $(LAB_OBJ) $(BUILD)/glad.o
	$(CXX) $(SIM_FLAGS) $^ -o $@ $(LDLIBS)

tests: $(TEST_BIN)

$(BUILD)/test_%: tests/test_%.cpp $(wildcard core/*.h core/*/*.h) | $(BUILD)
	$(CXX) $(CORE_FLAGS) $< -o $@

test: tests
	@for t in $(TEST_BIN); do echo "== $$t"; $$t || exit 1; done

run: all
	./$(BUILD)/bouncy

lab: $(BUILD)/rotation_lab
	./$(BUILD)/rotation_lab

clean:
	rm -rf $(BUILD)

.PHONY: all tests test run lab clean
-include $(wildcard $(BUILD)/*.d)
