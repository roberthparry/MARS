# Numerical benchmark and reference rules, included by tests/number/native/Makefile.

$(BUILD_DIR)/generate_gamma_compact: bench/number/native/number/generate_gamma_compact.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_special_limits: bench/number/native/number/generate_special_limits.c tests/tests.db \
    $(BUILD_DIR)/special_limits_reference.o $(BUILD_DIR)/error_inverse_reference.o | $(BUILD_DIR)
	$(CC) $(TEST_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/special_limits_reference.o $(BUILD_DIR)/error_inverse_reference.o $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_inline_floating: bench/number/native/number/generate_inline_floating.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_complex_exp: bench/number/native/number/generate_complex_exp.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_moderate_pairs: bench/number/native/number/generate_moderate_pairs.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_binary64: bench/number/native/number/generate_binary64.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_nearest_integer: bench/number/native/number/generate_nearest_integer.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_polylog_coefficients: bench/number/native/number/generate_polylog_coefficients.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_nonfinite_references: bench/number/native/number/generate_nonfinite_references.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -o $@

$(BUILD_DIR)/generate_fraction_domains: bench/number/native/number/generate_fraction_domains.c tests/tests.db $(MARS_LIBRARY) | $(BUILD_DIR)
	$(CC) $(MARS_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/generate_fraction_arithmetic: bench/number/native/number/generate_fraction_arithmetic.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_sum_work: bench/number/native/number/generate_sum_work.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_threaded_gaussian: bench/number/native/number/generate_threaded_gaussian.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_constant_seed_checks: bench/number/native/number/generate_constant_seed_checks.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_stirling_checks: bench/number/native/number/generate_stirling_checks.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_exp_enclosure_checks: bench/number/native/number/generate_exp_enclosure_checks.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_exponential_range: bench/number/native/number/generate_exponential_range.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -lmpfr -lgmp -o $@

$(BUILD_DIR)/bench_zeta_classified: bench/number/native/number/bench_zeta_classified.c $(PUBLIC_HEADER) $(BUILD_DIR)/bench_measure.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/generate_gamma_fixed: bench/number/native/generators/generate_gamma_fixed.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_special_limits: bench/number/native/number/bench_special_limits.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/special_limits_reference.o $(BUILD_DIR)/error_inverse_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) -Isrc/internal $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/special_limits_reference.o $(BUILD_DIR)/error_inverse_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_gaussian_finite: bench/number/native/number/bench_gaussian_finite.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/special_limits_reference.o $(BUILD_DIR)/error_inverse_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/special_limits_reference.o $(BUILD_DIR)/error_inverse_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/generate_lambert_exact_fixtures: bench/number/native/number/generate_lambert_exact_fixtures.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lgmp -o $@

$(BUILD_DIR)/bench_lambert_sum: bench/number/native/number/bench_lambert_sum.c tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/lambert_sum_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) -Isrc/internal $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lambert_sum_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_nonfinite: bench/number/native/number/bench_nonfinite.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_root_capture: bench/number/native/number/bench_root_capture.c tests/number/native/include/root_capture_fixture.h \
    tests/tests.db $(PUBLIC_HEADER) $(BUILD_DIR)/root_capture_fixture.o $(BUILD_DIR)/bench_measure.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/root_capture_fixture.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_exact_circular: bench/number/native/number/bench_exact_circular.c $(PUBLIC_HEADER) \
    $(BUILD_DIR)/bench_measure.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/generate_exact_circular: bench/number/native/number/generate_exact_circular.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -lmpfr -lgmp -o $@

$(BUILD_DIR)/generate_bessel_half: bench/number/native/number/generate_bessel_half.c bench/number/native/include/bessel_half_reference.h \
    $(BUILD_DIR)/bessel_half_reference.o
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bessel_half_reference.o -lmpc -lmpfr -lgmp -o $@

$(BUILD_DIR)/bench_beta_density: bench/number/native/number/bench_beta_density.c tests/number/native/include/beta_density_reference.h $(BUILD_DIR)/beta_density_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/beta_density_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_complex_gamma_inverse: bench/number/native/number/bench_complex_gamma_inverse.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) -Isrc/internal $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_polygamma_complex: bench/number/native/number/bench_polygamma_complex.c tests/tests.db tests/number/native/include/polygamma_complex_reference.h $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_gamma_complex: bench/number/native/number/bench_gamma_complex.c tests/number/native/include/gamma_complex_reference.h $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_beta_complex: bench/number/native/number/bench_beta_complex.c tests/tests.db tests/number/native/include/beta_complex_reference.h tests/number/native/include/beta_density_reference.h $(BUILD_DIR)/beta_density_complex_reference.o $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/beta_density_complex_reference.o $(BUILD_DIR)/beta_complex_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_gamma_inc: bench/number/native/number/bench_gamma_inc.c tests/number/native/include/gamma_inc_reference.h $(BUILD_DIR)/gamma_inc_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/gamma_inc_reference.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_hypergeometric: bench/number/native/number/bench_hypergeometric.c tests/number/native/include/hypergeometric_reference.h $(BUILD_DIR)/hypergeometric_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/hypergeometric_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/generate_display_native: bench/number/native/number/generate_display_native.c tests/tests.db $(MARS_LIBRARY) | $(BUILD_DIR)
	$(CC) -Iinclude $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_display: bench/number/native/number/bench_display.c tests/tests.db $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/generate_bessel_native: bench/number/native/number/generate_bessel_native.c tests/number/native/include/bessel_reference.h \
    tests/number/native/include/bessel_fixture.h $(BUILD_DIR)/bessel_reference.o $(BUILD_DIR)/bessel_second_reference.o \
    $(BUILD_DIR)/bessel_fixtures.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bessel_reference.o $(BUILD_DIR)/bessel_second_reference.o $(BUILD_DIR)/bessel_fixtures.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) -lmpc -lmpfr -lgmp -lm -pthread -o $@

$(BUILD_DIR)/generate_constant_seed: bench/number/native/generators/generate_constant_seed.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/generate_constant_basis: bench/number/native/generators/generate_constant_basis.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_source_varying: bench/number/native/number/bench_source_varying.c $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_zeta_pair: bench/number/native/number/bench_zeta_pair.c tests/number/native/include/zeta_pair_reference.h $(BUILD_DIR)/zeta_pair_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/zeta_pair_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_qdigamma: bench/number/native/number/bench_qdigamma.c tests/number/native/include/qdigamma_reference.h $(BUILD_DIR)/qdigamma_reference.o $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/qdigamma_reference.o $(BUILD_DIR)/polygamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_decimal: bench/number/native/number/bench_decimal.c tests/number/native/include/decimal_reference.h $(BUILD_DIR)/decimal_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/decimal_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_lommel: bench/number/native/number/bench_lommel.c tests/number/native/include/lommel_reference.h $(BUILD_DIR)/lommel_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lommel_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_bessel: bench/number/native/number/bench_bessel.c tests/number/native/include/bessel_reference.h $(BUILD_DIR)/bessel_reference.o $(BUILD_DIR)/bessel_second_reference.o $(BUILD_DIR)/bessel_fixtures.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bessel_reference.o $(BUILD_DIR)/bessel_second_reference.o $(BUILD_DIR)/bessel_fixtures.o $(BUILD_DIR)/gamma_complex_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_observations: bench/number/native/number/bench_observations.c $(BUILD_DIR)/observation_fixtures.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/observation_fixtures.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_observations: $(BUILD_DIR)/bench_original_values.o

$(BUILD_DIR)/bench_original_values.o: bench/number/native/number/bench_original_values.c bench/number/native/include/bench_original_values.h bench/number/native/include/bench_reference_values.h | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bench_qfloat: bench/number/native/number/bench_qfloat.c tests/tests.db $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/generate_numf_stirling: bench/number/native/generators/generate_numf_stirling.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/bench_polynomial: bench/number/native/number/bench_polynomial.c tests/include/test_numeric_reference.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_error_inverse: bench/number/native/number/bench_error_inverse.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/error_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/error_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_complex_error_inverse: bench/number/native/number/bench_complex_error_inverse.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_normal_cdf: bench/number/native/number/bench_normal_cdf.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_complex_normal_cdf: bench/number/native/number/bench_complex_normal_cdf.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/complex_error_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_expint: bench/number/native/number/bench_expint.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_expint_complex: bench/number/native/number/bench_expint_complex.c tests/number/native/include/expint_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

bench-expint: $(BUILD_DIR)/bench_expint $(BUILD_DIR)/bench_expint_complex
	@set -e; for precision in 53 106 256 1024 6656; do \
	    for fixture in 0 1 2 3 4 5 6 7 8 9 10; do $(TEST_RUNNER) $(BUILD_DIR)/bench_expint $$precision $$fixture; done; \
	    for fixture in 0 1 2 3 4 5 6 7 8 9; do $(TEST_RUNNER) $(BUILD_DIR)/bench_expint_complex $$precision $$fixture; done; \
	done

$(BUILD_DIR)/bench_expint_e1: bench/number/native/number/bench_expint_e1.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_expint_e1_complex: bench/number/native/number/bench_expint_e1_complex.c tests/number/native/include/expint_reference.h $(PUBLIC_HEADER) $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/generate_expint_data: bench/number/native/generators/generate_expint_data.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/generate_normal_native_data: bench/number/native/generators/generate_normal_native_data.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

bench-expint-e1: $(BUILD_DIR)/bench_expint_e1 $(BUILD_DIR)/bench_expint_e1_complex
	@set -e; for precision in 53 106 256 1024 6656; do \
	    for fixture in 0 1 2 3 4 5 6 7 8 9 10; do $(TEST_RUNNER) $(BUILD_DIR)/bench_expint_e1 $$precision $$fixture; done; \
	    for fixture in 0 1 2 3 4 5 6 7 8 9; do $(TEST_RUNNER) $(BUILD_DIR)/bench_expint_e1_complex $$precision $$fixture; done; \
	done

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

$(BUILD_DIR)/bench_error: bench/number/native/number/bench_error.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_complex_error: bench/number/native/number/bench_complex_error.c $(PUBLIC_HEADER) $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_numf: bench/number/native/numf/bench_numf.c bench/number/native/include/bench_reference.h $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lmpfr -lgmp -lm -o $@ -pthread

.PHONY: bench-numf
bench-numf: test-numf test-real-complex $(BUILD_DIR)/bench_numf
	$(BUILD_DIR)/bench_numf
	$(BUILD_DIR)/bench_numf arithmetic
	$(BUILD_DIR)/bench_numf qfloat
	$(BUILD_DIR)/bench_numf sqrt

$(BUILD_DIR)/bench_number_api: bench/number/native/number/bench_number_api.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

.PHONY: bench-number-api
bench-number-api: test-fractions $(BUILD_DIR)/bench_number_api
	$(BUILD_DIR)/bench_number_api

$(BUILD_DIR)/bench_numq: bench/number/native/numq/bench_numq.c $(PUBLIC_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

.PHONY: bench-numq
bench-numq: test-numq $(BUILD_DIR)/bench_numq
	$(BUILD_DIR)/bench_numq

$(BUILD_DIR)/gen_numz_root_workspace: bench/number/native/generators/numz/gen_root_workspace.c src/number/numz/internal/numz_root.h $(LIBRARY) $(NATIVE_BUILD_RULES)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/generate_printf_fixtures: bench/number/native/number/generate_printf_fixtures.c tests/tests.db $(MARS_LIBRARY) | $(BUILD_DIR)
	$(CC) $(MARS_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/generate_dms_fixtures: bench/number/native/number/generate_dms_fixtures.c tests/tests.db | $(BUILD_DIR)
	$(CC) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(PFQ_FIXTURE_SQL_LIBS) -lmpfr -lgmp -lm -o $@

$(BUILD_DIR)/bench_dms: bench/number/native/number/bench_dms.c tests/tests.db $(BUILD_DIR)/dms_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/dms_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_clausen_order: bench/number/native/number/bench_clausen_order.c tests/tests.db $(BUILD_DIR)/clausen_order_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_order_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_printf: bench/number/native/number/bench_printf.c tests/tests.db $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_native_ops.o: bench/number/native/number/bench_native_ops.c bench/number/native/number/include/bench_native_internal.h $(NATIVE_BUILD_RULES) | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bench_native: bench/number/native/number/bench_native.c bench/number/native/number/include/bench_native_internal.h $(BUILD_DIR)/bench_native_ops.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_native_ops.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_text: bench/number/native/number/bench_text.c tests/number/native/include/integer_text_fixture.h \
    $(BUILD_DIR)/integer_text_fixture.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/integer_text_fixture.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_integer_families: bench/number/native/number/bench_integer_families.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_fibonacci: bench/number/native/number/bench_fibonacci.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_products: bench/number/native/numz/bench_products.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

.PHONY: bench-families
bench-families: bench-reference-tests $(BUILD_DIR)/bench_integer_families
	$(BUILD_DIR)/bench_integer_families

.PHONY: bench-native bench-text test-format
bench-native: bench-reference-tests $(BUILD_DIR)/bench_native
	$(BUILD_DIR)/bench_native

bench-text: bench-reference-tests $(BUILD_DIR)/bench_text
	$(BUILD_DIR)/bench_text

$(BUILD_DIR)/bench_gcd: bench/number/native/number/bench_gcd.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_numz_support.o: bench/number/native/numz/bench_numz_support.c bench/number/native/numz/include/bench_numz_support.h include/number-t.h src/number/numz/internal/numz_arena.h $(NATIVE_BUILD_RULES) | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bench_multiply_fft: bench/number/native/numz/bench_multiply_fft.c $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_multiply_fft_fermat: bench/number/native/numz/bench_multiply_fft_fermat.c $(INTERNAL_HEADERS) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_numz: bench/number/native/numz/bench_numz.c include/number-t.h $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_add: bench/number/native/number/bench_add.c include/number-t.h $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_integer: bench/number/native/number/bench_integer.c include/number-t.h bench/number/native/numz/include/bench_numz_support.h $(BUILD_DIR)/bench_numz_support.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_dual: bench/number/native/number/bench_integer_dual.c include/number-t.h bench/number/native/numz/include/bench_numz_support.h $(BUILD_DIR)/bench_numz_support.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_divide: bench/number/native/number/bench_divide.c include/number-t.h bench/number/native/numz/include/bench_numz_support.h $(BUILD_DIR)/bench_numz_support.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_divide_multi: bench/number/native/number/bench_divide_multi.c include/number-t.h bench/number/native/numz/include/bench_numz_support.h $(BUILD_DIR)/bench_numz_support.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_numz_support.o $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_divide_owning: bench/number/native/number/bench_divide_owning.c $(PUBLIC_HEADER) \
    src/number/internal/number_integer.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/bench_measure.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) -lgmp -lm -pthread -o $@

$(BUILD_DIR)/bench_arena_batch: bench/number/native/number/bench_arena_batch.c include/number-t.h src/number/numz/internal/numz_arena.h $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

$(BUILD_DIR)/bench_words: bench/number/native/numz/bench_words.c $(WORD_HEADER) $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lgmp -lm -o $@ -pthread

bench: bench-integer

bench-add: bench-reference-tests $(BUILD_DIR)/bench_add
	$(BUILD_DIR)/bench_add

bench-sub: bench-reference-tests $(BUILD_DIR)/bench_integer
	$(BUILD_DIR)/bench_integer sub

bench-mul: bench-reference-tests $(BUILD_DIR)/bench_integer
	$(BUILD_DIR)/bench_integer mul

bench-arena-batch: bench-reference-tests $(BUILD_DIR)/bench_arena_batch
	$(BUILD_DIR)/bench_arena_batch

bench-words: bench-reference-tests $(BUILD_DIR)/bench_words
	$(BUILD_DIR)/bench_words

# Optional comparison with the already-built production library; never rebuild it here.
$(BUILD_DIR)/bench_lifecycle: bench/number/native/number/bench_lifecycle.c $(PUBLIC_HEADER) $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

bench-lifecycle: $(BUILD_DIR)/bench_lifecycle
	$(BUILD_DIR)/bench_lifecycle

# Optional existing-backend comparison; this does not add floating storage to number.
$(BUILD_DIR)/bench_qfloat_mpfr: bench/number/native/number/bench_qfloat_mpfr.c include/qfloat-t.h $(MARS_LIBRARY) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

.PHONY: bench-qfloat-mpfr
bench-qfloat-mpfr: $(BUILD_DIR)/bench_qfloat_mpfr
	$(BUILD_DIR)/bench_qfloat_mpfr

$(BUILD_DIR)/bench_zeta: bench/number/native/number/bench_zeta.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

.PHONY: bench-zeta
bench-zeta: $(BUILD_DIR)/bench_zeta
	$(BUILD_DIR)/bench_zeta

$(BUILD_DIR)/bench_rounding: bench/number/native/number/bench_rounding.c tests/include/test_numeric_reference.h bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_decimal_rounding: bench/number/native/number/bench_decimal_rounding.c tests/include/test_numeric_reference.h bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_inverse_reference.o: bench/number/native/number/bench_inverse_reference.c bench/number/native/include/bench_inverse_reference.h | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bench_measure.o: bench/number/native/number/bench_measure.c bench/number/native/include/bench_measure.h | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/bench_elementary: bench/number/native/number/bench_elementary.c bench/number/native/include/bench_inverse_reference.h bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h tests/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_inverse_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_polylog: bench/number/native/number/bench_polylog.c tests/include/test_numeric_reference.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_gamma: bench/number/native/number/bench_gamma.c tests/include/test_numeric_reference.h bench/number/native/include/bench_measure.h bench/number/native/include/bench_reference_values.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_reference_values.o: bench/number/native/number/bench_reference_values.c bench/number/native/include/bench_reference_values.h bench/number/reference/internal/legacy_number_internal.h $(NUMBER_REFERENCE_LIBRARY) | $(BUILD_DIR)
	$(CC) $(BENCH_CPPFLAGS) -Isrc/internal $(CFLAGS) -c $< -o $@

$(NUMBER_REFERENCE_LIBRARY): $(wildcard bench/number/reference/src/* bench/number/reference/include/* bench/number/reference/internal/*) bench/number/reference/module.mk bench/number/reference/format_bridge.c
	$(MAKE) -f bench/number/reference/module.mk "$@"

$(BUILD_DIR)/bench_beta: bench/number/native/number/bench_beta.c bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h tests/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_probability: bench/number/native/number/bench_probability.c bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h tests/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_circular: bench/number/native/number/bench_circular.c bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h tests/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_roots: bench/number/native/number/bench_roots.c bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h tests/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

.PHONY: bench-roots
bench-roots: test-roots $(BUILD_DIR)/bench_roots
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for degree in 4 5 7 16 31 100; do \
	        for input in 0 1; do $(TEST_RUNNER) $(BUILD_DIR)/bench_roots $$precision $$degree $$input; done; \
	    done; \
	done

$(BUILD_DIR)/bench_probability_complex: bench/number/native/number/bench_probability_complex.c bench/number/native/include/bench_reference_values.h bench/number/native/include/bench_measure.h tests/include/test_numeric_reference.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

.PHONY: bench-probability-complex
bench-probability-complex: test-probability $(BUILD_DIR)/bench_probability_complex
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for operation in 0 1 2 3; do \
	        for input in 0 1 2; do \
	            $(TEST_RUNNER) $(BUILD_DIR)/bench_probability_complex $$precision $$input $$operation; \
	            NUMBER_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_probability_complex $$precision $$input $$operation; \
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
	            NUMBER_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_probability $$precision $$input $$operation; \
	        done; \
	    done; \
	done

$(BUILD_DIR)/bench_gamma_derivatives: bench/number/native/number/bench_gamma_derivatives.c tests/include/test_numeric_reference.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_named_circular: bench/number/native/number/bench_named_circular.c tests/include/test_numeric_reference.h bench/number/native/include/bench_measure.h $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

.PHONY: bench-beta
bench-beta: test-beta $(BUILD_DIR)/bench_beta
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for input in 0 1 2 3 4 5 6 7; do \
	        $(TEST_RUNNER) $(BUILD_DIR)/bench_beta $$precision $$input; \
	        NUMBER_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_beta $$precision $$input; \
	    done; \
	done

$(BUILD_DIR)/bench_random: bench/number/native/number/bench_random.c bench/number/native/include/bench_measure.h $(PUBLIC_HEADER) $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

.PHONY: bench-logbeta
bench-logbeta: test-beta $(BUILD_DIR)/bench_beta
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for input in 0 1 2 3 6 7; do \
	        $(TEST_RUNNER) $(BUILD_DIR)/bench_beta $$precision $$input 1; \
	        NUMBER_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_beta $$precision $$input 1; \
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
	            NUMBER_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_gamma $$precision $$input $$operation; \
	        done; \
	    done; \
	done

.PHONY: bench-gamma-branches
bench-gamma-branches: test-gamma $(BUILD_DIR)/bench_gamma
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for operation in 4 5 6 7; do \
	        for input in 3 4 5 6; do \
	            $(TEST_RUNNER) $(BUILD_DIR)/bench_gamma $$precision $$input $$operation; \
	            NUMBER_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_gamma $$precision $$input $$operation; \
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
	            NUMBER_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_gamma_derivatives $$precision $$input $$order; \
	        done; \
	    done; \
	done

.PHONY: bench-polygamma
bench-polygamma: test-polygamma $(BUILD_DIR)/bench_gamma_derivatives
	@set -e; for precision in 53 106 256 1024 4096; do \
	    for order in 3 4 5 6 7 8 9 10 11 12 13 14 15 16; do \
	        for input in 0 3 8 13 15; do \
	            NUMBER_BENCH_DENSE=1 $(TEST_RUNNER) $(BUILD_DIR)/bench_gamma_derivatives $$precision $$input $$order; \
	        done; \
	    done; \
	done

$(BUILD_DIR)/bench_geometry: bench/number/native/number/bench_geometry.c bench/number/native/include/bench_measure.h $(BUILD_DIR)/bench_measure.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(BUILD_DIR)/test_numeric_reference.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_paired: bench/number/native/number/bench_paired.c bench/number/native/include/bench_measure.h $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_constants: bench/number/native/number/bench_constants.c $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

.PHONY: bench-constants
bench-constants: test-constants $(BUILD_DIR)/bench_constants
	$(BUILD_DIR)/bench_constants

$(BUILD_DIR)/bench_logint: bench/number/native/number/bench_logint.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_logint_complex: bench/number/native/number/bench_logint_complex.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/generate_logint_data: bench/number/native/generators/generate_logint_data.c $(LIBRARY)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/bench_expint_inverse_complex: bench/number/native/number/bench_expint_inverse_complex.c $(BUILD_DIR)/invexpint_complex_reference.o $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invexpint_complex_reference.o $(BUILD_DIR)/expint_reference.o $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_expint_inverse_axis: bench/number/native/number/bench_expint_inverse_axis.c $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_expint_inverse: bench/number/native/number/bench_expint_inverse.c $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invexpint_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_sinc: bench/number/native/number/bench_sinc.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_sinc_complex: bench/number/native/number/bench_sinc_complex.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_sinc_axes: bench/number/native/number/bench_sinc_axes.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_sinc_inverse: bench/number/native/number/bench_sinc_inverse.c $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_sinc_inverse_axes: bench/number/native/number/bench_sinc_inverse_axes.c $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/invsinc_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_lambert_w: bench/number/native/number/bench_lambert_w.c $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lambert_w_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_lambert_complex: bench/number/native/number/bench_lambert_complex.c $(BUILD_DIR)/lambert_complex_reference.o $(BUILD_DIR)/lambert_branch_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lambert_complex_reference.o $(BUILD_DIR)/lambert_branch_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_grid_product: bench/number/native/number/bench_grid_product.c $(BUILD_DIR)/bench_measure.o $(LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/bench_measure.o $(LIBRARY) -lm -pthread -o $@

$(BUILD_DIR)/bench_clausen_inverse: bench/number/native/number/bench_clausen_inverse.c $(BUILD_DIR)/clausen_inverse_reference.o $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_inverse_reference.o $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_clausen: bench/number/native/number/bench_clausen.c $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/clausen_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_complex_dilog: bench/number/native/number/bench_complex_dilog.c $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_dilog: bench/number/native/number/bench_dilog.c $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_dilog_inverse: bench/number/native/number/bench_dilog_inverse.c $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_complex_dilog_inverse: bench/number/native/number/bench_complex_dilog_inverse.c $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/dilog_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_polylog_integer: bench/number/native/number/bench_polylog_integer.c tests/tests.db $(BUILD_DIR)/polylog_integer_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/polylog_integer_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_hurwitz: bench/number/native/number/bench_hurwitz.c tests/tests.db $(BUILD_DIR)/hurwitz_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/hurwitz_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_lerch: bench/number/native/number/bench_lerch.c tests/tests.db $(BUILD_DIR)/lerch_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/lerch_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_appell_fd: bench/number/native/number/bench_appell_fd.c tests/tests.db $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@

$(BUILD_DIR)/bench_appell_family: bench/number/native/number/bench_appell_family.c tests/tests.db $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY)
	$(CC) $(BENCH_CPPFLAGS) $(PFQ_FIXTURE_SQL_CPPFLAGS) $(CFLAGS) $< $(BUILD_DIR)/appell_reference.o $(BUILD_DIR)/test_numeric_reference.o $(BUILD_DIR)/bench_original_values.o $(BUILD_DIR)/bench_reference_values.o $(BUILD_DIR)/bench_measure.o $(LIBRARY) $(MARS_LIBRARY) $(PFQ_FIXTURE_SQL_LIBS) $(MARS_REFERENCE_LIBS) -o $@
