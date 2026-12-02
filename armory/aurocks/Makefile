# Aurocks: a scannerless GLR parser generator.
# Generated files go below ../build/aurocks; the source tree stays clean.
CC       ?= cc
CFLAGS   ?= -std=c11 -Wall -Wextra -g -O2
CPPFLAGS ?= -Iinclude
LDFLAGS  ?=
LDLIBS   ?=

BUILD_DIR := ../build/aurocks
SRC       := $(sort $(wildcard src/*.c))
OBJ       := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SRC))
BIN       := $(BUILD_DIR)/aurock
PROFILES  := $(wildcard profiles/*.m4)
EXAMPLES  := $(wildcard examples/*.g)
TESTS     := $(BUILD_DIR)/tests

.PHONY: all clean test examples profiles

all: $(BIN)

$(BIN): $(OBJ)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(LDFLAGS) -o $@ $(OBJ) $(LDLIBS)

$(BUILD_DIR)/%.o: src/%.c include/aurocks.h
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

test: $(BIN)
	@sh tests/run.sh

examples: $(BIN)
	@for g in $(EXAMPLES); do \
		echo "== $$g"; \
		$(BIN) -P C -I profiles "$$g" -o "$(BUILD_DIR)/$$(basename $$g .g).c" || exit $$?; \
	done

clean:
	rm -rf $(BUILD_DIR)

-include $(OBJ:.o=.d)
