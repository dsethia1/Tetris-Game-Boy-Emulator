# we used ai help to generate the make file. Specifically we used claude on the web server. 
# we did not use claude code. 

#   make
#   make run ROM=path/to/rom.gb
#   make blargg-cpu-instrs
#   make run-cpu-instrs TEST_ROM=tests/blargg/cpu_instrs/source/01-special.gb

CXX := g++

BUILD_DIR := build
SRC_DIR := src
INCLUDE_DIR := include
TEST_DIR := tests

TARGET := $(BUILD_DIR)/gameboy

CPPFLAGS := -I$(INCLUDE_DIR)
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -Werror
DEPFLAGS := -MMD -MP

SDL2_CONFIG ?= sdl2-config
SDL2_PREFIX ?= /opt/homebrew/opt/sdl2

ifneq ($(shell command -v $(SDL2_CONFIG) 2>/dev/null),)
SDL2_CPPFLAGS ?= $(shell $(SDL2_CONFIG) --cflags)
SDL2_LDLIBS ?= $(shell $(SDL2_CONFIG) --libs)
else
SDL2_CPPFLAGS ?= -I$(SDL2_PREFIX)/include/SDL2
SDL2_LDLIBS ?= -L$(SDL2_PREFIX)/lib -lSDL2
endif

WLA ?= wla-gb
WLALINK ?= wlalink
BLARGG_CPU_INSTRS_DIR := $(TEST_DIR)/blargg/cpu_instrs/source
BLARGG_TEST_STEPS ?= 0
TEST_ROM ?= $(BLARGG_CPU_INSTRS_DIR)/01-special.gb

SOURCES := $(wildcard $(SRC_DIR)/*.cpp)
OBJECTS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SOURCES))
DEPS := $(OBJECTS:.o=.d)

CORE_SOURCES := $(filter-out $(SRC_DIR)/main.cpp,$(SOURCES))
CORE_OBJECTS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(CORE_SOURCES))

.PHONY: all clean help run blargg-cpu-instrs run-cpu-instrs run-cpu-instrs-dashboard

all: $(TARGET)

help:
	@printf "Available targets:\n"
	@printf "  make                                      Build the emulator.\n"
	@printf "  make run ROM=path/to/rom.gb              Run the emulator with a ROM.\n"
	@printf "  make blargg-cpu-instrs                    Assemble Blargg CPU instruction ROMs.\n"
	@printf "  make run-cpu-instrs TEST_ROM=...          Run one Blargg CPU instruction ROM.\n"
	@printf "  make run-cpu-instrs-dashboard             Run the Blargg CPU instruction dashboard.\n"
	@printf "  make clean                                Remove build artifacts.\n"

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(SDL2_LDLIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(SDL2_CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $@

run: $(TARGET)
	@if [ -z "$(ROM)" ]; then \
		echo "Specify ROM=path/to/rom.gb"; \
		exit 1; \
	fi
	$(TARGET) "$(ROM)"

# The Blargg CPU instruction tests require the wla-dx toolchain.
blargg-cpu-instrs:
	@command -v $(WLA) >/dev/null 2>&1 || { echo "error: '$(WLA)' not found. Install wla-dx or set WLA=/path/to/wla-gb." >&2; exit 1; }
	@command -v $(WLALINK) >/dev/null 2>&1 || { echo "error: '$(WLALINK)' not found. Install wla-dx or set WLALINK=/path/to/wlalink." >&2; exit 1; }
	@find "$(BLARGG_CPU_INSTRS_DIR)" -maxdepth 1 -name '*.s' -print0 | while IFS= read -r -d '' src; do \
		base="$${src##*/}"; \
		name="$${base%.s}"; \
		echo "assembling $$src -> $(BLARGG_CPU_INSTRS_DIR)/test.o"; \
		( cd "$(BLARGG_CPU_INSTRS_DIR)" && $(WLA) -o test.o "$$base" ); \
		echo "linking $(BLARGG_CPU_INSTRS_DIR)/$$name.gb"; \
		( cd "$(BLARGG_CPU_INSTRS_DIR)" && $(WLALINK) linkfile "$$name.gb" ); \
	done
	@echo "Built Blargg CPU instruction ROMs."

run-cpu-instrs: $(TARGET)
	@if [ -z "$(TEST_ROM)" ]; then \
		echo "Specify TEST_ROM=path/to/test.gb"; \
		exit 1; \
	fi
	@if [ ! -f "$(TEST_ROM)" ]; then \
		echo "error: TEST_ROM '$(TEST_ROM)' does not exist. Run make blargg-cpu-instrs first or specify a valid ROM." >&2; \
		exit 1; \
	fi
	$(TARGET) "$(TEST_ROM)" --steps "$(BLARGG_TEST_STEPS)" --sdl-test-window

run-cpu-instrs-dashboard: $(TARGET)
	$(TARGET) "$(BLARGG_CPU_INSTRS_DIR)" --steps "$(BLARGG_TEST_STEPS)" --sdl-cpu-instrs-dashboard

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPS)
