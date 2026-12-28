# Builds are made to be quick: no optimization, all cores, and ccache and a fast linker if
# they are installed. The programs still use only a small part of each frame.
# "make RELEASE=1 ..." builds with -O2 instead, into build/release.
ifdef RELEASE
OPT   := -O2
BUILD := build/release
else
OPT   := -O0
BUILD := build
endif

# An explicit -j wins, and "clean" must finish before anything else starts.
ifeq ($(filter clean,$(MAKECMDGOALS))$(filter -j%,$(MAKEFLAGS)),)
MAKEFLAGS += -j$(shell nproc)
endif

CXX    ?= g++
CC     ?= gcc
CCACHE := $(shell command -v ccache)
LINKER := $(shell for l in mold lld gold; do command -v ld.$$l >/dev/null && echo $$l && break; done)
# The code needs nothing newer than C++11, and newer standards make <math.h> much bigger.
CORE_FLAGS ?= -std=c++11 -Wall -Wextra $(OPT) -g -I.
SIM_FLAGS  := $(CORE_FLAGS) -Iglad-build/include $(shell pkg-config --cflags sdl3)
# glad only looks up functions once, so there is nothing to optimize.
C_FLAGS    ?= -std=c11 -Wall -Wextra -O0 -Iglad-build/include
LDFLAGS    += $(if $(LINKER),-fuse-ld=$(LINKER))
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
DEMO  := build/demo.vrm

# The programs are unity builds: one translation unit each, plus glad and, for the
# character, the Assimp importer.
PROGRAM_OBJ := $(patsubst %,$(BUILD)/%.o,main lab_main sandbox_main character_main)
TEST_SRC := $(wildcard tests/test_*.cpp)
ifneq ($(HAVE_ASSIMP),yes)
TEST_SRC := $(filter-out tests/test_character.cpp,$(TEST_SRC))
endif
TEST_OBJ := $(patsubst tests/%.cpp,$(BUILD)/%.o,$(TEST_SRC))
TEST_BIN := $(TEST_OBJ:.o=)

all: $(BUILD)/bouncy

$(BUILD):
	mkdir -p $(BUILD)

# The compiler writes down which headers each object used (-MMD), so a change rebuilds only
# what needs it. A change to the Makefile rebuilds everything, because the flags are in it.
$(PROGRAM_OBJ): $(BUILD)/%.o: %.cpp Makefile | $(BUILD)
	$(CCACHE) $(CXX) $(SIM_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/import.o: core/assets/import.cpp Makefile | $(BUILD)
	$(CCACHE) $(CXX) $(CORE_FLAGS) $(ASSIMP_CFLAGS) -MMD -MP -c $< -o $@

$(TEST_OBJ): $(BUILD)/%.o: tests/%.cpp Makefile | $(BUILD)
	$(CCACHE) $(CXX) $(CORE_FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/glad.o: glad-build/src/gl.c Makefile | $(BUILD)
	$(CCACHE) $(CC) $(C_FLAGS) -c $< -o $@

$(BUILD)/bouncy: $(BUILD)/main.o $(BUILD)/glad.o
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/rotation_lab: $(BUILD)/lab_main.o $(BUILD)/glad.o
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/particle_sandbox: $(BUILD)/sandbox_main.o $(BUILD)/glad.o
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/character: $(BUILD)/character_main.o $(BUILD)/import.o $(BUILD)/glad.o
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS) $(ASSIMP_LIBS)

$(BUILD)/test_character: $(BUILD)/import.o | $(DEMO)
$(BUILD)/test_character: TEST_LIBS := $(ASSIMP_LIBS)
$(TEST_BIN): %: %.o
	$(CXX) $(LDFLAGS) $^ -o $@ $(TEST_LIBS)

# Checked first, so nothing is compiled or downloaded in vain.
$(BUILD)/character_main.o $(BUILD)/import.o $(LONG_HAIR) $(SEED_SAN): | need_assimp

need_assimp:
ifneq ($(HAVE_ASSIMP),yes)
	@echo "This needs Assimp, which pkg-config cannot find. On Arch: sudo pacman -S assimp"
	@exit 1
endif

# Moved into place only after the check, so a broken download is never used.
$(LONG_HAIR) $(SEED_SAN):
	mkdir -p $(@D)
	curl -fL --progress-bar -o $@.part "$(URL)"
	echo "$(SHA)  $@.part" | sha256sum --check --quiet
	mv $@.part $@

# A small character for the tests, and for trying things without a download.
build/make_demo_model: tools/make_demo_model.cpp $(wildcard core/math/*.h core/utils/*.h)
	mkdir -p build
	$(CXX) $(CORE_FLAGS) $(LDFLAGS) $< -o $@

$(DEMO): build/make_demo_model
	./$< $@

tests: $(TEST_BIN)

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
character: $(BUILD)/character $(filter $(LONG_HAIR) $(SEED_SAN) $(DEMO),$(MODEL))
	./$(BUILD)/character "$(MODEL)"

clean:
	rm -rf build

.PHONY: all tests test run lab sandbox character need_assimp clean
-include $(wildcard $(BUILD)/*.d)
