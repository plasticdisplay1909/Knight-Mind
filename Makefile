# Knight Mind - top-level Makefile
# OWNER: Chief Architect.
#
# Targets:
#   make            release build  -> build/release/knightmind
#   make debug      -O0 -g3, assertions on
#   make asan       AddressSanitizer + UBSan build
#   make test       build and run tests/test_*.c
#   make perft      run perft regression (needs test build)
#   make bench      fixed-depth benchmark
#   make format     clang-format all sources
#   make deps-check enforce module layering
#   make clean

CC      ?= gcc
TARGET  := knightmind

SRC_DIR   := src
INC_DIR   := include
TEST_DIR  := tests
BENCH_DIR := benchmarks
BUILD     := build

WARN   := -std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wstrict-prototypes
CFLAGS_COMMON := $(WARN) -I$(INC_DIR) -MMD -MP

# ---- Configurations -------------------------------------------------
CFG ?= release

ifeq ($(CFG),release)
  CFLAGS  := $(CFLAGS_COMMON) -O3 -DNDEBUG -march=native -fno-plt
  LDFLAGS := -lm -lpthread
endif
ifeq ($(CFG),debug)
  CFLAGS  := $(CFLAGS_COMMON) -O0 -g3 -DKM_DEBUG
  LDFLAGS := -lm -lpthread
endif
ifeq ($(CFG),asan)
  CFLAGS  := $(CFLAGS_COMMON) -O1 -g3 -DKM_DEBUG -fsanitize=address,undefined -fno-omit-frame-pointer
  LDFLAGS := -lm -lpthread -fsanitize=address,undefined
endif
ifeq ($(CFG),profile)
  CFLAGS  := $(CFLAGS_COMMON) -O2 -g -pg -DNDEBUG
  LDFLAGS := -lm -lpthread -pg
endif

# Optional: make WERROR=1
ifeq ($(WERROR),1)
  CFLAGS += -Werror
endif

OUT := $(BUILD)/$(CFG)

# ---- Sources --------------------------------------------------------
# Every .c under src/ except main.c forms the engine library objects.
LIB_SRCS  := $(filter-out $(SRC_DIR)/main.c,$(shell find $(SRC_DIR) -name '*.c'))
LIB_OBJS  := $(patsubst %.c,$(OUT)/%.o,$(LIB_SRCS))
MAIN_OBJ  := $(OUT)/$(SRC_DIR)/main.o

TEST_SRCS := $(shell find $(TEST_DIR)/unit $(TEST_DIR)/integration $(TEST_DIR)/perft -name "test_*.c" -not -path "*/unity/*" 2>/dev/null)
TEST_BINS := $(patsubst $(TEST_DIR)/%.c,$(OUT)/$(TEST_DIR)/%,$(TEST_SRCS))
UNITY_DIR := $(TEST_DIR)/unit/unity
UNITY_SRC := $(wildcard $(UNITY_DIR)/*.c)
UNITY_OBJ := $(patsubst %.c,$(OUT)/%.o,$(UNITY_SRC))

BENCH_SRCS := $(wildcard $(BENCH_DIR)/*.c)
BENCH_BINS := $(patsubst $(BENCH_DIR)/%.c,$(OUT)/$(BENCH_DIR)/%,$(BENCH_SRCS))

# ---- Rules ----------------------------------------------------------
.PHONY: all release debug asan profile test perft bench format deps-check clean

all: $(OUT)/$(TARGET)

release:
	@$(MAKE) --no-print-directory CFG=release all
debug:
	@$(MAKE) --no-print-directory CFG=debug all
asan:
	@$(MAKE) --no-print-directory CFG=asan all
profile:
	@$(MAKE) --no-print-directory CFG=profile all

$(OUT)/$(TARGET): $(LIB_OBJS) $(MAIN_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $^ -o $@ $(LDFLAGS)
	@echo "Built $@"

$(OUT)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(UNITY_DIR) -c $< -o $@

# ---- Tests ----------------------------------------------------------
# Each tests/{unit,integration,perft}/test_<name>.c is a standalone executable linked with the library objects.
$(OUT)/$(TEST_DIR)/%: $(TEST_DIR)/%.c $(LIB_OBJS) $(UNITY_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(UNITY_DIR) $< $(LIB_OBJS) $(UNITY_OBJ) -o $@ $(LDFLAGS)

test:
	@$(MAKE) --no-print-directory CFG=$(CFG) run-tests

run-tests: $(TEST_BINS)
	@fail=0; for t in $(TEST_BINS); do \
	  echo "== $$t"; $$t || fail=1; \
	done; \
	if [ $$fail -ne 0 ]; then echo "TESTS FAILED"; exit 1; else echo "ALL TESTS PASSED"; fi

perft:
	@$(MAKE) --no-print-directory CFG=$(CFG) $(OUT)/$(TEST_DIR)/perft/test_perft
	$(OUT)/$(TEST_DIR)/perft/test_perft

# ---- Benchmarks -----------------------------------------------------
$(OUT)/$(BENCH_DIR)/%: $(BENCH_DIR)/%.c $(LIB_OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(LIB_OBJS) -o $@ $(LDFLAGS)

bench:
	@$(MAKE) --no-print-directory CFG=release run-bench

run-bench: $(BENCH_BINS)
	@for b in $(BENCH_BINS); do echo "== $$b"; $$b; done

# ---- Tooling --------------------------------------------------------
format:
	find $(SRC_DIR) $(INC_DIR) $(TEST_DIR) $(BENCH_DIR) \
	  \( -name '*.c' -o -name '*.h' \) -not -path '*/unity/*' | xargs clang-format -i

deps-check:
	@sh scripts/check_deps.sh

clean:
	rm -rf $(BUILD)

# Auto-generated header dependencies
-include $(LIB_OBJS:.o=.d) $(MAIN_OBJ:.o=.d) $(UNITY_OBJ:.o=.d)

CPPFLAGS += -Iinclude