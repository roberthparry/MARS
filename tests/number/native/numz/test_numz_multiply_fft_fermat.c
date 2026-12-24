/**
 * @file test_numz_multiply_fft_fermat.c
 * @brief Independent exact-product tests for Fermat-ring convolution and coefficient carries.
 *
 * Independent reference integers check complete products and squares. Sparse,
 * maximal, alternating, random and boundary-bit words exercise negacyclic rotations and
 * radix carries. Disjoint sentinels check the exact workspace query; inputs are
 * compared afterwards. Unsupported sizes and missing spans leave output intact.
 */
#include <gmp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MARS_NUMZ_MULTIPLY_FFT_FERMAT_INTERNAL_ACCESS
#include "numz_multiply_fft_fermat.h"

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

static void check_plan(size_t na, size_t nb, unsigned pattern, unsigned logarithm)
{
    size_t count = na + nb;
    size_t scratch_count = numz_multiply_fft_fermat_split_workspace_words(na, nb, logarithm);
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
    if (pattern == 4) {
        memset(a, 0, na * sizeof(*a));
        memset(b, 0, nb * sizeof(*b));
        a[0] = UINT64_MAX;
        b[nb - 1] = UINT64_C(1) << 63;
    }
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
        size_t used = numz_multiply_fft_fermat_split(output + 1, x, nx, y, ny, logarithm, scratch + 1);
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

static void check_case(size_t na, size_t nb, unsigned pattern)
{
    check_plan(na, nb, pattern, 0);
}

static void check_overlapping_inputs(void)
{
    uint64_t input[40], saved[40], output[36];
    for (size_t i = 0; i < 40; ++i)
        input[i] = random_word() | 1;
    memcpy(saved, input, sizeof(input));
    size_t scratch_count = numz_multiply_fft_fermat_workspace_words(17, 19);
    uint64_t *scratch = malloc(scratch_count * sizeof(*scratch));
    require(scratch != NULL, "overlapping fixture scratch");
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    for (size_t offset = 0; offset < 8; ++offset) {
        mpz_import(a, 17, -1, sizeof(uint64_t), 0, 0, input);
        mpz_import(b, 19, -1, sizeof(uint64_t), 0, 0, input + offset);
        mpz_mul(expected, a, b);
        require(numz_multiply_fft_fermat(output, input, 17, input + offset, 19, scratch) == mpz_size(expected),
                "overlapping inputs with unequal lengths are products, not squares");
        for (size_t i = 0; i < 36; ++i)
            require(output[i] == mpz_getlimbn(expected, i), "complete overlapping-input product");
        require(!memcmp(input, saved, sizeof(input)), "overlapping borrowed inputs are unchanged");
    }
    mpz_clears(a, b, expected, NULL);
    free(scratch);
}

/* Exercise supported boundaries without allocating impractically large transforms. */
/* Compare the enclosing bound against every automatic plan, including non-monotone modular scratch boundaries. */
static void check_nested_workspace_bounds(void)
{
    size_t observed = 0;
    const size_t maxima[] = {2047, 2048, 2049, 2730, 2731, 3071, 3072, 3073, 3276, 3277,
                              4095, 4096, 8191, 8192, 8193,
                              16384, 32768, 65536, 131072, 262144, 524288};
    size_t first = 1;
    require(numz_multiply_fft_fermat_bound_workspace_words(0) == 0, "empty nested transform bound");
    for (size_t i = 0; i < sizeof(maxima) / sizeof(*maxima); ++i) {
        for (size_t count = first; count <= maxima[i]; ++count) {
            size_t scratch = numz_multiply_fft_fermat_workspace_words(count, count);
            require(scratch != SIZE_MAX, "supported automatic plan has finite scratch");
            if (scratch > observed)
                observed = scratch;
        }
        size_t bound = numz_multiply_fft_fermat_bound_workspace_words(maxima[i]);
        require(bound != SIZE_MAX && bound >= observed, "enclosing scratch covers every smaller transform");
        first = maxima[i] + 1;
    }
    require(numz_multiply_fft_fermat_bound_workspace_words(SIZE_MAX) >= observed,
            "nested bound clamps lengths outside the transform domain");
}

int main(void)
{
    const size_t maximum_words = (size_t)1 << 19;
    require(numz_multiply_fft_fermat_workspace_words(0, SIZE_MAX) == 0, "empty bound avoids overflow");
    require(numz_multiply_fft_fermat_workspace_words(maximum_words, maximum_words) != SIZE_MAX,
            "maximum supported transform bound");
    require(numz_multiply_fft_fermat_workspace_words(maximum_words, maximum_words + 1) == SIZE_MAX,
            "unsupported next transform is rejected");
    require(numz_multiply_fft_fermat_workspace_words(SIZE_MAX, 1) == SIZE_MAX, "word-count overflow is rejected");
    require(numz_multiply_fft_fermat(NULL, NULL, 0, NULL, SIZE_MAX, NULL) == 0, "empty spans permit NULL");
    uint64_t output = 17, one = 1, scratch = 0;
    require(numz_multiply_fft_fermat(&output, &one, SIZE_MAX, &one, 1, &scratch) == SIZE_MAX && output == 17,
            "unsupported count preserves output");
    require(numz_multiply_fft_fermat(&output, NULL, 1, &one, 1, &scratch) == SIZE_MAX && output == 17,
            "missing non-empty input preserves output");
    require(numz_multiply_fft_fermat_split_workspace_words(1, 1, 1) == SIZE_MAX &&
            numz_multiply_fft_fermat_split_workspace_words(1, 1, 13) == SIZE_MAX,
            "unsupported split bounds are rejected");
    require(numz_multiply_fft_fermat_split(&output, &one, 1, &one, 1, 13, &scratch) == SIZE_MAX && output == 17,
            "unsupported split preserves output");
    require(numz_multiply_fft_fermat_split(NULL, NULL, 0, NULL, SIZE_MAX, 13, NULL) == 0,
            "empty explicit split avoids all accesses");
    const size_t planned_lengths[] = {1, 7, 65, 257};
    for (unsigned logarithm = 2; logarithm <= 12; ++logarithm)
        for (size_t i = 0; i < sizeof(planned_lengths) / sizeof(*planned_lengths); ++i)
            for (unsigned pattern = 0; pattern < 5; ++pattern) {
                check_plan(planned_lengths[i], planned_lengths[i], pattern, logarithm);
                check_plan(planned_lengths[i], 1, pattern, logarithm);
            }
    const size_t lengths[] = {1, 2, 3, 4, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129,
                               255, 256, 257, 511, 512, 513, 1023, 1024, 1025, 2047, 2048, 2049, 8191, 8192, 8193,
                               16383, 16384, 16385, 32767, 32768, 32769, 65536};
    for (size_t i = 0; i < sizeof(lengths) / sizeof(*lengths); ++i) {
        size_t n = lengths[i];
        for (unsigned pattern = 0; pattern < 5; ++pattern) {
            check_case(n, n, pattern);
            if (n > 1)
                check_case(n, n - 1, pattern);
            if (n > 3)
                check_case(n, 3, pattern);
        }
    }
    check_overlapping_inputs();
    check_case(maximum_words, maximum_words, 1);
    check_nested_workspace_bounds();
    printf("PASS exact transform multiplication: %zu assertions\n", checks);
    return 0;
}
