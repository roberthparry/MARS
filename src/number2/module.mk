# Staged build for the independent numerical implementation during the MARS migration.
CC ?= cc
AR ?= ar
CFLAGS ?= -O3 -g -std=gnu11 -Wall -Wextra -Werror
ASFLAGS ?= -g
TEST_RUNNER ?=
MARS_CPPFLAGS := -Iinclude -Itests/include
# include/ is public; src/internal/ belongs to number2's dispatch and value layer.
# The nested numz module shares declaration-only interfaces through its src/internal/.
# Do not add -Isrc/number2/numz: its storage layout is local to the owning implementation.
CPPFLAGS += $(MARS_CPPFLAGS) -Itests/include -Iinclude -Isrc/internal -Isrc/number2/numz/internal -Isrc/number2/numq/internal -Isrc/number2/numf/internal -Isrc/number2/numc/internal
MARS_LIBRARY ?= build/release/libmarscalc.a
MARS_LIBS := -lunistring -lmpfr -lmpc -lgmp -lsodium -lm -pthread
MARS_TEXT_LIBS := -lunistring -lsodium -lm -pthread
MARS_FORMAT_LIBS := $(MARS_TEXT_LIBS) -lgmp
PFQ_FIXTURE_SQL_CPPFLAGS := $(shell pkg-config --cflags sqlcipher)
PFQ_FIXTURE_SQL_LIBS := $(shell pkg-config --libs sqlcipher)
TEST_CPPFLAGS = $(CPPFLAGS) -Itests/include -Itests/number/native/numz/include -Itests/number/native/include
BENCH_CPPFLAGS = $(CPPFLAGS) -Ibench/number/native/include -Ibench/number/native/number2/include -Ibench/number/native/numz/include -Itests/number/native/include
MARS_TEST_CORE_NAMES := runtime text diagnostics
MARS_TEST_CORE_OBJECTS = $(addprefix $(BUILD_DIR)/mars_test_,$(addsuffix .o,$(MARS_TEST_CORE_NAMES)))
TARGET_MACHINE := $(shell $(CC) -dumpmachine)
X86_TARGET := $(if $(findstring linux,$(TARGET_MACHINE)),$(filter x86_64-%,$(TARGET_MACHINE)))
BACKEND ?= $(if $(X86_TARGET),x86_64,c)
BUILD_DIR ?= build/number-native/$(notdir $(firstword $(CC)))/$(TARGET_MACHINE)/$(BACKEND)
NUMZ_NATIVE_CPPFLAGS := $(if $(filter x86_64,$(BACKEND)),\
    -DMARS_NUMZ_SHIFT_VALUE_NATIVE -DMARS_NUMZ_BITS_VALUE_NATIVE \
    -DMARS_NUMZ_SIGN_NATIVE -DMARS_NUMZ_PAIR_NATIVE -DMARS_NUMZ_EXACT_VALUE_NATIVE)
# Portable logical entries retain cache-line alignment when local helpers change emission order.
NUMZ_BITS_CFLAGS := $(if $(and $(filter c,$(BACKEND)),$(X86_TARGET)),-falign-functions=64)

ifeq ($(filter $(BACKEND),c x86_64),)
$(error BACKEND must be c or x86_64)
endif
ifeq ($(BACKEND),x86_64)
ifeq ($(X86_TARGET),)
$(error The assembly backend requires Linux x86_64, not $(TARGET_MACHINE); use BACKEND=c)
endif
endif

WORD_SOURCE := src/number2/numz/numz_words_$(BACKEND).$(if $(filter x86_64,$(BACKEND)),s,c)
SHIFT_SOURCE := src/number2/numz/numz_shift$(if $(filter x86_64,$(BACKEND)),_x86_64.s,.c)
WORD_DIV_SOURCE := src/number2/numz/numz_divide_word_x86_64.s
INTEGER_DIV_SOURCE := src/number2/numz/numz_divide_digit_x86_64.s
NORMALISED_DIV_SOURCE := src/number2/numz/numz_divide_normalised_x86_64.s
CANCEL_DIV_SOURCE := src/number2/numz/numz_divide_cancel_x86_64.s
GCD_PAIR_SOURCE := src/number2/numz/numz_gcd_pair_x86_64.s
GCD_WORD_SOURCE := src/number2/numz/numz_gcd_word_x86_64.s
GCD_PREFIX_SOURCE := src/number2/numz/numz_gcd_prefix_x86_64.s
GCD_MATRIX_SOURCE := src/number2/numz/numz_gcd_matrix_x86_64.s
GCD_RESIDUE_SOURCE := src/number2/numz/numz_gcd_residue_x86_64.s
GCD_PAIR_RESIDUE_SOURCE := src/number2/numz/numz_gcd_pair_residue_x86_64.s
REMAINDER_SOURCE := src/number2/numz/numz_remainder_word_x86_64.s
PAIR_REMAINDER_SOURCE := src/number2/numz/numz_remainder_pair_x86_64.s
ROOT_SOURCE := src/number2/numz/numz_root_$(BACKEND).$(if $(filter x86_64,$(BACKEND)),s,c)
MODULAR_POWER_WORD_SOURCE := src/number2/numz/numz_modular_power_word_x86_64.s
MODULAR_PAIR_SOURCE := src/number2/numz/numz_modular_pair_x86_64.s
MODULAR_REDUCE_SOURCE := src/number2/numz/numz_modular_reduce_x86_64.s
ARITHMETIC_SOURCE := src/number2/number2_arithmetic_$(BACKEND).$(if $(filter x86_64,$(BACKEND)),s,c)
NUMZ_ARITHMETIC_SOURCE := src/number2/numz/numz_arithmetic_$(BACKEND).$(if $(filter x86_64,$(BACKEND)),s,c)
# Common algorithm families keep their selected native/portable kernels separate.
OBJECT_NAMES := numz numz_storage numz_words numz_multiply numz_multiply_toom numz_divide
OBJECT_NAMES += number2 numz_gcd numz_word_constants numz_text number2_string number2_format
OBJECT_NAMES += number2_format_printf
OBJECT_NAMES += number2_format_dms
OBJECT_NAMES += number2_integer number2_bits number2_powers number2_modular number2_sequences
OBJECT_NAMES += number2_primes number2_division number2_roots number2_number_theory
OBJECT_NAMES += number2_conversion number2_random numz_modular_secure number2_primitive
OBJECT_NAMES += number2_random_normal
OBJECT_NAMES += number2_observations
OBJECT_NAMES += number2_bessel
OBJECT_NAMES += numf_bessel
OBJECT_NAMES += numc_bessel
OBJECT_NAMES += number2_zeta numf_zeta_data number_zeta_index
OBJECT_NAMES += number2_hurwitz
OBJECT_NAMES += number2_hurwitz_inverse numf_hurwitz_inverse
OBJECT_NAMES += number2_lerch numc_lerch
OBJECT_NAMES += number2_lambert_sum numc_lambert_sum numf_lambert_sum
OBJECT_NAMES += number2_appell numc_appell numc_appell_family numc_appell_grid
OBJECT_NAMES += number2_primitive_kernels numz_root_seed numz_root numz_root_bounded
OBJECT_NAMES += numz_modular_word numz_modular_power
OBJECT_NAMES += number2_scope numz_gcdext numz_hgcd numz_fibonacci numz_partition numz_products
OBJECT_NAMES += numz_bits numz_shift numz_multiply_fft numz_multiply_fft_fermat
OBJECT_NAMES += numq numq_text number2_rational number2_fraction
OBJECT_NAMES += number2_round_decimal
OBJECT_NAMES += numq_multiply_words
OBJECT_NAMES += number2_precision numf
OBJECT_NAMES += numf_arithmetic
OBJECT_NAMES += numf_decimal
OBJECT_NAMES += numf_round_decimal
OBJECT_NAMES += number2_qdigamma numf_qdigamma
OBJECT_NAMES += numc_qdigamma
OBJECT_NAMES += numf_convert
OBJECT_NAMES += numf_root_refine
OBJECT_NAMES += numf_norm
OBJECT_NAMES += numf_gamma numf_gamma_fixed numf_beta numf_bernoulli numf_polygamma numf_polygamma_order
OBJECT_NAMES += numf_gamma_series numc_beta_series
OBJECT_NAMES += numf_periodic
OBJECT_NAMES += numc_beta
OBJECT_NAMES += numf_polygamma_fixed numf_polygamma_recur
OBJECT_NAMES += numf_mixed
OBJECT_NAMES += numf_maths numf_explog numf_trig numf_hyperbolic numf_constants numf_series
OBJECT_NAMES += numf_series_data numf_series_binary
OBJECT_NAMES += numf_error
OBJECT_NAMES += numf_normal_native numf_normal_mills numc_normal_axis
OBJECT_NAMES += numf_error_inverse numf_error_inverse_pair numf_error_inverse_tail
OBJECT_NAMES += numr numc numc_arithmetic numc_zeta
OBJECT_NAMES += numc_zeta_polynomial
OBJECT_NAMES += numc_log_exact
OBJECT_NAMES += number2_numeric number2_numeric_text number2_maths number2_constants numc_maths
OBJECT_NAMES += number2_circular
OBJECT_NAMES += number2_error numc_error
OBJECT_NAMES += numc_error_inverse numc_error_tail
OBJECT_NAMES += number2_geometry
OBJECT_NAMES += number2_waveform
OBJECT_NAMES += number2_polynomial
OBJECT_NAMES += number2_polylog
OBJECT_NAMES += number2_polylog_integer numc_polylog
OBJECT_NAMES += number2_hypergeometric number2_hypergeometric_short number2_hypergeometric_fixed
OBJECT_NAMES += number2_expint numf_expint numf_expint_asympt numf_expint_unit numc_expint numc_expint_inverse
OBJECT_NAMES += numf_expint_short numf_expint_data numf_expint_grid
OBJECT_NAMES += number2_logint numf_logint_short numf_log_short numf_logint_data
OBJECT_NAMES += numf_expint_inverse
OBJECT_NAMES += number2_sinc numf_sinc numc_sinc
OBJECT_NAMES += numf_sinc_inverse
OBJECT_NAMES += number2_lambert numf_lambert_w numc_lambert_w
OBJECT_NAMES += numf_dilog numf_dilog_real numc_dilog
OBJECT_NAMES += numf_dilog_inverse
OBJECT_NAMES += numc_dilog_inverse
OBJECT_NAMES += number2_clausen numf_clausen numc_clausen numf_clausen_inverse numc_clausen_inverse
OBJECT_NAMES += numf_clausen_order numf_clausen_fourier numf_polylog_integer numc_clausen_order
OBJECT_NAMES += number2_gamma numc_gamma
OBJECT_NAMES += numc_polygamma
OBJECT_NAMES += number2_gamma_inc numf_gamma_inc numf_gamma_inc_short numf_gamma_inc_fixed numc_gamma_inc
OBJECT_NAMES += numc_gamma_inc_short
OBJECT_NAMES += number2_beta_density numf_beta_density numc_beta_density
OBJECT_NAMES += number2_probability numf_probability
OBJECT_NAMES += numc_probability
OBJECT_NAMES += numf_qfloat_basic numf_qfloat_tables
OBJECT_NAMES += numz_multiply_fft_fermat_mod number2_arithmetic numz_arithmetic
ifeq ($(BACKEND),x86_64)
OBJECT_NAMES += numz_divide_digit numz_divide_normalised numz_divide_word numz_divide_cancel
OBJECT_NAMES += numz_gcd_pair numz_gcd_word numz_gcd_prefix numz_gcd_matrix
OBJECT_NAMES += numz_gcd_residue numz_gcd_pair_residue numz_remainder_word numz_remainder_pair
OBJECT_NAMES += numz_modular_power_word numz_modular_pair numz_modular_reduce
OBJECT_NAMES += numz_multiply_basecase numz_shift_value numz_bits_value numz_bits_signed
OBJECT_NAMES += numz_words_combine
OBJECT_NAMES += numz_bits_positive numz_symbols numz_multiply_fft_x86_64 number2_native
OBJECT_NAMES += number2_probability_native
OBJECT_NAMES += numf_arithmetic_native numf_integral_native
else
OBJECT_NAMES += numz_divide_c numz_gcd_c numz_modular_c
endif
OBJECT_NAMES += number2_display
OBJECT_NAMES += number2_special_limits
OBJECTS := $(addprefix $(BUILD_DIR)/,$(addsuffix .o,$(OBJECT_NAMES)))
LIBRARY := $(BUILD_DIR)/libnumber2.a
WORD_HEADER := src/number2/numz/internal/numz_words.h
INTERNAL_HEADERS := $(wildcard src/internal/*.h src/number2/numz/internal/*.h src/number2/numz/*_internal.h src/number2/numq/internal/*.h src/number2/numf/internal/*.h src/number2/numc/internal/*.h)
NUMZ_STORAGE_HEADER := src/number2/numz/numz_storage_internal.h
PUBLIC_HEADER := include/number2-t.h
FORMAT_HEADERS := include/format-t.h include/string-t.h include/attributes-t.h
EXECUTABLES := test_number2_api test_number2_dispatch test_numz_gcd test_numz test_numz_words test_numz_multiply test_numz_div test_numz_arena \
               bench_add bench_integer bench_dual bench_divide bench_divide_multi bench_arena_batch \
               bench_numz bench_words bench_lifecycle
EXECUTABLES += test_numz_text test_number2_format test_number2_format_first test_number2_format_last bench_native bench_text
EXECUTABLES += test_number2_printf test_number2_printf_readme bench_printf
EXECUTABLES += test_number2_dms bench_dms test_number2_dms_readme
EXECUTABLES += test_clausen_integer_sum
EXECUTABLES += test_clausen_order test_clausen_order_complex bench_clausen_order test_number2_clausen_order_readme
EXECUTABLES += test_polylog_integer bench_polylog_integer test_number2_polylog_integer_readme
EXECUTABLES += test_polylog_integer_coefficients
EXECUTABLES += test_hurwitz bench_hurwitz test_sum_work test_number2_hurwitz_readme
EXECUTABLES += test_hurwitz_inverse
EXECUTABLES += test_number2_hurwitz_inverse_readme
EXECUTABLES += test_lerch bench_lerch
EXECUTABLES += test_integer_families
EXECUTABLES += test_number2_primitives
EXECUTABLES += bench_integer_families
EXECUTABLES += test_numz_root
EXECUTABLES += test_numz_modular_word
EXECUTABLES += test_number2_scope
EXECUTABLES += test_number2_modular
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
EXECUTABLES += test_number2_fractions
EXECUTABLES += test_number2_readme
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
EXECUTABLES += test_number2_special_limits_readme
EXECUTABLES += test_lambert_sum test_lambert_sum_public bench_lambert_sum test_number2_lambert_sum_readme bench_nonfinite
EXECUTABLES += test_complex_root test_root_publication test_number2_nonfinite_readme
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
EXECUTABLES += test_hypergeometric test_number2_hypergeometric_readme
EXECUTABLES += bench_hypergeometric
EXECUTABLES += test_observations
EXECUTABLES += test_display test_display_math bench_display test_number2_display_readme
EXECUTABLES += test_binary64
EXECUTABLES += test_qfloat test_number2_qfloat_readme bench_qfloat
EXECUTABLES += test_bessel
EXECUTABLES += test_lommel
EXECUTABLES += test_decimal
EXECUTABLES += test_numf_periodic
EXECUTABLES += test_complex_beta
EXECUTABLES += test_complex_density
EXECUTABLES += test_complex_polygamma bench_polygamma_complex
EXECUTABLES += test_complex_gamma_inverse bench_complex_gamma_inverse test_number2_complex_gamma_inverse_readme
EXECUTABLES += test_number2_polygamma_complex_readme
EXECUTABLES += test_number2_beta_complex_readme
EXECUTABLES += test_qdigamma
EXECUTABLES += test_zeta_pair bench_zeta_pair test_number2_zeta_pair_readme
EXECUTABLES += test_exp_enclosure
EXECUTABLES += test_constant_seeds
EXECUTABLES += test_complex_exp
EXECUTABLES += test_moderate_pairs
EXECUTABLES += bench_source_varying
EXECUTABLES += test_numf_products
EXECUTABLES += bench_qdigamma
EXECUTABLES += test_number2_qdigamma_readme
EXECUTABLES += bench_decimal test_number2_decimal_readme
EXECUTABLES += bench_lommel
EXECUTABLES += test_benchmark_sources
EXECUTABLES += test_number2_bessel_readme
EXECUTABLES += test_number2_struve_readme
EXECUTABLES += bench_bessel
EXECUTABLES += bench_observations test_number2_observations_readme
EXECUTABLES += bench_gamma_complex
EXECUTABLES += bench_beta_complex
EXECUTABLES += bench_gamma_inc
EXECUTABLES += bench_beta_density
EXECUTABLES += test_grid_product bench_grid_product
EXECUTABLES += test_normal_cdf test_normal_cdf_original test_normal_cdf_mills test_normal_cdf_density
EXECUTABLES += test_normal_cdf_tail bench_normal_cdf bench_complex_normal_cdf
EXECUTABLES += test_normal_cdf_threads
EXECUTABLES += test_public_maths test_number2_math_readme bench_elementary
EXECUTABLES += test_inverse_routes test_reciprocal_forwards
EXECUTABLES += test_geometry bench_geometry test_paired bench_paired
EXECUTABLES += test_number2_constants test_number2_constants_readme bench_constants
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
EXECUTABLES += test_expint_inverse_axis bench_expint_inverse_axis test_number2_inverse_axis_readme
EXECUTABLES += test_complex_invexpint
EXECUTABLES += bench_expint_inverse_complex
EXECUTABLES += test_number2_complex_inverse_readme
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
EXECUTABLES += test_number2_rounding_readme bench_rounding bench_decimal_rounding

$(OBJECTS) $(addprefix $(BUILD_DIR)/,$(EXECUTABLES)) $(BUILD_DIR)/test_numz_support.o \
    $(BUILD_DIR)/bench_numz_support.o: $(PUBLIC_HEADER) $(FORMAT_HEADERS) $(INTERNAL_HEADERS)

.DEFAULT_GOAL := all

$(BUILD_DIR)/number2_division.o: src/number2/number2_division.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMBER2_SHIFT_NATIVE) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numq.o: src/number2/numq/numq.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numf.o: src/number2/numf/numf.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMF_PAIR_ROUND_NATIVE -DMARS_NUMF_INTEGRAL_NATIVE) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numf_arithmetic.o: src/number2/numf/numf_arithmetic.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMF_PAIR_NATIVE) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numf_arithmetic_native.o: src/number2/numf/numf_arithmetic_x86_64.s src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/numf_integral_native.o: src/number2/numf/numf_integral_x86_64.s src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/numf_mixed.o: src/number2/numf/numf_mixed.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numf_%.o: src/number2/numf/numf_%.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numr.o: src/number2/numr/numr.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numc.o: src/number2/numc/numc.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numc_%.o: src/number2/numc/numc_%.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numf_qfloat_basic.o: src/qfloat/qfloat_basic.c src/qfloat/qfloat_internal.h src/internal/qfloat_internal.h include/qfloat-t.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Isrc $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numf_qfloat_tables.o: src/qfloat/qfloat_tables.c src/qfloat/qfloat_internal.h src/internal/qfloat_internal.h include/qfloat-t.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Isrc $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numq_multiply_words.o: src/number2/numq/numq_multiply_words.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numq_text.o: src/number2/numq/numq_text.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_rational.o: src/number2/number2_rational.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_fraction.o: src/number2/number2_fraction.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_numq: tests/number/native/numq/test_numq.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@ -pthread

$(BUILD_DIR)/test_numeric_reference.o: tests/number/native/maths/test_numeric_reference.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_nonfinite: tests/number/native/maths/test_nonfinite.c tests/tests.db $(PUBLIC_HEADER) tests/include/test_harness.h \
    tests/number/native/include/root_capture_fixture.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_FORMAT_LIBS) -o $@

$(BUILD_DIR)/special_limits_reference.o: tests/number/native/maths/special_limits_reference.c tests/number/native/include/special_limits_reference.h tests/number/native/include/error_inverse_reference.h
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_special_limits: tests/number/native/maths/test_special_limits.c src/internal/number2_numeric_internal.h \
    tests/tests.db tests/number/native/include/numeric_fixture.h $(PUBLIC_HEADER) tests/include/test_harness.h \
    $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/test_inline_floating: tests/number/native/maths/test_inline_floating.c tests/tests.db tests/number/native/include/numeric_fixture.h \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-special-limits
test: test-special-limits
test-special-limits: $(BUILD_DIR)/test_special_limits
	$(TEST_RUNNER) $(BUILD_DIR)/test_special_limits

$(BUILD_DIR)/numeric_fixtures.o: tests/number/native/maths/numeric_fixtures.c tests/number/native/include/numeric_fixture.h tests/number/native/include/root_capture_fixture.h $(PUBLIC_HEADER)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_gamma_classified: tests/number/native/maths/test_gamma_classified.c tests/tests.db tests/number/native/include/numeric_fixture.h \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/verify_classified_limits: bench/number/native/number2/verify_classified_limits.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/test_gamma_compact: tests/number/native/maths/test_gamma_compact.c tests/tests.db $(PUBLIC_HEADER) \
    tests/number/native/include/root_capture_fixture.h tests/number/native/include/numeric_fixture.h tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/generate_gamma_compact: bench/number/native/number2/generate_gamma_compact.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_special_limits: bench/number/native/number2/generate_special_limits.c tests/tests.db \
    $(BUILD_DIR)/special_limits_reference.o $(BUILD_DIR)/error_inverse_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/special_limits_reference.o $(BUILD_DIR)/error_inverse_reference.o $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_inline_floating: bench/number/native/number2/generate_inline_floating.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_complex_exp: bench/number/native/number2/generate_complex_exp.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_moderate_pairs: bench/number/native/number2/generate_moderate_pairs.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_binary64: bench/number/native/number2/generate_binary64.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_nearest_integer: bench/number/native/number2/generate_nearest_integer.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_polylog_coefficients: bench/number/native/number2/generate_polylog_coefficients.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_nonfinite_references: bench/number/native/number2/generate_nonfinite_references.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -o $@

$(BUILD_DIR)/generate_fraction_domains: bench/number/native/number2/generate_fraction_domains.c tests/tests.db $(MARS_LIBRARY) | $(BUILD_DIR)
	$(CC) $(MARS_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/generate_fraction_arithmetic: bench/number/native/number2/generate_fraction_arithmetic.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -lmpfr -lgmp -o $@

$(BUILD_DIR)/division_fixture.o: tests/number/native/numf/division_fixture.c tests/number/native/include/division_fixture.h | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/verify_division_fixtures: bench/number/native/number2/verify_division_fixtures.c tests/tests.db \
    tests/number/native/include/division_fixture.h $(BUILD_DIR)/division_fixture.o
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/division_fixture.o $(PFQ_FIXTURE_SQL_LIBS) -lgmp -o $@

$(BUILD_DIR)/generate_sum_work: bench/number/native/number2/generate_sum_work.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_threaded_gaussian: bench/number/native/number2/generate_threaded_gaussian.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_constant_seed_checks: bench/number/native/number2/generate_constant_seed_checks.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_stirling_checks: bench/number/native/number2/generate_stirling_checks.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_exp_enclosure_checks: bench/number/native/number2/generate_exp_enclosure_checks.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_exponential_range: bench/number/native/number2/generate_exponential_range.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -lmpfr -lgmp -o $@

$(BUILD_DIR)/thread_fixtures.o: tests/number/native/maths/thread_fixtures.c tests/number/native/include/thread_fixture.h | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_zeta_classified: tests/number/native/maths/test_zeta_classified.c tests/tests.db tests/number/native/include/numeric_fixture.h \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-zeta-limits
test-zeta-limits: $(BUILD_DIR)/test_zeta_classified
	$(TEST_RUNNER) $(BUILD_DIR)/test_zeta_classified

test: test-zeta-limits

$(BUILD_DIR)/bench_zeta_classified: bench/number/native/number2/bench_zeta_classified.c $(PUBLIC_HEADER) $(BUILD_DIR)/bench_measure.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-gamma-limits
test-gamma-limits: $(BUILD_DIR)/test_gamma_classified $(BUILD_DIR)/test_gamma_compact
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma_classified
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma_compact

test: test-gamma-limits

$(BUILD_DIR)/generate_gamma_fixed: bench/number/native/generators/generate_gamma_fixed.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_special_limits: bench/number/native/number2/bench_special_limits.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/special_limits_reference.o $(BUILD_DIR)/error_inverse_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) -Isrc/internal $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/special_limits_reference.o $(BUILD_DIR)/error_inverse_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_gaussian_finite: bench/number/native/number2/bench_gaussian_finite.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/special_limits_reference.o $(BUILD_DIR)/error_inverse_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/special_limits_reference.o $(BUILD_DIR)/error_inverse_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_special_limits_readme: tests/number/native/number2/test_number2_special_limits_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/test_lambert_sum: tests/number/native/maths/test_lambert_sum.c tests/tests.db $(PUBLIC_HEADER) \
    tests/include/test_harness.h tests/number/native/include/root_capture_fixture.h \
    $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/generate_lambert_exact_fixtures: bench/number/native/number2/generate_lambert_exact_fixtures.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lgmp -o $@

$(BUILD_DIR)/lambert_sum_reference.o: tests/number/native/maths/lambert_sum_reference.c tests/number/native/include/lambert_sum_reference.h tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_lambert_sum_public: tests/number/native/maths/test_lambert_sum_public.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/lambert_sum_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lambert_sum_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_lambert_sum: bench/number/native/number2/bench_lambert_sum.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/lambert_sum_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) -Isrc/internal $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lambert_sum_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_lambert_sum_readme: tests/number/native/number2/test_number2_lambert_sum_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_TEXT_LIBS) -o $@

.PHONY: test-lambert-sum
test-lambert-sum: $(BUILD_DIR)/test_lambert_sum $(BUILD_DIR)/test_lambert_sum_public $(BUILD_DIR)/test_number2_lambert_sum_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_lambert_sum
	$(TEST_RUNNER) $(BUILD_DIR)/test_lambert_sum_public
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_lambert_sum_readme

$(BUILD_DIR)/bench_nonfinite: bench/number/native/number2/bench_nonfinite.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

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

$(BUILD_DIR)/bench_root_capture: bench/number/native/number2/bench_root_capture.c tests/number/native/include/root_capture_fixture.h \
    tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/root_capture_fixture.o $(BUILD_DIR)/bench_measure.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/root_capture_fixture.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_exact_circular: tests/number/native/maths/test_exact_circular.c tests/number/native/include/root_capture_fixture.h tests/number/native/include/numeric_fixture.h \
    tests/tests.db $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/bench_exact_circular: bench/number/native/number2/bench_exact_circular.c $(PUBLIC_HEADER) \
    $(BUILD_DIR)/bench_measure.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/generate_exact_circular: bench/number/native/number2/generate_exact_circular.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -lmpfr -lgmp -o $@

.PHONY: test-exact-circular
test: test-exact-circular
test-exact-circular: $(BUILD_DIR)/test_exact_circular
	$(TEST_RUNNER) $(BUILD_DIR)/test_exact_circular

$(BUILD_DIR)/test_bessel_half: tests/number/native/maths/test_bessel_half.c tests/number/native/include/root_capture_fixture.h tests/number/native/include/numeric_fixture.h \
    tests/tests.db $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/bessel_half_reference.o: bench/number/native/number2/bessel_half_reference.c bench/number/native/include/bessel_half_reference.h
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/generate_bessel_half: bench/number/native/number2/generate_bessel_half.c bench/number/native/include/bessel_half_reference.h \
    $(BUILD_DIR)/bessel_half_reference.o
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bessel_half_reference.o -lmpc -lmpfr -lgmp -o $@

.PHONY: test-bessel-half
test: test-bessel-half
test-bessel-half: $(BUILD_DIR)/test_bessel_half
	$(TEST_RUNNER) $(BUILD_DIR)/test_bessel_half

$(BUILD_DIR)/test_numf_root_capture: tests/number/native/numf/test_numf_root_capture.c tests/number/native/include/root_capture_fixture.h \
    tests/tests.db $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-root-boundaries
test: test-root-boundaries
test-root-boundaries: $(BUILD_DIR)/test_root_publication $(BUILD_DIR)/test_complex_root $(BUILD_DIR)/test_complex_root_extreme $(BUILD_DIR)/test_complex_root_dense $(BUILD_DIR)/test_numf_wide_division $(BUILD_DIR)/test_numf_root_capture
	$(TEST_RUNNER) $(BUILD_DIR)/test_root_publication
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_root
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_root_extreme
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_root_dense
	$(TEST_RUNNER) $(BUILD_DIR)/test_numf_wide_division
	$(TEST_RUNNER) $(BUILD_DIR)/test_numf_root_capture

$(BUILD_DIR)/test_number2_nonfinite_readme: tests/number/native/number2/test_number2_nonfinite_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/test_waveform: tests/number/native/maths/test_waveform.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-waveform
test-waveform: $(BUILD_DIR)/test_waveform
	$(TEST_RUNNER) $(BUILD_DIR)/test_waveform

$(BUILD_DIR)/test_polynomial: tests/number/native/maths/test_polynomial.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-polynomial
test-polynomial: $(BUILD_DIR)/test_polynomial
	$(TEST_RUNNER) $(BUILD_DIR)/test_polynomial

$(BUILD_DIR)/test_binomial: tests/number/native/maths/test_binomial.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

.PHONY: test-binomial
test-binomial: $(BUILD_DIR)/test_binomial
	$(TEST_RUNNER) $(BUILD_DIR)/test_binomial

$(BUILD_DIR)/test_norm: tests/number/native/maths/test_norm.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

.PHONY: test-norm
test-norm: $(BUILD_DIR)/test_norm
	$(TEST_RUNNER) $(BUILD_DIR)/test_norm

$(BUILD_DIR)/test_gamma: tests/number/native/maths/test_gamma.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -o $@ -pthread -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc

.PHONY: test-gamma test-gamma-cache test-gamma-derivatives
test-gamma: $(BUILD_DIR)/test_gamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma

test-gamma-cache: $(BUILD_DIR)/test_gamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma cold
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma branch-cold

$(BUILD_DIR)/test_beta: tests/number/native/maths/test_beta.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

$(BUILD_DIR)/beta_density_reference.o: tests/number/native/maths/beta_density_reference.c tests/number/native/include/beta_density_reference.h $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_beta_density: tests/number/native/maths/test_beta_density.c tests/number/native/include/beta_density_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/beta_density_reference.o $(BUILD_DIR)/beta_density_complex_reference.o $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/beta_density_reference.o $(BUILD_DIR)/beta_density_complex_reference.o $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_beta_density: bench/number/native/number2/bench_beta_density.c tests/number/native/include/beta_density_reference.h $(BUILD_DIR)/beta_density_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/beta_density_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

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
	$(CC) $(TEST_CPPFLAGS) -Ibench/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_complex_gamma_inverse: bench/number/native/number2/bench_complex_gamma_inverse.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) -Isrc/internal $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_complex_gamma_inverse_readme: tests/number/native/number2/test_number2_complex_gamma_inverse_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_TEXT_LIBS) -o $@

.PHONY: test-complex-gamma-inverse
test-complex-gamma-inverse: $(BUILD_DIR)/test_complex_gamma_inverse $(BUILD_DIR)/test_number2_complex_gamma_inverse_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_gamma_inverse
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_complex_gamma_inverse_readme

$(BUILD_DIR)/beta_complex_reference.o: tests/number/native/maths/beta_complex_reference.c tests/number/native/include/beta_complex_reference.h tests/number/native/include/gamma_complex_reference.h $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_complex_beta: tests/number/native/maths/test_complex_beta.c tests/number/native/include/beta_complex_reference.h tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-complex-beta
test-complex-beta: $(BUILD_DIR)/test_complex_beta
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_beta

test: test-complex-beta

$(BUILD_DIR)/beta_density_complex_reference.o: tests/number/native/maths/beta_density_complex_reference.c tests/number/native/include/beta_density_reference.h tests/number/native/include/beta_complex_reference.h $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_complex_density: tests/number/native/maths/test_complex_density.c tests/number/native/include/beta_density_reference.h tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/beta_density_complex_reference.o $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/beta_density_complex_reference.o $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-complex-density
test-complex-density: $(BUILD_DIR)/test_complex_density
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_density

test: test-complex-density

$(BUILD_DIR)/polygamma_complex_reference.o: tests/number/native/maths/polygamma_complex_reference.c tests/number/native/include/polygamma_complex_reference.h $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_complex_polygamma: tests/number/native/maths/test_complex_polygamma.c tests/number/native/include/polygamma_complex_reference.h src/internal/number2_numeric_internal.h src/internal/number2_complex_internal.h src/internal/number2_real_internal.h tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-complex-polygamma
test-complex-polygamma: $(BUILD_DIR)/test_complex_polygamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_polygamma

test: test-complex-polygamma

$(BUILD_DIR)/bench_polygamma_complex: bench/number/native/number2/bench_polygamma_complex.c tests/tests.db tests/number/native/include/polygamma_complex_reference.h $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_gamma_complex: bench/number/native/number2/bench_gamma_complex.c tests/number/native/include/gamma_complex_reference.h $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_beta_complex: bench/number/native/number2/bench_beta_complex.c tests/tests.db tests/number/native/include/beta_complex_reference.h tests/number/native/include/beta_density_reference.h $(BUILD_DIR)/beta_density_complex_reference.o $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/beta_density_complex_reference.o $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

.PHONY: test-complex-gamma
test-complex-gamma: $(BUILD_DIR)/test_complex_gamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_gamma

$(BUILD_DIR)/gamma_inc_reference.o: tests/number/native/maths/gamma_inc_reference.c tests/number/native/include/gamma_inc_reference.h tests/number/native/include/gamma_complex_reference.h $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_gamma_inc: tests/number/native/maths/test_gamma_inc.c tests/number/native/include/gamma_inc_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/gamma_inc_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/gamma_inc_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_gamma_inc: bench/number/native/number2/bench_gamma_inc.c tests/number/native/include/gamma_inc_reference.h $(BUILD_DIR)/gamma_inc_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/gamma_inc_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: test-gamma-inc
test-gamma-inc: $(BUILD_DIR)/test_gamma_inc
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma_inc

$(BUILD_DIR)/test_bench_measure: tests/number/native/number2/test_bench_measure.c bench/number/native/include/bench_measure.h \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/bench_measure.o
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include -Ibench/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/bench_measure.o -lm -o $@

.PHONY: test-bench-measure
test-bench-measure: $(BUILD_DIR)/test_bench_measure
	$(TEST_RUNNER) $(BUILD_DIR)/test_bench_measure

test: $(BUILD_DIR)/test_bench_measure

$(BUILD_DIR)/hypergeometric_reference.o: tests/number/native/maths/hypergeometric_reference.c tests/number/native/include/hypergeometric_reference.h tests/tests.db $(BUILD_DIR)/test_numeric_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_hypergeometric: tests/number/native/maths/test_hypergeometric.c tests/number/native/include/hypergeometric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/hypergeometric_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/hypergeometric_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_hypergeometric: bench/number/native/number2/bench_hypergeometric.c tests/number/native/include/hypergeometric_reference.h $(BUILD_DIR)/hypergeometric_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/hypergeometric_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

.PHONY: test-hypergeometric
test-hypergeometric: $(BUILD_DIR)/test_hypergeometric
	$(TEST_RUNNER) $(BUILD_DIR)/test_hypergeometric

$(BUILD_DIR)/test_number2_hypergeometric_readme: tests/number/native/number2/test_number2_hypergeometric_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

test-format: $(BUILD_DIR)/test_number2_hypergeometric_readme

test: $(BUILD_DIR)/test_hypergeometric

$(BUILD_DIR)/observation_fixtures.o: tests/number/native/maths/observation_fixtures.c tests/number/native/include/observation_fixtures.h tests/tests.db | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_observations: tests/number/native/maths/test_observations.c $(BUILD_DIR)/observation_fixtures.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/observation_fixtures.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-observations
test-observations: $(BUILD_DIR)/test_observations
	$(TEST_RUNNER) $(BUILD_DIR)/test_observations

test: $(BUILD_DIR)/test_observations

$(BUILD_DIR)/test_display: tests/number/native/maths/test_display.c tests/tests.db $(PUBLIC_HEADER) $(INTERNAL_HEADERS) \
    tests/number/native/include/thread_fixture.h tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/thread_fixtures.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/thread_fixtures.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/test_display_math: tests/number/native/maths/test_display_math.c tests/tests.db $(PUBLIC_HEADER) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/generate_display_native: bench/number/native/number2/generate_display_native.c tests/tests.db $(MARS_LIBRARY) | $(BUILD_DIR)
	$(CC) -Iinclude $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_display: bench/number/native/number2/bench_display.c tests/tests.db $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_display_readme: tests/number/native/number2/test_number2_display_readme.c $(PUBLIC_HEADER) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

.PHONY: test-display
test-display: $(BUILD_DIR)/test_display $(BUILD_DIR)/test_display_math $(BUILD_DIR)/test_number2_display_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_display
	$(TEST_RUNNER) $(BUILD_DIR)/test_display_math
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_display_readme

test: $(BUILD_DIR)/test_display $(BUILD_DIR)/test_display_math

$(BUILD_DIR)/test_binary64: tests/number/native/maths/test_binary64.c tests/tests.db tests/number/native/include/numeric_fixture.h \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-binary64
test-binary64: $(BUILD_DIR)/test_binary64
	$(TEST_RUNNER) $(BUILD_DIR)/test_binary64

test: $(BUILD_DIR)/test_binary64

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

$(BUILD_DIR)/generate_bessel_native: bench/number/native/number2/generate_bessel_native.c tests/number/native/include/bessel_reference.h \
    tests/number/native/include/bessel_fixture.h $(BUILD_DIR)/bessel_reference.o $(BUILD_DIR)/bessel_second_reference.o \
    $(BUILD_DIR)/bessel_fixtures.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bessel_reference.o $(BUILD_DIR)/bessel_second_reference.o $(BUILD_DIR)/bessel_fixtures.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-bessel
test-bessel: $(BUILD_DIR)/test_bessel
	$(TEST_RUNNER) $(BUILD_DIR)/test_bessel

test: test-bessel

$(BUILD_DIR)/lommel_reference.o: tests/number/native/maths/lommel_reference.c tests/number/native/include/lommel_reference.h
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_lommel: tests/number/native/maths/test_lommel.c tests/number/native/include/lommel_reference.h tests/tests.db $(BUILD_DIR)/lommel_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lommel_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-lommel
test-lommel: $(BUILD_DIR)/test_lommel
	$(TEST_RUNNER) $(BUILD_DIR)/test_lommel

test: test-lommel

$(BUILD_DIR)/decimal_reference.o: tests/number/native/maths/decimal_reference.c tests/number/native/include/decimal_reference.h
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_decimal: tests/number/native/maths/test_decimal.c tests/number/native/include/decimal_reference.h tests/tests.db $(BUILD_DIR)/decimal_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/decimal_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-decimal
test-decimal: $(BUILD_DIR)/test_decimal
	$(TEST_RUNNER) $(BUILD_DIR)/test_decimal

test: test-decimal

$(BUILD_DIR)/qdigamma_reference.o: tests/number/native/maths/qdigamma_reference.c tests/number/native/include/qdigamma_reference.h
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_qdigamma: tests/number/native/maths/test_qdigamma.c tests/number/native/include/qdigamma_reference.h tests/tests.db $(BUILD_DIR)/qdigamma_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/qdigamma_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-qdigamma
test-qdigamma: $(BUILD_DIR)/test_qdigamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_qdigamma

test: test-qdigamma

$(BUILD_DIR)/zeta_pair_reference.o: tests/number/native/maths/zeta_pair_reference.c tests/number/native/include/zeta_pair_reference.h
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_zeta_pair: tests/number/native/maths/test_zeta_pair.c tests/number/native/include/zeta_pair_reference.h tests/tests.db $(BUILD_DIR)/zeta_pair_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/zeta_pair_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_exp_enclosure: tests/number/native/maths/test_exp_enclosure.c tests/number/native/include/numeric_fixture.h tests/tests.db \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/test_constant_seeds: tests/number/native/maths/test_constant_seeds.c tests/number/native/include/numeric_fixture.h tests/tests.db \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/generate_constant_seed: bench/number/native/generators/generate_constant_seed.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/generate_constant_basis: bench/number/native/generators/generate_constant_basis.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_source_varying: bench/number/native/number2/bench_source_varying.c $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: test-zeta-pair
test-zeta-pair: $(BUILD_DIR)/test_zeta_pair
	$(TEST_RUNNER) $(BUILD_DIR)/test_zeta_pair

test: test-zeta-pair

$(BUILD_DIR)/bench_zeta_pair: bench/number/native/number2/bench_zeta_pair.c tests/number/native/include/zeta_pair_reference.h $(BUILD_DIR)/zeta_pair_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/zeta_pair_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_zeta_pair_readme: tests/number/native/number2/test_number2_zeta_pair_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/bench_qdigamma: bench/number/native/number2/bench_qdigamma.c tests/number/native/include/qdigamma_reference.h $(BUILD_DIR)/qdigamma_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/qdigamma_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_decimal: bench/number/native/number2/bench_decimal.c tests/number/native/include/decimal_reference.h $(BUILD_DIR)/decimal_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/decimal_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_decimal_readme: tests/number/native/number2/test_number2_decimal_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

test-format: $(BUILD_DIR)/test_number2_decimal_readme

$(BUILD_DIR)/test_number2_qdigamma_readme: tests/number/native/number2/test_number2_qdigamma_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

test-format: $(BUILD_DIR)/test_number2_qdigamma_readme
test-format: $(BUILD_DIR)/test_number2_zeta_pair_readme

$(BUILD_DIR)/bench_lommel: bench/number/native/number2/bench_lommel.c tests/number/native/include/lommel_reference.h $(BUILD_DIR)/lommel_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lommel_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_bessel: bench/number/native/number2/bench_bessel.c tests/number/native/include/bessel_reference.h $(BUILD_DIR)/bessel_reference.o $(BUILD_DIR)/bessel_second_reference.o $(BUILD_DIR)/bessel_fixtures.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bessel_reference.o $(BUILD_DIR)/bessel_second_reference.o $(BUILD_DIR)/bessel_fixtures.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_benchmark_sources: tests/number/native/number2/test_benchmark_sources.c bench/number/native/include/bench_original_values.h $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: test-benchmark-sources
test-benchmark-sources: $(BUILD_DIR)/test_benchmark_sources
	$(TEST_RUNNER) $(BUILD_DIR)/test_benchmark_sources

test: test-benchmark-sources

.PHONY: test-qfloat
test-qfloat: $(BUILD_DIR)/test_qfloat
	$(TEST_RUNNER) $(BUILD_DIR)/test_qfloat

test: $(BUILD_DIR)/test_qfloat

$(BUILD_DIR)/test_number2_qfloat_readme: tests/number/native/number2/test_number2_qfloat_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/test_number2_bessel_readme: tests/number/native/number2/test_number2_bessel_readme.c $(PUBLIC_HEADER) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

test-format: $(BUILD_DIR)/test_number2_bessel_readme

$(BUILD_DIR)/test_number2_struve_readme: tests/number/native/number2/test_number2_struve_readme.c $(PUBLIC_HEADER) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

test-format: $(BUILD_DIR)/test_number2_struve_readme

test-format: $(BUILD_DIR)/test_number2_qfloat_readme

$(BUILD_DIR)/bench_observations: bench/number/native/number2/bench_observations.c $(BUILD_DIR)/observation_fixtures.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/observation_fixtures.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_observations: $(BUILD_DIR)/bench_original_values.o

$(BUILD_DIR)/bench_original_values.o: bench/number/native/number2/bench_original_values.c bench/number/native/include/bench_original_values.h bench/number/native/include/bench_reference_values.h | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bench_qfloat: bench/number/native/number2/bench_qfloat.c tests/tests.db $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_observations_readme: tests/number/native/number2/test_number2_observations_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

test-format: $(BUILD_DIR)/test_number2_observations_readme

$(BUILD_DIR)/test_probability: tests/number/native/maths/test_probability.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -DMARS_NUMBER2_MEMORY_TEST $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

$(BUILD_DIR)/test_probability_values: tests/number/native/maths/test_probability.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-probability
test-probability: $(BUILD_DIR)/test_probability
	$(TEST_RUNNER) $(BUILD_DIR)/test_probability

$(BUILD_DIR)/test_roots: tests/number/native/maths/test_roots.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

.PHONY: test-roots
test-roots: $(BUILD_DIR)/test_roots
	$(TEST_RUNNER) $(BUILD_DIR)/test_roots

test: $(BUILD_DIR)/test_roots

$(BUILD_DIR)/test_gamma_derivatives: tests/number/native/maths/test_gamma_derivatives.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

test-gamma-derivatives: $(BUILD_DIR)/test_gamma_derivatives
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma_derivatives

$(BUILD_DIR)/test_polygamma: tests/number/native/maths/test_polygamma.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: test-polygamma
test-polygamma: $(BUILD_DIR)/test_polygamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_polygamma

$(BUILD_DIR)/test_named_circular: tests/number/native/maths/test_named_circular.c tests/number/native/include/test_numeric_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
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

$(BUILD_DIR)/generate_numf_stirling: bench/number/native/generators/generate_numf_stirling.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lm -pthread -o $@

.PHONY: stirling-seeds
stirling-seeds: $(BUILD_DIR)/generate_numf_stirling
	$(BUILD_DIR)/generate_numf_stirling

test: $(BUILD_DIR)/test_stirling

$(BUILD_DIR)/test_exponential_range: tests/number/native/maths/test_exponential_range.c tests/number/native/include/numeric_fixture.h tests/tests.db \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-exponential-range
test-exponential-range: $(BUILD_DIR)/test_exponential_range
	$(TEST_RUNNER) $(BUILD_DIR)/test_exponential_range

test: $(BUILD_DIR)/test_exponential_range

test: $(BUILD_DIR)/test_gamma
test: $(BUILD_DIR)/test_complex_gamma
test: $(BUILD_DIR)/test_gamma_inc
test: $(BUILD_DIR)/test_beta
test: $(BUILD_DIR)/test_beta_density
test: $(BUILD_DIR)/test_probability
test: $(BUILD_DIR)/test_gamma_derivatives
test: $(BUILD_DIR)/test_polygamma
test: $(BUILD_DIR)/test_named_circular

test: $(BUILD_DIR)/test_norm

test: $(BUILD_DIR)/test_binomial

$(BUILD_DIR)/test_exact_math: tests/number/native/maths/test_exact_math.c tests/number/native/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-exact-math
test-exact-math: $(BUILD_DIR)/test_exact_math
	$(TEST_RUNNER) $(BUILD_DIR)/test_exact_math

$(BUILD_DIR)/bench_polynomial: bench/number/native/number2/bench_polynomial.c tests/number/native/include/test_numeric_reference.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: test-numq
test-numq: $(BUILD_DIR)/test_numq
	$(TEST_RUNNER) $(BUILD_DIR)/test_numq

$(BUILD_DIR)/test_number2_fractions: tests/number/native/number2/test_number2_fractions.c $(PUBLIC_HEADER) \
    tests/tests.db tests/number/native/include/root_capture_fixture.h tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_FORMAT_LIBS) -o $@

.PHONY: test-fractions
test-fractions: $(BUILD_DIR)/test_number2_fractions
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_fractions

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

test: test-numf-periodic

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
test: $(BUILD_DIR)/test_error $(BUILD_DIR)/test_complex_error $(BUILD_DIR)/test_error_inverse $(BUILD_DIR)/test_complex_error_inverse
test-error-inverse: $(BUILD_DIR)/test_error_inverse $(BUILD_DIR)/test_complex_error_inverse
	$(TEST_RUNNER) $(BUILD_DIR)/test_error_inverse
	NUMBER2_COMPLEX_TAIL_FIXTURE=tests/number/native/fixtures/error_inverse_tail.db $(TEST_RUNNER) $(BUILD_DIR)/test_complex_error_inverse

$(BUILD_DIR)/bench_error_inverse: bench/number/native/number2/bench_error_inverse.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/error_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/error_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_complex_error_inverse: bench/number/native/number2/bench_complex_error_inverse.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@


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

$(BUILD_DIR)/bench_normal_cdf: bench/number/native/number2/bench_normal_cdf.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_complex_normal_cdf: bench/number/native/number2/bench_complex_normal_cdf.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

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

$(BUILD_DIR)/bench_expint: bench/number/native/number2/bench_expint.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_expint_complex: bench/number/native/number2/bench_expint_complex.c tests/number/native/include/expint_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

test: test-expint
test-expint: $(BUILD_DIR)/test_expint $(BUILD_DIR)/test_expint_complex $(BUILD_DIR)/test_expint_original $(BUILD_DIR)/test_expint_large
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER2_EI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint; \
	    NUMBER2_EI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_complex; \
	    NUMBER2_EI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_original; \
	done
	@set -e; for precision in 53 106 256 1024 6656; do \
	    NUMBER2_EI_LARGE_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_large; \
	done
	@set -e; for precision in 53 106 256; do \
	    NUMBER2_EI_PRECISION=$$precision NUMBER2_EI_RANDOM=1024 $(TEST_RUNNER) $(BUILD_DIR)/test_expint; \
	    NUMBER2_EI_PRECISION=$$precision NUMBER2_EI_RANDOM=128 NUMBER2_EI_RANDOM_LARGE=1 $(TEST_RUNNER) $(BUILD_DIR)/test_expint; \
	    NUMBER2_EI_PRECISION=$$precision NUMBER2_EI_COMPLEX_RANDOM=256 $(TEST_RUNNER) $(BUILD_DIR)/test_expint_complex; \
	done

bench-expint: $(BUILD_DIR)/bench_expint $(BUILD_DIR)/bench_expint_complex
	@set -e; for precision in 53 106 256 1024 6656; do \
	    for fixture in 0 1 2 3 4 5 6 7 8 9 10; do $(TEST_RUNNER) $(BUILD_DIR)/bench_expint $$precision $$fixture; done; \
	    for fixture in 0 1 2 3 4 5 6 7 8 9; do $(TEST_RUNNER) $(BUILD_DIR)/bench_expint_complex $$precision $$fixture; done; \
	done

.PHONY: test-expint-e1 bench-expint-e1
$(BUILD_DIR)/test_expint_e1: tests/number/native/maths/test_expint_e1.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_expint_e1_complex: tests/number/native/maths/test_expint_e1_complex.c tests/number/native/include/expint_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_expint_e1: bench/number/native/number2/bench_expint_e1.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_expint_e1_complex: bench/number/native/number2/bench_expint_e1_complex.c tests/number/native/include/expint_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/generate_expint_data: bench/number/native/generators/generate_expint_data.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/generate_normal_native_data: bench/number/native/generators/generate_normal_native_data.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

test: test-expint-e1
test-expint-e1: $(BUILD_DIR)/test_expint_e1 $(BUILD_DIR)/test_expint_e1_complex $(BUILD_DIR)/test_expint_original
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER2_E1_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_e1; \
	    NUMBER2_E1_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_e1_complex; \
	    NUMBER2_EXPINT_ORIGINAL_E1=1 NUMBER2_EI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_original; \
	done

	@set -e; for precision in 53 106; do \
	    NUMBER2_E1_PRECISION=$$precision NUMBER2_E1_BOUNDARIES=1 $(TEST_RUNNER) $(BUILD_DIR)/test_expint_e1; \
	done
	@set -e; for precision in 53 106 256; do \
	    NUMBER2_E1_PRECISION=$$precision NUMBER2_E1_RANDOM=1024 $(TEST_RUNNER) $(BUILD_DIR)/test_expint_e1; \
	    NUMBER2_E1_PRECISION=$$precision NUMBER2_E1_RANDOM=128 NUMBER2_E1_RANDOM_LARGE=1 $(TEST_RUNNER) $(BUILD_DIR)/test_expint_e1; \
	    NUMBER2_E1_PRECISION=$$precision NUMBER2_E1_COMPLEX_RANDOM=256 $(TEST_RUNNER) $(BUILD_DIR)/test_expint_e1_complex; \
	done

$(BUILD_DIR)/test_log_endpoints: tests/number/native/maths/test_log_endpoints.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-log-endpoints
test: test-log-endpoints
test-log-endpoints: $(BUILD_DIR)/test_log_endpoints
	@set -e; for precision in 1 7 53 106 256 1024 6656; do \
	    NUMBER2_LOG_ENDPOINT_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_log_endpoints; \
	done

bench-expint-e1: $(BUILD_DIR)/bench_expint_e1 $(BUILD_DIR)/bench_expint_e1_complex
	@set -e; for precision in 53 106 256 1024 6656; do \
	    for fixture in 0 1 2 3 4 5 6 7 8 9 10; do $(TEST_RUNNER) $(BUILD_DIR)/bench_expint_e1 $$precision $$fixture; done; \
	    for fixture in 0 1 2 3 4 5 6 7 8 9; do $(TEST_RUNNER) $(BUILD_DIR)/bench_expint_e1_complex $$precision $$fixture; done; \
	done

.PHONY: test-normal-cdf bench-normal-cdf
test: $(BUILD_DIR)/test_normal_cdf_threads
test-normal-cdf: $(BUILD_DIR)/test_normal_cdf_threads
test: $(BUILD_DIR)/test_normal_cdf $(BUILD_DIR)/test_normal_cdf_original $(BUILD_DIR)/test_normal_cdf_mills $(BUILD_DIR)/test_normal_cdf_density $(BUILD_DIR)/test_normal_cdf_tail
test-normal-cdf: $(BUILD_DIR)/test_normal_cdf $(BUILD_DIR)/test_normal_cdf_original $(BUILD_DIR)/test_normal_cdf_mills $(BUILD_DIR)/test_normal_cdf_density $(BUILD_DIR)/test_normal_cdf_tail
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_mills
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_density
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_tail
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_threads
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 4096 6656; do \
	    NUMBER2_CDF_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf; \
	    NUMBER2_CDF_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_original; \
	done
	NUMBER2_CDF_PRECISION=53 NUMBER2_CDF_RANDOM=4096 NUMBER2_CDF_RANDOM_UNIT=4096 NUMBER2_CDF_RANDOM_FULL=1024 $(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf
	NUMBER2_CDF_PRECISION=106 NUMBER2_CDF_RANDOM=0 NUMBER2_CDF_RANDOM_UNIT=0 NUMBER2_CDF_RANDOM_FULL=4096 $(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf

bench-normal-cdf: $(BUILD_DIR)/bench_normal_cdf $(BUILD_DIR)/bench_complex_normal_cdf
	@set -e; for precision in 53 64 106 256 1024 4096 6656; do \
	    for fixture in 0 1 2 3 4 5 6 7; do \
	        $(TEST_RUNNER) $(BUILD_DIR)/bench_normal_cdf $$precision $$fixture; \
	    done; \
	done
	@set -e; for precision in 53 106 256 1024 4096 6656; do \
	    for fixture in 0 1 2 3 4 5; do \
	        $(TEST_RUNNER) $(BUILD_DIR)/bench_complex_normal_cdf $$precision $$fixture; \
	    done; \
	done

$(BUILD_DIR)/generate_numf_error_inverse: bench/number/native/generators/generate_numf_error_inverse.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/generate_error_inverse_fixture: bench/number/native/generators/generate_error_inverse_fixture.c tests/number/native/include/complex_error_inverse_reference.h $(BUILD_DIR)/complex_error_inverse_reference.o
	$(CC) $(TEST_CPPFLAGS) $(shell pkg-config --cflags sqlcipher) $(CFLAGS) $< $(BUILD_DIR)/complex_error_inverse_reference.o -lmpc -lmpfr -lgmp $(shell pkg-config --libs sqlcipher) -lm -pthread -o $@

$(BUILD_DIR)/bench_error: bench/number/native/number2/bench_error.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_complex_error: bench/number/native/number2/bench_complex_error.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_numr_numc: tests/number/native/numr/test_numr_numc.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lmpfr -lgmp -lm -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free -o $@ -pthread

.PHONY: test-real-complex
test-real-complex: $(BUILD_DIR)/test_numr_numc
	$(TEST_RUNNER) $(BUILD_DIR)/test_numr_numc

$(BUILD_DIR)/bench_numf: bench/number/native/numf/bench_numf.c bench/number/native/include/bench_reference.h $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lmpfr -lgmp -lm -o $@ -pthread

.PHONY: bench-numf
bench-numf: test-numf test-real-complex $(BUILD_DIR)/bench_numf
	$(BUILD_DIR)/bench_numf
	$(BUILD_DIR)/bench_numf arithmetic
	$(BUILD_DIR)/bench_numf qfloat
	$(BUILD_DIR)/bench_numf sqrt

$(BUILD_DIR)/bench_number_api: bench/number/native/number2/bench_number_api.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: bench-number-api
bench-number-api: test-fractions $(BUILD_DIR)/bench_number_api
	$(BUILD_DIR)/bench_number_api

$(BUILD_DIR)/bench_numq: bench/number/native/numq/bench_numq.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

.PHONY: bench-numq
bench-numq: test-numq $(BUILD_DIR)/bench_numq
	$(BUILD_DIR)/bench_numq

$(BUILD_DIR)/number2.o $(BUILD_DIR)/number2_division.o $(BUILD_DIR)/number2_sequences.o \
$(BUILD_DIR)/number2_rational.o $(BUILD_DIR)/number2_maths.o $(BUILD_DIR)/number2_powers.o \
$(BUILD_DIR)/number2_numeric.o: CPPFLAGS += $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMBER2_OWNED_ENTRY_NATIVE)
$(BUILD_DIR)/number2_probability.o: CPPFLAGS += $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMBER2_NORMAL_ENTRY_NATIVE)

$(BUILD_DIR)/numz_divide_cancel.o: $(CANCEL_DIV_SOURCE) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter x86_64,$(BACKEND)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/number2_roots.o: src/number2/number2_roots.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_number_theory.o: src/number2/number2_number_theory.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_conversion.o: src/number2/number2_conversion.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_random.o: src/number2/number2_random.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_random_normal.o: src/number2/number2_random_normal.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_modular_secure.o: src/number2/numz/numz_modular_secure.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_integer_extensions: tests/number/native/number2/test_integer_extensions.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@ -pthread

.PHONY: test-extensions
test-extensions: $(BUILD_DIR)/test_integer_extensions
	$(TEST_RUNNER) $(BUILD_DIR)/test_integer_extensions

$(BUILD_DIR)/test_random: tests/number/native/number2/test_random.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lm -pthread \
    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=getrandom,--wrap=pthread_atfork -o $@

$(BUILD_DIR)/test_random_normal: tests/number/native/number2/test_random_normal.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lmpfr -lgmp -lm -pthread -Wl,--wrap=num2_random_word -o $@

.PHONY: test-random
test-random: $(BUILD_DIR)/test_random $(BUILD_DIR)/test_random_normal
	$(TEST_RUNNER) $(BUILD_DIR)/test_random
	$(TEST_RUNNER) $(BUILD_DIR)/test_random_normal

test: $(BUILD_DIR)/test_random $(BUILD_DIR)/test_random_normal

test: $(BUILD_DIR)/test_integer_extensions
test: $(BUILD_DIR)/test_numq $(BUILD_DIR)/test_numf $(BUILD_DIR)/test_numr_numc
test: $(BUILD_DIR)/test_number2_fractions
test: $(BUILD_DIR)/test_elementary $(BUILD_DIR)/test_public_maths $(BUILD_DIR)/test_number2_constants
test: $(BUILD_DIR)/test_inverse_routes $(BUILD_DIR)/test_reciprocal_forwards
test: $(BUILD_DIR)/test_circular
test: $(BUILD_DIR)/test_inverse_reference
test: $(BUILD_DIR)/test_waveform
test: $(BUILD_DIR)/test_polynomial
test: $(BUILD_DIR)/test_exact_math
test: $(BUILD_DIR)/test_polylog
test: $(BUILD_DIR)/test_polylog_integer $(BUILD_DIR)/test_hurwitz $(BUILD_DIR)/test_hurwitz_inverse $(BUILD_DIR)/test_sum_work

$(BUILD_DIR)/numz_shift.o: $(SHIFT_SOURCE) src/number2/numz/internal/numz_shift.h src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter x86_64,$(BACKEND)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/test_numz_shift: tests/number/native/numz/test_numz_shift.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

.NOTPARALLEL:
.PHONY: all test bench bench-add bench-sub bench-mul bench-gcd bench-gcd-wide bench-div bench-div-multi bench-arena-batch bench-integer bench-words bench-lifecycle show-backend clean
all: $(LIBRARY) $(BUILD_DIR)/test_number2_api $(BUILD_DIR)/test_number2_dispatch $(BUILD_DIR)/test_numz_gcd $(BUILD_DIR)/test_numz $(BUILD_DIR)/test_numz_words $(BUILD_DIR)/test_numz_multiply $(BUILD_DIR)/test_numz_div \
     $(BUILD_DIR)/test_numz_arena $(BUILD_DIR)/bench_add $(BUILD_DIR)/bench_integer

$(BUILD_DIR)/number2_string.o: src/number2/number2_string.c $(PUBLIC_HEADER) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_format.o: src/number2/number2_format.c $(PUBLIC_HEADER) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/integer_text_fixture.o: tests/number/native/numz/integer_text_fixture.c tests/number/native/include/integer_text_fixture.h | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_numz_text: tests/number/native/numz/test_numz_text.c tests/number/native/include/integer_text_fixture.h \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/integer_text_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) \
        $(BUILD_DIR)/integer_text_fixture.o $(LIBRARY) -lm -o $@ -pthread

$(BUILD_DIR)/test_integer_families: tests/number/native/number2/test_integer_families.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lmpfr -lgmp -o $@ -pthread -lm

$(BUILD_DIR)/test_number2_primitives: tests/number/native/number2/test_number2_primitives.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_root: tests/number/native/numz/test_numz_root.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_modular_word: tests/number/native/numz/test_numz_modular_word.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_number2_scope: tests/number/native/number2/test_number2_scope.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -pthread -Wl,--wrap=calloc,--wrap=malloc -o $@ -lm

$(BUILD_DIR)/test_number2_modular: tests/number/native/number2/test_number2_modular.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@ -lm -pthread

$(BUILD_DIR)/test_numz_sequences: tests/number/native/numz/test_numz_sequences.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -Wl,--wrap=malloc,--wrap=calloc -o $@ -lm -pthread

$(BUILD_DIR)/numz_root_seed.o: $(ROOT_SOURCE) src/number2/numz/internal/numz_root.h src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter x86_64,$(BACKEND)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_root.o: src/number2/numz/numz_root.c src/number2/numz/internal/numz_root_workspace_data.inc $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMZ_QUAD_ESTIMATE_NATIVE) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/gen_numz_root_workspace: bench/number/native/generators/numz/gen_root_workspace.c src/number2/numz/internal/numz_root.h $(LIBRARY) src/number2/module.mk
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lm -pthread -o $@

.PHONY: regen-numz-root-workspace
regen-numz-root-workspace: $(BUILD_DIR)/gen_numz_root_workspace
	@set -e; \
	root_workspace_output="$(BUILD_DIR)/numz_root_workspace_data.inc"; \
	"$<" > "$$root_workspace_output"; \
	if cmp -s "$$root_workspace_output" src/number2/numz/internal/numz_root_workspace_data.inc; then \
	    rm -- "$$root_workspace_output"; \
	else \
	    mv -- "$$root_workspace_output" src/number2/numz/internal/numz_root_workspace_data.inc; \
	fi

$(BUILD_DIR)/number2_arithmetic.o: $(ARITHMETIC_SOURCE) $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter x86_64,$(BACKEND)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/number2_native.o: src/number2/number2_native_x86_64.s $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_probability_native.o: src/number2/number2_probability_x86_64.s $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_primitive_kernels.o: src/number2/number2_primitive_kernels.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMBER2_PRIMITIVE_NATIVE) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_primitive.o: src/number2/number2_primitive.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMBER2_PRIMITIVE_NATIVE) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_modular_word.o: src/number2/numz/numz_modular_word.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_modular_power.o: src/number2/numz/numz_modular_power.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_modular_power_word.o: $(MODULAR_POWER_WORD_SOURCE) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(MODULAR_POWER_WORD_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_modular_pair.o: $(MODULAR_PAIR_SOURCE) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(MODULAR_PAIR_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_modular_reduce.o: $(MODULAR_REDUCE_SOURCE) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(MODULAR_REDUCE_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/test_numz_modular_power: tests/number/native/numz/test_numz_modular_power.c $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -Wl,--wrap=malloc,--wrap=calloc -o $@ -lm -pthread

$(BUILD_DIR)/test_numz_binomial: tests/number/native/numz/test_numz_binomial.c $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -Wl,--wrap=malloc,--wrap=calloc -o $@ -lm -pthread

$(BUILD_DIR)/test_number2_format: tests/number/native/number2/test_number2_format.c $(PUBLIC_HEADER) tests/tests.db \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_FORMAT_LIBS) -o $@

$(BUILD_DIR)/test_number2_printf: tests/number/native/number2/test_number2_printf.c tests/tests.db tests/include/test_harness.h \
    $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_TEXT_LIBS) -o $@

$(BUILD_DIR)/generate_printf_fixtures: bench/number/native/number2/generate_printf_fixtures.c tests/tests.db $(MARS_LIBRARY) | $(BUILD_DIR)
	$(CC) $(MARS_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/dms_reference.o: tests/number/native/maths/dms_reference.c tests/number/native/include/dms_reference.h $(PUBLIC_HEADER) | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/generate_dms_fixtures: bench/number/native/number2/generate_dms_fixtures.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -o $@

$(BUILD_DIR)/test_number2_dms: tests/number/native/number2/test_number2_dms.c tests/tests.db tests/include/test_harness.h \
    $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_FORMAT_LIBS) -o $@

$(BUILD_DIR)/bench_dms: bench/number/native/number2/bench_dms.c tests/tests.db $(BUILD_DIR)/dms_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/dms_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_dms_readme: tests/number/native/number2/test_number2_dms_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) -lunistring -lsodium -lm -pthread -o $@

$(BUILD_DIR)/test_clausen_integer_sum: tests/number/native/maths/test_clausen_integer_sum.c tests/tests.db $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/clausen_order_reference.o: tests/number/native/maths/clausen_order_reference.c tests/number/native/include/clausen_order_reference.h $(PUBLIC_HEADER) | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_clausen_order: tests/number/native/maths/test_clausen_order.c tests/tests.db $(BUILD_DIR)/clausen_order_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_order_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_clausen_order_complex: tests/number/native/maths/test_clausen_order_complex.c tests/tests.db $(BUILD_DIR)/clausen_order_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_order_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_clausen_order: bench/number/native/number2/bench_clausen_order.c tests/tests.db $(BUILD_DIR)/clausen_order_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_order_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_clausen_order_readme: tests/number/native/number2/test_number2_clausen_order_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) -lunistring -lsodium -lm -pthread -o $@

$(BUILD_DIR)/test_number2_printf_readme: tests/number/native/number2/test_number2_printf_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) -lunistring -lsodium -lm -pthread -o $@

$(BUILD_DIR)/bench_printf: bench/number/native/number2/bench_printf.c tests/tests.db $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_format_first: tests/number/native/number2/test_number2_format_order.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) -DNUMBER2_FIRST=1 $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_format_last: tests/number/native/number2/test_number2_format_order.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) -DNUMBER2_FIRST=0 $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_native_ops.o: bench/number/native/number2/bench_native_ops.c bench/number/native/number2/include/bench_native_internal.h src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bench_native: bench/number/native/number2/bench_native.c bench/number/native/number2/include/bench_native_internal.h $(BUILD_DIR)/bench_native_ops.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_native_ops.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_text: bench/number/native/number2/bench_text.c tests/number/native/include/integer_text_fixture.h \
    $(BUILD_DIR)/integer_text_fixture.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/integer_text_fixture.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_integer_families: bench/number/native/number2/bench_integer_families.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_fibonacci: bench/number/native/number2/bench_fibonacci.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_products: bench/number/native/numz/bench_products.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

.PHONY: bench-families
bench-families: test $(BUILD_DIR)/bench_integer_families
	$(BUILD_DIR)/bench_integer_families

.PHONY: bench-native bench-text test-format
bench-native: test $(BUILD_DIR)/bench_native
	$(BUILD_DIR)/bench_native

bench-text: test $(BUILD_DIR)/bench_text
	$(BUILD_DIR)/bench_text

$(BUILD_DIR)/test_number2_readme: tests/number/native/number2/test_number2_readme.c $(PUBLIC_HEADER) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

test-format: $(BUILD_DIR)/test_number2_format $(BUILD_DIR)/test_number2_format_first $(BUILD_DIR)/test_number2_format_last $(BUILD_DIR)/test_number2_readme
test-format: $(BUILD_DIR)/test_number2_math_readme $(BUILD_DIR)/test_number2_constants_readme
test-format: $(BUILD_DIR)/test_number2_hurwitz_readme $(BUILD_DIR)/test_number2_display_readme
test-format: $(BUILD_DIR)/test_number2_beta_complex_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_format
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_format_first
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_format_last
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_math_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_beta_complex_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_constants_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_display_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_hypergeometric_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_observations_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_qfloat_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_bessel_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_struve_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_decimal_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_qdigamma_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_zeta_pair_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_hurwitz_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_hurwitz_inverse_readme

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/number2.o: src/number2/number2.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_%.o: src/number2/number2_%.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_zeta.o: CPPFLAGS += -Isrc/internal
$(BUILD_DIR)/number2_zeta.o: src/internal/number_zeta_inverse_internal.h
$(BUILD_DIR)/number_zeta_index.o: src/number/number_zeta_index.c src/internal/number_zeta_inverse_internal.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Isrc/internal $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/number2_number_theory.o: CPPFLAGS += $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMZ_SYMBOLS_NATIVE)

$(BUILD_DIR)/numz_symbols.o: src/number2/numz/numz_symbols_x86_64.s src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_gcd.o: src/number2/numz/numz_gcd.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_gcd_word.o: $(GCD_WORD_SOURCE) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(GCD_WORD_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_word_constants.o: src/number2/numz/numz_word_constants.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_gcdext.o: src/number2/numz/numz_gcdext.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bench_gcd: bench/number/native/number2/bench_gcd.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_div_recursive: tests/number/native/numz/test_numz_div_recursive.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/numz_hgcd.o: src/number2/numz/numz_hgcd.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_fibonacci.o: src/number2/numz/numz_fibonacci.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_partition.o: src/number2/numz/numz_partition.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_products.o: src/number2/numz/numz_products.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_bits.o: src/number2/numz/numz_bits.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMZ_BITS_SIGNED_NATIVE -DMARS_NUMZ_BITS_POSITIVE_NATIVE) \
	    $(CFLAGS) $(NUMZ_BITS_CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_bits_positive.o: src/number2/numz/numz_bits_positive_x86_64.s $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_bits_signed.o: src/number2/numz/numz_bits_signed_x86_64.s $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_multiply_fft.o: src/number2/numz/numz_multiply_fft.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMZ_MULTIPLY_FFT_NATIVE) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_multiply_fft_x86_64.o: src/number2/numz/numz_multiply_fft_x86_64.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_multiply_fft_fermat.o: src/number2/numz/numz_multiply_fft_fermat.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_multiply_fft_fermat_mod.o: src/number2/numz/numz_multiply_fft_fermat_mod.c $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_gcd_pair.o: $(GCD_PAIR_SOURCE) $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(GCD_PAIR_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_gcd_prefix.o: $(GCD_PREFIX_SOURCE) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(GCD_PREFIX_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_gcd_matrix.o: $(GCD_MATRIX_SOURCE) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(GCD_MATRIX_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_gcd_residue.o: $(GCD_RESIDUE_SOURCE) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(GCD_RESIDUE_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_gcd_pair_residue.o: $(GCD_PAIR_RESIDUE_SOURCE) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(GCD_PAIR_RESIDUE_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_remainder_word.o: $(REMAINDER_SOURCE) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(REMAINDER_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_remainder_pair.o: $(PAIR_REMAINDER_SOURCE) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(PAIR_REMAINDER_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz.o: src/number2/numz/numz.c include/number2-t.h $(INTERNAL_HEADERS) $(NUMZ_STORAGE_HEADER) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(NUMZ_NATIVE_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_shift_value.o: src/number2/numz/numz_shift_value_x86_64.s $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_bits_value.o: src/number2/numz/numz_bits_value_x86_64.s $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_arithmetic.o: $(NUMZ_ARITHMETIC_SOURCE) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(NUMZ_ARITHMETIC_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_test_access.o: src/number2/numz/numz.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) $(NUMZ_STORAGE_HEADER) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -DMARS_NUMZ_TEST_FIXTURES $(NUMZ_NATIVE_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_numz_bounds: tests/number/native/numz/test_numz_bounds.c $(INTERNAL_HEADERS) $(BUILD_DIR)/numz_test_access.o $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/numz_test_access.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_storage: tests/number/native/numz/test_numz_storage.c $(INTERNAL_HEADERS) $(BUILD_DIR)/numz_test_access.o $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/numz_test_access.o $(LIBRARY) -Wl,--wrap=malloc,--wrap=calloc,--wrap=free -o $@ -lm -pthread

$(BUILD_DIR)/numz_storage.o: src/number2/numz/numz_storage.c $(NUMZ_STORAGE_HEADER) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_numz_support.o: tests/number/native/numz/test_numz_support.c tests/number/native/numz/include/test_numz_support.h include/number2-t.h src/number2/numz/internal/numz_arena.h src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bench_numz_support.o: bench/number/native/numz/bench_numz_support.c bench/number/native/numz/include/bench_numz_support.h include/number2-t.h src/number2/numz/internal/numz_arena.h src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_words.o: $(WORD_SOURCE) $(WORD_HEADER) src/number2/numz/internal/numz_multiply.h src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter x86_64,$(BACKEND)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_multiply_basecase.o: src/number2/numz/numz_multiply_basecase_x86_64.s src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_words_combine.o: src/number2/numz/numz_words_combine_x86_64.s src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_multiply.o: src/number2/numz/numz_multiply.c $(WORD_HEADER) src/number2/numz/internal/numz_multiply.h src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMZ_UPPER_PRODUCT_NATIVE) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_divide.o: src/number2/numz/numz_divide.c src/number2/numz/internal/numz_divide.h src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_divide_digit.o: $(INTEGER_DIV_SOURCE) src/number2/numz/internal/numz_divide.h src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(INTEGER_DIV_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_divide_normalised.o: $(NORMALISED_DIV_SOURCE) src/number2/numz/internal/numz_divide.h src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(NORMALISED_DIV_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(BUILD_DIR)/numz_divide_word.o: $(WORD_DIV_SOURCE) $(WORD_HEADER) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(if $(filter %.s,$(WORD_DIV_SOURCE)),$(ASFLAGS),$(CPPFLAGS) $(CFLAGS)) -c $< -o $@

$(LIBRARY): $(OBJECTS)
	$(RM) $@
	$(AR) rcs $@ $^

$(BUILD_DIR)/mars_test_%.o: tests/test_harness/test_harness_%.c tests/include/test_harness.h \
    tests/include/test_harness_adapter.h tests/test_harness/test_harness_internal.h
	@mkdir -p $(dir $@)
	$(CC) -D_GNU_SOURCE -Itests/include $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_number2_api: tests/number/native/number2/test_number2_api.c $(PUBLIC_HEADER) tests/include/test_harness.h \
    $(MARS_TEST_CORE_OBJECTS) $(LIBRARY)
	$(CC) $(MARS_CPPFLAGS) -Iinclude -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -o $@ -lm -pthread

$(BUILD_DIR)/test_number2_dispatch: tests/number/native/number2/test_number2_dispatch.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -o $@ -lm -pthread

$(BUILD_DIR)/test_numz: tests/number/native/numz/test_numz.c include/number2-t.h tests/number/native/numz/include/test_numz_support.h $(BUILD_DIR)/test_numz_support.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_gcd: tests/number/native/numz/test_numz_gcd.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) tests/number/native/numz/include/test_numz_support.h $(BUILD_DIR)/test_numz_support.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_words: tests/number/native/numz/test_numz_words.c $(WORD_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_multiply: tests/number/native/numz/test_numz_multiply.c include/number2-t.h src/number2/numz/internal/numz_multiply.h tests/number/native/numz/include/test_numz_support.h $(BUILD_DIR)/test_numz_support.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_multiply_fft: tests/number/native/numz/test_numz_multiply_fft.c $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_multiply_fft_methods: tests/number/native/numz/test_numz_multiply_fft_methods.c $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMZ_MULTIPLY_FFT_NATIVE) $(CFLAGS) $< $(LIBRARY) -o $@ -lm -pthread

$(BUILD_DIR)/bench_multiply_fft: bench/number/native/numz/bench_multiply_fft.c $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_multiply_fft_fermat: tests/number/native/numz/test_numz_multiply_fft_fermat.c $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_multiply_fft_fermat_mod: tests/number/native/numz/test_numz_multiply_fft_fermat_mod.c $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_multiply_fft_fermat: bench/number/native/numz/bench_multiply_fft_fermat.c $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_div: tests/number/native/numz/test_numz_div.c include/number2-t.h $(WORD_HEADER) tests/number/native/numz/include/test_numz_support.h $(BUILD_DIR)/test_numz_support.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMZ_SHORT_DIVIDE_NATIVE) $(CFLAGS) $< $(BUILD_DIR)/test_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/test_numz_arena: tests/number/native/numz/test_numz_arena.c include/number2-t.h src/number2/numz/internal/numz_arena.h $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_numz: bench/number/native/numz/bench_numz.c include/number2-t.h $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_add: bench/number/native/number2/bench_add.c include/number2-t.h $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_integer: bench/number/native/number2/bench_integer.c include/number2-t.h bench/number/native/numz/include/bench_numz_support.h $(BUILD_DIR)/bench_numz_support.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_dual: bench/number/native/number2/bench_integer_dual.c include/number2-t.h bench/number/native/numz/include/bench_numz_support.h $(BUILD_DIR)/bench_numz_support.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_divide: bench/number/native/number2/bench_divide.c include/number2-t.h bench/number/native/numz/include/bench_numz_support.h $(BUILD_DIR)/bench_numz_support.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_divide_multi: bench/number/native/number2/bench_divide_multi.c include/number2-t.h bench/number/native/numz/include/bench_numz_support.h $(BUILD_DIR)/bench_numz_support.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_divide_owning: bench/number/native/number2/bench_divide_owning.c $(PUBLIC_HEADER) \
    src/internal/number2_integer_internal.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/bench_measure.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_arena_batch: bench/number/native/number2/bench_arena_batch.c include/number2-t.h src/number2/numz/internal/numz_arena.h $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_words: bench/number/native/numz/bench_words.c $(WORD_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

test: $(BUILD_DIR)/test_number2_api $(BUILD_DIR)/test_number2_dispatch $(BUILD_DIR)/test_numz_gcd $(BUILD_DIR)/test_numz $(BUILD_DIR)/test_numz_words $(BUILD_DIR)/test_numz_multiply $(BUILD_DIR)/test_numz_div $(BUILD_DIR)/test_numz_arena $(BUILD_DIR)/test_numz_text $(BUILD_DIR)/test_integer_families $(BUILD_DIR)/test_number2_primitives $(BUILD_DIR)/test_numz_root $(BUILD_DIR)/test_numz_modular_word $(BUILD_DIR)/test_number2_scope $(BUILD_DIR)/test_number2_modular $(BUILD_DIR)/test_numz_sequences $(BUILD_DIR)/test_numz_div_recursive $(BUILD_DIR)/test_numz_bounds
	$(TEST_RUNNER) $(BUILD_DIR)/test_bench_measure
	$(TEST_RUNNER) $(BUILD_DIR)/test_hypergeometric
	$(TEST_RUNNER) $(BUILD_DIR)/test_observations
	$(TEST_RUNNER) $(BUILD_DIR)/test_display
	$(TEST_RUNNER) $(BUILD_DIR)/test_display_math
	$(TEST_RUNNER) $(BUILD_DIR)/test_binary64
	$(TEST_RUNNER) $(BUILD_DIR)/test_qfloat
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_api
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_scope
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_dispatch
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_text
	$(TEST_RUNNER) $(BUILD_DIR)/test_integer_families
	$(TEST_RUNNER) $(BUILD_DIR)/test_integer_extensions
	$(TEST_RUNNER) $(BUILD_DIR)/test_numq
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_fractions
	$(TEST_RUNNER) $(BUILD_DIR)/test_random
	$(TEST_RUNNER) $(BUILD_DIR)/test_random_normal
	$(TEST_RUNNER) $(BUILD_DIR)/test_numf
	$(TEST_RUNNER) $(BUILD_DIR)/test_numr_numc
	$(TEST_RUNNER) $(BUILD_DIR)/test_elementary
	$(TEST_RUNNER) $(BUILD_DIR)/test_public_maths
	$(TEST_RUNNER) $(BUILD_DIR)/test_circular
	$(TEST_RUNNER) $(BUILD_DIR)/test_waveform
	$(TEST_RUNNER) $(BUILD_DIR)/test_polynomial
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_constants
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
	NUMBER2_COMPLEX_TAIL_FIXTURE=tests/number/native/fixtures/error_inverse_tail.db $(TEST_RUNNER) $(BUILD_DIR)/test_complex_error_inverse
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_original
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_threads
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_mills
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_density
	$(TEST_RUNNER) $(BUILD_DIR)/test_normal_cdf_tail
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_modular
	$(TEST_RUNNER) $(BUILD_DIR)/test_roots
	$(TEST_RUNNER) $(BUILD_DIR)/test_gamma_derivatives
	$(TEST_RUNNER) $(BUILD_DIR)/test_exponential_range
	$(TEST_RUNNER) $(BUILD_DIR)/test_polygamma
	$(TEST_RUNNER) $(BUILD_DIR)/test_named_circular
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_modular_power
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_sequences
	$(TEST_RUNNER) $(BUILD_DIR)/test_numz_binomial
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_primitives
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
	NUMBER2_TEST_ARENA=1 $(TEST_RUNNER) $(BUILD_DIR)/test_numz
	NUMBER2_TEST_ARENA=1 $(TEST_RUNNER) $(BUILD_DIR)/test_numz_multiply
	NUMBER2_TEST_ARENA=1 $(TEST_RUNNER) $(BUILD_DIR)/test_numz_div
	NUMBER2_TEST_ARENA=1 $(TEST_RUNNER) $(BUILD_DIR)/test_numz_gcd

.PHONY: test-memory
test: $(BUILD_DIR)/test_numz_modular_power $(BUILD_DIR)/test_numz_binomial $(BUILD_DIR)/test_numz_multiply_fft $(BUILD_DIR)/test_numz_multiply_fft_methods
test: $(BUILD_DIR)/test_numz_multiply_fft_fermat $(BUILD_DIR)/test_numz_multiply_fft_fermat_mod
test: $(BUILD_DIR)/test_numz_shift
test: $(BUILD_DIR)/test_numz_storage
test-memory:
	$(MAKE) -j1 test test-format TEST_RUNNER='valgrind --tool=memcheck --error-exitcode=99 --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=definite,indirect,possible --track-origins=yes'

bench: bench-integer

bench-add: test $(BUILD_DIR)/bench_add
	$(BUILD_DIR)/bench_add

OPERATION ?= mul
bench-integer: test $(BUILD_DIR)/bench_integer
	$(BUILD_DIR)/bench_integer $(OPERATION)

bench-sub: test $(BUILD_DIR)/bench_integer
	$(BUILD_DIR)/bench_integer sub

bench-mul: test $(BUILD_DIR)/bench_integer
	$(BUILD_DIR)/bench_integer mul

GCD_SHAPE ?= 4 4
bench-gcd: test $(BUILD_DIR)/bench_integer
	$(BUILD_DIR)/bench_integer gcd shape $(GCD_SHAPE)

GCD_WORDS ?=
bench-gcd-wide: test $(BUILD_DIR)/bench_gcd
	$(BUILD_DIR)/bench_gcd $(GCD_WORDS)

DIVIDE_WORDS ?=
bench-div: test $(BUILD_DIR)/bench_divide
	$(BUILD_DIR)/bench_divide $(DIVIDE_WORDS)

DIVIDE_SHAPE ?= 2 2
bench-div-multi: test $(BUILD_DIR)/bench_divide_multi
	$(BUILD_DIR)/bench_divide_multi $(DIVIDE_SHAPE)

bench-arena-batch: test $(BUILD_DIR)/bench_arena_batch
	$(BUILD_DIR)/bench_arena_batch

bench-words: test $(BUILD_DIR)/bench_words
	$(BUILD_DIR)/bench_words

# Optional comparison with the already-built production library; never rebuild it here.
$(BUILD_DIR)/bench_lifecycle: bench/number/native/number2/bench_lifecycle.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

bench-lifecycle: $(BUILD_DIR)/bench_lifecycle
	$(BUILD_DIR)/bench_lifecycle

# Optional existing-backend comparison; this does not add floating storage to number2.
$(BUILD_DIR)/bench_qfloat_mpfr: bench/number/native/number2/bench_qfloat_mpfr.c include/qfloat-t.h $(MARS_LIBRARY) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: bench-qfloat-mpfr
bench-qfloat-mpfr: $(BUILD_DIR)/bench_qfloat_mpfr
	$(BUILD_DIR)/bench_qfloat_mpfr

show-backend:
	@printf 'Compiler target: %s\nWord backend: %s\nBuild directory: %s\n' '$(TARGET_MACHINE)' '$(BACKEND)' '$(BUILD_DIR)'

$(BUILD_DIR)/test_zeta: tests/number/native/maths/test_zeta.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: test-zeta
test-zeta: $(BUILD_DIR)/test_zeta
	$(TEST_RUNNER) $(BUILD_DIR)/test_zeta

$(BUILD_DIR)/bench_zeta: bench/number/native/number2/bench_zeta.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: bench-zeta
bench-zeta: $(BUILD_DIR)/bench_zeta
	$(BUILD_DIR)/bench_zeta

clean:
	rm -rf build

# Common C families and portable kernel families share ordinary compilation rules.
$(BUILD_DIR)/numz_%.o: src/number2/numz/numz_%.c $(PUBLIC_HEADER) $(INTERNAL_HEADERS) src/number2/module.mk | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/numz_divide.o: CPPFLAGS += $(if $(filter x86_64,$(BACKEND)),-DMARS_NUMZ_EXACT_VALUE_NATIVE -DMARS_NUMZ_SHORT_DIVIDE_NATIVE)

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

$(BUILD_DIR)/test_number2_rounding_readme: tests/number/native/number2/test_number2_rounding_readme.c $(PUBLIC_HEADER) $(LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/bench_rounding: bench/number/native/number2/bench_rounding.c tests/number/native/include/test_numeric_reference.h bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_decimal_rounding: bench/number/native/number2/bench_decimal_rounding.c tests/number/native/include/test_numeric_reference.h bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: test-integral-rounding
test-integral-rounding: $(BUILD_DIR)/test_integral_rounding $(BUILD_DIR)/test_integral_rounding_threads $(BUILD_DIR)/test_number2_rounding_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_integral_rounding
	$(TEST_RUNNER) $(BUILD_DIR)/test_integral_rounding_threads
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_rounding_readme

.PHONY: test-decimal-rounding
test-decimal-rounding: $(BUILD_DIR)/test_decimal_rounding $(BUILD_DIR)/test_number2_rounding_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_decimal_rounding
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_rounding_readme

.PHONY: test-reciprocal-routes
test-reciprocal-routes: $(BUILD_DIR)/test_inverse_routes $(BUILD_DIR)/test_reciprocal_forwards
	$(TEST_RUNNER) $(BUILD_DIR)/test_inverse_routes
	$(TEST_RUNNER) $(BUILD_DIR)/test_reciprocal_forwards

.PHONY: test-public-maths
test-public-maths: $(BUILD_DIR)/test_public_maths
	$(TEST_RUNNER) $(BUILD_DIR)/test_public_maths

$(BUILD_DIR)/test_circular: tests/number/native/maths/test_circular.c tests/number/native/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

.PHONY: test-circular
test-circular: $(BUILD_DIR)/test_circular
	$(TEST_RUNNER) $(BUILD_DIR)/test_circular

$(BUILD_DIR)/test_polylog: tests/number/native/maths/test_polylog.c tests/number/native/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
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

$(BUILD_DIR)/test_number2_constants: tests/number/native/number2/test_number2_constants.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) \
	    -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc -o $@

.PHONY: test-constants
test-constants: $(BUILD_DIR)/test_number2_constants
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_constants

$(BUILD_DIR)/bench_inverse_reference.o: bench/number/native/number2/bench_inverse_reference.c bench/number/native/include/bench_inverse_reference.h | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_inverse_reference: tests/number/native/maths/test_inverse_reference.c bench/number/native/include/bench_inverse_reference.h $(BUILD_DIR)/bench_inverse_reference.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_inverse_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-inverse-reference
test-inverse-reference: $(BUILD_DIR)/test_inverse_reference
	$(TEST_RUNNER) $(BUILD_DIR)/test_inverse_reference

$(BUILD_DIR)/bench_measure.o: bench/number/native/number2/bench_measure.c bench/number/native/include/bench_measure.h | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bench_elementary: bench/number/native/number2/bench_elementary.c bench/number/native/include/bench_inverse_reference.h bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/bench_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_polylog: bench/number/native/number2/bench_polylog.c tests/number/native/include/test_numeric_reference.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_gamma: bench/number/native/number2/bench_gamma.c tests/number/native/include/test_numeric_reference.h bench/number/native/include/bench_measure.h bench/number/native/include/bench_reference_values.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_reference_values.o: bench/number/native/number2/bench_reference_values.c bench/number/native/include/bench_reference_values.h src/internal/number_internal.h | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) -Isrc/internal $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bench_beta: bench/number/native/number2/bench_beta.c bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h tests/number/native/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_probability: bench/number/native/number2/bench_probability.c bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h tests/number/native/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_circular: bench/number/native/number2/bench_circular.c bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h tests/number/native/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_roots: bench/number/native/number2/bench_roots.c bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h tests/number/native/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: bench-roots
bench-roots: test-roots $(BUILD_DIR)/bench_roots
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for degree in 4 5 7 16 31 100; do \
	        for input in 0 1; do $(TEST_RUNNER) $(BUILD_DIR)/bench_roots $$precision $$degree $$input; done; \
	    done; \
	done

$(BUILD_DIR)/bench_probability_complex: bench/number/native/number2/bench_probability_complex.c bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h tests/number/native/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: bench-probability-complex
bench-probability-complex: test-probability $(BUILD_DIR)/bench_probability_complex
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for operation in 0 1 2 3; do \
	        for input in 0 1 2; do \
	            $(TEST_RUNNER) $(BUILD_DIR)/bench_probability_complex $$precision $$input $$operation; \
	            NUMBER2_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_probability_complex $$precision $$input $$operation; \
	        done; \
	    done; \
	done

.PHONY: bench-probability
bench-probability: test-probability $(BUILD_DIR)/bench_probability
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for operation in 0 1 2 3; do \
	        case $$operation in 2) inputs='0 1';; 3) inputs='2 3';; *) inputs='0 2';; esac; \
	        for input in $$inputs; do \
	            $(TEST_RUNNER) $(BUILD_DIR)/bench_probability $$precision $$input $$operation; \
	            NUMBER2_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_probability $$precision $$input $$operation; \
	        done; \
	    done; \
	done

$(BUILD_DIR)/bench_gamma_derivatives: bench/number/native/number2/bench_gamma_derivatives.c tests/number/native/include/test_numeric_reference.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_named_circular: bench/number/native/number2/bench_named_circular.c tests/number/native/include/test_numeric_reference.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: bench-beta
bench-beta: test-beta $(BUILD_DIR)/bench_beta
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for input in 0 1 2 3 4 5 6 7; do \
	        $(TEST_RUNNER) $(BUILD_DIR)/bench_beta $$precision $$input; \
	        NUMBER2_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_beta $$precision $$input; \
	    done; \
	done

$(BUILD_DIR)/bench_random: bench/number/native/number2/bench_random.c bench/number/native/include/bench_measure.h $(PUBLIC_HEADER) $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: bench-logbeta
bench-logbeta: test-beta $(BUILD_DIR)/bench_beta
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for input in 0 1 2 3 6 7; do \
	        $(TEST_RUNNER) $(BUILD_DIR)/bench_beta $$precision $$input 1; \
	        NUMBER2_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_beta $$precision $$input 1; \
	    done; \
	done

.PHONY: bench-random
bench-random: test-random $(BUILD_DIR)/bench_random
	@set -e; for precision in 53 106 256 1024 4096 6656; do \
	    for operation in 0 1 2; do \
	        $(TEST_RUNNER) $(BUILD_DIR)/bench_random $$precision $$operation; \
	    done; \
	done

.PHONY: bench-gamma-inverses
bench-gamma-inverses: test-gamma $(BUILD_DIR)/bench_gamma
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for operation in 2 3; do \
	        for input in 0 1 2 3 4 5 6 7; do \
	            $(TEST_RUNNER) $(BUILD_DIR)/bench_gamma $$precision $$input $$operation; \
	            NUMBER2_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_gamma $$precision $$input $$operation; \
	        done; \
	    done; \
	done

.PHONY: bench-gamma-branches
bench-gamma-branches: test-gamma $(BUILD_DIR)/bench_gamma
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for operation in 4 5 6 7; do \
	        for input in 3 4 5 6; do \
	            $(TEST_RUNNER) $(BUILD_DIR)/bench_gamma $$precision $$input $$operation; \
	            NUMBER2_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_gamma $$precision $$input $$operation; \
	        done; \
	    done; \
	done

.PHONY: bench-named-circular
bench-named-circular: test-named-circular $(BUILD_DIR)/bench_named_circular
	@for precision in 53 106 256 1024 4096; do \
	    for angle in 0 1 2 3 4 5 6 7; do \
	        for operation in 0 1 2 3 4 5; do \
	            for snapshot in 0 1; do \
	                $(TEST_RUNNER) $(BUILD_DIR)/bench_named_circular $$precision $$angle $$operation $$snapshot || exit $$?; \
	            done; \
	        done; \
	    done; \
	done

.PHONY: bench-gamma-derivatives
bench-gamma-derivatives: test-gamma-derivatives $(BUILD_DIR)/bench_gamma_derivatives
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for order in 0 1 2; do \
	        for input in 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do \
	            NUMBER2_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_gamma_derivatives $$precision $$input $$order; \
	        done; \
	    done; \
	done

.PHONY: bench-polygamma
bench-polygamma: test-polygamma $(BUILD_DIR)/bench_gamma_derivatives
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for order in 3 4 5 6 7 8 9 10 11 12 13 14 15 16; do \
	        for input in 0 3 8 13 15; do \
	            NUMBER2_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_gamma_derivatives $$precision $$input $$order; \
	        done; \
	    done; \
	done

$(BUILD_DIR)/bench_geometry: bench/number/native/number2/bench_geometry.c bench/number/native/include/bench_measure.h $(BUILD_DIR)/bench_measure.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_paired: bench/number/native/number2/bench_paired.c bench/number/native/include/bench_measure.h $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_constants: bench/number/native/number2/bench_constants.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: bench-constants
bench-constants: test-constants $(BUILD_DIR)/bench_constants
	$(BUILD_DIR)/bench_constants

$(BUILD_DIR)/test_number2_math_readme: tests/number/native/number2/test_number2_math_readme.c $(PUBLIC_HEADER) \
    tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

$(BUILD_DIR)/test_number2_beta_complex_readme: tests/number/native/number2/test_number2_beta_complex_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

$(BUILD_DIR)/test_number2_polygamma_complex_readme: tests/number/native/number2/test_number2_polygamma_complex_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

$(BUILD_DIR)/test_number2_constants_readme: tests/number/native/number2/test_number2_constants_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

.PHONY: test-constants-readme
test-constants-readme: $(BUILD_DIR)/test_number2_constants_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_constants_readme


$(BUILD_DIR)/test_li: tests/number/native/maths/test_li.c $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_li_original: tests/number/native/maths/test_li_original.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/expint_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/expint_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_li_complex: tests/number/native/maths/test_li_complex.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/expint_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/expint_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_logint: bench/number/native/number2/bench_logint.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_logint_complex: bench/number/native/number2/bench_logint_complex.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/generate_logint_data: bench/number/native/generators/generate_logint_data.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lm -pthread -o $@

.PHONY: test-logint
test: test-logint
test-logint: $(BUILD_DIR)/test_li $(BUILD_DIR)/test_li_original $(BUILD_DIR)/test_li_complex
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER2_LI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_li; \
	    NUMBER2_LI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_li_original; \
	    NUMBER2_LI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_li_complex; \
	done

$(BUILD_DIR)/test_li_roots: tests/number/native/maths/test_li_roots.c $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-logint-roots
test: test-logint-roots
test-logint-roots: $(BUILD_DIR)/test_li_roots
	@set -e; for precision in 53 64 106 256 6656; do \
	    NUMBER2_LI_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_li_roots; \
	done

$(BUILD_DIR)/invexpint_reference.o: tests/number/native/maths/invexpint_reference.c tests/number/native/include/invexpint_reference.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/invexpint_complex_reference.o: tests/number/native/maths/invexpint_complex_reference.c tests/number/native/include/invexpint_complex_reference.h tests/number/native/include/expint_reference.h tests/number/native/include/invexpint_reference.h | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_complex_invexpint: tests/number/native/maths/test_complex_invexpint.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/invexpint_complex_reference.o $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invexpint_complex_reference.o $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_number2_complex_inverse_readme: tests/number/native/number2/test_number2_complex_inverse_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

.PHONY: test-complex-invexpint
test: test-complex-invexpint
test-complex-invexpint: $(BUILD_DIR)/test_complex_invexpint
	$(TEST_RUNNER) $(BUILD_DIR)/test_complex_invexpint

$(BUILD_DIR)/bench_expint_inverse_complex: bench/number/native/number2/bench_expint_inverse_complex.c $(BUILD_DIR)/invexpint_complex_reference.o $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invexpint_complex_reference.o $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_expint_inverse: tests/number/native/maths/test_expint_inverse.c $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_expint_inverse_axis: tests/number/native/maths/test_expint_inverse_axis.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_expint_inverse_axis: bench/number/native/number2/bench_expint_inverse_axis.c $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_inverse_axis_readme: tests/number/native/number2/test_number2_inverse_axis_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_FORMAT_LIBS) -o $@

.PHONY: test-expint-inverse-axis
test: test-expint-inverse-axis
test-expint-inverse-axis: $(BUILD_DIR)/test_expint_inverse_axis
	@set -e; for precision in 53 106 128 256; do \
	    NUMBER2_INVERSE_AXIS_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_inverse_axis; \
	    NUMBER2_INVERSE_AXIS_STORED=1 NUMBER2_INVERSE_AXIS_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_inverse_axis; \
	done

$(BUILD_DIR)/bench_expint_inverse: bench/number/native/number2/bench_expint_inverse.c $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: test-expint-inverse
test: test-expint-inverse
test-expint-inverse: $(BUILD_DIR)/test_expint_inverse
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER2_INVEXPINT_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_expint_inverse; \
	done

$(BUILD_DIR)/test_sinc: tests/number/native/maths/test_sinc.c $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_sinc_complex: tests/number/native/maths/test_sinc_complex.c $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_sinc_original: tests/number/native/maths/test_sinc_original.c $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-sinc
test: test-sinc
test-sinc: $(BUILD_DIR)/test_sinc $(BUILD_DIR)/test_sinc_complex $(BUILD_DIR)/test_sinc_original
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER2_SINC_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_sinc; \
	    NUMBER2_SINC_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_sinc_complex; \
	    NUMBER2_SINC_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_sinc_original; \
	done

$(BUILD_DIR)/bench_sinc: bench/number/native/number2/bench_sinc.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_sinc_complex: bench/number/native/number2/bench_sinc_complex.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_sinc_axes: bench/number/native/number2/bench_sinc_axes.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_numf_nearest: tests/number/native/numf/test_numf_nearest.c tests/number/native/include/root_capture_fixture.h tests/tests.db \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

.PHONY: test-nearest-integer
test: test-nearest-integer
test-nearest-integer: $(BUILD_DIR)/test_numf_nearest
	$(TEST_RUNNER) $(BUILD_DIR)/test_numf_nearest

$(BUILD_DIR)/invsinc_reference.o: tests/number/native/maths/invsinc_reference.c tests/number/native/include/invsinc_reference.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_sinc_inverse: tests/number/native/maths/test_sinc_inverse.c $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_sinc_inverse: bench/number/native/number2/bench_sinc_inverse.c $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_sinc_inverse_axes: bench/number/native/number2/bench_sinc_inverse_axes.c $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/check_reference_values: bench/number/native/number2/check_reference_values.c $(BUILD_DIR)/bench_reference_values.o $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_reference_values.o $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_sinc_inverse_rounding: tests/number/native/maths/test_sinc_inverse_rounding.c $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/lambert_w_reference.o: tests/number/native/maths/lambert_w_reference.c tests/number/native/include/lambert_w_reference.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_lambert_w: tests/number/native/maths/test_lambert_w.c $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_lambert_w_rounding: tests/number/native/maths/test_lambert_w_rounding.c $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_lambert_w: bench/number/native/number2/bench_lambert_w.c $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: test-sinc-inverse
test: test-sinc-inverse
test-sinc-inverse: $(BUILD_DIR)/test_sinc_inverse $(BUILD_DIR)/test_sinc_inverse_rounding
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER2_INVSINC_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_sinc_inverse; \
	    NUMBER2_INVSINC_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_sinc_inverse_rounding; \
	done

.PHONY: test-lambert-w
test: test-lambert-w
test-lambert-w: $(BUILD_DIR)/test_lambert_w $(BUILD_DIR)/test_lambert_w_rounding
	@set -e; for precision in 1 7 53 64 106 192 256 512 1024 2048 4096 6656; do \
	    NUMBER2_LAMBERT_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_lambert_w; \
	    NUMBER2_LAMBERT_PRECISION=$$precision $(TEST_RUNNER) $(BUILD_DIR)/test_lambert_w_rounding; \
	done

$(BUILD_DIR)/lambert_complex_reference.o: tests/number/native/maths/lambert_complex_reference.c tests/number/native/include/lambert_complex_reference.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_lambert_complex: tests/number/native/maths/test_lambert_complex.c $(BUILD_DIR)/lambert_complex_reference.o $(BUILD_DIR)/lambert_branch_reference.o $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/lambert_complex_reference.o $(BUILD_DIR)/lambert_branch_reference.o $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_lambert_complex: bench/number/native/number2/bench_lambert_complex.c $(BUILD_DIR)/lambert_complex_reference.o $(BUILD_DIR)/lambert_branch_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lambert_complex_reference.o $(BUILD_DIR)/lambert_branch_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

.PHONY: test-lambert-complex
test: test-lambert-complex
test-lambert-complex: $(BUILD_DIR)/test_lambert_complex
	$(TEST_RUNNER) $(BUILD_DIR)/test_lambert_complex

$(BUILD_DIR)/lambert_branch_reference.o: tests/number/native/maths/lambert_branch_reference.c tests/number/native/include/lambert_branch_reference.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_lambert_branches: tests/number/native/maths/test_lambert_branches.c $(BUILD_DIR)/lambert_branch_reference.o $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(CPPFLAGS) -Itests/number/native/include $(CFLAGS) $< $(BUILD_DIR)/lambert_branch_reference.o $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

.PHONY: test-lambert-branches
test: test-lambert-branches
test-lambert-branches: $(BUILD_DIR)/test_lambert_branches
	NUMBER2_LAMBERT_BRANCH_FRONTEND=1 $(TEST_RUNNER) $(BUILD_DIR)/test_lambert_branches

$(BUILD_DIR)/dilog_reference.o: tests/number/native/maths/dilog_reference.c tests/number/native/include/dilog_reference.h
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/clausen_reference.o: tests/number/native/maths/clausen_reference.c tests/number/native/include/clausen_reference.h
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/clausen_inverse_reference.o: tests/number/native/maths/clausen_inverse_reference.c tests/number/native/include/clausen_reference.h
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_grid_product: tests/number/native/maths/test_grid_product.c $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_grid_product: bench/number/native/number2/bench_grid_product.c $(BUILD_DIR)/bench_measure.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/test_clausen: tests/number/native/maths/test_clausen.c $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_clausen_inverse: tests/number/native/maths/test_clausen_inverse.c $(BUILD_DIR)/clausen_inverse_reference.o $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_inverse_reference.o $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/test_clausen_inverse_public: tests/number/native/maths/test_clausen_inverse_public.c $(BUILD_DIR)/clausen_inverse_reference.o $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_inverse_reference.o $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_clausen_inverse: bench/number/native/number2/bench_clausen_inverse.c $(BUILD_DIR)/clausen_inverse_reference.o $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_inverse_reference.o $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_clausen: bench/number/native/number2/bench_clausen.c $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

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

$(BUILD_DIR)/bench_complex_dilog: bench/number/native/number2/bench_complex_dilog.c $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_dilog: bench/number/native/number2/bench_dilog.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_dilog_inverse: bench/number/native/number2/bench_dilog_inverse.c $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_complex_dilog_inverse: bench/number/native/number2/bench_complex_dilog_inverse.c $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_LIBS) -o $@

$(BUILD_DIR)/polylog_integer_reference.o: tests/number/native/maths/polylog_integer_reference.c tests/number/native/include/polylog_integer_reference.h $(PUBLIC_HEADER) | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_polylog_integer: tests/number/native/maths/test_polylog_integer.c tests/tests.db $(BUILD_DIR)/polylog_integer_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/polylog_integer_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_polylog_integer: bench/number/native/number2/bench_polylog_integer.c tests/tests.db $(BUILD_DIR)/polylog_integer_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/polylog_integer_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_polylog_integer_readme: tests/number/native/number2/test_number2_polylog_integer_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) -lunistring -lsodium -lm -pthread -o $@

.PHONY: test-polylog-integer
test-polylog-integer: $(BUILD_DIR)/test_polylog_integer
	$(TEST_RUNNER) $(BUILD_DIR)/test_polylog_integer

$(BUILD_DIR)/test_polylog_integer_coefficients: tests/number/native/maths/test_polylog_integer_coefficients.c tests/tests.db \
    tests/number/native/include/numeric_fixture.h $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@

$(BUILD_DIR)/test_hurwitz: tests/number/native/maths/test_hurwitz.c tests/tests.db $(BUILD_DIR)/hurwitz_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/hurwitz_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/hurwitz_reference.o: tests/number/native/maths/hurwitz_reference.c tests/number/native/include/hurwitz_reference.h $(PUBLIC_HEADER) | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bench_hurwitz: bench/number/native/number2/bench_hurwitz.c tests/tests.db $(BUILD_DIR)/hurwitz_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/hurwitz_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_hurwitz_readme: tests/number/native/number2/test_number2_hurwitz_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) -lunistring -lsodium -lm -pthread -o $@

.PHONY: test-hurwitz
test-hurwitz: $(BUILD_DIR)/test_sum_work $(BUILD_DIR)/test_hurwitz $(BUILD_DIR)/test_hurwitz_inverse $(BUILD_DIR)/test_number2_hurwitz_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_sum_work
	$(TEST_RUNNER) $(BUILD_DIR)/test_hurwitz
	$(TEST_RUNNER) $(BUILD_DIR)/test_hurwitz_inverse
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_hurwitz_readme
	$(TEST_RUNNER) $(BUILD_DIR)/test_number2_hurwitz_inverse_readme

$(BUILD_DIR)/test_hurwitz_inverse: tests/number/native/maths/test_hurwitz_inverse.c tests/tests.db $(BUILD_DIR)/hurwitz_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/hurwitz_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_hurwitz_inverse_readme: tests/number/native/number2/test_number2_hurwitz_inverse_readme.c $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) -lunistring -lsodium -lm -pthread -o $@

test-hurwitz: $(BUILD_DIR)/test_number2_hurwitz_inverse_readme
test-format: $(BUILD_DIR)/test_number2_hurwitz_inverse_readme

$(BUILD_DIR)/lerch_reference.o: tests/number/native/maths/lerch_reference.c tests/number/native/include/lerch_reference.h tests/number/native/include/test_numeric_reference.h bench/number/native/include/bench_reference_values.h $(PUBLIC_HEADER)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_lerch: tests/number/native/maths/test_lerch.c tests/tests.db $(BUILD_DIR)/lerch_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lerch_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_lerch: bench/number/native/number2/bench_lerch.c tests/tests.db $(BUILD_DIR)/lerch_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lerch_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

.PHONY: test-lerch
test-lerch: $(BUILD_DIR)/test_lerch
	$(TEST_RUNNER) $(BUILD_DIR)/test_lerch

$(BUILD_DIR)/test_number2_lerch_readme: tests/number/native/number2/test_number2_lerch_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_TEXT_LIBS) -o $@

$(BUILD_DIR)/appell_reference.o: tests/number/native/maths/appell_reference.c tests/number/native/include/appell_reference.h tests/number/native/include/appell_family_reference.h tests/number/native/include/test_numeric_reference.h bench/number/native/include/bench_reference_values.h $(PUBLIC_HEADER)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/test_appell_fd: tests/number/native/maths/test_appell_fd.c tests/tests.db $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_appell_fd: bench/number/native/number2/bench_appell_fd.c tests/tests.db $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_number2_appell_readme: tests/number/native/number2/test_number2_appell_readme.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS)
	$(CC) -Itests/number/native/include $(TEST_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(LIBRARY) $(MARS_LIBRARY) $(MARS_TEXT_LIBS) -o $@

$(BUILD_DIR)/test_appell_family: tests/number/native/maths/test_appell_family.c tests/tests.db $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/bench_appell_family: bench/number/native/number2/bench_appell_family.c tests/tests.db $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_LIBS) -o $@

$(BUILD_DIR)/test_sum_work: tests/number/native/maths/test_sum_work.c tests/tests.db tests/number/native/include/numeric_fixture.h \
    $(PUBLIC_HEADER) tests/include/test_harness.h $(MARS_TEST_CORE_OBJECTS) \
    $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY)
	$(CC) $(TEST_CPPFLAGS) -Itests/number/native/include $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_TEST_CORE_OBJECTS) $(BUILD_DIR)/numeric_fixtures.o $(BUILD_DIR)/root_capture_fixture.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lm -pthread -o $@
