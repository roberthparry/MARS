# Native verification and optional reference benchmarks, using the main build's arithmetic archive.
CC ?= cc
CFLAGS ?= -O3 -g -fPIC -std=gnu17 -Wall -Wextra -Werror
TEST_RUNNER ?=
MARS_CPPFLAGS := -Iinclude -Itests/include
CPPFLAGS += $(MARS_CPPFLAGS) -Isrc/internal -Isrc/number/internal -Isrc/number/numz/internal -Isrc/number/numq/internal \
    -Isrc/number/numf/internal -Isrc/number/numc/internal \
    -Ibench/number/reference/include -Ibench/number/reference/internal
MARS_LIBRARY ?= build/release/libmars.a
PFQ_FIXTURE_SQL_CPPFLAGS = $(shell pkg-config --cflags sqlcipher)
PFQ_FIXTURE_SQL_LIBS = $(shell pkg-config --libs sqlcipher)
MARS_TEXT_LIBS = -lunistring -lm -lz -pthread $(PFQ_FIXTURE_SQL_LIBS) -lzstd -lsodium -lcurl
MARS_FORMAT_LIBS = $(MARS_TEXT_LIBS)
NUMBER_REFERENCE_LIBRARY ?= build/bench/number/reference/liblegacy_number.a
MARS_REFERENCE_LIBS = -Wl,--start-group $(NUMBER_REFERENCE_LIBRARY) $(MARS_LIBRARY) -Wl,--end-group $(MARS_TEXT_LIBS) -lmpfr -lmpc -lgmp
TEST_CPPFLAGS = $(CPPFLAGS) -Itests/number/native/numz/include -Itests/number/native/include
BENCH_CPPFLAGS = $(CPPFLAGS) -Ibench/number/native/include -Ibench/number/native/number/include \
    -Ibench/number/native/numz/include -Itests/number/native/include \
    -Ibench/number/reference/include -Ibench/number/reference/internal
MARS_TEST_CORE_NAMES := runtime text diagnostics
MARS_TEST_CORE_OBJECTS = $(addprefix $(BUILD_DIR)/mars_test_,$(addsuffix .o,$(MARS_TEST_CORE_NAMES)))
TARGET_MACHINE := $(shell $(CC) -dumpmachine)
X86_TARGET := $(if $(findstring linux,$(TARGET_MACHINE)),$(filter x86_64-%,$(TARGET_MACHINE)))
BACKEND ?= $(if $(X86_TARGET),x86_64,c)
BUILD_DIR ?= build/number-native/$(notdir $(firstword $(CC)))/$(TARGET_MACHINE)/$(BACKEND)
LIBRARY := $(abspath $(BUILD_DIR)/library/libnumber.a)
NATIVE_BUILD_RULES := tests/number/native/Makefile bench/number/native/Makefile packaging/number.mk
NUMZ_NATIVE_CPPFLAGS := $(if $(filter x86_64,$(BACKEND)),\
    -DMARS_NUMZ_SHIFT_VALUE_NATIVE -DMARS_NUMZ_BITS_VALUE_NATIVE \
    -DMARS_NUMZ_SIGN_NATIVE -DMARS_NUMZ_PAIR_NATIVE -DMARS_NUMZ_EXACT_VALUE_NATIVE)
WORD_HEADER := src/number/numz/internal/numz_words.h
INTERNAL_HEADERS := $(wildcard src/internal/*.h src/number/internal/*.h src/number/numz/internal/*.h src/number/numz/*_internal.h \
    src/number/numq/internal/*.h src/number/numf/internal/*.h src/number/numc/internal/*.h)
NUMZ_STORAGE_HEADER := src/number/numz/numz_storage_internal.h
PUBLIC_HEADER := include/number-t.h
FORMAT_HEADERS := include/format-t.h include/string-t.h include/attributes-t.h

.DEFAULT_GOAL := all

all: $(LIBRARY)

# Ordinary regression entry points use the retained public Number suite without external numerical libraries.
test:
	+$(MAKE) --no-print-directory -f Makefile -j1 CC="$(CC)" NUMBER_BACKEND="$(BACKEND)" test_number

.PHONY: check-reference-deps bench-reference-build bench-reference-tests bench-reference-format
.PHONY: bench-reference-build-run bench-reference-tests-run bench-reference-format-run
check-reference-deps:
	+$(MAKE) --no-print-directory -f Makefile CC="$(CC)" check-reference-deps

bench-reference-build bench-reference-tests bench-reference-format: check-reference-deps
	+$(MAKE) --no-print-directory -f tests/number/native/Makefile -j1 "$@-run"

# Compilation is owned by the main build; the verification coordinator never maintains a second kernel list.
$(LIBRARY): $(shell find src/number -type f | sort) $(PUBLIC_HEADER) $(FORMAT_HEADERS) Makefile packaging/number.mk
	$(MAKE) --no-print-directory -f Makefile CC="$(CC)" CFLAGS="$(CFLAGS)" \
	    NUMBER_BACKEND="$(BACKEND)" NUMBER_BUILD_DIR="$(abspath $(BUILD_DIR)/library)" "$@"

$(MARS_LIBRARY): Makefile packaging/number.mk
	$(MAKE) --no-print-directory -f Makefile "$@"

include bench/number/native/Makefile

EXECUTABLES := test_number_api test_number_dispatch test_numz_gcd test_numz test_numz_words test_numz_multiply test_numz_div test_numz_arena \
               bench_add bench_integer bench_dual bench_divide bench_divide_multi bench_arena_batch \
               bench_numz bench_words bench_lifecycle
EXECUTABLES += test_numz_text test_number_format test_number_format_first test_number_format_last bench_native bench_text
EXECUTABLES += test_number_printf test_number_printf_readme bench_printf
EXECUTABLES += test_number_dms bench_dms test_number_dms_readme
EXECUTABLES += test_clausen_integer_sum
EXECUTABLES += test_clausen_order test_clausen_order_complex bench_clausen_order test_number_clausen_order_readme
EXECUTABLES += test_polylog_integer bench_polylog_integer test_number_polylog_integer_readme
EXECUTABLES += test_polylog_integer_coefficients
EXECUTABLES += test_hurwitz bench_hurwitz test_sum_work test_number_hurwitz_readme
EXECUTABLES += test_hurwitz_inverse
EXECUTABLES += test_number_hurwitz_inverse_readme
EXECUTABLES += test_lerch bench_lerch
EXECUTABLES += test_integer_families
EXECUTABLES += test_number_primitives
EXECUTABLES += bench_integer_families
EXECUTABLES += test_numz_root
EXECUTABLES += test_numz_modular_word
EXECUTABLES += test_number_scope
EXECUTABLES += test_number_modular
EXECUTABLES += bench_fibonacci
EXECUTABLES += bench_gcd
EXECUTABLES += bench_products
EXECUTABLES += test_numz_bounds
EXECUTABLES += test_numz_sequences
EXECUTABLES += test_numz_div_recursive
EXECUTABLES += test_numz_modular_power
EXECUTABLES += test_numz_binomial
EXECUTABLES += test_numz_multiply_fft
EXECUTABLES += test_numz_multiply_fft_methods
EXECUTABLES += bench_multiply_fft
EXECUTABLES += test_numz_multiply_fft_fermat
EXECUTABLES += test_numz_multiply_fft_fermat_mod
EXECUTABLES += test_numz_shift
EXECUTABLES += bench_multiply_fft_fermat
EXECUTABLES += test_numz_storage
EXECUTABLES += test_integer_extensions
EXECUTABLES += test_numq
EXECUTABLES += bench_numq
EXECUTABLES += test_number_fractions
EXECUTABLES += test_number_readme
EXECUTABLES += test_zeta
EXECUTABLES += test_numf
EXECUTABLES += test_numr_numc
EXECUTABLES += bench_numf
EXECUTABLES += test_numf_quotient
EXECUTABLES += test_elementary
EXECUTABLES += test_nonfinite
EXECUTABLES += test_special_limits
EXECUTABLES += test_gamma_classified test_gamma_compact
EXECUTABLES += test_zeta_classified bench_zeta_classified
EXECUTABLES += bench_special_limits
EXECUTABLES += bench_gaussian_finite
EXECUTABLES += test_inline_floating
EXECUTABLES += test_number_special_limits_readme
EXECUTABLES += test_lambert_sum test_lambert_sum_public bench_lambert_sum test_number_lambert_sum_readme bench_nonfinite
EXECUTABLES += test_complex_root test_root_publication test_number_nonfinite_readme
EXECUTABLES += test_complex_root_extreme test_numf_wide_division
EXECUTABLES += test_complex_root_dense
EXECUTABLES += test_numf_root_capture
EXECUTABLES += bench_root_capture
EXECUTABLES += test_exact_circular bench_exact_circular generate_exact_circular generate_display_native
EXECUTABLES += verify_classified_limits
EXECUTABLES += generate_gamma_compact
EXECUTABLES += generate_special_limits
EXECUTABLES += generate_inline_floating
EXECUTABLES += generate_complex_exp
EXECUTABLES += generate_binary64
EXECUTABLES += generate_sum_work
EXECUTABLES += generate_threaded_gaussian
EXECUTABLES += generate_constant_seed_checks
EXECUTABLES += generate_stirling_checks
EXECUTABLES += generate_exp_enclosure_checks
EXECUTABLES += generate_exponential_range
EXECUTABLES += generate_moderate_pairs
EXECUTABLES += generate_nearest_integer
EXECUTABLES += generate_polylog_coefficients
EXECUTABLES += verify_division_fixtures
EXECUTABLES += generate_nonfinite_references
EXECUTABLES += generate_fraction_domains
EXECUTABLES += generate_fraction_arithmetic
EXECUTABLES += test_bessel_half generate_bessel_half
EXECUTABLES += generate_bessel_native
EXECUTABLES += test_error test_complex_error bench_error bench_complex_error
EXECUTABLES += test_error_inverse test_complex_error_inverse bench_error_inverse bench_complex_error_inverse
EXECUTABLES += test_lambert_complex bench_lambert_complex
EXECUTABLES += test_lambert_branches
EXECUTABLES += test_dilog
EXECUTABLES += bench_dilog
EXECUTABLES += test_clausen bench_clausen
EXECUTABLES += test_clausen_inverse
EXECUTABLES += test_clausen_inverse_public
EXECUTABLES += bench_clausen_inverse
EXECUTABLES += test_beta_density
EXECUTABLES += test_complex_gamma
EXECUTABLES += test_gamma_inc
EXECUTABLES += test_bench_measure
EXECUTABLES += test_hypergeometric test_number_hypergeometric_readme
EXECUTABLES += bench_hypergeometric
EXECUTABLES += test_observations
EXECUTABLES += test_display test_display_math bench_display test_number_display_readme
EXECUTABLES += test_binary64
EXECUTABLES += test_qfloat test_number_qfloat_readme bench_qfloat
EXECUTABLES += test_bessel
EXECUTABLES += test_lommel
EXECUTABLES += test_decimal
EXECUTABLES += test_numf_periodic
EXECUTABLES += test_complex_beta
EXECUTABLES += test_complex_density
EXECUTABLES += test_complex_polygamma bench_polygamma_complex
EXECUTABLES += test_complex_gamma_inverse bench_complex_gamma_inverse test_number_complex_gamma_inverse_readme
EXECUTABLES += test_number_polygamma_complex_readme
EXECUTABLES += test_number_beta_complex_readme
EXECUTABLES += test_qdigamma
EXECUTABLES += test_zeta_pair bench_zeta_pair test_number_zeta_pair_readme
EXECUTABLES += test_exp_enclosure
EXECUTABLES += test_constant_seeds
EXECUTABLES += test_complex_exp
EXECUTABLES += test_moderate_pairs
EXECUTABLES += bench_source_varying
EXECUTABLES += test_numf_products
EXECUTABLES += bench_qdigamma
EXECUTABLES += test_number_qdigamma_readme
EXECUTABLES += bench_decimal test_number_decimal_readme
EXECUTABLES += bench_lommel
EXECUTABLES += test_benchmark_sources
EXECUTABLES += test_number_bessel_readme
EXECUTABLES += test_number_struve_readme
EXECUTABLES += bench_bessel
EXECUTABLES += bench_observations test_number_observations_readme
EXECUTABLES += bench_gamma_complex
EXECUTABLES += bench_beta_complex
EXECUTABLES += bench_gamma_inc
EXECUTABLES += bench_beta_density
EXECUTABLES += test_grid_product bench_grid_product
EXECUTABLES += test_normal_cdf test_normal_cdf_original test_normal_cdf_mills test_normal_cdf_density
EXECUTABLES += test_normal_cdf_tail bench_normal_cdf bench_complex_normal_cdf
EXECUTABLES += test_normal_cdf_threads
EXECUTABLES += test_public_maths test_number_math_readme bench_elementary
EXECUTABLES += test_inverse_routes test_reciprocal_forwards
EXECUTABLES += test_geometry bench_geometry test_paired bench_paired
EXECUTABLES += test_number_constants test_number_constants_readme bench_constants
EXECUTABLES += bench_number_api
EXECUTABLES += test_inverse_reference
EXECUTABLES += test_waveform
EXECUTABLES += test_polynomial
EXECUTABLES += test_exact_math
EXECUTABLES += test_polylog
EXECUTABLES += test_binomial
EXECUTABLES += test_norm
EXECUTABLES += test_gamma
EXECUTABLES += test_gamma_derivatives
EXECUTABLES += test_polygamma
EXECUTABLES += test_beta
EXECUTABLES += test_named_circular
EXECUTABLES += test_circular bench_circular
EXECUTABLES += test_random
EXECUTABLES += test_random_normal
EXECUTABLES += test_stirling
EXECUTABLES += test_exponential_range
EXECUTABLES += bench_polynomial
EXECUTABLES += bench_polylog
EXECUTABLES += bench_gamma
EXECUTABLES += bench_random
EXECUTABLES += bench_gamma_derivatives
EXECUTABLES += bench_named_circular
EXECUTABLES += bench_beta
EXECUTABLES += test_probability
EXECUTABLES += test_probability_values
EXECUTABLES += bench_probability
EXECUTABLES += bench_probability_complex
EXECUTABLES += test_roots bench_roots
EXECUTABLES += test_expint test_expint_complex bench_expint bench_expint_complex
EXECUTABLES += test_expint_original
EXECUTABLES += test_expint_large
EXECUTABLES += test_li test_li_original test_li_complex bench_logint bench_logint_complex generate_logint_data
EXECUTABLES += test_li_roots
EXECUTABLES += test_expint_inverse bench_expint_inverse
EXECUTABLES += test_expint_inverse_axis bench_expint_inverse_axis test_number_inverse_axis_readme
EXECUTABLES += test_complex_invexpint
EXECUTABLES += bench_expint_inverse_complex
EXECUTABLES += test_number_complex_inverse_readme
EXECUTABLES += test_sinc test_sinc_complex bench_sinc bench_sinc_complex
EXECUTABLES += test_sinc_original
EXECUTABLES += bench_sinc_axes
EXECUTABLES += test_numf_nearest
EXECUTABLES += test_sinc_inverse
EXECUTABLES += bench_sinc_inverse
EXECUTABLES += bench_sinc_inverse_axes
EXECUTABLES += check_reference_values
EXECUTABLES += test_sinc_inverse_rounding
EXECUTABLES += test_lambert_w
EXECUTABLES += test_lambert_w_rounding
EXECUTABLES += bench_lambert_w
EXECUTABLES += test_integral_rounding test_integral_rounding_threads test_decimal_rounding
EXECUTABLES += test_number_rounding_readme bench_rounding bench_decimal_rounding

$(addprefix $(BUILD_DIR)/,$(EXECUTABLES)) $(BUILD_DIR)/test_numz_support.o \
    $(BUILD_DIR)/bench_numz_support.o: $(PUBLIC_HEADER) $(FORMAT_HEADERS) $(INTERNAL_HEADERS)

$(BUILD_DIR)/test_numq: tests/number/native/numq/test_numq.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@ -pthread

$(BUILD_DIR)/test_numeric_reference.o: bench/number/reference/checks/numeric_reference.c tests/include/test_numeric_reference.h $(PUBLIC_HEADER)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_nonfinite: tests/number/native/maths/test_nonfinite.c tests/tests.db $(PUBLIC_HEADER) tests/include/test_harness.h \
    tests/number/native/include/root_capture_fixture.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_FORMAT_LIBS) -o $@

$(BUILD_DIR)/special_limits_reference.o: tests/number/native/maths/special_limits_reference.c tests/number/native/include/special_limits_reference.h tests/number/native/include/error_inverse_reference.h
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_special_limits: tests/number/native/maths/test_special_limits.c src/number/internal/number_numeric.h \
    tests/tests.db tests/number/native/include/numeric_fixture.h $(PUBLIC_HEADER) tests/include/test_harness.h \
    $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/test_inline_floating: tests/number/native/maths/test_inline_floating.c tests/tests.db tests/number/native/include/numeric_fixture.h \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-special-limits
bench-reference-tests-run: test-special-limits
test-special-limits: $(BUILD_DIR)/test_special_limits
	$(TEST_RUNNER) $(BUILD_DIR)/test_special_limits

$(BUILD_DIR)/numeric_fixtures.o: tests/number/native/maths/numeric_fixtures.c tests/number/native/include/numeric_fixture.h tests/number/native/include/root_capture_fixture.h $(PUBLIC_HEADER)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_gamma_classified: tests/number/native/maths/test_gamma_classified.c tests/tests.db tests/number/native/include/numeric_fixture.h \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/verify_classified_limits: bench/number/native/number/verify_classified_limits.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/test_gamma_compact: tests/number/native/maths/test_gamma_compact.c tests/tests.db $(PUBLIC_HEADER) \
    tests/number/native/include/root_capture_fixture.h tests/number/native/include/numeric_fixture.h tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/division_fixture.o: tests/number/native/numf/division_fixture.c tests/number/native/include/division_fixture.h | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/verify_division_fixtures: bench/number/native/number/verify_division_fixtures.c tests/tests.db \
    tests/number/native/include/division_fixture.h $(BUILD_DIR)/division_fixture.o
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/division_fixture.o $(PFQ_FIXTURE_SQL_LIBS) -lgmp -o $@

$(BUILD_DIR)/thread_fixtures.o: tests/number/native/maths/thread_fixtures.c tests/number/native/include/thread_fixture.h | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_zeta_classified: tests/number/native/maths/test_zeta_classified.c tests/tests.db tests/number/native/include/numeric_fixture.h \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-zeta-limits
test-zeta-limits: $(BUILD_DIR)/test_zeta_classified
	$(TEST_RUNNER) $(BUILD_DIR)/test_zeta_classified

bench-reference-tests-run: test-zeta-limits

.PHONY: test-gamma-limits
test-gamma-limits: $(BUILD_DIR)/test_gamma_classified $(BUILD_DIR)/test_gamma_compact
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma_classified
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma_compact

bench-reference-tests-run: test-gamma-limits

$(BUILD_DIR)/test_number_special_limits_readme: tests/number/native/number/test_number_special_limits_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/test_lambert_sum: tests/number/native/maths/test_lambert_sum.c tests/tests.db $(PUBLIC_HEADER) \
    tests/include/test_harness.h tests/number/native/include/root_capture_fixture.h \
    $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/lambert_sum_reference.o: tests/number/native/maths/lambert_sum_reference.c tests/number/native/include/lambert_sum_reference.h tests/include/test_numeric_reference.h $(PUBLIC_HEADER)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_lambert_sum_public: tests/number/native/maths/test_lambert_sum_public.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/lambert_sum_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lambert_sum_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/test_number_lambert_sum_readme: tests/number/native/number/test_number_lambert_sum_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_TEXT_LIBS) -o $@

.PHONY: test-lambert-sum
test-lambert-sum: $(BUILD_DIR)/test_lambert_sum $(BUILD_DIR)/test_lambert_sum_public $(BUILD_DIR)/test_number_lambert_sum_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_lambert_sum
	$(TEST_RUNNER) $(BUILD_DIR)/test_lambert_sum_public
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_lambert_sum_readme

.PHONY: test-nonfinite
test-nonfinite: $(BUILD_DIR)/test_nonfinite
	$(TEST_RUNNER) $(BUILD_DIR)/test_nonfinite

$(BUILD_DIR)/test_complex_root: tests/number/native/maths/test_complex_root.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_root_publication: tests/number/native/maths/test_root_publication.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_complex_root_extreme: tests/number/native/maths/test_complex_root_extreme.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_complex_root_dense: tests/number/native/maths/test_complex_root_dense.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_numf_wide_division: tests/number/native/numf/test_numf_wide_division.c tests/tests.db tests/number/native/include/division_fixture.h \
    tests/number/native/include/root_capture_fixture.h $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/division_fixture.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/division_fixture.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/root_capture_fixture.o: tests/number/native/numf/root_capture_fixture.c tests/number/native/include/root_capture_fixture.h
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_exact_circular: tests/number/native/maths/test_exact_circular.c tests/number/native/include/root_capture_fixture.h tests/number/native/include/numeric_fixture.h \
    tests/tests.db $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-exact-circular
bench-reference-tests-run: test-exact-circular
test-exact-circular: $(BUILD_DIR)/test_exact_circular
	$(TEST_RUNNER) $(BUILD_DIR)/test_exact_circular

$(BUILD_DIR)/test_bessel_half: tests/number/native/maths/test_bessel_half.c tests/number/native/include/root_capture_fixture.h tests/number/native/include/numeric_fixture.h \
    tests/tests.db $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/bessel_half_reference.o: bench/number/native/number/bessel_half_reference.c bench/number/native/include/bessel_half_reference.h
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

.PHONY: test-bessel-half
bench-reference-tests-run: test-bessel-half
test-bessel-half: $(BUILD_DIR)/test_bessel_half
	$(TEST_RUNNER) $(BUILD_DIR)/test_bessel_half

$(BUILD_DIR)/test_numf_root_capture: tests/number/native/numf/test_numf_root_capture.c tests/number/native/include/root_capture_fixture.h \
    tests/tests.db $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-root-boundaries
bench-reference-tests-run: test-root-boundaries
test-root-boundaries: $(BUILD_DIR)/test_root_publication $(BUILD_DIR)/test_complex_root $(BUILD_DIR)/test_complex_root_extreme $(BUILD_DIR)/test_complex_root_dense $(BUILD_DIR)/test_numf_wide_division $(BUILD_DIR)/test_numf_root_capture
	$(TEST_RUNNER) $(BUILD_DIR)/test_root_publication
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_root
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_root_extreme
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_root_dense
	$(TEST_RUNNER) $(BUILD_DIR)/test_numf_wide_division
	$(TEST_RUNNER) $(BUILD_DIR)/test_numf_root_capture

$(BUILD_DIR)/test_number_nonfinite_readme: tests/number/native/number/test_number_nonfinite_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/test_waveform: tests/number/native/maths/test_waveform.c tests/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-waveform
test-waveform: $(BUILD_DIR)/test_waveform
	$(TEST_RUNNER) $(BUILD_DIR)/test_waveform

$(BUILD_DIR)/test_polynomial: tests/number/native/maths/test_polynomial.c tests/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-polynomial
test-polynomial: $(BUILD_DIR)/test_polynomial
	$(TEST_RUNNER) $(BUILD_DIR)/test_polynomial

$(BUILD_DIR)/test_binomial: tests/number/native/maths/test_binomial.c tests/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

.PHONY: test-binomial
test-binomial: $(BUILD_DIR)/test_binomial
	$(TEST_RUNNER) $(BUILD_DIR)/test_binomial

$(BUILD_DIR)/test_norm: tests/number/native/maths/test_norm.c tests/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

.PHONY: test-norm
test-norm: $(BUILD_DIR)/test_norm
	$(TEST_RUNNER) $(BUILD_DIR)/test_norm

$(BUILD_DIR)/test_gamma: tests/number/native/maths/test_gamma.c tests/tests.db tests/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/polygamma_complex_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/polygamma_complex_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -o $@ -pthread -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc

.PHONY: test-gamma test-gamma-cache test-gamma-derivatives
test-gamma: $(BUILD_DIR)/test_gamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma

test-gamma-cache: $(BUILD_DIR)/test_gamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma cold
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma branch-cold

$(BUILD_DIR)/test_beta: tests/number/native/maths/test_beta.c tests/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

$(BUILD_DIR)/beta_density_reference.o: tests/number/native/maths/beta_density_reference.c tests/number/native/include/beta_density_reference.h $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_beta_density: tests/number/native/maths/test_beta_density.c tests/number/native/include/beta_density_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/beta_density_reference.o $(BUILD_DIR)/beta_density_complex_reference.o $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/beta_density_reference.o $(BUILD_DIR)/beta_density_complex_reference.o $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-beta
test-beta: $(BUILD_DIR)/test_beta
	$(TEST_RUNNER) $(BUILD_DIR)/test_beta

.PHONY: test-beta-density
test-beta-density: $(BUILD_DIR)/test_beta_density
	$(TEST_RUNNER) $(BUILD_DIR)/test_beta_density

$(BUILD_DIR)/gamma_complex_reference.o: tests/number/native/maths/gamma_complex_reference.c tests/number/native/include/gamma_complex_reference.h $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_complex_gamma: tests/number/native/maths/test_complex_gamma.c tests/number/native/include/gamma_complex_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_complex_gamma_inverse: tests/number/native/maths/test_complex_gamma_inverse.c tests/number/native/include/gamma_complex_reference.h tests/number/native/include/polygamma_complex_reference.h tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Ibench/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/test_number_complex_gamma_inverse_readme: tests/number/native/number/test_number_complex_gamma_inverse_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_TEXT_LIBS) -o $@

.PHONY: test-complex-gamma-inverse
test-complex-gamma-inverse: $(BUILD_DIR)/test_complex_gamma_inverse $(BUILD_DIR)/test_number_complex_gamma_inverse_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_gamma_inverse
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_complex_gamma_inverse_readme

$(BUILD_DIR)/beta_complex_reference.o: tests/number/native/maths/beta_complex_reference.c tests/number/native/include/beta_complex_reference.h tests/number/native/include/gamma_complex_reference.h $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_complex_beta: tests/number/native/maths/test_complex_beta.c tests/number/native/include/beta_complex_reference.h tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-complex-beta
test-complex-beta: $(BUILD_DIR)/test_complex_beta
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_beta

bench-reference-tests-run: test-complex-beta

$(BUILD_DIR)/beta_density_complex_reference.o: tests/number/native/maths/beta_density_complex_reference.c tests/number/native/include/beta_density_reference.h tests/number/native/include/beta_complex_reference.h $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_complex_density: tests/number/native/maths/test_complex_density.c tests/number/native/include/beta_density_reference.h tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/beta_density_complex_reference.o $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/beta_density_complex_reference.o $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-complex-density
test-complex-density: $(BUILD_DIR)/test_complex_density
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_density

bench-reference-tests-run: test-complex-density

$(BUILD_DIR)/polygamma_complex_reference.o: tests/number/native/maths/polygamma_complex_reference.c tests/number/native/include/polygamma_complex_reference.h $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_complex_polygamma: tests/number/native/maths/test_complex_polygamma.c tests/number/native/include/polygamma_complex_reference.h src/number/internal/number_numeric.h src/number/internal/number_complex.h src/number/internal/number_real.h tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-complex-polygamma
test-complex-polygamma: $(BUILD_DIR)/test_complex_polygamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_polygamma

bench-reference-tests-run: test-complex-polygamma

.PHONY: test-complex-gamma
test-complex-gamma: $(BUILD_DIR)/test_complex_gamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_gamma

$(BUILD_DIR)/gamma_inc_reference.o: tests/number/native/maths/gamma_inc_reference.c tests/number/native/include/gamma_inc_reference.h tests/number/native/include/gamma_complex_reference.h $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_gamma_inc: tests/number/native/maths/test_gamma_inc.c tests/number/native/include/gamma_inc_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/gamma_inc_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/gamma_inc_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-gamma-inc
test-gamma-inc: $(BUILD_DIR)/test_gamma_inc
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma_inc

$(BUILD_DIR)/test_bench_measure: tests/number/native/number/test_bench_measure.c bench/number/native/include/bench_measure.h \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/bench_measure.o
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include -Ibench/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/bench_measure.o -lm -o $@

.PHONY: test-bench-measure
test-bench-measure: $(BUILD_DIR)/test_bench_measure
	$(TEST_RUNNER) $(BUILD_DIR)/test_bench_measure

bench-reference-tests-run: $(BUILD_DIR)/test_bench_measure

$(BUILD_DIR)/hypergeometric_reference.o: tests/number/native/maths/hypergeometric_reference.c tests/number/native/include/hypergeometric_reference.h tests/tests.db $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_hypergeometric: tests/number/native/maths/test_hypergeometric.c tests/number/native/include/hypergeometric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/hypergeometric_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/hypergeometric_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-hypergeometric
test-hypergeometric: $(BUILD_DIR)/test_hypergeometric
	$(TEST_RUNNER) $(BUILD_DIR)/test_hypergeometric

$(BUILD_DIR)/test_number_hypergeometric_readme: tests/number/native/number/test_number_hypergeometric_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

test-format: $(BUILD_DIR)/test_number_hypergeometric_readme

bench-reference-tests-run: $(BUILD_DIR)/test_hypergeometric

$(BUILD_DIR)/observation_fixtures.o: tests/number/native/maths/observation_fixtures.c tests/number/native/include/observation_fixtures.h tests/tests.db | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_observations: tests/number/native/maths/test_observations.c $(BUILD_DIR)/observation_fixtures.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/observation_fixtures.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-observations
test-observations: $(BUILD_DIR)/test_observations
	$(TEST_RUNNER) $(BUILD_DIR)/test_observations

bench-reference-tests-run: $(BUILD_DIR)/test_observations

$(BUILD_DIR)/test_display: tests/number/native/maths/test_display.c tests/tests.db $(PUBLIC_HEADER) $(INTERNAL_HEADERS) \
    tests/number/native/include/thread_fixture.h tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/thread_fixtures.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/thread_fixtures.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/test_display_math: tests/number/native/maths/test_display_math.c tests/tests.db $(PUBLIC_HEADER) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/test_number_display_readme: tests/number/native/number/test_number_display_readme.c $(PUBLIC_HEADER) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

.PHONY: test-display
test-display: $(BUILD_DIR)/test_display $(BUILD_DIR)/test_display_math $(BUILD_DIR)/test_number_display_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_display
	$(TEST_RUNNER) $(BUILD_DIR)/test_display_math
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_display_readme

bench-reference-tests-run: $(BUILD_DIR)/test_display $(BUILD_DIR)/test_display_math

$(BUILD_DIR)/test_binary64: tests/number/native/maths/test_binary64.c tests/tests.db tests/number/native/include/numeric_fixture.h \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-binary64
test-binary64: $(BUILD_DIR)/test_binary64
	$(TEST_RUNNER) $(BUILD_DIR)/test_binary64

bench-reference-tests-run: $(BUILD_DIR)/test_binary64

$(BUILD_DIR)/test_qfloat: tests/number/native/maths/test_qfloat.c tests/tests.db $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bessel_reference.o: tests/number/native/maths/bessel_reference.c tests/number/native/include/bessel_reference.h tests/number/native/include/bessel_fixture.h
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bessel_second_reference.o: tests/number/native/maths/bessel_second_reference.c tests/number/native/include/bessel_reference.h tests/number/native/include/bessel_fixture.h
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bessel_fixtures.o: tests/number/native/maths/bessel_fixtures.c tests/number/native/include/bessel_fixture.h
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_bessel: tests/number/native/maths/test_bessel.c tests/number/native/include/bessel_fixture.h tests/number/native/include/root_capture_fixture.h tests/number/native/include/numeric_fixture.h \
    tests/tests.db tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/bessel_fixtures.o \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/bessel_fixtures.o $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-bessel
test-bessel: $(BUILD_DIR)/test_bessel
	$(TEST_RUNNER) $(BUILD_DIR)/test_bessel

bench-reference-tests-run: test-bessel

$(BUILD_DIR)/lommel_reference.o: tests/number/native/maths/lommel_reference.c tests/number/native/include/lommel_reference.h
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_lommel: tests/number/native/maths/test_lommel.c tests/number/native/include/lommel_reference.h tests/tests.db $(BUILD_DIR)/lommel_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lommel_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-lommel
test-lommel: $(BUILD_DIR)/test_lommel
	$(TEST_RUNNER) $(BUILD_DIR)/test_lommel

bench-reference-tests-run: test-lommel

$(BUILD_DIR)/decimal_reference.o: tests/number/native/maths/decimal_reference.c tests/number/native/include/decimal_reference.h
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_decimal: tests/number/native/maths/test_decimal.c tests/number/native/include/decimal_reference.h tests/tests.db $(BUILD_DIR)/decimal_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/decimal_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-decimal
test-decimal: $(BUILD_DIR)/test_decimal
	$(TEST_RUNNER) $(BUILD_DIR)/test_decimal

bench-reference-tests-run: test-decimal

$(BUILD_DIR)/qdigamma_reference.o: tests/number/native/maths/qdigamma_reference.c tests/number/native/include/qdigamma_reference.h tests/number/native/include/polygamma_complex_reference.h
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_qdigamma: tests/number/native/maths/test_qdigamma.c tests/number/native/include/qdigamma_reference.h tests/tests.db $(BUILD_DIR)/qdigamma_reference.o $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/qdigamma_reference.o $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-qdigamma
test-qdigamma: $(BUILD_DIR)/test_qdigamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_qdigamma

bench-reference-tests-run: test-qdigamma

$(BUILD_DIR)/zeta_pair_reference.o: tests/number/native/maths/zeta_pair_reference.c tests/number/native/include/zeta_pair_reference.h
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_zeta_pair: tests/number/native/maths/test_zeta_pair.c tests/number/native/include/zeta_pair_reference.h tests/tests.db $(BUILD_DIR)/zeta_pair_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/zeta_pair_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/test_exp_enclosure: tests/number/native/maths/test_exp_enclosure.c tests/number/native/include/numeric_fixture.h tests/tests.db \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/test_constant_seeds: tests/number/native/maths/test_constant_seeds.c tests/number/native/include/numeric_fixture.h tests/tests.db \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-zeta-pair
test-zeta-pair: $(BUILD_DIR)/test_zeta_pair
	$(TEST_RUNNER) $(BUILD_DIR)/test_zeta_pair

bench-reference-tests-run: test-zeta-pair

$(BUILD_DIR)/test_number_zeta_pair_readme: tests/number/native/number/test_number_zeta_pair_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/test_number_decimal_readme: tests/number/native/number/test_number_decimal_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

test-format: $(BUILD_DIR)/test_number_decimal_readme

$(BUILD_DIR)/test_number_qdigamma_readme: tests/number/native/number/test_number_qdigamma_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

test-format: $(BUILD_DIR)/test_number_qdigamma_readme
test-format: $(BUILD_DIR)/test_number_zeta_pair_readme

$(BUILD_DIR)/test_benchmark_sources: tests/number/native/number/test_benchmark_sources.c bench/number/native/include/bench_original_values.h $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

.PHONY: test-benchmark-sources
test-benchmark-sources: $(BUILD_DIR)/test_benchmark_sources
	$(TEST_RUNNER) $(BUILD_DIR)/test_benchmark_sources

bench-reference-tests-run: test-benchmark-sources

.PHONY: test-qfloat
test-qfloat: $(BUILD_DIR)/test_qfloat
	$(TEST_RUNNER) $(BUILD_DIR)/test_qfloat

bench-reference-tests-run: $(BUILD_DIR)/test_qfloat

$(BUILD_DIR)/test_number_qfloat_readme: tests/number/native/number/test_number_qfloat_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/test_number_bessel_readme: tests/number/native/number/test_number_bessel_readme.c $(PUBLIC_HEADER) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

test-format: $(BUILD_DIR)/test_number_bessel_readme

$(BUILD_DIR)/test_number_struve_readme: tests/number/native/number/test_number_struve_readme.c $(PUBLIC_HEADER) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

test-format: $(BUILD_DIR)/test_number_struve_readme

test-format: $(BUILD_DIR)/test_number_qfloat_readme

$(BUILD_DIR)/test_number_observations_readme: tests/number/native/number/test_number_observations_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

test-format: $(BUILD_DIR)/test_number_observations_readme

$(BUILD_DIR)/test_probability: tests/number/native/maths/test_probability.c tests/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -DMARS_NUMBER_MEMORY_TEST $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

$(BUILD_DIR)/test_probability_values: tests/number/native/maths/test_probability.c tests/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-probability
test-probability: $(BUILD_DIR)/test_probability
	$(TEST_RUNNER) $(BUILD_DIR)/test_probability

$(BUILD_DIR)/test_roots: tests/number/native/maths/test_roots.c tests/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

.PHONY: test-roots
test-roots: $(BUILD_DIR)/test_roots
	$(TEST_RUNNER) $(BUILD_DIR)/test_roots

bench-reference-tests-run: $(BUILD_DIR)/test_roots

$(BUILD_DIR)/test_gamma_derivatives: tests/number/native/maths/test_gamma_derivatives.c tests/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

test-gamma-derivatives: $(BUILD_DIR)/test_gamma_derivatives
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma_derivatives

$(BUILD_DIR)/test_polygamma: tests/number/native/maths/test_polygamma.c tests/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

.PHONY: test-polygamma
test-polygamma: $(BUILD_DIR)/test_polygamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_polygamma

$(BUILD_DIR)/test_named_circular: tests/number/native/maths/test_named_circular.c tests/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

.PHONY: test-named-circular
test-named-circular: $(BUILD_DIR)/test_named_circular
	$(TEST_RUNNER) $(BUILD_DIR)/test_named_circular

$(BUILD_DIR)/test_stirling: tests/number/native/maths/test_stirling.c tests/number/native/include/numeric_fixture.h tests/tests.db \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-stirling
test-stirling: $(BUILD_DIR)/test_stirling
	$(TEST_RUNNER) $(BUILD_DIR)/test_stirling

.PHONY: stirling-seeds
stirling-seeds: $(BUILD_DIR)/generate_numf_stirling
	$(BUILD_DIR)/generate_numf_stirling

bench-reference-tests-run: $(BUILD_DIR)/test_stirling

$(BUILD_DIR)/test_exponential_range: tests/number/native/maths/test_exponential_range.c tests/number/native/include/numeric_fixture.h tests/tests.db \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-exponential-range
test-exponential-range: $(BUILD_DIR)/test_exponential_range
	$(TEST_RUNNER) $(BUILD_DIR)/test_exponential_range

bench-reference-tests-run: $(BUILD_DIR)/test_exponential_range

bench-reference-tests-run: $(BUILD_DIR)/test_gamma
bench-reference-tests-run: $(BUILD_DIR)/test_complex_gamma
bench-reference-tests-run: $(BUILD_DIR)/test_gamma_inc
bench-reference-tests-run: $(BUILD_DIR)/test_beta
bench-reference-tests-run: $(BUILD_DIR)/test_beta_density
bench-reference-tests-run: $(BUILD_DIR)/test_probability
bench-reference-tests-run: $(BUILD_DIR)/test_gamma_derivatives
bench-reference-tests-run: $(BUILD_DIR)/test_polygamma
bench-reference-tests-run: $(BUILD_DIR)/test_named_circular

bench-reference-tests-run: $(BUILD_DIR)/test_norm

bench-reference-tests-run: $(BUILD_DIR)/test_binomial

$(BUILD_DIR)/test_exact_math: tests/number/native/maths/test_exact_math.c tests/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-exact-math
test-exact-math: $(BUILD_DIR)/test_exact_math
	$(TEST_RUNNER) $(BUILD_DIR)/test_exact_math

.PHONY: test-numq
test-numq: $(BUILD_DIR)/test_numq
	$(TEST_RUNNER) $(BUILD_DIR)/test_numq

$(BUILD_DIR)/test_number_fractions: tests/number/native/number/test_number_fractions.c $(PUBLIC_HEADER) \
    tests/tests.db tests/number/native/include/root_capture_fixture.h tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_FORMAT_LIBS) -o $@

.PHONY: test-fractions
test-fractions: $(BUILD_DIR)/test_number_fractions
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_fractions

$(BUILD_DIR)/test_numf: tests/number/native/numf/test_numf.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMF_PAIR_ROUND_NATIVE) $(CFLAGS) $< $(LIBRARY) -lmpfr -lgmp -lm -o $@ -pthread

.PHONY: test-numf
test-numf: $(BUILD_DIR)/test_numf $(BUILD_DIR)/test_numf_quotient $(BUILD_DIR)/test_numf_enclosure
	$(TEST_RUNNER) $(BUILD_DIR)/test_numf
	$(TEST_RUNNER) $(BUILD_DIR)/test_numf_quotient
	$(TEST_RUNNER) $(BUILD_DIR)/test_numf_enclosure

$(BUILD_DIR)/test_numf_products: tests/number/native/numf/test_numf_products.c tests/number/native/include/root_capture_fixture.h tests/tests.db \
    $(PUBLIC_HEADER) $(INTERNAL_HEADERS) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/test_numf_enclosure: tests/number/native/numf/test_numf_enclosure.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_numf_quotient: tests/number/native/numf/test_numf_quotient.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_elementary: tests/number/native/maths/test_elementary.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_numf_periodic: tests/number/native/numf/test_numf_periodic.c tests/tests.db $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-numf-periodic
test-numf-periodic: $(BUILD_DIR)/test_numf_periodic
	$(TEST_RUNNER) $(BUILD_DIR)/test_numf_periodic

bench-reference-tests-run: test-numf-periodic

.PHONY: test-elementary
test-elementary: $(BUILD_DIR)/test_elementary
	$(TEST_RUNNER) $(BUILD_DIR)/test_elementary

$(BUILD_DIR)/test_error: tests/number/native/maths/test_error.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_complex_error: tests/number/native/maths/test_complex_error.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-error
test-error: $(BUILD_DIR)/test_error $(BUILD_DIR)/test_complex_error
	$(TEST_RUNNER) $(BUILD_DIR)/test_error
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_error

$(BUILD_DIR)/error_inverse_reference.o: tests/number/native/maths/error_inverse_reference.c tests/number/native/include/error_inverse_reference.h | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/complex_error_inverse_reference.o: tests/number/native/maths/complex_error_inverse_reference.c tests/number/native/include/complex_error_inverse_reference.h tests/number/native/include/complex_error_forward_reference.h | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_error_inverse: tests/number/native/maths/test_error_inverse.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/error_inverse_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/error_inverse_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_complex_error_inverse: tests/number/native/maths/test_complex_error_inverse.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(shell pkg-config --cflags sqlcipher) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp $(shell pkg-config --libs sqlcipher) -lm -pthread -o $@

.PHONY: test-error-inverse
bench-reference-tests-run: $(BUILD_DIR)/test_error $(BUILD_DIR)/test_complex_error $(BUILD_DIR)/test_error_inverse $(BUILD_DIR)/test_complex_error_inverse
test-error-inverse: $(BUILD_DIR)/test_error_inverse $(BUILD_DIR)/test_complex_error_inverse
	$(TEST_RUNNER) $(BUILD_DIR)/test_error_inverse
	NUMBER_COMPLEX_TAIL_FIXTURE=tests/number/native/fixtures/error_inverse_tail.db $(TEST_RUNNER) $(BUILD_DIR)/test_complex_error_inverse


$(BUILD_DIR)/test_normal_cdf: tests/number/native/maths/test_normal_cdf.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_normal_cdf_original: tests/number/native/maths/test_normal_cdf_original.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_normal_cdf_mills: tests/number/native/maths/test_normal_cdf_mills.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_normal_cdf_density: tests/number/native/maths/test_normal_cdf_density.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_normal_cdf_tail: tests/number/native/maths/test_normal_cdf_tail.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_normal_cdf_threads: tests/number/native/maths/test_normal_cdf_threads.c $(PUBLIC_HEADER) tests/tests.db \
    tests/number/native/include/numeric_fixture.h tests/number/native/include/thread_fixture.h tests/include/test_harness.h \
    $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o \
    $(BUILD_DIR)/thread_fixtures.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(BUILD_DIR)/thread_fixtures.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-expint bench-expint
$(BUILD_DIR)/expint_reference.o: tests/number/native/maths/expint_reference.c tests/number/native/include/expint_reference.h | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_expint: tests/number/native/maths/test_expint.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_expint_complex: tests/number/native/maths/test_expint_complex.c tests/number/native/include/expint_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_expint_original: tests/number/native/maths/test_expint_original.c tests/number/native/include/expint_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_expint_large: tests/number/native/maths/test_expint_large.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

bench-reference-tests-run: test-expint
test-expint: $(BUILD_DIR)/test_expint $(BUILD_DIR)/test_expint_complex $(BUILD_DIR)/test_expint_original $(BUILD_DIR)/test_expint_large
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER_EI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint; \
	    NUMBER_EI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_complex; \
	    NUMBER_EI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_original; \
	done
	@set -e; for precision in 53 106 256 1024 6656; do \
	    NUMBER_EI_LARGE_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_large; \
	done
	@set -e; for precision in 53 106 256; do \
	    NUMBER_EI_PRECISION=$$precision NUMBER_EI_RANDOM=1024 $(TEST_RUNNER) $(BUILD_DIR)/test_expint; \
	    NUMBER_EI_PRECISION=$$precision NUMBER_EI_RANDOM=128 NUMBER_EI_RANDOM_LARGE=1 $(TEST_RUNNER) $(BUILD_DIR)/test_expint; \
	    NUMBER_EI_PRECISION=$$precision NUMBER_EI_COMPLEX_RANDOM=256 $(TEST_RUNNER) $(BUILD_DIR)/test_expint_complex; \
	done

.PHONY: test-expint-e1 bench-expint-e1
$(BUILD_DIR)/test_expint_e1: tests/number/native/maths/test_expint_e1.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_expint_e1_complex: tests/number/native/maths/test_expint_e1_complex.c tests/number/native/include/expint_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

bench-reference-tests-run: test-expint-e1
test-expint-e1: $(BUILD_DIR)/test_expint_e1 $(BUILD_DIR)/test_expint_e1_complex $(BUILD_DIR)/test_expint_original
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER_E1_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_e1; \
	    NUMBER_E1_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_e1_complex; \
	    NUMBER_EXPINT_ORIGINAL_E1=1 NUMBER_EI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_original; \
	done

	@set -e; for precision in 53 106; do \
	    NUMBER_E1_PRECISION=$$precision NUMBER_E1_BOUNDARIES=1 $(TEST_RUNNER) $(BUILD_DIR)/test_expint_e1; \
	done
	@set -e; for precision in 53 106 256; do \
	    NUMBER_E1_PRECISION=$$precision NUMBER_E1_RANDOM=1024 $(TEST_RUNNER) $(BUILD_DIR)/test_expint_e1; \
	    NUMBER_E1_PRECISION=$$precision NUMBER_E1_RANDOM=128 NUMBER_E1_RANDOM_LARGE=1 $(TEST_RUNNER) $(BUILD_DIR)/test_expint_e1; \
	    NUMBER_E1_PRECISION=$$precision NUMBER_E1_COMPLEX_RANDOM=256 $(TEST_RUNNER) $(BUILD_DIR)/test_expint_e1_complex; \
	done

$(BUILD_DIR)/test_log_endpoints: tests/number/native/maths/test_log_endpoints.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-log-endpoints
bench-reference-tests-run: test-log-endpoints
test-log-endpoints: $(BUILD_DIR)/test_log_endpoints
	@set -e; for precision in 1 7 53 106 256 1024 6656; do \
	    NUMBER_LOG_ENDPOINT_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_log_endpoints; \
	done

.PHONY: test-normal-cdf bench-normal-cdf
bench-reference-tests-run: $(BUILD_DIR)/test_normal_cdf_threads
test-normal-cdf: $(BUILD_DIR)/test_normal_cdf_threads
bench-reference-tests-run: $(BUILD_DIR)/test_normal_cdf $(BUILD_DIR)/test_normal_cdf_original $(BUILD_DIR)/test_normal_cdf_mills $(BUILD_DIR)/test_normal_cdf_density $(BUILD_DIR)/test_normal_cdf_tail
test-normal-cdf: $(BUILD_DIR)/test_normal_cdf $(BUILD_DIR)/test_normal_cdf_original $(BUILD_DIR)/test_normal_cdf_mills $(BUILD_DIR)/test_normal_cdf_density $(BUILD_DIR)/test_normal_cdf_tail
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_mills
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_density
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_tail
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_threads
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 4096 6656; do \
	    NUMBER_CDF_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf; \
	    NUMBER_CDF_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_original; \
	done
	NUMBER_CDF_PRECISION=53 NUMBER_CDF_RANDOM=4096 NUMBER_CDF_RANDOM_UNIT=4096 NUMBER_CDF_RANDOM_FULL=1024 $(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf
	NUMBER_CDF_PRECISION=106 NUMBER_CDF_RANDOM=0 NUMBER_CDF_RANDOM_UNIT=0 NUMBER_CDF_RANDOM_FULL=4096 $(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf

$(BUILD_DIR)/test_numr_numc: tests/number/native/numr/test_numr_numc.c $(PUBLIC_HEADER) $(BUILD_DIR)/numz_storage_test_access.o $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/numz_storage_test_access.o $(LIBRARY) -lmpfr -lgmp -lm -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free -o $@ -pthread

.PHONY: test-real-complex
test-real-complex: $(BUILD_DIR)/test_numr_numc
	$(TEST_RUNNER) $(BUILD_DIR)/test_numr_numc

$(BUILD_DIR)/test_integer_extensions: tests/number/native/number/test_integer_extensions.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@ -pthread

.PHONY: test-extensions
test-extensions: $(BUILD_DIR)/test_integer_extensions
	$(TEST_RUNNER) $(BUILD_DIR)/test_integer_extensions

$(BUILD_DIR)/test_random: tests/number/native/number/test_random.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lm -pthread \
    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=getrandom,--wrap=pthread_atfork -o $@

$(BUILD_DIR)/test_random_normal: tests/number/native/number/test_random_normal.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lmpfr -lgmp -lm -pthread -Wl,--wrap=num_random_word -o $@

.PHONY: test-random
test-random: $(BUILD_DIR)/test_random $(BUILD_DIR)/test_random_normal
	$(TEST_RUNNER) $(BUILD_DIR)/test_random
	$(TEST_RUNNER) $(BUILD_DIR)/test_random_normal

bench-reference-tests-run: $(BUILD_DIR)/test_random $(BUILD_DIR)/test_random_normal

bench-reference-tests-run: $(BUILD_DIR)/test_integer_extensions
bench-reference-tests-run: $(BUILD_DIR)/test_numq $(BUILD_DIR)/test_numf $(BUILD_DIR)/test_numr_numc
bench-reference-tests-run: $(BUILD_DIR)/test_number_fractions
bench-reference-tests-run: $(BUILD_DIR)/test_elementary $(BUILD_DIR)/test_public_maths $(BUILD_DIR)/test_number_constants
bench-reference-tests-run: $(BUILD_DIR)/test_inverse_routes $(BUILD_DIR)/test_reciprocal_forwards
bench-reference-tests-run: $(BUILD_DIR)/test_circular
bench-reference-tests-run: $(BUILD_DIR)/test_inverse_reference
bench-reference-tests-run: $(BUILD_DIR)/test_waveform
bench-reference-tests-run: $(BUILD_DIR)/test_polynomial
bench-reference-tests-run: $(BUILD_DIR)/test_exact_math
bench-reference-tests-run: $(BUILD_DIR)/test_polylog
bench-reference-tests-run: $(BUILD_DIR)/test_polylog_integer $(BUILD_DIR)/test_hurwitz $(BUILD_DIR)/test_hurwitz_inverse $(BUILD_DIR)/test_sum_work

$(BUILD_DIR)/test_numz_shift: tests/number/native/numz/test_numz_shift.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

.NOTPARALLEL:
.PHONY: all test bench bench-add bench-sub bench-mul bench-gcd bench-gcd-wide bench-div bench-div-multi bench-arena-batch bench-integer bench-words bench-lifecycle show-backend clean
bench-reference-build-run: $(LIBRARY) $(BUILD_DIR)/test_number_api $(BUILD_DIR)/test_number_dispatch $(BUILD_DIR)/test_numz_gcd $(BUILD_DIR)/test_numz $(BUILD_DIR)/test_numz_words $(BUILD_DIR)/test_numz_multiply $(BUILD_DIR)/test_numz_div \
     $(BUILD_DIR)/test_numz_arena $(BUILD_DIR)/bench_add $(BUILD_DIR)/bench_integer

$(BUILD_DIR)/integer_text_fixture.o: tests/number/native/numz/integer_text_fixture.c tests/number/native/include/integer_text_fixture.h | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_numz_text: tests/number/native/numz/test_numz_text.c tests/number/native/include/integer_text_fixture.h \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/integer_text_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) \
        $(BUILD_DIR)/integer_text_fixture.o $(LIBRARY) -lm -o $@ -pthread

$(BUILD_DIR)/test_integer_families: tests/number/native/number/test_integer_families.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lmpfr -lgmp -o $@ -pthread -lm

$(BUILD_DIR)/test_number_primitives: tests/number/native/number/test_number_primitives.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_root: tests/number/native/numz/test_numz_root.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_modular_word: tests/number/native/numz/test_numz_modular_word.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_number_scope: tests/number/native/number/test_number_scope.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -pthread -Wl,--wrap=calloc,--wrap=malloc -o $@ -lm

$(BUILD_DIR)/test_number_modular: tests/number/native/number/test_number_modular.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@ -lm -pthread

$(BUILD_DIR)/test_numz_sequences: tests/number/native/numz/test_numz_sequences.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -Wl,--wrap=malloc,--wrap=calloc -o $@ -lm -pthread

.PHONY: regen-numz-root-workspace
regen-numz-root-workspace: $(BUILD_DIR)/gen_numz_root_workspace
	@set -e; \
	root_workspace_output="$(BUILD_DIR)/numz_root_workspace_data.inc"; \
	"$<" > "$$root_workspace_output"; \
	if cmp -s "$$root_workspace_output" src/number/numz/internal/numz_root_workspace_data.inc; then \
	    rm -- "$$root_workspace_output"; \
	else \
	    mv -- "$$root_workspace_output" src/number/numz/internal/numz_root_workspace_data.inc; \
	fi

$(BUILD_DIR)/test_numz_modular_power: tests/number/native/numz/test_numz_modular_power.c $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -Wl,--wrap=malloc,--wrap=calloc -o $@ -lm -pthread

$(BUILD_DIR)/test_numz_binomial: tests/number/native/numz/test_numz_binomial.c $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -Wl,--wrap=malloc,--wrap=calloc -o $@ -lm -pthread

$(BUILD_DIR)/test_number_format: tests/number/native/number/test_number_format.c $(PUBLIC_HEADER) tests/tests.db \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_FORMAT_LIBS) -o $@

$(BUILD_DIR)/test_number_printf: tests/number/native/number/test_number_printf.c tests/tests.db tests/include/test_harness.h \
    $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_TEXT_LIBS) -o $@

$(BUILD_DIR)/dms_reference.o: tests/number/native/maths/dms_reference.c tests/number/native/include/dms_reference.h $(PUBLIC_HEADER) | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_number_dms: tests/number/native/number/test_number_dms.c tests/tests.db tests/include/test_harness.h \
    $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_FORMAT_LIBS) -o $@

$(BUILD_DIR)/test_number_dms_readme: tests/number/native/number/test_number_dms_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) -lunistring -lsodium -lm -pthread -o $@

$(BUILD_DIR)/test_clausen_integer_sum: tests/number/native/maths/test_clausen_integer_sum.c tests/tests.db $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/clausen_order_reference.o: tests/number/native/maths/clausen_order_reference.c tests/number/native/include/clausen_order_reference.h $(PUBLIC_HEADER) | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_clausen_order: tests/number/native/maths/test_clausen_order.c tests/tests.db $(BUILD_DIR)/clausen_order_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_order_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/test_clausen_order_complex: tests/number/native/maths/test_clausen_order_complex.c tests/tests.db $(BUILD_DIR)/clausen_order_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_order_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/test_number_clausen_order_readme: tests/number/native/number/test_number_clausen_order_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) -lunistring -lsodium -lm -pthread -o $@

$(BUILD_DIR)/test_number_printf_readme: tests/number/native/number/test_number_printf_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) -lunistring -lsodium -lm -pthread -o $@

$(BUILD_DIR)/test_number_format_first: tests/number/native/number/test_number_format_order.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) -DNUMBER_FIRST=1 $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/test_number_format_last: tests/number/native/number/test_number_format_order.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) -DNUMBER_FIRST=0 $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/test_number_format_first $(BUILD_DIR)/test_number_format_last \
    $(BUILD_DIR)/test_zeta $(BUILD_DIR)/test_number_constants: $(NUMBER_REFERENCE_LIBRARY)

$(BUILD_DIR)/test_number_readme: tests/number/native/number/test_number_readme.c $(PUBLIC_HEADER) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

bench-reference-format-run: $(BUILD_DIR)/test_number_format_first $(BUILD_DIR)/test_number_format_last
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_format_first
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_format_last

test-format: $(BUILD_DIR)/test_number_format $(BUILD_DIR)/test_number_readme
test-format: $(BUILD_DIR)/test_number_math_readme $(BUILD_DIR)/test_number_constants_readme
test-format: $(BUILD_DIR)/test_number_hurwitz_readme $(BUILD_DIR)/test_number_display_readme
test-format: $(BUILD_DIR)/test_number_beta_complex_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_format
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_math_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_beta_complex_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_constants_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_display_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_hypergeometric_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_observations_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_qfloat_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_bessel_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_struve_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_decimal_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_qdigamma_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_zeta_pair_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_hurwitz_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_hurwitz_inverse_readme

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/test_numz_div_recursive: tests/number/native/numz/test_numz_div_recursive.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/numz_test_access.o: src/number/numz/numz.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) $(NUMZ_STORAGE_HEADER) $(NATIVE_BUILD_RULES) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -DMARS_NUMZ_TEST_FIXTURES $(NUMZ_NATIVE_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_storage_test_access.o: src/number/numz/numz_storage.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) $(NUMZ_STORAGE_HEADER) $(NATIVE_BUILD_RULES) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -DMARS_NUMZ_TEST_FIXTURES $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_numz_bounds: tests/number/native/numz/test_numz_bounds.c $(INTERNAL_HEADERS) $(BUILD_DIR)/numz_test_access.o $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/numz_test_access.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_storage: tests/number/native/numz/test_numz_storage.c $(INTERNAL_HEADERS) $(BUILD_DIR)/numz_test_access.o $(BUILD_DIR)/numz_storage_test_access.o $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/numz_test_access.o $(BUILD_DIR)/numz_storage_test_access.o $(LIBRARY) -Wl,--wrap=malloc,--wrap=calloc,--wrap=free -o $@ -lm -pthread

$(BUILD_DIR)/test_numz_support.o: tests/number/native/numz/test_numz_support.c tests/number/native/numz/include/test_numz_support.h include/number-t.h src/number/numz/internal/numz_arena.h $(NATIVE_BUILD_RULES) | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/mars_test_%.o: tests/test_harness/test_harness_%.c tests/include/test_harness.h \
    tests/include/test_harness_adapter.h tests/test_harness/test_harness_internal.h
	@mkdir -p $(dir $@)
	$(CC) -D_GNU_SOURCE -Itests/include $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_number_api: tests/number/native/number/test_number_api.c $(PUBLIC_HEADER) tests/include/test_harness.h \
    $(MARS_TEST_CORE_OBJECTS) $(LIBRARY)
	$(CC) $(MARS_CPPFLAGS) -Iinclude -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -o $@ -lm -pthread

$(BUILD_DIR)/test_number_dispatch: tests/number/native/number/test_number_dispatch.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -o $@ -lm -pthread

$(BUILD_DIR)/test_numz: tests/number/native/numz/test_numz.c include/number-t.h tests/number/native/numz/include/test_numz_support.h $(BUILD_DIR)/test_numz_support.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_gcd: tests/number/native/numz/test_numz_gcd.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) tests/number/native/numz/include/test_numz_support.h $(BUILD_DIR)/test_numz_support.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_words: tests/number/native/numz/test_numz_words.c $(WORD_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_multiply: tests/number/native/numz/test_numz_multiply.c include/number-t.h src/number/numz/internal/numz_multiply.h tests/number/native/numz/include/test_numz_support.h $(BUILD_DIR)/test_numz_support.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_multiply_fft: tests/number/native/numz/test_numz_multiply_fft.c $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_multiply_fft_methods: tests/number/native/numz/test_numz_multiply_fft_methods.c $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMZ_MULTIPLY_FFT_NATIVE) $(CFLAGS) $< $(LIBRARY) -o $@ -lm -pthread

$(BUILD_DIR)/test_numz_multiply_fft_fermat: tests/number/native/numz/test_numz_multiply_fft_fermat.c $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_multiply_fft_fermat_mod: tests/number/native/numz/test_numz_multiply_fft_fermat_mod.c $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_div: tests/number/native/numz/test_numz_div.c include/number-t.h $(WORD_HEADER) tests/number/native/numz/include/test_numz_support.h $(BUILD_DIR)/test_numz_support.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMZ_SHORT_DIVIDE_NATIVE) $(CFLAGS) $< $(BUILD_DIR)/test_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_arena: tests/number/native/numz/test_numz_arena.c include/number-t.h src/number/numz/internal/numz_arena.h $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

bench-reference-tests-run: $(BUILD_DIR)/test_number_api $(BUILD_DIR)/test_number_dispatch $(BUILD_DIR)/test_numz_gcd $(BUILD_DIR)/test_numz $(BUILD_DIR)/test_numz_words $(BUILD_DIR)/test_numz_multiply $(BUILD_DIR)/test_numz_div $(BUILD_DIR)/test_numz_arena $(BUILD_DIR)/test_numz_text $(BUILD_DIR)/test_integer_families $(BUILD_DIR)/test_number_primitives $(BUILD_DIR)/test_numz_root $(BUILD_DIR)/test_numz_modular_word $(BUILD_DIR)/test_number_scope $(BUILD_DIR)/test_number_modular $(BUILD_DIR)/test_numz_sequences $(BUILD_DIR)/test_numz_div_recursive $(BUILD_DIR)/test_numz_bounds
	$(TEST_RUNNER) $(BUILD_DIR)/test_bench_measure
	$(TEST_RUNNER) $(BUILD_DIR)/test_hypergeometric
	$(TEST_RUNNER) $(BUILD_DIR)/test_observations
	$(TEST_RUNNER) $(BUILD_DIR)/test_display
	$(TEST_RUNNER) $(BUILD_DIR)/test_display_math
	$(TEST_RUNNER) $(BUILD_DIR)/test_binary64
	$(TEST_RUNNER) $(BUILD_DIR)/test_qfloat
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_api
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_scope
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_dispatch
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_text
	$(TEST_RUNNER) $(BUILD_DIR)/test_integer_families
	$(TEST_RUNNER) $(BUILD_DIR)/test_integer_extensions
	$(TEST_RUNNER) $(BUILD_DIR)/test_numq
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_fractions
	$(TEST_RUNNER) $(BUILD_DIR)/test_random
	$(TEST_RUNNER) $(BUILD_DIR)/test_random_normal
	$(TEST_RUNNER) $(BUILD_DIR)/test_numf
	$(TEST_RUNNER) $(BUILD_DIR)/test_numr_numc
	$(TEST_RUNNER) $(BUILD_DIR)/test_elementary
	$(TEST_RUNNER) $(BUILD_DIR)/test_public_maths
	$(TEST_RUNNER) $(BUILD_DIR)/test_circular
	$(TEST_RUNNER) $(BUILD_DIR)/test_waveform
	$(TEST_RUNNER) $(BUILD_DIR)/test_polynomial
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_constants
	$(TEST_RUNNER) $(BUILD_DIR)/test_exact_math
	$(TEST_RUNNER) $(BUILD_DIR)/test_polylog
	$(TEST_RUNNER) $(BUILD_DIR)/test_polylog_integer
	$(TEST_RUNNER) $(BUILD_DIR)/test_sum_work
	$(TEST_RUNNER) $(BUILD_DIR)/test_hurwitz
	$(TEST_RUNNER) $(BUILD_DIR)/test_hurwitz_inverse
	$(TEST_RUNNER) $(BUILD_DIR)/test_inverse_reference
	$(TEST_RUNNER) $(BUILD_DIR)/test_inverse_routes
	$(TEST_RUNNER) $(BUILD_DIR)/test_reciprocal_forwards
	$(TEST_RUNNER) $(BUILD_DIR)/test_binomial
	$(TEST_RUNNER) $(BUILD_DIR)/test_norm
	$(TEST_RUNNER) $(BUILD_DIR)/test_stirling
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma cold
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_gamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma_inc
	$(TEST_RUNNER) $(BUILD_DIR)/test_beta
	$(TEST_RUNNER) $(BUILD_DIR)/test_beta_density
	$(TEST_RUNNER) $(BUILD_DIR)/test_probability
	$(TEST_RUNNER) $(BUILD_DIR)/test_error
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_error
	$(TEST_RUNNER) $(BUILD_DIR)/test_error_inverse
	NUMBER_COMPLEX_TAIL_FIXTURE=tests/number/native/fixtures/error_inverse_tail.db $(TEST_RUNNER) $(BUILD_DIR)/test_complex_error_inverse
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_original
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_threads
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_mills
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_density
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_tail
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_modular
	$(TEST_RUNNER) $(BUILD_DIR)/test_roots
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma_derivatives
	$(TEST_RUNNER) $(BUILD_DIR)/test_exponential_range
	$(TEST_RUNNER) $(BUILD_DIR)/test_polygamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_named_circular
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_modular_power
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_sequences
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_binomial
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_primitives
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_root
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_modular_word
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_gcd
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_bounds
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_storage
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_words
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_shift
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_multiply
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_multiply_fft_methods
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_multiply_fft
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_multiply_fft_fermat
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_multiply_fft_fermat_mod
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_div
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_div_recursive
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_arena
	NUMBER_TEST_ARENA=1 $(TEST_RUNNER) $(BUILD_DIR)/test_numz
	NUMBER_TEST_ARENA=1 $(TEST_RUNNER) $(BUILD_DIR)/test_numz_multiply
	NUMBER_TEST_ARENA=1 $(TEST_RUNNER) $(BUILD_DIR)/test_numz_div
	NUMBER_TEST_ARENA=1 $(TEST_RUNNER) $(BUILD_DIR)/test_numz_gcd

.PHONY: test-memory
bench-reference-tests-run: $(BUILD_DIR)/test_numz_modular_power $(BUILD_DIR)/test_numz_binomial $(BUILD_DIR)/test_numz_multiply_fft $(BUILD_DIR)/test_numz_multiply_fft_methods
bench-reference-tests-run: $(BUILD_DIR)/test_numz_multiply_fft_fermat $(BUILD_DIR)/test_numz_multiply_fft_fermat_mod
bench-reference-tests-run: $(BUILD_DIR)/test_numz_shift
bench-reference-tests-run: $(BUILD_DIR)/test_numz_storage
test-memory:
	$(MAKE) -f tests/number/native/Makefile -j1 bench-reference-tests test-format bench-reference-format TEST_RUNNER='valgrind --tool=memcheck --error-exitcode=99 --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=definite,indirect,possible --track-origins=yes'

OPERATION ?= mul
bench-integer: bench-reference-tests $(BUILD_DIR)/bench_integer
	$(BUILD_DIR)/bench_integer $(OPERATION)

GCD_SHAPE ?= 4 4
bench-gcd: bench-reference-tests $(BUILD_DIR)/bench_integer
	$(BUILD_DIR)/bench_integer gcd shape $(GCD_SHAPE)

GCD_WORDS ?=
bench-gcd-wide: bench-reference-tests $(BUILD_DIR)/bench_gcd
	$(BUILD_DIR)/bench_gcd $(GCD_WORDS)

DIVIDE_WORDS ?=
bench-div: bench-reference-tests $(BUILD_DIR)/bench_divide
	$(BUILD_DIR)/bench_divide $(DIVIDE_WORDS)

DIVIDE_SHAPE ?= 2 2
bench-div-multi: bench-reference-tests $(BUILD_DIR)/bench_divide_multi
	$(BUILD_DIR)/bench_divide_multi $(DIVIDE_SHAPE)

show-backend:
	@printf 'Compiler target: %s\nWord backend: %s\nBuild directory: %s\n' '$(TARGET_MACHINE)' '$(BACKEND)' '$(BUILD_DIR)'

$(BUILD_DIR)/test_zeta: tests/number/native/maths/test_zeta.c tests/tests.db src/number/internal/number_zeta_inverse.h \
    src/number/internal/number_zeta.h bench/number/reference/internal/number_oracle_internal.h $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) $(PFQ_FIXTURE_SQL_LIBS) -o $@

.PHONY: test-zeta
test-zeta: $(BUILD_DIR)/test_zeta
	$(TEST_RUNNER) $(BUILD_DIR)/test_zeta

clean:
	$(RM) -r "$(BUILD_DIR)"

$(BUILD_DIR)/test_public_maths: tests/number/native/maths/test_public_maths.c $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_inverse_routes: tests/number/native/maths/test_inverse_routes.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_reciprocal_forwards: tests/number/native/maths/test_reciprocal_forwards.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_integral_rounding: tests/number/native/maths/test_integral_rounding.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_integral_rounding_threads: tests/number/native/maths/test_integral_rounding_threads.c $(PUBLIC_HEADER) \
    tests/number/native/include/thread_fixture.h tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/thread_fixtures.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/thread_fixtures.o $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/test_decimal_rounding: tests/number/native/maths/test_decimal_rounding.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_number_rounding_readme: tests/number/native/number/test_number_rounding_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

.PHONY: test-integral-rounding
test-integral-rounding: $(BUILD_DIR)/test_integral_rounding $(BUILD_DIR)/test_integral_rounding_threads $(BUILD_DIR)/test_number_rounding_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_integral_rounding
	$(TEST_RUNNER) $(BUILD_DIR)/test_integral_rounding_threads
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_rounding_readme

.PHONY: test-decimal-rounding
test-decimal-rounding: $(BUILD_DIR)/test_decimal_rounding $(BUILD_DIR)/test_number_rounding_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_decimal_rounding
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_rounding_readme

.PHONY: test-reciprocal-routes
test-reciprocal-routes: $(BUILD_DIR)/test_inverse_routes $(BUILD_DIR)/test_reciprocal_forwards
	$(TEST_RUNNER) $(BUILD_DIR)/test_inverse_routes
	$(TEST_RUNNER) $(BUILD_DIR)/test_reciprocal_forwards

.PHONY: test-public-maths
test-public-maths: $(BUILD_DIR)/test_public_maths
	$(TEST_RUNNER) $(BUILD_DIR)/test_public_maths

$(BUILD_DIR)/test_circular: tests/number/native/maths/test_circular.c tests/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

.PHONY: test-circular
test-circular: $(BUILD_DIR)/test_circular
	$(TEST_RUNNER) $(BUILD_DIR)/test_circular

$(BUILD_DIR)/test_polylog: tests/number/native/maths/test_polylog.c tests/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-polylog
test-polylog: $(BUILD_DIR)/test_polylog
	$(TEST_RUNNER) $(BUILD_DIR)/test_polylog

$(BUILD_DIR)/test_geometry: tests/number/native/maths/test_geometry.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-geometry
test-geometry: $(BUILD_DIR)/test_geometry
	$(TEST_RUNNER) $(BUILD_DIR)/test_geometry

$(BUILD_DIR)/test_paired: tests/number/native/maths/test_paired.c tests/tests.db $(LIBRARY)
	$(CC) $(CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_complex_exp: tests/number/native/maths/test_complex_exp.c tests/number/native/include/numeric_fixture.h tests/tests.db \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-complex-exp
test-complex-exp: $(BUILD_DIR)/test_complex_exp
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_exp

$(BUILD_DIR)/test_moderate_pairs: tests/number/native/maths/test_moderate_pairs.c tests/number/native/include/numeric_fixture.h tests/tests.db \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-moderate-pairs
test-moderate-pairs: $(BUILD_DIR)/test_moderate_pairs
	$(TEST_RUNNER) $(BUILD_DIR)/test_moderate_pairs

.PHONY: test-paired
test-paired: $(BUILD_DIR)/test_paired
	$(TEST_RUNNER) $(BUILD_DIR)/test_paired

$(BUILD_DIR)/test_number_constants: tests/number/native/number/test_number_constants.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

.PHONY: test-constants
test-constants: $(BUILD_DIR)/test_number_constants
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_constants

$(BUILD_DIR)/test_inverse_reference: tests/number/native/maths/test_inverse_reference.c bench/number/native/include/bench_inverse_reference.h $(BUILD_DIR)/bench_inverse_reference.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_inverse_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-inverse-reference
test-inverse-reference: $(BUILD_DIR)/test_inverse_reference
	$(TEST_RUNNER) $(BUILD_DIR)/test_inverse_reference

$(BUILD_DIR)/test_number_math_readme: tests/number/native/number/test_number_math_readme.c $(PUBLIC_HEADER) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

$(BUILD_DIR)/test_number_beta_complex_readme: tests/number/native/number/test_number_beta_complex_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

$(BUILD_DIR)/test_number_polygamma_complex_readme: tests/number/native/number/test_number_polygamma_complex_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

$(BUILD_DIR)/test_number_constants_readme: tests/number/native/number/test_number_constants_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

.PHONY: test-constants-readme
test-constants-readme: $(BUILD_DIR)/test_number_constants_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_constants_readme


$(BUILD_DIR)/test_li: tests/number/native/maths/test_li.c $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_li_original: tests/number/native/maths/test_li_original.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/expint_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/expint_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_li_complex: tests/number/native/maths/test_li_complex.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/expint_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/expint_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-logint
bench-reference-tests-run: test-logint
test-logint: $(BUILD_DIR)/test_li $(BUILD_DIR)/test_li_original $(BUILD_DIR)/test_li_complex
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER_LI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_li; \
	    NUMBER_LI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_li_original; \
	    NUMBER_LI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_li_complex; \
	done

$(BUILD_DIR)/test_li_roots: tests/number/native/maths/test_li_roots.c $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-logint-roots
bench-reference-tests-run: test-logint-roots
test-logint-roots: $(BUILD_DIR)/test_li_roots
	@set -e; for precision in 53 64 106 256 6656; do \
	    NUMBER_LI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_li_roots; \
	done

$(BUILD_DIR)/invexpint_reference.o: tests/number/native/maths/invexpint_reference.c tests/number/native/include/invexpint_reference.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/invexpint_complex_reference.o: tests/number/native/maths/invexpint_complex_reference.c tests/number/native/include/invexpint_complex_reference.h tests/number/native/include/expint_reference.h tests/number/native/include/invexpint_reference.h | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_complex_invexpint: tests/number/native/maths/test_complex_invexpint.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/invexpint_complex_reference.o $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invexpint_complex_reference.o $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_number_complex_inverse_readme: tests/number/native/number/test_number_complex_inverse_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

.PHONY: test-complex-invexpint
bench-reference-tests-run: test-complex-invexpint
test-complex-invexpint: $(BUILD_DIR)/test_complex_invexpint
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_invexpint

$(BUILD_DIR)/test_expint_inverse: tests/number/native/maths/test_expint_inverse.c $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_expint_inverse_axis: tests/number/native/maths/test_expint_inverse_axis.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_number_inverse_axis_readme: tests/number/native/number/test_number_inverse_axis_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

.PHONY: test-expint-inverse-axis
bench-reference-tests-run: test-expint-inverse-axis
test-expint-inverse-axis: $(BUILD_DIR)/test_expint_inverse_axis
	@set -e; for precision in 53 106 128 256; do \
	    NUMBER_INVERSE_AXIS_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_inverse_axis; \
	    NUMBER_INVERSE_AXIS_STORED=1 NUMBER_INVERSE_AXIS_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_inverse_axis; \
	done

.PHONY: test-expint-inverse
bench-reference-tests-run: test-expint-inverse
test-expint-inverse: $(BUILD_DIR)/test_expint_inverse
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER_INVEXPINT_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_inverse; \
	done

$(BUILD_DIR)/test_sinc: tests/number/native/maths/test_sinc.c $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_sinc_complex: tests/number/native/maths/test_sinc_complex.c $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_sinc_original: tests/number/native/maths/test_sinc_original.c $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-sinc
bench-reference-tests-run: test-sinc
test-sinc: $(BUILD_DIR)/test_sinc $(BUILD_DIR)/test_sinc_complex $(BUILD_DIR)/test_sinc_original
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER_SINC_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_sinc; \
	    NUMBER_SINC_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_sinc_complex; \
	    NUMBER_SINC_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_sinc_original; \
	done

$(BUILD_DIR)/test_numf_nearest: tests/number/native/numf/test_numf_nearest.c tests/number/native/include/root_capture_fixture.h tests/tests.db \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-nearest-integer
bench-reference-tests-run: test-nearest-integer
test-nearest-integer: $(BUILD_DIR)/test_numf_nearest
	$(TEST_RUNNER) $(BUILD_DIR)/test_numf_nearest

$(BUILD_DIR)/invsinc_reference.o: tests/number/native/maths/invsinc_reference.c tests/number/native/include/invsinc_reference.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_sinc_inverse: tests/number/native/maths/test_sinc_inverse.c $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/check_reference_values: bench/number/native/number/check_reference_values.c $(BUILD_DIR)/bench_reference_values.o $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_reference_values.o $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/test_sinc_inverse_rounding: tests/number/native/maths/test_sinc_inverse_rounding.c $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/lambert_w_reference.o: tests/number/native/maths/lambert_w_reference.c tests/number/native/include/lambert_w_reference.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_lambert_w: tests/number/native/maths/test_lambert_w.c $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_lambert_w_rounding: tests/number/native/maths/test_lambert_w_rounding.c $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-sinc-inverse
bench-reference-tests-run: test-sinc-inverse
test-sinc-inverse: $(BUILD_DIR)/test_sinc_inverse $(BUILD_DIR)/test_sinc_inverse_rounding
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER_INVSINC_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_sinc_inverse; \
	    NUMBER_INVSINC_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_sinc_inverse_rounding; \
	done

.PHONY: test-lambert-w
bench-reference-tests-run: test-lambert-w
test-lambert-w: $(BUILD_DIR)/test_lambert_w $(BUILD_DIR)/test_lambert_w_rounding
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER_LAMBERT_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_lambert_w; \
	    NUMBER_LAMBERT_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_lambert_w_rounding; \
	done

$(BUILD_DIR)/lambert_complex_reference.o: tests/number/native/maths/lambert_complex_reference.c tests/number/native/include/lambert_complex_reference.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_lambert_complex: tests/number/native/maths/test_lambert_complex.c $(BUILD_DIR)/lambert_complex_reference.o $(BUILD_DIR)/lambert_branch_reference.o $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/lambert_complex_reference.o $(BUILD_DIR)/lambert_branch_reference.o $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-lambert-complex
bench-reference-tests-run: test-lambert-complex
test-lambert-complex: $(BUILD_DIR)/test_lambert_complex
	$(TEST_RUNNER) $(BUILD_DIR)/test_lambert_complex

$(BUILD_DIR)/lambert_branch_reference.o: tests/number/native/maths/lambert_branch_reference.c tests/number/native/include/lambert_branch_reference.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_lambert_branches: tests/number/native/maths/test_lambert_branches.c $(BUILD_DIR)/lambert_branch_reference.o $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/lambert_branch_reference.o $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-lambert-branches
bench-reference-tests-run: test-lambert-branches
test-lambert-branches: $(BUILD_DIR)/test_lambert_branches
	NUMBER_LAMBERT_BRANCH_FRONTEND=1 $(TEST_RUNNER) $(BUILD_DIR)/test_lambert_branches

$(BUILD_DIR)/dilog_reference.o: tests/number/native/maths/dilog_reference.c tests/number/native/include/dilog_reference.h
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/clausen_reference.o: tests/number/native/maths/clausen_reference.c tests/number/native/include/clausen_reference.h
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/clausen_inverse_reference.o: tests/number/native/maths/clausen_inverse_reference.c tests/number/native/include/clausen_reference.h
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_grid_product: tests/number/native/maths/test_grid_product.c $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_clausen: tests/number/native/maths/test_clausen.c $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_clausen_inverse: tests/number/native/maths/test_clausen_inverse.c $(BUILD_DIR)/clausen_inverse_reference.o $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_inverse_reference.o $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_clausen_inverse_public: tests/number/native/maths/test_clausen_inverse_public.c $(BUILD_DIR)/clausen_inverse_reference.o $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_inverse_reference.o $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_dilog_public: tests/number/native/maths/test_dilog_public.c $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_complex_dilog: tests/number/native/maths/test_complex_dilog.c $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_dilog: tests/number/native/maths/test_dilog.c $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_dilog_inverse: tests/number/native/maths/test_dilog_inverse.c $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_complex_dilog_inverse: tests/number/native/maths/test_complex_dilog_inverse.c $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/polylog_integer_reference.o: tests/number/native/maths/polylog_integer_reference.c tests/number/native/include/polylog_integer_reference.h $(PUBLIC_HEADER) | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_polylog_integer: tests/number/native/maths/test_polylog_integer.c tests/tests.db $(BUILD_DIR)/polylog_integer_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/polylog_integer_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/test_number_polylog_integer_readme: tests/number/native/number/test_number_polylog_integer_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) -lunistring -lsodium -lm -pthread -o $@

.PHONY: test-polylog-integer
test-polylog-integer: $(BUILD_DIR)/test_polylog_integer
	$(TEST_RUNNER) $(BUILD_DIR)/test_polylog_integer

$(BUILD_DIR)/test_polylog_integer_coefficients: tests/number/native/maths/test_polylog_integer_coefficients.c tests/tests.db \
    tests/number/native/include/numeric_fixture.h $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/test_hurwitz: tests/number/native/maths/test_hurwitz.c tests/tests.db $(BUILD_DIR)/hurwitz_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/hurwitz_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/hurwitz_reference.o: tests/number/native/maths/hurwitz_reference.c tests/number/native/include/hurwitz_reference.h $(PUBLIC_HEADER) | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_number_hurwitz_readme: tests/number/native/number/test_number_hurwitz_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) -lunistring -lsodium -lm -pthread -o $@

.PHONY: test-hurwitz
test-hurwitz: $(BUILD_DIR)/test_sum_work $(BUILD_DIR)/test_hurwitz $(BUILD_DIR)/test_hurwitz_inverse $(BUILD_DIR)/test_number_hurwitz_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_sum_work
	$(TEST_RUNNER) $(BUILD_DIR)/test_hurwitz
	$(TEST_RUNNER) $(BUILD_DIR)/test_hurwitz_inverse
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_hurwitz_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number_hurwitz_inverse_readme

$(BUILD_DIR)/test_hurwitz_inverse: tests/number/native/maths/test_hurwitz_inverse.c tests/tests.db $(BUILD_DIR)/hurwitz_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/hurwitz_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/test_number_hurwitz_inverse_readme: tests/number/native/number/test_number_hurwitz_inverse_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) -lunistring -lsodium -lm -pthread -o $@

test-hurwitz: $(BUILD_DIR)/test_number_hurwitz_inverse_readme
test-format: $(BUILD_DIR)/test_number_hurwitz_inverse_readme

$(BUILD_DIR)/lerch_reference.o: tests/number/native/maths/lerch_reference.c tests/number/native/include/lerch_reference.h tests/include/test_numeric_reference.h bench/number/native/include/bench_reference_values.h $(PUBLIC_HEADER)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_lerch: tests/number/native/maths/test_lerch.c tests/tests.db $(BUILD_DIR)/lerch_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lerch_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

.PHONY: test-lerch
test-lerch: $(BUILD_DIR)/test_lerch
	$(TEST_RUNNER) $(BUILD_DIR)/test_lerch

$(BUILD_DIR)/test_number_lerch_readme: tests/number/native/number/test_number_lerch_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_TEXT_LIBS) -o $@

$(BUILD_DIR)/appell_reference.o: tests/number/native/maths/appell_reference.c tests/number/native/include/appell_reference.h tests/number/native/include/appell_family_reference.h tests/include/test_numeric_reference.h bench/number/native/include/bench_reference_values.h $(PUBLIC_HEADER)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_appell_fd: tests/number/native/maths/test_appell_fd.c tests/tests.db $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/test_number_appell_readme: tests/number/native/number/test_number_appell_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_TEXT_LIBS) -o $@

$(BUILD_DIR)/test_appell_family: tests/number/native/maths/test_appell_family.c tests/tests.db $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/test_sum_work: tests/number/native/maths/test_sum_work.c tests/tests.db tests/number/native/include/numeric_fixture.h \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@
