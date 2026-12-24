/**
 * @file test_grid_product.c
 * @brief Independent carry, boundary and host-control checks for shared fixed-grid multiplication.
 *
 * Exact reference integers multiply complete native words before an independent binary shift. Stateful
 * deterministic fixtures exercise every bit boundary and wide carry chains under all host rounding
 * modes. Reference libraries belong only to this developer executable, never the numerical archive.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

static size_t assertions;
static uint64_t random_state = UINT64_C(0xa7eb019e518fbad3);

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL grid product: %s errno=%d\n", message, errno);
        abort();
    }
}

static uint64_t next_word(void)
{
    uint64_t value = (random_state += UINT64_C(0x9e3779b97f4a7c15));
    value = (value ^ (value >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    value = (value ^ (value >> 27)) * UINT64_C(0x94d049bb133111eb);
    return value ^ (value >> 31);
}

static void check(unsigned __int128 left, unsigned __int128 right, mpz_ptr a, mpz_ptr b, mpz_ptr expected)
{
    uint64_t first[2] = {(uint64_t)left, (uint64_t)(left >> 64)};
    uint64_t second[2] = {(uint64_t)right, (uint64_t)(right >> 64)}, words[2] = {0};
    mpz_import(a, 2, -1, sizeof(*first), 0, 0, first);
    mpz_import(b, 2, -1, sizeof(*second), 0, 0, second);
    mpz_mul(expected, a, b);
    mpz_fdiv_q_2exp(expected, expected, 126);
    if (mpz_sizeinbase(expected, 2) > 128)
        return;
    size_t used = 0;
    mpz_export(words, &used, -1, sizeof(*words), 0, 0, expected);
    require(used <= 2, "representable reference result");
    int rounding = fegetround(), flags = fetestexcept(FE_ALL_EXCEPT);
    errno = EDOM;
    unsigned __int128 result = numf_grid_product_126(left, right);
    require(result == ((unsigned __int128)words[1] << 64 | words[0]), "independent exact shifted product");
    require(errno == EDOM && fegetround() == rounding && fetestexcept(FE_ALL_EXCEPT) == flags,
            "errno and floating controls unchanged");
}

static void check_wide(const uint64_t left[3], const uint64_t right[3], mpz_ptr a, mpz_ptr b, mpz_ptr expected)
{
    uint64_t words[3] = {0}, actual[3] = {0}, alias[3] = {left[0], left[1], left[2]};
    mpz_import(a, 3, -1, sizeof(*left), 0, 0, left);
    mpz_import(b, 3, -1, sizeof(*right), 0, 0, right);
    mpz_mul(expected, a, b);
    mpz_fdiv_q_2exp(expected, expected, 160);
    if (mpz_sizeinbase(expected, 2) > 192)
        return;
    size_t used = 0;
    mpz_export(words, &used, -1, sizeof(*words), 0, 0, expected);
    int rounding = fegetround(), flags = fetestexcept(FE_ALL_EXCEPT);
    errno = EDOM;
    require(numf_grid_product_160(actual, left, right), "wide product succeeds");
    require(actual[0] == words[0] && actual[1] == words[1] && actual[2] == words[2], "wide independent product");
    require(numf_grid_product_160(alias, alias, right) &&
            alias[0] == words[0] && alias[1] == words[1] && alias[2] == words[2], "wide source/result alias");
    require(errno == EDOM && fegetround() == rounding && fetestexcept(FE_ALL_EXCEPT) == flags,
            "wide controls unchanged");
}

static void check_import(const uint64_t words[3], int64_t scale, mpz_ptr expected)
{
    numf_t *source = numf_from_words(words, 3, scale, true, 192);
    numf_view_t view;
    require(source && numf_borrow(source, &view), "actual canonical finite source view");
    mpz_import(expected, 3, -1, sizeof(*words), 0, 0, words);
    if (scale + 160 < 0)
        mpz_fdiv_q_2exp(expected, expected, (mp_bitcnt_t)(-scale - 160));
    else
        mpz_mul_2exp(expected, expected, (mp_bitcnt_t)(scale + 160));
    uint64_t reference[3] = {0}, actual[3] = {0};
    size_t used = 0;
    mpz_export(reference, &used, -1, sizeof(*reference), 0, 0, expected);
    require(used <= 3, "wide import reference fits");
    require(numf_grid_magnitude_160(&view, actual), "wide magnitude import succeeds");
    require(actual[0] == reference[0] && actual[1] == reference[1] && actual[2] == reference[2],
            "independent wide source shift ignoring sign");
    numf_free(source);
}

int main(void)
{
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    int initial = fegetround();
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "set host rounding mode");
        feclearexcept(FE_ALL_EXCEPT);
        feraiseexcept(FE_INEXACT);
        check(0, ~(unsigned __int128)0, a, b, expected);
        check(1, ~(unsigned __int128)0, a, b, expected);
        for (unsigned left_bit = 0; left_bit < 128; ++left_bit)
            for (unsigned right_bit = 0; right_bit < 128; ++right_bit) {
                unsigned __int128 x = (unsigned __int128)1 << left_bit, y = (unsigned __int128)1 << right_bit;
                check(x, y, a, b, expected);
                check(x - 1, y - 1, a, b, expected);
                check(x + 1, y - 1, a, b, expected);
                check(x - 1, y + 1, a, b, expected);
            }
        for (unsigned index = 0; index < 50000; ++index) {
            unsigned __int128 left = (unsigned __int128)next_word() << 64 | next_word();
            unsigned __int128 right = (unsigned __int128)next_word() << 64 | next_word();
            if (index & 1)
                left >>= 2;
            else
                right >>= 2;
            check(left, right, a, b, expected);
        }
        for (unsigned index = 0; index < 10000; ++index) {
            uint64_t left[3] = {next_word(), next_word(), next_word()};
            uint64_t right[3] = {next_word(), next_word(), next_word() & UINT64_C(0xffffffff)};
            check_wide(left, right, a, b, expected);
            check_import(left, -(int64_t)(192 + index % 400), expected);
        }
    }
    require(!fesetround(initial), "restore host rounding mode");
    feclearexcept(FE_ALL_EXCEPT);
    mpz_clears(a, b, expected, NULL);
    printf("PASS %zu exact grid-product assertions\n", assertions);
    return 0;
}
