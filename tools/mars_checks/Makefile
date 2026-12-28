# One application makefile: local entry points delegate to the root graph.
# The root includes this file after defining BUILD_DIR, STATIC_LIB and test helpers.
ifeq ($(abspath $(firstword $(MAKEFILE_LIST))),$(abspath $(lastword $(MAKEFILE_LIST))))
.DEFAULT_GOAL := all
MARS_ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../..)
DEBUG ?= 0

.PHONY: all test run clean help
all:
	+$(MAKE) --no-print-directory -C "$(MARS_ROOT)" DEBUG=$(DEBUG) native-checks

test:
	+$(MAKE) --no-print-directory -j1 -C "$(MARS_ROOT)" DEBUG=$(DEBUG) test_mars_checks

run: all
	"$(MARS_ROOT)/tools/mars_checks/build/$(if $(filter 1,$(DEBUG)),debug,release)/mars_checks" $(ARGS)

clean:
	+$(MAKE) --no-print-directory -C "$(MARS_ROOT)" clean-checks

help:
	@echo "MARS checks: make [DEBUG=1] | make test | make run ARGS='compliance --allow-untracked'"

else

CHECKS_CONFIG := $(notdir $(BUILD_DIR))
CHECKS_BUILD_DIR := tools/mars_checks/build/$(CHECKS_CONFIG)
CHECKS_SRCS := $(sort $(wildcard tools/mars_checks/src/*/*.c))
CHECKS_OBJS := $(patsubst tools/mars_checks/src/%.c,$(CHECKS_BUILD_DIR)/%.o,$(CHECKS_SRCS))
CHECKS_OBJS += $(APP_RESOURCE_OBJ)
CHECKS_SUPPORT_OBJS := $(filter-out $(CHECKS_BUILD_DIR)/app/checks_main.o,$(CHECKS_OBJS))
CHECKS_BIN := $(CHECKS_BUILD_DIR)/mars_checks
CHECKS_TEST_SRCS := $(sort $(wildcard tools/mars_checks/tests/*.c))
CHECKS_TEST_OBJS := $(patsubst tools/mars_checks/tests/%.c,$(CHECKS_BUILD_DIR)/tests/%.o,$(CHECKS_TEST_SRCS))
CHECKS_TEST_BIN := $(CHECKS_BUILD_DIR)/tests/test_mars_checks
CHECKS_TEST_FIXTURE_BIN := $(CHECKS_BUILD_DIR)/tests/fixtures/checks_process_fixture
CHECKS_BENCHMARK_TEST_OBJ := $(CHECKS_BUILD_DIR)/tests/fixtures/checks_benchmarks_measure.o
CHECKS_TEST_SUPPORT_OBJS := $(filter-out $(CHECKS_BUILD_DIR)/benchmarks/benchmarks_measure.o,$(CHECKS_SUPPORT_OBJS)) \
    $(CHECKS_BENCHMARK_TEST_OBJ)
CHECKS_MARSNUM_STATIC_BIN := $(CHECKS_BUILD_DIR)/tests/fixtures/checks_marsnum_static
CHECKS_MARSNUM_SHARED_BIN := $(CHECKS_BUILD_DIR)/tests/fixtures/checks_marsnum_shared
CHECKS_MARSNUM_STATIC_LINK := -Wl,--whole-archive $(MARSNUM_STATIC_LIB) -Wl,--no-whole-archive $(MARSNUM_LDLIBS)
CHECKS_MARSNUM_SHARED_LINK := -L$(abspath $(BUILD_DIR)) -Wl,-rpath,$(abspath $(BUILD_DIR)) -lmarsnum
CHECKS_HEADERS := $(wildcard tools/mars_checks/include/*.h tools/mars_checks/tests/*.h)
CHECKS_HEADERS += $(wildcard tools/mars_checks/internal/*.h)
CHECKS_HEADERS += $(wildcard tools/mars_checks/src/benchmarks/*.h)
CHECKS_BENCHMARK_FLAGS := $(CC) $(CFLAGS)
CHECKS_REFERENCE_BIN := $(CHECKS_BIN)-reference
CHECKS_REFERENCE_DIR := $(CHECKS_BUILD_DIR)/reference
CHECKS_REFERENCE_MEASURE_OBJ := $(CHECKS_REFERENCE_DIR)/benchmarks_measure.o
CHECKS_REFERENCE_OBJ := $(CHECKS_REFERENCE_DIR)/benchmarks_reference.o
CHECKS_REFERENCE_LINK_OBJS := $(filter-out $(CHECKS_BUILD_DIR)/benchmarks/benchmarks_measure.o,$(CHECKS_OBJS)) \
    $(CHECKS_REFERENCE_MEASURE_OBJ) $(CHECKS_REFERENCE_OBJ)

# Publish only a completely linked executable. A unique sibling directory keeps
# the current runner usable during rebuilds, including failed or overlapping links.
define CHECKS_LINK
	@set -eu; \
	checks_link_directory=$$(mktemp -d "$(@D)/.$(@F).link.XXXXXX"); \
	trap 'rm -rf "$$checks_link_directory"' 0; \
	trap 'exit 1' 1 2 3 15; \
	$(CC) $(1) -o "$$checks_link_directory/$(@F)" $(2); \
	mv -f "$$checks_link_directory/$(@F)" "$@"
endef

$(CHECKS_BUILD_DIR)/benchmarks/benchmarks_run.o: CFLAGS += \
    -DMARS_BENCHMARK_BUILD_FLAGS='"$(CHECKS_BENCHMARK_FLAGS)"' \
    -DMARS_BENCHMARK_LIBRARY='"$(STATIC_LIB)"'

$(CHECKS_BUILD_DIR)/%.o: tools/mars_checks/src/%.c $(CHECKS_HEADERS) tools/mars_checks/Makefile Makefile
	@mkdir -p $(dir $@) $(dir $@).deps
	$(CC) $(CFLAGS) $(DEPFLAGS) $(INCLUDES) -Itools/mars_checks/include -c $< -o $@

$(CHECKS_BIN): $(CHECKS_OBJS) $(TEST_DATABASE_OBJS) $(STATIC_LIB)
	@mkdir -p $(dir $@)
	$(call CHECKS_LINK,$(LDFLAGS),$(CHECKS_OBJS) $(TEST_DATABASE_OBJS) $(STATIC_LIB) $(LDLIBS))

# Direct numerical libraries belong only to this explicit benchmark executable.
$(CHECKS_REFERENCE_MEASURE_OBJ): tools/mars_checks/src/benchmarks/benchmarks_measure.c $(CHECKS_HEADERS) tools/mars_checks/Makefile $(STATIC_LIB)
	@mkdir -p $(dir $@) $(dir $@).deps
	$(CC) $(CFLAGS) $(DEPFLAGS) $(INCLUDES) -Itools/mars_checks/include \
	    -DMARS_BENCHMARK_DIRECT_REFERENCES \
	    -DMARS_BENCHMARK_REFERENCE_LIBRARY_SHA256='"$(shell sha256sum $(STATIC_LIB) | cut -d " " -f 1)"' -c $< -o $@

$(CHECKS_REFERENCE_OBJ): tools/mars_checks/bench/benchmarks_reference.c $(CHECKS_HEADERS) tools/mars_checks/Makefile
	@mkdir -p $(dir $@) $(dir $@).deps
	$(CC) $(CFLAGS) $(DEPFLAGS) $(INCLUDES) -Itools/mars_checks/src/benchmarks -c $< -o $@

$(CHECKS_REFERENCE_BIN): $(CHECKS_REFERENCE_LINK_OBJS) $(TEST_DATABASE_OBJS) $(STATIC_LIB) | check-reference-deps
	$(call CHECKS_LINK,$(LDFLAGS),$(CHECKS_REFERENCE_LINK_OBJS) $(TEST_DATABASE_OBJS) $(STATIC_LIB) $(LDLIBS) $(REFERENCE_LDLIBS))

.PHONY: bench-direct-reference-worker
bench-direct-reference-worker: $(CHECKS_REFERENCE_BIN)

$(CHECKS_BUILD_DIR)/tests/%.o: tools/mars_checks/tests/%.c $(CHECKS_HEADERS) $(TEST_SHARED_HEADERS) tools/mars_checks/Makefile Makefile
	@mkdir -p $(dir $@) $(dir $@).deps
	$(CC) $(CFLAGS) $(DEPFLAGS) $(INCLUDES) -Itools/mars_checks/include -Itools/mars_checks/tests \
	    -Itools/mars_checks/internal \
	    -DMARS_CHECKS_ROOT_DIR='"$(CURDIR)"' \
	    -DMARS_CHECKS_PROGRAM_PATH='"$(abspath $(CHECKS_BIN))"' \
	    -DMARS_CHECKS_LIBRARY_PATH='"$(STATIC_LIB)"' \
	    -DMARS_CHECKS_BENCHMARK_PATH='"$(abspath $(BUILD_DIR)/bench/expression/bench_expr_parse)"' \
	    -DMARS_CHECKS_PROCESS_FIXTURE_PATH='"$(abspath $(CHECKS_TEST_FIXTURE_BIN))"' -c $< -o $@

$(CHECKS_BUILD_DIR)/tests/test_checks_marscalc.o: CFLAGS += \
    -DMARS_CHECKS_MARSNUM_STATIC_PATH='"$(abspath $(CHECKS_MARSNUM_STATIC_BIN))"' \
    -DMARS_CHECKS_MARSNUM_SHARED_PATH='"$(abspath $(CHECKS_MARSNUM_SHARED_BIN))"' \
    -DMARS_CHECKS_FULL_SHARED_PATH='"$(abspath $(SHARED_LIB))"'

# Independent clients deliberately omit libmars. Whole-archive also checks
# references in mathematical APIs that the small runtime fixture does not call.
$(CHECKS_MARSNUM_STATIC_BIN): tools/mars_checks/tests/fixtures/checks_marsnum_fixture.c $(MARSNUM_STATIC_LIB) tools/mars_checks/Makefile
	@mkdir -p $(dir $@)
	$(call CHECKS_LINK,$(CFLAGS) $(LDFLAGS) $(INCLUDES),$< $(CHECKS_MARSNUM_STATIC_LINK))

$(CHECKS_MARSNUM_SHARED_BIN): tools/mars_checks/tests/fixtures/checks_marsnum_fixture.c $(MARSNUM_SHARED_LIB) tools/mars_checks/Makefile
	@mkdir -p $(dir $@)
	$(call CHECKS_LINK,$(CFLAGS) $(LDFLAGS) $(INCLUDES),$< $(CHECKS_MARSNUM_SHARED_LINK))

$(CHECKS_TEST_FIXTURE_BIN): tools/mars_checks/tests/fixtures/checks_process_fixture.c tools/mars_checks/Makefile Makefile
	@mkdir -p $(dir $@)
	$(call CHECKS_LINK,$(CFLAGS) $(LDFLAGS),$<)

$(CHECKS_BENCHMARK_TEST_OBJ): tools/mars_checks/src/benchmarks/benchmarks_measure.c $(CHECKS_HEADERS) tools/mars_checks/Makefile Makefile
	@mkdir -p $(dir $@) $(dir $@).deps
	$(CC) $(CFLAGS) $(DEPFLAGS) $(INCLUDES) -Itools/mars_checks/include -Itools/mars_checks/internal \
	    -DMARS_CHECKS_TEST_FIXTURES -c $< -o $@

# Reference regressions consume an already-built optional worker. Keep its archive fingerprint current;
# an absent worker remains optional and adds no numerical reference-library dependency to ordinary tests.
$(CHECKS_TEST_BIN): $(wildcard $(CHECKS_REFERENCE_BIN))

$(CHECKS_TEST_BIN): $(CHECKS_TEST_OBJS) $(CHECKS_TEST_SUPPORT_OBJS) $(TEST_COMMON_HELPER_OBJS) $(STATIC_LIB) $(SHARED_LIB) $(CHECKS_TEST_FIXTURE_BIN) $(CHECKS_MARSNUM_STATIC_BIN) $(CHECKS_MARSNUM_SHARED_BIN)
	@mkdir -p $(dir $@)
	$(call CHECKS_LINK,$(LDFLAGS),$(CHECKS_TEST_OBJS) $(CHECKS_TEST_SUPPORT_OBJS) $(TEST_COMMON_HELPER_OBJS) $(STATIC_LIB) $(LDLIBS))

.PHONY: native-checks clean-checks
native-checks: $(CHECKS_BIN)

clean-checks:
	rm -rf tools/mars_checks/build/release tools/mars_checks/build/debug

# Crucially, neither the archive nor these objects depend on all, release or
# check-public-distribution: that check consumes CHECKS_BIN, which consumes the archive.
-include $(wildcard $(CHECKS_BUILD_DIR)/*/.deps/*.d $(CHECKS_BUILD_DIR)/tests/fixtures/.deps/*.d)

endif
