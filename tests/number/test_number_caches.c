/**
 * @file test_number_caches.c
 * @brief Stateful checks of private logarithm and Dirichlet-power reuse and directed complex bounds.
 *
 * These number-module white-box fixtures compare cached logarithms with independent MPC evaluations across keys,
 * signed branch-cut zeros, precision changes and uncached indices. Even zeta coefficients and Bernoulli prefixes
 * are checked against independent MPFR references across precision upgrades. Integer logarithms cover precision reuse,
 * direct calculation beyond the cache limits and invalid input. Concurrent callers exercise copied ownership
 * without running independent test cases or suites in parallel. Ordinary mathematical input cases remain in SQL.
 * Dirichlet powers are checked against higher-precision MPC evaluations across both keys, signed branch-cut zeros,
 * precision changes, uncached indices and competing threads.
 * Cloned mathematical constants retain the identity needed to recompute them at a higher precision.
 */
#include <mpc.h>
#include <pthread.h>

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#define MARS_NUMBER_ZETA_INTERNAL_ACCESS
#include "number_zeta_internal.h"
#include "test_harness.h"
#include "test_number.h"
#include "test_number_reference.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_REFERENCE_INTERNAL_ACCESS
#include "number_oracle_internal.h"

/* Keep original cache fixtures relevant to the active engine as well as the archived differential oracle. */
static bool native_complex_matches(number_t actual, mpc_srcptr expected, mpfr_prec_t precision, bool unit_floor)
{
    mpc_t value, difference;
    mpc_init2(value, precision + 64); mpc_init2(difference, precision + 64);
    mpfr_t error, bound;
    mpfr_inits2(precision + 64, error, bound, (mpfr_ptr)0);
    bool ok = num_is_finite(actual) && test_number_to_mpc(value, actual);
    if (ok) {
        mpc_sub(difference, value, expected, MPC_RNDNN);
        mpc_abs(error, difference, MPFR_RNDU);
        mpc_abs(bound, expected, MPFR_RNDD);
        if (unit_floor && mpfr_cmp_ui(bound, 1) < 0) mpfr_set_ui(bound, 1, MPFR_RNDN);
        mpfr_mul_2si(bound, bound, -precision + 4, MPFR_RNDD);
        ok = mpfr_number_p(error) && mpfr_lessequal_p(error, bound);
    }
    mpfr_clears(error, bound, (mpfr_ptr)0);
    mpc_clear(value); mpc_clear(difference);
    return ok;
}

static bool native_real_matches(number_t actual, mpfr_srcptr expected, mpfr_prec_t precision)
{
    mpfr_t value, error, bound;
    mpfr_inits2(precision + 64, value, error, bound, (mpfr_ptr)0);
    bool ok = num_is_finite(actual) && test_num_real_to_mpfr(actual, value);
    if (ok) {
        mpfr_sub(error, value, expected, MPFR_RNDN); mpfr_abs(error, error, MPFR_RNDU);
        mpfr_abs(bound, expected, MPFR_RNDD);
        if (mpfr_zero_p(bound)) mpfr_set_ui(bound, 1, MPFR_RNDN);
        mpfr_mul_2si(bound, bound, -precision + 4, MPFR_RNDD);
        ok = mpfr_number_p(error) && mpfr_lessequal_p(error, bound);
    }
    mpfr_clears(value, error, bound, (mpfr_ptr)0);
    return ok;
}

static bool cloned_constant_precision_is_preserved(void)
{
    const number_t constants[] = {NUM_PI, NUM_E, NUM_EULER_MASCHERONI};
    const size_t precisions[][2] = {{160u, 84u}, {512u, 128u}};
    bool ok = true;

    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        for (size_t c = 0; c < sizeof constants / sizeof *constants; ++c) {
            number_t high = num_const_prec(constants[c], precisions[p][0]);
            number_t constant = num_const_prec(constants[c], precisions[p][1]);
            number_t low = num_clone(constant);
            ok = num_get_prec_bits(low) == precisions[p][1] && ok;
            ok = !num_set_prec_bits(&low, precisions[p][0]) && ok;
            ok = test_number_same_bits(low, high) && ok;
            number_t sum = num_add(low, low);
            number_t reference = num_add(high, high);
            number_t scaled = num_const_prec(sum, precisions[p][0] * 2u);
            ok = num_eq(scaled, reference) && ok;
            num_destroy(&scaled);
            num_destroy(&reference);
            num_destroy(&sum);
            num_destroy(&low);
            num_destroy(&constant);
            num_destroy(&high);
        }
    }
    return ok;
}

static bool cache_log_matches(mpc_srcptr offset, unsigned long index, mpfr_prec_t precision)
{
    NUM_SCOPE(scope);
    if (!scope) return false;
    mpc_t value, reference, difference;
    mpc_init2(value, precision); mpc_init2(reference, precision + 64); mpc_init2(difference, precision + 64);
    mpfr_t error, bound;
    mpfr_inits2(precision + 64, error, bound, (mpfr_ptr)0);
    legacy_number_zeta_logarithm(value, offset, index);
    mpc_add_ui(reference, offset, index, MPC_RNDNN);
    mpc_log(reference, reference, MPC_RNDNN);
    mpc_sub(difference, value, reference, MPC_RNDNN);
    mpc_abs(error, difference, MPFR_RNDU);
    mpc_abs(bound, reference, MPFR_RNDD);
    if (mpfr_cmp_ui(bound, 1u) < 0) mpfr_set_ui(bound, 1u, MPFR_RNDN);
    mpfr_mul_2si(bound, bound, -(long)precision + 8, MPFR_RNDD);
    bool ok = mpfr_number_p(error) && mpfr_lessequal_p(error, bound);
    number_t source = test_number_from_mpc(offset, (size_t)precision);
    number_t actual = num_ln(num_add_long(source, (long)index));
    ok = native_complex_matches(actual, reference, precision, true) && ok;
    mpfr_clears(error, bound, (mpfr_ptr)0);
    mpc_clear(value); mpc_clear(reference); mpc_clear(difference);
    return ok;
}

typedef struct { unsigned index; bool ok; } cache_job_t;

static bool cache_integer_log_matches(unsigned long input, mpfr_prec_t precision)
{
    NUM_SCOPE(scope);
    if (!scope) return false;
    mpfr_t value, reference, error, bound;
    mpfr_inits2(precision, value, (mpfr_ptr)0);
    mpfr_inits2(precision + 64, reference, error, bound, (mpfr_ptr)0);
    bool ok = !legacy_number_integer_logarithm(value, input);
    mpfr_log_ui(reference, input, MPFR_RNDN);
    mpfr_sub(error, value, reference, MPFR_RNDU);
    mpfr_abs(error, error, MPFR_RNDU);
    mpfr_abs(bound, reference, MPFR_RNDD);
    if (mpfr_cmp_ui(bound, 1u) < 0) mpfr_set_ui(bound, 1u, MPFR_RNDN);
    mpfr_mul_2si(bound, bound, -(long)precision + 4, MPFR_RNDD);
    ok = ok && mpfr_number_p(error) && mpfr_lessequal_p(error, bound);
    const numf_t *cached = numf_zeta_logarithm((unsigned)input, (size_t)precision);
    number_t actual = num_float_publish(cached ? numf_with_precision(cached, (size_t)precision) : NULL);
    ok = native_real_matches(actual, reference, precision) && ok;
    mpfr_clears(value, reference, error, bound, (mpfr_ptr)0);
    return ok;
}

static bool cache_power_matches(mpc_srcptr offset, mpc_srcptr exponent, unsigned long index, mpfr_prec_t precision)
{
    NUM_SCOPE(scope);
    if (!scope) return false;
    mpc_t value, reference, negative;
    mpc_init2(value, precision); mpc_init2(reference, precision + 64); mpc_init2(negative, precision + 64);
    mpfr_t error, bound;
    mpfr_inits2(precision + 64, error, bound, (mpfr_ptr)0);
    legacy_number_dirichlet_power(value, offset, exponent, index);
    mpc_add_ui(reference, offset, index, MPC_RNDNN);
    mpc_neg(negative, exponent, MPC_RNDNN); mpc_pow(reference, reference, negative, MPC_RNDNN);
    mpc_sub(negative, value, reference, MPC_RNDNN);
    mpc_abs(error, negative, MPFR_RNDU); mpc_abs(bound, reference, MPFR_RNDD);
    mpfr_mul_2si(bound, bound, -(long)precision + 4, MPFR_RNDD);
    bool ok = mpfr_number_p(error) && mpfr_lessequal_p(error, bound);
    number_t source = test_number_from_mpc(offset, (size_t)precision);
    number_t power = test_number_from_mpc(exponent, (size_t)precision);
    number_t actual = num_pow(num_add_long(source, (long)index), num_neg(power));
    mpc_add_ui(reference, offset, index, MPC_RNDNN);
    mpc_neg(negative, exponent, MPC_RNDNN); mpc_pow(reference, reference, negative, MPC_RNDNN);
    ok = native_complex_matches(actual, reference, precision, false) && ok;
    mpfr_clears(error, bound, (mpfr_ptr)0);
    mpc_clear(value); mpc_clear(reference); mpc_clear(negative);
    return ok;
}

/* Check both Bernoulli forms and even zeta after prefix extension, using independent MPFR references. */
static bool cache_coefficient_matches(unsigned long index, mpfr_prec_t precision)
{
    NUM_SCOPE(scope);
    if (!scope) return false;
    mpfr_t value, reference, scale, error, bound;
    mpfr_init2(value, precision);
    mpfr_inits2(precision + 128, reference, scale, error, bound, (mpfr_ptr)0);
    mpfr_const_pi(scale, MPFR_RNDN); mpfr_mul_2ui(scale, scale, 1u, MPFR_RNDN);
    mpfr_pow_ui(scale, scale, 2ul * index, MPFR_RNDN);
    mpfr_zeta_ui(reference, 2ul * index, MPFR_RNDN);
    mpfr_mul_2ui(reference, reference, 1u, MPFR_RNDN); mpfr_div(reference, reference, scale, MPFR_RNDN);
    if (!(index & 1u)) mpfr_neg(reference, reference, MPFR_RNDN);
    bool ok = legacy_number_coefficient_normalised(value, index) == 0;
    mpfr_sub(error, value, reference, MPFR_RNDN); mpfr_abs(error, error, MPFR_RNDU);
    mpfr_abs(bound, reference, MPFR_RNDD); mpfr_mul_2si(bound, bound, -precision + 4, MPFR_RNDD);
    ok = ok && mpfr_number_p(error) && mpfr_lessequal_p(error, bound);
    const numf_t *coefficient = numf_zeta_coefficient((unsigned)index, (size_t)precision + 32);
    number_t normalised = num_float_publish(coefficient ? numf_with_precision(coefficient, (size_t)precision) : NULL);
    ok = native_real_matches(normalised, reference, precision) && ok;
    mpfr_fac_ui(scale, 2ul * index, MPFR_RNDN); mpfr_mul(reference, reference, scale, MPFR_RNDN);
    ok = legacy_number_coefficient_bernoulli(value, index) == 0 && ok;
    mpfr_sub(error, value, reference, MPFR_RNDN); mpfr_abs(error, error, MPFR_RNDU);
    mpfr_abs(bound, reference, MPFR_RNDD); mpfr_mul_2si(bound, bound, -precision + 4, MPFR_RNDD);
    ok = ok && mpfr_number_p(error) && mpfr_lessequal_p(error, bound);
    number_t bernoulli = num_mul_long(numf_stirling_coefficient(index), (long)(2 * index));
    bernoulli = num_mul_long(bernoulli, (long)(2 * index - 1));
    ok = native_real_matches(bernoulli, reference, precision) && ok;
    mpfr_zeta_ui(reference, 2ul * index, MPFR_RNDN);
    ok = legacy_number_coefficient_zeta(value, 2ul * index) == 0 && ok;
    mpfr_sub(error, value, reference, MPFR_RNDN); mpfr_abs(error, error, MPFR_RNDU);
    mpfr_abs(bound, reference, MPFR_RNDD); mpfr_mul_2si(bound, bound, -precision + 4, MPFR_RNDD);
    ok = ok && mpfr_number_p(error) && mpfr_lessequal_p(error, bound);
    number_t circle = num_mul_long(num_const_prec(NUM_PI, (size_t)precision + 64), 2);
    number_t degree = num_create_from_long((long)(2 * index));
    number_t native_coefficient = num_float_publish(coefficient ?
        numf_with_precision(coefficient, (size_t)precision + 32) : NULL);
    number_t even_zeta = num_div(num_mul(native_coefficient, num_pow(circle, degree)), NUM_TWO);
    if (!(index & 1u)) even_zeta = num_neg(even_zeta);
    ok = native_real_matches(even_zeta, reference, precision) && ok;
    mpfr_clears(reference, scale, error, bound, value, (mpfr_ptr)0);
    return ok;
}

/* Dyadic thread-specific keys and a separate uniform MPC sum check copied result ownership under contention. */
static bool cache_lerch_matches(mpc_srcptr offset, mpc_srcptr exponent)
{
    NUM_SCOPE(scope);
    if (!scope) return false;
    mpc_t argument, result, reference, base, negative, power, term;
    mpc_init2(argument, 640); mpc_init2(result, 512); mpc_init2(reference, 640);
    mpc_init2(base, 640); mpc_init2(negative, 640); mpc_init2(power, 640); mpc_init2(term, 640);
    mpc_set_d_d(argument, 0.125, 0.0625, MPC_RNDNN);
    mpc_neg(negative, exponent, MPC_RNDNN);
    mpc_set_ui(power, 1u, MPC_RNDNN); mpc_set_ui(reference, 0u, MPC_RNDNN);
    for (unsigned long k = 0; k < 256; ++k) {
        mpc_add_ui(base, offset, k, MPC_RNDNN); mpc_pow(term, base, negative, MPC_RNDNN);
        mpc_mul(term, term, power, MPC_RNDNN); mpc_add(reference, reference, term, MPC_RNDNN);
        mpc_mul(power, power, argument, MPC_RNDNN);
    }
    bool ok = true;
    mpfr_t error, bound;
    mpfr_inits2(640, error, bound, (mpfr_ptr)0);
    for (unsigned repeat = 0; repeat < 2; ++repeat) {
        ok = legacy_number_lerch_blocks(result, argument, exponent, offset, 512) && ok;
        mpc_sub(term, result, reference, MPC_RNDNN);
        mpc_abs(error, term, MPFR_RNDU); mpc_abs(bound, reference, MPFR_RNDD);
        mpfr_mul_2si(bound, bound, -504, MPFR_RNDD);
        ok = mpfr_number_p(error) && mpfr_lessequal_p(error, bound) && ok;
        number_t z = test_number_from_mpc(argument, 512), s = test_number_from_mpc(exponent, 512);
        number_t a = test_number_from_mpc(offset, 512);
        ok = native_complex_matches(num_lerch_phi(z, s, a), reference, 512, false) && ok;
    }
    mpfr_clears(error, bound, (mpfr_ptr)0);
    mpc_clear(argument); mpc_clear(result); mpc_clear(reference); mpc_clear(base);
    mpc_clear(negative); mpc_clear(power); mpc_clear(term);
    return ok;
}

static void *cache_log_thread(void *data)
{
    cache_job_t *job = data;
    mpc_t offset;
    mpc_t exponent;
    mpc_init2(offset, 256);
    mpc_init2(exponent, 256);
    mpc_set_d_d(exponent, 1.25, 0.125 * job->index, MPC_RNDNN);
    mpc_set_d_d(offset, 0.75 + job->index, 0.125, MPC_RNDNN);
    job->ok = true;
    for (unsigned i = 0; i < 24 && job->ok; ++i)
        job->ok = cache_log_matches(offset, i, i & 1u ? 128 : 256) &&
                  cache_integer_log_matches(i + 1u, i & 1u ? 128 : 256) &&
                  cache_power_matches(offset, exponent, i, i & 1u ? 128 : 256);
    job->ok = cache_lerch_matches(offset, exponent) && job->ok;
    mpc_clear(offset);
    mpc_clear(exponent);
    mpfr_free_cache();
    return NULL;
}

/* Verify cache keys, precision upgrades, bounded fallbacks and concurrent copied ownership. */
void run_number_cache_tests(void)
{
    ASSERT_TRUE(cloned_constant_precision_is_preserved());
    /* Prefix extension, a lower request, a higher upgrade and the uncached index exercise stateful ownership. */
    const unsigned long coefficient_indices[] = {1, 2, 64, 3, 6, 765, 2, 128, 1024, 4096, 766, 767, 768};
    const mpfr_prec_t coefficient_bits[] = {128, 128, 256, 16320, 512, 4096, 128, 4096, 256, 128, 2048, 512, 4096};
    for (size_t i = 0; i < sizeof coefficient_indices / sizeof *coefficient_indices; ++i)
        ASSERT_TRUE(cache_coefficient_matches(coefficient_indices[i], coefficient_bits[i]));
    /* Exact prefix conversion must preserve higher-precision entries and remain valid after growth and upgrades. */
    ASSERT_FALSE(legacy_number_coefficient_zeta_prefix(31, 2048));
    ASSERT_FALSE(legacy_number_coefficient_zeta_prefix(1025, 2048));
    ASSERT_FALSE(legacy_number_coefficient_zeta_prefix(64, 512));
    ASSERT_TRUE(legacy_number_coefficient_zeta_prefix(64, 6144));
    ASSERT_TRUE(cache_coefficient_matches(3, 16320));
    ASSERT_TRUE(cache_coefficient_matches(31, 4096));
    ASSERT_TRUE(cache_coefficient_matches(64, 6144));
    ASSERT_TRUE(legacy_number_coefficient_zeta_prefix(32, 2048));
    ASSERT_TRUE(legacy_number_coefficient_zeta_prefix(96, 8192));
    ASSERT_TRUE(cache_coefficient_matches(63, 6144));
    ASSERT_TRUE(cache_coefficient_matches(96, 8192));
    /* A caller's restricted exponent range must not leave non-finite coefficients in the shared cache. */
    mpfr_exp_t saved_emax = mpfr_get_emax();
    mpfr_flags_t saved_flags = mpfr_flags_save();
    int restricted = mpfr_set_emax(2);
    bool rejected = !legacy_number_coefficient_zeta_prefix(97, 9000);
    int restored = mpfr_set_emax(saved_emax);
    mpfr_flags_restore(saved_flags, MPFR_FLAGS_ALL);
    ASSERT_TRUE(!restricted && !restored && rejected);
    ASSERT_TRUE(legacy_number_coefficient_zeta_prefix(97, 9000));
    ASSERT_TRUE(cache_coefficient_matches(97, 8192));
    /* Raw Bernoulli preparation uses its own prefix state and must preserve normalised/zeta entries. */
    ASSERT_FALSE(legacy_number_coefficient_bernoulli_prepare(31, 2048));
    ASSERT_FALSE(legacy_number_coefficient_bernoulli_prepare(1025, 2048));
    ASSERT_FALSE(legacy_number_coefficient_bernoulli_prepare(64, 512));
    ASSERT_TRUE(legacy_number_coefficient_bernoulli_prepare(64, 6144));
    ASSERT_TRUE(cache_coefficient_matches(3, 16320));
    ASSERT_TRUE(cache_coefficient_matches(31, 4096));
    ASSERT_TRUE(cache_coefficient_matches(64, 6144));
    ASSERT_TRUE(legacy_number_coefficient_bernoulli_prepare(32, 2048));
    ASSERT_TRUE(legacy_number_coefficient_bernoulli_prepare(96, 8192));
    ASSERT_TRUE(cache_coefficient_matches(63, 6144));
    ASSERT_TRUE(cache_coefficient_matches(96, 8192));
    saved_flags = mpfr_flags_save();
    restricted = mpfr_set_emax(2);
    rejected = !legacy_number_coefficient_bernoulli_prepare(97, 9000);
    restored = mpfr_set_emax(saved_emax);
    mpfr_flags_restore(saved_flags, MPFR_FLAGS_ALL);
    ASSERT_TRUE(!restricted && !restored && rejected);
    ASSERT_TRUE(legacy_number_coefficient_bernoulli_prepare(97, 9000));
    ASSERT_TRUE(cache_coefficient_matches(97, 8192));
    mpc_t offset;
    mpc_t exponent;
    mpc_init2(offset, 512);
    mpc_init2(exponent, 512);
    mpc_set_d_d(exponent, 0.75, 0.125, MPC_RNDNN);
    mpc_set_d_d(offset, -1.25, 0.0, MPC_RNDNN);
    bool ok = cache_log_matches(offset, 0, 128);
    ok = cache_power_matches(offset, exponent, 0, 128) && ok;
    mpfr_set_zero(mpc_imagref(offset), -1);
    ok = cache_log_matches(offset, 0, 128) && ok;
    ok = cache_power_matches(offset, exponent, 0, 128) && ok;
    mpfr_set_zero(mpc_imagref(offset), 1);
    ok = cache_log_matches(offset, 0, 256) && ok;
    ok = cache_log_matches(offset, 0, 128) && ok;
    ok = cache_power_matches(offset, exponent, 0, 256) && ok;
    ok = cache_power_matches(offset, exponent, 0, 128) && ok;
    mpc_set_d_d(offset, 0.75, 0.125, MPC_RNDNN);
    ok = cache_log_matches(offset, 511, 4096) && ok;
    ok = cache_log_matches(offset, 511, 256) && ok;
    ok = cache_log_matches(offset, 5000, 256) && ok;
    ok = cache_power_matches(offset, exponent, 511, 4096) && ok;
    ok = cache_power_matches(offset, exponent, 511, 256) && ok;
    ok = cache_power_matches(offset, exponent, 5000, 256) && ok;
    mpc_set_d_d(exponent, 1.5, -0.125, MPC_RNDNN);
    ok = cache_power_matches(offset, exponent, 0, 256) && ok;
    mpc_set_prec(offset, 32768);
    mpc_set_d_d(offset, 0.75, 0.125, MPC_RNDNN);
    ok = cache_log_matches(offset, 0, 256) && ok;
    ok = cache_power_matches(offset, exponent, 0, 32768) && ok;
    mpc_clear(offset);
    mpc_clear(exponent);

    ok = cache_integer_log_matches(1, 128) && ok;
    ok = cache_integer_log_matches(577, 128) && ok;
    ok = cache_integer_log_matches(577, 4096) && ok;
    ok = cache_integer_log_matches(577, 128) && ok;
    ok = cache_integer_log_matches(5000, 256) && ok;
    ok = cache_integer_log_matches(577, 32768) && ok;
    mpfr_t invalid;
    mpfr_init2(invalid, 128);
    ok = legacy_number_integer_logarithm(invalid, 0) == -1 && mpfr_nan_p(invalid) && ok;
    mpfr_clear(invalid);

    pthread_t workers[4];
    cache_job_t jobs[4] = {{0}};
    unsigned started = 0;
    for (unsigned i = 0; i < 4; ++i) {
        jobs[i].index = i;
        if (pthread_create(workers + i, NULL, cache_log_thread, jobs + i)) break;
        ++started;
    }
    ok = started == 4 && ok;
    for (unsigned i = 0; i < started; ++i) ok = !pthread_join(workers[i], NULL) && jobs[i].ok && ok;

    mpc_t input;
    mpc_init2(input, 128);
    mpfr_t lower, upper, exact;
    mpfr_inits2(128, lower, upper, exact, (mpfr_ptr)0);
    mpc_set_d_d(input, 3.0, -4.0, MPC_RNDNN);
    legacy_number_mpc_abs_lower(lower, input); legacy_number_mpc_abs_upper(upper, input); mpc_abs(exact, input, MPFR_RNDN);
    ok = mpfr_cmp(lower, exact) <= 0 && mpfr_cmp(exact, upper) <= 0 && ok;
    mpfr_set_nan(mpc_imagref(input));
    legacy_number_mpc_abs_lower(lower, input); legacy_number_mpc_abs_upper(upper, input);
    ok = mpfr_nan_p(lower) && mpfr_nan_p(upper) && ok;
    mpc_set_si(input, -3, MPC_RNDNN);
    legacy_number_mpc_abs_lower(lower, input); legacy_number_mpc_abs_upper(upper, input);
    ok = !mpfr_cmp_ui(lower, 3u) && !mpfr_cmp_ui(upper, 3u) && ok;
    mpc_set_ui(input, 0u, MPC_RNDNN);
    legacy_number_mpc_abs_lower(lower, input); legacy_number_mpc_abs_upper(upper, input);
    ok = mpfr_zero_p(lower) && mpfr_zero_p(upper) && ok;
    mpfr_set_nan(mpc_realref(input));
    legacy_number_mpc_abs_lower(lower, input); legacy_number_mpc_abs_upper(upper, input);
    ok = mpfr_nan_p(lower) && mpfr_nan_p(upper) && ok;
    mpfr_clears(lower, upper, exact, (mpfr_ptr)0);
    mpc_clear(input);

    mpfr_t term, scale, reference;
    mpfr_inits2(128, term, scale, reference, (mpfr_ptr)0);
    const mpfr_prec_t precisions[] = {1, 32, 128, 4096};
    for (size_t i = 0; i < sizeof precisions / sizeof *precisions; ++i) {
        for (unsigned factor = 0; factor < 5; ++factor) {
            mpfr_set_ui_2exp(scale, 1u, -10000, MPFR_RNDN);
            for (long offset = -3; offset <= 3; ++offset) {
                mpfr_set_ui_2exp(term, 3u, -10000 - precisions[i] - factor + offset, MPFR_RNDN);
                bool small = legacy_number_series_small(term, scale, precisions[i], factor);
                mpfr_mul_2si(reference, term, (long)precisions[i] + factor, MPFR_RNDU);
                ok = (!small || mpfr_lessequal_p(reference, scale)) && ok;
            }
        }
    }
    mpfr_set_zero(term, 1); mpfr_set_zero(scale, 1);
    ok = legacy_number_series_small(term, scale, 32, 0) && ok;
    mpfr_set_ui(term, 1u, MPFR_RNDN);
    ok = !legacy_number_series_small(term, scale, 32, 0) && ok;
    mpfr_set_inf(scale, 1);
    ok = !legacy_number_series_small(term, scale, 32, 0) && ok;
    mpfr_set_ui(scale, 1u, MPFR_RNDN); mpfr_neg(term, term, MPFR_RNDN);
    ok = !legacy_number_series_small(term, scale, 32, 0) && ok;
    mpfr_set_nan(term);
    ok = !legacy_number_series_small(term, scale, 32, 0) && ok;
    mpfr_clears(term, scale, reference, (mpfr_ptr)0);
    ASSERT_TRUE(ok);
}
