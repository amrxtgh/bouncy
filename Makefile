CXX        ?= g++
CC         ?= gcc
CORE_FLAGS ?= -std=c++23 -Wall -Wextra -O2 -g -I.
SIM_FLAGS  := $(CORE_FLAGS) -Iglad-build/include $(shell pkg-config --cflags sdl3)
C_FLAGS    ?= -std=c11 -Wall -Wextra -O2 -g -Iglad-build/include
LDLIBS     := -lGL -ldl $(shell pkg-config --libs sdl3)

# Only the character program and its test need Assimp. Everything else builds without it.
HAVE_ASSIMP   := $(shell pkg-config --exists assimp && echo yes)
ASSIMP_CFLAGS := $(shell pkg-config --cflags assimp 2>/dev/null)
ASSIMP_LIBS   := $(shell pkg-config --libs assimp 2>/dev/null)

# Free models, downloaded once and kept. Both are under the VRM Public License 1.0
# (https://vrm.dev/licenses/1.0/). Seed-san must be credited to VirtualCast, Inc.
SAMPLES_URL := https://raw.githubusercontent.com/vrm-c/vrm-specification/bc5963677d82c2b809629190c08e9e3f29abb4ba/samples
LONG_HAIR   := models/long-hair.vrm
SEED_SAN    := models/seed-san.vrm
$(LONG_HAIR): URL := $(SAMPLES_URL)/VRM1_Constraint_Twist_Sample/vrm/VRM1_Constraint_Twist_Sample.vrm
$(LONG_HAIR): SHA := 12c2b97e95e700783a6a550dc0eee2d7880aeedccef9ae67bc4c5a2f0f2631a2
$(SEED_SAN):  URL := $(SAMPLES_URL)/Seed-san/vrm/Seed-san.vrm
$(SEED_SAN):  SHA := 624d0d554bc205bbdc33e22a68a2c3c20edebb3e573011ead8878a65e5329b23

# The model that "make character" opens.
MODEL ?= $(LONG_HAIR)

BUILD    := build
# The programs are unity builds: one translation unit each, plus glad.
TEST_SRC := $(wildcard tests/test_*.cpp)
ifneq ($(HAVE_ASSIMP),yes)
TEST_SRC := $(filter-out tests/test_character.cpp,$(TEST_SRC))
endif
TEST_BIN := $(patsubst tests/%.cpp,$(BUILD)/%,$(TEST_SRC))

all: $(BUILD)/bouncy

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/glad.o: glad-build/src/gl.c | $(BUILD)
	$(CC) $(C_FLAGS) -c $< -o $@

$(BUILD)/main.o: main.cpp | $(BUILD)
	$(CXX) $(SIM_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/bouncy: $(BUILD)/main.o $(BUILD)/glad.o
	$(CXX) $(SIM_FLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/lab_main.o: lab_main.cpp | $(BUILD)
	$(CXX) $(SIM_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/rotation_lab: $(BUILD)/lab_main.o $(BUILD)/glad.o
	$(CXX) $(SIM_FLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/sandbox_main.o: sandbox_main.cpp | $(BUILD)
	$(CXX) $(SIM_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/particle_sandbox: $(BUILD)/sandbox_main.o $(BUILD)/glad.o
	$(CXX) $(SIM_FLAGS) $^ -o $@ $(LDLIBS)

need_assimp:
ifneq ($(HAVE_ASSIMP),yes)
	@echo "This needs Assimp, which pkg-config cannot find. On Arch: sudo pacman -S assimp"
	@exit 1
endif

$(BUILD)/character_main.o: character_main.cpp | $(BUILD) need_assimp
	$(CXX) $(SIM_FLAGS) $(ASSIMP_CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/character: $(BUILD)/character_main.o $(BUILD)/glad.o
	$(CXX) $(SIM_FLAGS) $^ -o $@ $(LDLIBS) $(ASSIMP_LIBS)

# Moved into place only after the check, so a broken download is never used.
$(LONG_HAIR) $(SEED_SAN):
	mkdir -p $(@D)
	curl -fL --progress-bar -o $@.part "$(URL)"
	echo "$(SHA)  $@.part" | sha256sum --check --quiet
	mv $@.part $@

# A small character for the tests, and for trying things without a download.
$(BUILD)/make_demo_model: tools/make_demo_model.cpp $(wildcard core/math/*.h core/utils/*.h) | $(BUILD)
	$(CXX) $(CORE_FLAGS) $< -o $@

$(BUILD)/demo.vrm: $(BUILD)/make_demo_model
	./$< $@

tests: $(TEST_BIN)

$(BUILD)/test_%: tests/test_%.cpp $(wildcard core/*/*.h sim/*/*.h sim/*/*.cpp) | $(BUILD)
	$(CXX) $(CORE_FLAGS) $(TEST_CFLAGS) $< -o $@ $(TEST_LIBS)

$(BUILD)/test_character: TEST_CFLAGS := $(ASSIMP_CFLAGS)
$(BUILD)/test_character: TEST_LIBS := $(ASSIMP_LIBS)
$(BUILD)/test_character: | need_assimp $(BUILD)/demo.vrm

test: tests
	@for t in $(TEST_BIN); do echo "== $$t"; $$t || exit 1; done
ifneq ($(HAVE_ASSIMP),yes)
	@echo "test_character was skipped: it needs Assimp"
endif

run: all
	./$(BUILD)/bouncy

lab: $(BUILD)/rotation_lab
	./$(BUILD)/rotation_lab

sandbox: $(BUILD)/particle_sandbox
	./$(BUILD)/particle_sandbox

# Only these models can be made; any other must exist already.
character: $(BUILD)/character $(filter $(LONG_HAIR) $(SEED_SAN) $(BUILD)/demo.vrm,$(MODEL))
	./$(BUILD)/character "$(MODEL)"

clean:
	rm -rf $(BUILD)

.PHONY: all tests test run lab sandbox character need_assimp clean
-include $(wildcard $(BUILD)/*.d)
