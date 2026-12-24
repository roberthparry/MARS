/**
 * @file test_numf_enclosure.c
 * @brief Independent exact-endpoint tests for absolute, relative and square-root finite enclosures.
 *
 * Native owners retain their original dyadic centres. MPFR constructs both exact interval endpoints
 * independently and rounds each once to the requested precision. Random significands, short exact
 * centres, word boundaries and midpoint neighbours check acceptance and unchanged inputs. Absolute
 * certificates vary independently of stored and requested precision and use the same independent endpoints.
 * Square-root endpoints also check exact midpoint ambiguity and word-boundary precision budgets.
 * This is an ordinary arithmetic test, without allocation instrumentation or a memory-analysis runtime.
 */
#include <errno.h>
#include <stdio.h>
#include <gmp.h>
#include <mpfr.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_MATH_INTERNAL_ACCESS
#include "number2_math_internal.h"

static size_t assertions, accepted, declined;
static size_t roots_accepted, roots_declined;

typedef struct {
    const numf_t *source;
    __int128 error;
    size_t precision;
    int status;
} persistent_trial_t;

/* Exercise the persistent mathematical factory under the same work context used by native functions. */
static void *persistent_trial(void *context)
{
    persistent_trial_t *trial = context;
    numf_t *result = NULL;
    trial->status = numf_round_absolute_persistent(trial->source, trial->error, trial->precision, &result);
    return result;
}

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "Enclosure failure at assertion %zu; errno=%d\n", assertions, errno);
        exit(1);
    }
}

/* Exact reference endpoint formation uses enough bits to retain even a very small radius. */
static void check(mpz_srcptr magnitude, int64_t scale, bool negative, size_t working,
                   size_t precision, unsigned error_bits)
{
    uint64_t words[128] = {0};
    size_t count = 0;
    mpz_export(words, &count, -1, sizeof(*words), 0, 0, magnitude);
    size_t bits = mpz_sizeinbase(magnitude, 2);
    numf_t *source = numf_from_words(words, count, scale, negative, working);
    require(source != NULL);
    size_t reference_bits = working + error_bits + 128;
    mpfr_t centre, radius, lower, upper, first, second, actual;
    mpfr_inits2(reference_bits, centre, radius, lower, upper, (mpfr_ptr)0);
    mpfr_inits2(precision, first, second, actual, (mpfr_ptr)0);
    require(!mpfr_set_z(centre, magnitude, MPFR_RNDN));
    require(!mpfr_mul_2si(centre, centre, scale, MPFR_RNDN));
    if (negative)
        mpfr_neg(centre, centre, MPFR_RNDN);
    mpfr_set_ui(radius, 1, MPFR_RNDN);
    require(!mpfr_mul_2si(radius, radius, scale + (long)bits - (long)working + error_bits, MPFR_RNDN));
    require(!mpfr_sub(lower, centre, radius, MPFR_RNDN));
    require(!mpfr_add(upper, centre, radius, MPFR_RNDN));
    mpfr_set(first, lower, MPFR_RNDN);
    mpfr_set(second, upper, MPFR_RNDN);
    bool unique = mpfr_equal_p(first, second) && mpfr_signbit(first) == mpfr_signbit(second);
    for (unsigned encoding = 0; encoding < 3; ++encoding) {
        numf_t *result = NULL;
        __int128 absolute = (__int128)scale + bits - working + error_bits;
        int status;
        if (encoding == 2) {
            persistent_trial_t trial = {source, absolute, precision, 0};
            result = numf_workspace_run(persistent_trial, &trial);
            status = trial.status;
        } else status = encoding ? numf_round_absolute(source, absolute, precision, &result) :
                                  numf_round_relative(source, error_bits, precision, &result);
        if (status < 0 || (status != 0) != unique) {
            fprintf(stderr, "bits=%zu working=%zu requested=%zu error=%u sign=%d status=%d unique=%d\n",
                    bits, working, precision, error_bits, negative, status, unique);
            require(false);
        }
        if (status) {
            ++accepted;
            numf_view_t view;
            require(numf_borrow(result, &view) && view.precision == precision);
            mpz_t integer;
            mpz_init(integer);
            mpz_import(integer, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
            require(!mpfr_set_z(actual, integer, MPFR_RNDN));
            require(!mpfr_mul_2si(actual, actual, view.scale, MPFR_RNDN));
            if (view.negative)
                mpfr_neg(actual, actual, MPFR_RNDN);
            require(mpfr_equal_p(actual, first) && mpfr_signbit(actual) == mpfr_signbit(first));
            mpz_clear(integer);
        } else {
            ++declined;
            require(result == NULL);
        }
        numf_free(result);
    }
    numf_view_t unchanged;
    require(numf_borrow(source, &unchanged));
    mpz_t retained;
    mpz_init(retained);
    mpz_import(retained, unchanged.count, -1, sizeof(uint64_t), 0, 0, unchanged.words);
    require(!mpfr_set_z(lower, retained, MPFR_RNDN));
    require(!mpfr_mul_2si(lower, lower, unchanged.scale, MPFR_RNDN));
    if (unchanged.negative)
        mpfr_neg(lower, lower, MPFR_RNDN);
    require(mpfr_equal_p(lower, centre) && unchanged.precision == working);
    mpz_clear(retained);
    numf_free(source);
    mpfr_clears(centre, radius, lower, upper, first, second, actual, (mpfr_ptr)0);
}

/* Random canonical magnitudes include precision changes across the short/native storage boundary. */
static void random_intervals(void)
{
    const size_t precisions[] = {1, 2, 16, 53, 106, 128, 256, 512, 1024, 4096};
    const int extras[] = {-7, -1, 0, 1, 2, 5, 16, 63, 64, 65, 127, 130, 256};
    uint64_t words[128], random = UINT64_C(0xb9157a408239df6d);
    mpz_t magnitude;
    mpz_init(magnitude);
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        for (unsigned e = 0; e < sizeof(extras) / sizeof(*extras); ++e) {
            long width = (long)precisions[p] + extras[e];
            size_t bits = width > 0 ? (size_t)width : 1, count = (bits + 63) / 64;
            for (unsigned sample = 0; sample < 32; ++sample) {
                for (size_t i = 0; i < count; ++i) {
                    random = random * UINT64_C(6364136223846793005) + 1;
                    words[i] = random;
                }
                if (bits % 64)
                    words[count - 1] &= (UINT64_C(1) << (bits % 64)) - 1;
                words[count - 1] |= UINT64_C(1) << ((bits - 1) % 64);
                words[0] |= 1;
                mpz_import(magnitude, count, -1, sizeof(*words), 0, 0, words);
                size_t working = bits + 32 + sample % 3 * 32;
                check(magnitude, (int64_t)(sample % 3) * 311 - 311, sample & 1, working,
                       precisions[p], sample % 27);
            }
        }
    }
    mpz_clear(magnitude);
}

/* Both sides, exact tangency, tiny radii and cross-word boundaries are independently generated. */
static void midpoint_neighbours(void)
{
    const unsigned precisions[] = {1, 2, 16, 53, 106, 128, 256, 512, 1024, 4096};
    const unsigned extras[] = {2, 3, 16, 63, 64, 65, 127};
    mpz_t centre, radius, magnitude;
    mpz_inits(centre, radius, magnitude, NULL);
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        for (unsigned e = 0; e < sizeof(extras) / sizeof(*extras); ++e) {
            unsigned bits = precisions[p] + extras[e], radius_bit = extras[e] / 2 - 1;
            mpz_set_ui(centre, 1);
            mpz_mul_2exp(centre, centre, bits - 1);
            mpz_setbit(centre, extras[e] - 1);
            mpz_set_ui(radius, 1);
            mpz_mul_2exp(radius, radius, radius_bit);
            for (int side = -1; side <= 1; ++side) {
                for (int offset = -1; offset <= 1; ++offset) {
                    mpz_set(magnitude, centre);
                    if (side < 0)
                        mpz_sub(magnitude, magnitude, radius);
                    else if (side)
                        mpz_add(magnitude, magnitude, radius);
                    if (offset < 0)
                        mpz_sub_ui(magnitude, magnitude, 1);
                    else if (offset)
                        mpz_add_ui(magnitude, magnitude, 1);
                    check(magnitude, -123, side < 0, bits + 64, precisions[p], 64 + radius_bit);
                }
            }
        }
    }
    mpz_clears(centre, radius, magnitude, NULL);
}

/* Independent exact radicand endpoints establish both the accepted result and required declines. */
static void check_root(mpz_srcptr magnitude, int64_t scale, int64_t error, size_t precision, bool ambiguous)
{
    uint64_t words[40] = {0};
    size_t count;
    mpz_export(words, &count, -1, sizeof(*words), 0, 0, magnitude);
    require(count <= 40);
    numf_t *source = numf_from_words(words, count, scale, false, 4 * precision + 256), *result = NULL;
    numf_view_t input;
    require(source && numf_borrow(source, &input));
    mpfr_t centre, radius, lower, upper, first, second, actual;
    mpfr_inits2(4 * precision + 512, centre, radius, lower, upper, (mpfr_ptr)0);
    mpfr_inits2(precision, first, second, actual, (mpfr_ptr)0);
    require(!mpfr_set_z_2exp(centre, magnitude, scale, MPFR_RNDN));
    mpfr_set_ui_2exp(radius, 1, error, MPFR_RNDN);
    require(!mpfr_sub(lower, centre, radius, MPFR_RNDN));
    require(!mpfr_add(upper, centre, radius, MPFR_RNDN));
    require(mpfr_sgn(lower) > 0);
    mpfr_sqrt(first, lower, MPFR_RNDN);
    mpfr_sqrt(second, upper, MPFR_RNDN);
    if (ambiguous)
        require(!mpfr_equal_p(first, second));
    int status = numf_sqrt_enclosed_view(&input, error, precision, &result);
    require(status >= 0);
    if (status) {
        ++roots_accepted;
        require(!ambiguous && result && mpfr_equal_p(first, second));
        numf_view_t output;
        require(numf_borrow(result, &output) && output.precision == precision);
        mpz_t integer;
        mpz_init(integer);
        mpz_import(integer, output.count, -1, sizeof(*output.words), 0, 0, output.words);
        require(!mpfr_set_z_2exp(actual, integer, output.scale, MPFR_RNDN));
        require(mpfr_equal_p(actual, first));
        mpz_clear(integer);
    } else {
        ++roots_declined;
        require(result == NULL);
    }
    numf_free(result);
    numf_free(source);
    mpfr_clears(centre, radius, lower, upper, first, second, actual, (mpfr_ptr)0);
}

static void root_intervals(void)
{
    const unsigned precisions[] = {65, 66, 106, 107, 127, 128, 255, 256, 511, 512};
    uint64_t state = UINT64_C(0x9763b12e154acf89);
    mpz_t magnitude, midpoint;
    mpz_inits(magnitude, midpoint, NULL);
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        unsigned precision = precisions[p], bits = precision + 96;
        size_t count = (bits + 63) / 64;
        uint64_t words[16];
        for (unsigned sample = 0; sample < 64; ++sample) {
            for (size_t i = 0; i < count; ++i) {
                state = state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
                words[i] = state;
            }
            if (bits % 64)
                words[count - 1] &= (UINT64_C(1) << (bits % 64)) - 1;
            words[count - 1] |= UINT64_C(1) << ((bits - 1) % 64);
            words[0] |= 1;
            mpz_import(magnitude, count, -1, sizeof(*words), 0, 0, words);
            int64_t scale = -(int64_t)bits + sample % 3;
            check_root(magnitude, scale, scale + (sample % 3) * 24, precision, false);
        }
        mpz_set_ui(midpoint, 1);
        mpz_mul_2exp(midpoint, midpoint, precision - 1);
        mpz_add_ui(midpoint, midpoint, 17);
        mpz_mul_2exp(midpoint, midpoint, 1);
        mpz_add_ui(midpoint, midpoint, 1);
        mpz_mul(magnitude, midpoint, midpoint);
        check_root(magnitude, -2 * (int64_t)precision, -4 * (int64_t)precision, precision, true);
    }
    mpz_clears(magnitude, midpoint, NULL);
    require(roots_accepted >= 300 && roots_declined >= 6);
}

/* Execute ordinary exact interval checks, retaining both accepted and ambiguous decisions. */
int main(void)
{
    random_intervals();
    midpoint_neighbours();
    root_intervals();
    require(accepted > 1000 && declined > 100);
    printf("PASS absolute and relative finite enclosures: %zu assertions; %zu accepted, %zu declined\n",
           assertions, accepted, declined);
    printf("PASS square-root enclosures: %zu accepted, %zu declined\n", roots_accepted, roots_declined);
    return 0;
}
