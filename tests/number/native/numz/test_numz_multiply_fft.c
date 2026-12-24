/**
 * @file test_numz_multiply_fft.c
 * @brief Differential exact-convolution tests at transform and coefficient carry boundaries.
 *
 * Independent reference integers check complete products and squares. Sparse,
 * maximal, alternating and random words exercise all residue fields, CRT and
 * radix carries. Disjoint sentinels check the exact workspace query; inputs are
 * compared afterwards. Unsupported sizes and missing spans leave output intact.
 */
#include <gmp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MARS_NUMZ_MULTIPLY_FFT_INTERNAL_ACCESS
#include "numz_multiply_fft.h"

static size_t checks;
static uint64_t state = UINT64_C(0xeaa7634be519027d);

static void require(bool ok, const char *message)
{
    ++checks;
    if (!ok) {
        fprintf(stderr, "Exact transform failure: %s\n", message);
        exit(1);
    }
}

static uint64_t random_word(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static void check_case(size_t na, size_t nb, unsigned pattern)
{
    size_t count = na + nb, scratch_count = numz_multiply_fft_workspace_words(na, nb);
    require(scratch_count != SIZE_MAX, "supported workspace bound");
    uint64_t *a = malloc(na * sizeof(*a)), *b = malloc(nb * sizeof(*b));
    uint64_t *saved_a = malloc(na * sizeof(*a)), *saved_b = malloc(nb * sizeof(*b));
    uint64_t *output = malloc((count + 2) * sizeof(*output));
    uint64_t *scratch = malloc((scratch_count + 2) * sizeof(*scratch));
    require(a && b && saved_a && saved_b && output && scratch, "fixture allocation");
    for (size_t i = 0; i < na; ++i)
        a[i] = pattern == 0 ? 0 : pattern == 1 ? UINT64_MAX :
               pattern == 2 ? (i & 1 ? UINT64_C(0xffff0000ffff0000) : UINT64_C(0x0000ffff0000ffff)) : random_word();
    for (size_t i = 0; i < nb; ++i)
        b[i] = pattern == 0 ? 0 : pattern == 1 ? UINT64_MAX :
               pattern == 2 ? (i & 1 ? UINT64_C(0x0000ffff0000ffff) : UINT64_C(0xffff0000ffff0000)) : random_word();
    a[na - 1] |= 1;
    b[nb - 1] |= 1;
    memcpy(saved_a, a, na * sizeof(*a));
    memcpy(saved_b, b, nb * sizeof(*b));
    mpz_t left, right, expected;
    mpz_inits(left, right, expected, NULL);
    mpz_import(left, na, -1, sizeof(*a), 0, 0, a);
    mpz_import(right, nb, -1, sizeof(*b), 0, 0, b);
    for (unsigned mode = 0; mode < 3; ++mode) {
        if (mode == 2 && na != nb)
            continue;
        const uint64_t *x = mode == 1 ? b : a, *y = mode == 0 ? b : a;
        size_t nx = mode == 1 ? nb : na, ny = mode == 0 ? nb : na;
        mpz_mul(expected, left, mode == 2 ? left : right);
        const uint64_t sentinel = UINT64_C(0xf259ca783b6d104e);
        for (size_t i = 0; i < count + 2; ++i)
            output[i] = sentinel;
        for (size_t i = 0; i < scratch_count + 2; ++i)
            scratch[i] = sentinel ^ i;
        size_t used = numz_multiply_fft(output + 1, x, nx, y, ny, scratch + 1);
        require(used == mpz_size(expected), "normalised product length");
        for (size_t i = 0; i < count; ++i)
            require(output[i + 1] == mpz_getlimbn(expected, i), "complete exact product word");
        require(output[0] == sentinel && output[count + 1] == sentinel, "output span sentinels");
        require(scratch[0] == sentinel && scratch[scratch_count + 1] == (sentinel ^ (scratch_count + 1)),
                "queried workspace sentinels");
        require(!memcmp(a, saved_a, na * sizeof(*a)) && !memcmp(b, saved_b, nb * sizeof(*b)),
                "borrowed inputs remain unchanged");
    }
    mpz_clears(left, right, expected, NULL);
    free(a);
    free(b);
    free(saved_a);
    free(saved_b);
    free(output);
    free(scratch);
}

static void check_overlapping_inputs(void)
{
    uint64_t input[40], saved[40], output[36];
    for (size_t i = 0; i < 40; ++i)
        input[i] = random_word() | 1;
    memcpy(saved, input, sizeof(input));
    size_t scratch_count = numz_multiply_fft_workspace_words(17, 19);
    uint64_t *scratch = malloc(scratch_count * sizeof(*scratch));
    require(scratch != NULL, "overlapping fixture scratch");
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    for (size_t offset = 0; offset < 8; ++offset) {
        mpz_import(a, 17, -1, sizeof(uint64_t), 0, 0, input);
        mpz_import(b, 19, -1, sizeof(uint64_t), 0, 0, input + offset);
        mpz_mul(expected, a, b);
        require(numz_multiply_fft(output, input, 17, input + offset, 19, scratch) == mpz_size(expected),
                "overlapping inputs with unequal lengths are products, not squares");
        for (size_t i = 0; i < 36; ++i)
            require(output[i] == mpz_getlimbn(expected, i), "complete overlapping-input product");
        require(!memcmp(input, saved, sizeof(input)), "overlapping borrowed inputs are unchanged");
    }
    mpz_clears(a, b, expected, NULL);
    free(scratch);
}

/* Exercise supported boundaries without allocating impractically large transforms. */
int main(void)
{
    const size_t maximum_words = (size_t)1 << 19;
    require(numz_multiply_fft_workspace_words(0, SIZE_MAX) == 0, "empty bound avoids overflow");
    require(numz_multiply_fft_workspace_words(maximum_words, maximum_words) == ((size_t)1 << 19) * 9,
            "maximum supported transform bound");
    require(numz_multiply_fft_workspace_words(maximum_words, maximum_words + 1) == SIZE_MAX,
            "unsupported next transform is rejected");
    require(numz_multiply_fft_workspace_words(SIZE_MAX, 1) == SIZE_MAX, "word-count overflow is rejected");
    require(numz_multiply_fft(NULL, NULL, 0, NULL, SIZE_MAX, NULL) == 0, "empty spans permit NULL");
    uint64_t output = 17, one = 1, scratch = 0;
    require(numz_multiply_fft(&output, &one, SIZE_MAX, &one, 1, &scratch) == SIZE_MAX && output == 17,
            "unsupported count preserves output");
    require(numz_multiply_fft(&output, NULL, 1, &one, 1, &scratch) == SIZE_MAX && output == 17,
            "missing non-empty input preserves output");
    const size_t lengths[] = {1, 2, 3, 4, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129,
                               255, 256, 257, 511, 512, 513, 1023, 1024, 1025, 2047, 2048, 2049, 8191, 8192, 8193,
                               16383, 16384, 16385, 32767, 32768, 32769, 65536};
    for (size_t i = 0; i < sizeof(lengths) / sizeof(*lengths); ++i) {
        size_t n = lengths[i];
        for (unsigned pattern = 0; pattern < 4; ++pattern) {
            check_case(n, n, pattern);
            if (n > 1)
                check_case(n, n - 1, pattern);
            if (n > 3)
                check_case(n, 3, pattern);
        }
    }
    check_overlapping_inputs();
    check_case(maximum_words, maximum_words, 1);
    printf("PASS exact transform multiplication: %zu assertions\n", checks);
    return 0;
}
