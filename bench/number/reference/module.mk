# Optional archived numerical oracle. No production target includes this build.
CC ?= cc
AR ?= ar
OBJCOPY ?= objcopy
NM ?= nm
BUILD_DIR ?= build/bench/number/reference
CFLAGS ?= -O2 -g -fPIC -std=gnu17 -Wall -Wextra -Werror
REFERENCE_ROOT := bench/number/reference
CPPFLAGS += -I$(REFERENCE_ROOT)/include -I$(REFERENCE_ROOT)/internal -I$(REFERENCE_ROOT) -Isrc -Isrc/internal -Iinclude
SOURCES := $(sort $(wildcard $(REFERENCE_ROOT)/src/*.c))
HEADERS := $(wildcard $(REFERENCE_ROOT)/include/*.h $(REFERENCE_ROOT)/internal/*.h $(REFERENCE_ROOT)/src/*.h)
RAW_OBJECTS := $(patsubst $(REFERENCE_ROOT)/src/%.c,$(BUILD_DIR)/raw/%.o,$(SOURCES))
OBJECTS := $(patsubst $(BUILD_DIR)/raw/%,$(BUILD_DIR)/namespaced/%,$(RAW_OBJECTS))
LIBRARY := $(BUILD_DIR)/liblegacy_number.a

.DEFAULT_GOAL := $(LIBRARY)

$(BUILD_DIR)/raw/%.o: $(REFERENCE_ROOT)/src/%.c $(HEADERS) $(REFERENCE_ROOT)/module.mk
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/symbols.map: $(RAW_OBJECTS) $(REFERENCE_ROOT)/module.mk
	@mkdir -p $(@D)
	$(NM) -g --defined-only --format=posix $(RAW_OBJECTS) | awk '$$1 ~ /^(num_|numi_|number_|NUM_)/ {prefix = $$1 ~ /^NUM_/ ? "LEGACY_" : "legacy_"; print $$1 " " prefix $$1}' | sort -u > $@.tmp
	printf '%s\n' 'fmt_arg_number fmt_arg_legacy_number' 'fmt_scan_adapter_number fmt_scan_adapter_legacy_number' 'fmt_mask_rational legacy_fmt_mask_rational' 'fmt_precision_set_bits legacy_fmt_precision_set_bits' >> $@.tmp
	mv $@.tmp $@

$(BUILD_DIR)/namespaced/%.o: $(BUILD_DIR)/raw/%.o $(BUILD_DIR)/symbols.map
	@mkdir -p $(@D)
	$(OBJCOPY) --redefine-syms=$(BUILD_DIR)/symbols.map $< $@

$(BUILD_DIR)/format_bridge.o: $(REFERENCE_ROOT)/format_bridge.c $(REFERENCE_ROOT)/internal/format_bridge.h $(REFERENCE_ROOT)/module.mk
	@mkdir -p $(@D)
	$(CC) -Iinclude -I$(REFERENCE_ROOT)/internal $(CFLAGS) -c $< -o $@

$(LIBRARY): $(OBJECTS) $(BUILD_DIR)/format_bridge.o
	$(RM) $@
	$(AR) rcs $@ $^

.PHONY: all
all: $(LIBRARY)
