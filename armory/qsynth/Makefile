ROOT := ..
S7 ?= $(ROOT)/S7
BUILD := $(ROOT)/build/qsynth
RUNNER := $(BUILD)/s7-run

CFLAGS ?= -O2

.PHONY: all check
all: $(RUNNER)

# The Conservatory S7 checkout expects this optional configuration header.
$(BUILD)/mus-config.h:
	mkdir -p $(BUILD)
	touch $@

$(RUNNER): s7-run.c $(S7)/s7.c $(S7)/s7.h $(BUILD)/mus-config.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -I$(S7) -I$(BUILD) \
	    $(LDFLAGS) -o $@ s7-run.c $(S7)/s7.c -lm -ldl $(LDLIBS)

check: $(RUNNER)
	cd $(ROOT) && CC="$(CC)" sh qsynth/check.sh
