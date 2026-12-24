/**
 * @file test_random_normal.c
 * @brief Independent rounding, deterministic distribution and lazy-prefix regressions for normal sampling.
 *
 * Scripted words exercise exact halfway prefixes, very small deviates, large integer tails and equal
 * comparison prefixes. MPFR independently rounds their original dyadic witnesses plus a positive
 * unseen suffix. Separately seeded high-precision first draws establish cross-precision consistency.
 * Deterministic moments, normal-CDF bins and lag correlation check the distribution at binary64
 * precision. All fixtures are stateful executable tests; no database or memory-analysis runtime is used.
 */
#include <errno.h>
#include <fenv.h>
#include <gmp.h>
#include <math.h>
#include <stdint.h>
#include <mpfr.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_RANDOM_INTERNAL_ACCESS
#include "number2_random_internal.h"

uint64_t __real_num2_random_word(num2_random_t *random);

static size_t assertions;
static const char *context;
static const uint64_t *script;
static size_t script_size, script_offset;

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL normal sampler: %s assertion=%zu errno=%d word=%zu/%zu\n",
                context, assertions, errno, script_offset, script_size);
        exit(1);
    }
}

uint64_t __wrap_num2_random_word(num2_random_t *random)
{
    if (!script)
        return __real_num2_random_word(random);
    require(script_offset < script_size);
    return script[script_offset++];
}

static void import(mpfr_ptr result, const numf_t *value)
{
    numf_view_t view;
    require(numf_borrow(value, &view));
    mpz_t integer;
    mpz_init(integer);
    mpz_import(integer, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
    mpfr_set_z(result, integer, MPFR_RNDN);
    mpfr_mul_2si(result, result, (long)view.scale, MPFR_RNDN);
    if (view.negative)
        mpfr_neg(result, result, MPFR_RNDN);
    mpz_clear(integer);
}

static void scripted(const uint64_t *words, size_t count, size_t precision,
                     const uint64_t *fraction, size_t digits, uint64_t integer, bool negative)
{
    num2_random_t *random = num2_random_new(42);
    require(random != NULL);
    script = words;
    script_size = count;
    script_offset = 0;
    numf_t *value = num2_random_normal(random, precision);
    script = NULL;
    require(value != NULL && script_offset == count);
    require(numf_precision(value) == precision);
    mpfr_t expected, actual, suffix;
    mpfr_init2(expected, 8192);
    mpfr_init2(suffix, 8192);
    mpfr_init2(actual, precision);
    mpfr_set_ui(expected, integer, MPFR_RNDN);
    for (size_t i = 0; i < digits; ++i) {
        mpfr_set_uj(suffix, fraction[i], MPFR_RNDN);
        mpfr_mul_2si(suffix, suffix, -(long)(64 * (i + 1)), MPFR_RNDN);
        mpfr_add(expected, expected, suffix, MPFR_RNDN);
    }
    mpfr_set_ui_2exp(suffix, 1, -(long)(64 * digits + precision + 256), MPFR_RNDN);
    mpfr_add(expected, expected, suffix, MPFR_RNDN);
    if (negative)
        mpfr_neg(expected, expected, MPFR_RNDN);
    mpfr_prec_round(expected, precision, MPFR_RNDN);
    import(actual, value);
    require(mpfr_equal_p(actual, expected));
    mpfr_clears(expected, actual, suffix, (mpfr_ptr)0);
    numf_free(value);
    num2_random_free(random);
}

static void prefix_cases(void)
{
    context = "positive and negative midpoint prefixes with an unobserved positive suffix";
    const uint64_t midpoints[] = {UINT64_C(0xa000000000000000), UINT64_C(0x8000000000000400)};
    const size_t precisions[] = {2, 53};
    for (unsigned i = 0; i < 2; ++i)
        for (unsigned sign = 0; sign < 2; ++sign) {
            uint64_t words[] = {0, UINT64_MAX, UINT64_MAX, midpoints[i], sign ? UINT64_MAX : 0};
            scripted(words, 5, precisions[i], midpoints + i, 1, 0, sign != 0);
        }
    const uint64_t fraction[] = {UINT64_C(1) << 63, UINT64_C(1) << 21};
    const uint64_t wide[] = {0, UINT64_MAX, UINT64_MAX, fraction[0], 0, fraction[1]};
    scripted(wide, 6, 106, fraction, 2, 0, false);

    context = "leading-zero fractions do not become a point mass at zero";
    const uint64_t tiny_fraction[] = {0, 0, 0, 1, 0};
    const uint64_t tiny[] = {0, UINT64_MAX, UINT64_MAX, 0, 0, 0, 0, 1, 0};
    scripted(tiny, 9, 7, tiny_fraction, 5, 0, false);

    context = "tiny accepted samples retain exponents below binary64 rather than underflowing to zero";
    uint64_t extreme_fraction[22] = {0}, extreme[32] = {0, UINT64_MAX, UINT64_MAX, 0, 0};
    extreme_fraction[20] = 1;
    extreme[24] = 1;
    scripted(extreme, 26, 7, extreme_fraction, 22, 0, false);

    context = "equal prefixes grow through local storage without deciding an artificial tie";
    const uint64_t equal[] = {0, 0, 0, 0, 0, 0, UINT64_MAX, 0,
                              UINT64_MAX, UINT64_C(0xa000000000000000), 0};
    scripted(equal, 11, 2, midpoints, 1, 0, false);

    context = "the normal tail is independent of the selected significand precision";
    uint64_t tail[128];
    size_t count = 0;
    const uint64_t integer = 8;
    for (uint64_t i = 0; i < integer; ++i)
        tail[count++] = UINT64_MAX;
    tail[count++] = 0;
    tail[count++] = UINT64_MAX;
    for (uint64_t i = 0; i < integer * (integer - 1); ++i)
        tail[count++] = UINT64_MAX;
    for (uint64_t i = 0; i <= integer; ++i) {
        tail[count++] = UINT64_MAX;
        if (!i)
            tail[count++] = UINT64_C(1) << 62;
    }
    tail[count++] = 0;
    const uint64_t quarter = UINT64_C(1) << 62;
    scripted(tail, count, 1, &quarter, 1, integer, false);

    context = "selector rejection and a second descending comparison";
    const uint64_t selector_stop[] = {0, UINT64_MAX, UINT64_C(1) << 62,
                                     UINT64_C(1) << 63, 0, 0};
    const uint64_t half = UINT64_C(1) << 63;
    scripted(selector_stop, 6, 7, &half, 1, 0, false);

    context = "unbiased selector discards its incomplete product interval before an even-length run";
    const uint64_t selector_retry[] = {
        UINT64_MAX, UINT64_MAX, 0, UINT64_MAX, UINT64_MAX, UINT64_MAX,
        UINT64_C(1) << 62, UINT64_C(1) << 63, 0, UINT64_MAX,
        UINT64_C(1) << 61, UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX, 0
    };
    scripted(selector_retry, 16, 7, &half, 1, 2, false);
}

static void rounding_cases(void)
{
    context = "independent MPFR rounding of identical original high-precision first samples";
    const size_t precisions[] = {1, 2, 7, 24, 53, 58, 64, 79, 106, 127, 128, 129, 256, 1024, 6656, 16384};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    mpfr_t original, actual, expected;
    mpfr_init2(original, 16640);
    mpfr_init2(actual, 16640);
    mpfr_init2(expected, 16640);
    for (uint64_t seed = 1; seed <= 32; ++seed) {
        num2_random_t *random = num2_random_new(seed);
        require(random != NULL);
        numf_t *high = num2_random_normal(random, 16640);
        require(high != NULL);
        import(original, high);
        numf_free(high);
        num2_random_free(random);
        for (unsigned mode = 0; mode < 4; ++mode) {
            require(!fesetround(modes[mode]));
            for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
                random = num2_random_new(seed);
                require(random != NULL);
                numf_t *value = num2_random_normal(random, precisions[p]);
                require(value != NULL && numf_precision(value) == precisions[p]);
                import(actual, value);
                mpfr_set_prec(expected, precisions[p]);
                mpfr_set(expected, original, MPFR_RNDN);
                require(mpfr_equal_p(expected, actual) && fegetround() == modes[mode]);
                numf_free(value);
                num2_random_free(random);
            }
        }
    }
    require(!fesetround(FE_TONEAREST));
    mpfr_clears(original, actual, expected, (mpfr_ptr)0);
}

static void distribution_cases(void)
{
    context = "deterministic normal moments, independent CDF bins and serial correlation";
    const size_t count = 1048576;
    size_t bins[10] = {0};
    long double sum = 0, square = 0, fourth = 0, lag = 0;
    double previous = 0;
    num2_random_t *random = num2_random_new(123456789);
    require(random != NULL);
    for (size_t i = 0; i < count; ++i) {
        numf_t *value = num2_random_normal(random, 53);
        numf_view_t view;
        require(value && numf_borrow(value, &view) && view.precision == 53);
        double x = numf_trial_value(&view);
        require(isfinite(x));
        unsigned bin = x < -4 ? 0 : x >= 4 ? 9 : (unsigned)floor(x + 4) + 1;
        ++bins[bin];
        long double xx = (long double)x * x;
        sum += x;
        square += xx;
        fourth += xx * xx;
        if (i)
            lag += (long double)x * previous;
        previous = x;
        numf_free(value);
    }
    num2_random_free(random);
    long double mean = sum / count, variance = square / count - mean * mean;
    require(fabsl(mean) < .01L && variance > .99L && variance < 1.01L);
    require(fourth / count > 2.9L && fourth / count < 3.1L);
    require(fabsl(lag / (count - 1) - mean * mean) < .01L);
    mpfr_t boundary, root, cdf;
    mpfr_inits2(160, boundary, root, cdf, (mpfr_ptr)0);
    mpfr_sqrt_ui(root, 2, MPFR_RNDN);
    double prior = 0;
    long double chi_square = 0;
    for (unsigned i = 0; i < 10; ++i) {
        double current = 1;
        if (i < 9) {
            mpfr_set_si(boundary, (long)i - 4, MPFR_RNDN);
            mpfr_div(boundary, boundary, root, MPFR_RNDN);
            mpfr_neg(boundary, boundary, MPFR_RNDN);
            mpfr_erfc(cdf, boundary, MPFR_RNDN);
            mpfr_div_2ui(cdf, cdf, 1, MPFR_RNDN);
            current = mpfr_get_d(cdf, MPFR_RNDN);
        }
        long double expected = count * (current - prior), difference = bins[i] - expected;
        require(expected > 20);
        chi_square += difference * difference / expected;
        prior = current;
    }
    require(chi_square < 60);
    printf("Normal moments: mean=%.6Lf variance=%.6Lf fourth=%.6Lf lag=%.6Lf chi2=%.6Lf\n",
           mean, variance, fourth / count, lag / (count - 1) - mean * mean, chi_square);
    mpfr_clears(boundary, root, cdf, (mpfr_ptr)0);
}

int main(void)
{
    prefix_cases();
    rounding_cases();
    distribution_cases();
    mpfr_free_cache();
    printf("PASS native normal sampler: %zu assertions\n", assertions);
    return 0;
}
