ROOT := ..
S7 ?= $(ROOT)/S7
BUILD := $(ROOT)/build/qsynth
RUNNER := $(BUILD)/s7-run

CFLAGS ?= -O2
CXXFLAGS ?= -O2

.PHONY: all check
all: $(RUNNER)

# The Conservatory S7 checkout expects this optional configuration header.
$(BUILD)/mus-config.h:
	mkdir -p $(BUILD)
	touch $@

$(BUILD)/s7.o: $(S7)/s7.c $(S7)/s7.h $(BUILD)/mus-config.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -I$(S7) -I$(BUILD) -c $< -o $@

$(BUILD)/s7-run.o: s7-run.c $(S7)/s7.h | $(BUILD)/mus-config.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -I$(S7) -c $< -o $@

$(BUILD)/native.o: native.cpp ../Armory.hpp $(S7)/s7.h | $(BUILD)/mus-config.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -I$(S7) -c $< -o $@

$(RUNNER): $(BUILD)/s7.o $(BUILD)/s7-run.o $(BUILD)/native.o
	$(CXX) $(LDFLAGS) -o $@ $^ -lm -ldl $(LDLIBS)

check: $(RUNNER)
	cd $(ROOT) && CC="$(CC)" sh qsynth/check.sh
