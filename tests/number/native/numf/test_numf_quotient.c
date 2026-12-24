/**
 * @file test_numf_quotient.c
 * @brief Independent exact references for the bounded native and portable fractional quotient kernels.
 *
 * Normalised denominators, proper numerators and every 64-to-120-bit fractional budget cover both
 * quotient digits, the single-word boundary and exact halfway ties with either parity. Random dense
 * operands complement dyadic midpoint neighbours. Owning quotients also cover half-integer remainders
 * after numerator truncation, with both tie parities and wider dispatch boundaries. Integer references are
 * calculated independently before the unchecked finite kernel is called. These are ordinary tests;
 * no memory tool or production numerical dependency is introduced.
 */
#include <errno.h>
#include <fenv.h>
#include <gmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMF_ARITHMETIC_INTERNAL_ACCESS
#include "numf_arithmetic.h"

static size_t assertions;

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "Fractional quotient failure at assertion %zu, mode %d\n", assertions, fegetround());
        exit(1);
    }
}

static uint64_t next_word(uint64_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 7;
    *state ^= *state << 17;
    return *state;
}

static void check(unsigned __int128 numerator, unsigned __int128 denominator, size_t precision,
                    mpz_ptr u, mpz_ptr d, mpz_ptr q, mpz_ptr r)
{
    uint64_t words[2] = {(uint64_t)numerator, (uint64_t)(numerator >> 64)};
    mpz_import(u, 2, -1, sizeof(uint64_t), 0, 0, words);
    words[0] = denominator;
    words[1] = denominator >> 64;
    mpz_import(d, 2, -1, sizeof(uint64_t), 0, 0, words);
    mpz_mul_2exp(u, u, precision);
    mpz_fdiv_qr(q, r, u, d);
    mpz_mul_2exp(r, r, 1);
    int order = mpz_cmp(r, d);
    bool increment = order > 0 || (!order && mpz_tstbit(q, 0));
    unsigned __int128 floor_quotient = (unsigned __int128)mpz_getlimbn(q, 1) << 64 | mpz_getlimbn(q, 0);
    if (increment)
        mpz_add_ui(q, q, 1);
    unsigned __int128 expected = (unsigned __int128)mpz_getlimbn(q, 1) << 64 | mpz_getlimbn(q, 0);
    int mode = fegetround();
    errno = E2BIG;
    require(numf_divide_fraction_pair(numerator, denominator, precision) == expected);
    require(errno == E2BIG && fegetround() == mode);
    require(numf_divide_fraction_midpoint(numerator, denominator, floor_quotient, precision) == increment);
    require(errno == E2BIG && fegetround() == mode);
    mpz_mul_2exp(u, u, 128 - precision);
    mpz_fdiv_qr(q, r, u, d);
    unsigned __int128 exact_quotient = (unsigned __int128)mpz_getlimbn(q, 1) << 64 | mpz_getlimbn(q, 0);
    const uint64_t sentinel = UINT64_C(0x715a136936da5ef3);
    uint64_t remainder[4] = {sentinel, 0, 0, sentinel};
    errno = E2BIG;
    require(numf_divide_fraction_full(numerator, denominator, remainder + 1) == exact_quotient);
    require(remainder[1] == mpz_getlimbn(r, 0) && remainder[2] == mpz_getlimbn(r, 1));
    require(remainder[0] == sentinel && remainder[3] == sentinel);
    require(errno == E2BIG && fegetround() == mode);
}

/* N=(2*Q+1)*D is an exact quotient midpoint for the denominator2*D. Its adjacent integer
 * numerators lie strictly on either side; odd D makes the truncated remainder a half-integer. */
static void owning_midpoints(void)
{
    const size_t precisions[] = {7, 53, 106, 128, 129, 144, 184, 192, 256};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    uint64_t denominator[2] = {1, 1};
    numf_view_t b = {.words = denominator, .count = 2, .scale = 1};
    mpz_t divisor, q, middle, numerator, canonical, expected, actual;
    mpz_inits(divisor, q, middle, numerator, canonical, expected, actual, NULL);
    mpz_import(divisor, 2, -1, sizeof(uint64_t), 0, 0, denominator);
    for (unsigned mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]));
        for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            for (unsigned parity = 0; parity < 2; ++parity) {
                mpz_set_ui(q, 1); mpz_mul_2exp(q, q, precisions[p] - 1); mpz_add_ui(q, q, parity);
                mpz_mul_2exp(middle, q, 1); mpz_add_ui(middle, middle, 1); mpz_mul(middle, middle, divisor);
                for (int offset = -1; offset <= 1; ++offset) {
                    mpz_set(numerator, middle);
                    if (offset < 0) mpz_sub_ui(numerator, numerator, 1);
                    if (offset > 0) mpz_add_ui(numerator, numerator, 1);
                    mp_bitcnt_t shift = mpz_scan1(numerator, 0);
                    mpz_tdiv_q_2exp(canonical, numerator, shift);
                    uint64_t words[6] = {0};
                    size_t count;
                    mpz_export(words, &count, -1, sizeof(uint64_t), 0, 0, canonical);
                    mpz_set(expected, q);
                    if (offset > 0 || (!offset && parity)) mpz_add_ui(expected, expected, 1);
                    for (unsigned sign = 0; sign < 2; ++sign) {
                        numf_view_t a = {.words = words, .count = count, .scale = (int64_t)shift, .negative = sign != 0};
                        numf_t *value = numf_binary_views(&a, &b, NUMF_DIVIDE, precisions[p]);
                        numf_view_t view;
                        require(value && numf_borrow(value, &view));
                        require(view.precision == precisions[p] && view.negative == (sign != 0) &&
                                view.scale >= 0 && view.scale <= 256);
                        mpz_import(actual, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
                        mpz_mul_2exp(actual, actual, (mp_bitcnt_t)view.scale);
                        require(!mpz_cmp(actual, expected) && fegetround() == modes[mode]);
                        numf_free(value);
                    }
                }
            }
        }
    }
    require(!fesetround(previous));
    mpz_clears(divisor, q, middle, numerator, canonical, expected, actual, NULL);
}

/* Exercise complete fractional kernels, owning midpoint neighbours and independent exact references. */
int main(void)
{
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int previous_mode = fegetround();
    mpz_t u, d, q, r;
    mpz_inits(u, d, q, r, NULL);
    uint64_t state = UINT64_C(0x71c19d57a6e37b54);
    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]));
        for (size_t precision = 64; precision <= 120; ++precision) {
            for (size_t sample = 0; sample < 128; ++sample) {
                unsigned __int128 denominator = (unsigned __int128)next_word(&state) << 64 | next_word(&state);
                denominator |= (unsigned __int128)1 << 127;
                if (sample % 8 == 0)
                    denominator = ~(unsigned __int128)0;
                else if (sample % 8 == 1)
                    denominator = (unsigned __int128)1 << 127;
                else if (sample % 8 == 2)
                    denominator = (unsigned __int128)UINT64_MAX << 64 | 1;
                unsigned __int128 numerator = (unsigned __int128)next_word(&state) << 64 | next_word(&state);
                numerator %= denominator;
                if (sample % 8 == 3)
                    numerator = denominator - 1;
                else if (sample % 8 == 4)
                    numerator = 0;
                else if (sample % 8 == 5)
                    numerator = denominator / 2;
                check(numerator, denominator, precision, u, d, q, r);
            }
            unsigned __int128 denominator = (unsigned __int128)1 << 127;
            const unsigned __int128 candidates[] = {0, 1, 2, ((unsigned __int128)1 << (precision - 1)) - 1,
                                                    ((unsigned __int128)1 << precision) - 1};
            for (size_t i = 0; i < sizeof(candidates) / sizeof(*candidates); ++i) {
                unsigned __int128 midpoint = (2 * candidates[i] + 1) << (126 - precision);
                check(midpoint - 1, denominator, precision, u, d, q, r);
                check(midpoint, denominator, precision, u, d, q, r);
                check(midpoint + 1, denominator, precision, u, d, q, r);
            }
        }
    }
    owning_midpoints();
    require(!fesetround(previous_mode));
    mpz_clears(u, d, q, r, NULL);
    printf("PASS normalised fractional quotients: %zu assertions\n", assertions);
    return 0;
}
