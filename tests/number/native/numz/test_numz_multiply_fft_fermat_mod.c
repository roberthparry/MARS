/**
 * @file test_numz_multiply_fft_fermat_mod.c
 * @brief Independent exact residues, aliases and workspace bounds for modular FFT point products.
 *
 * Arbitrary-precision reference products are reduced modulo2^K+1 before every
 * comparison. Sparse, maximal, random and factorised operands exercise signed
 * polynomial intermediates, exact division, zero residues and the canonical
 * representation of minus one. Scratch and output sentinels bound every call.
 */
#include <gmp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MARS_NUMZ_MULTIPLY_FFT_FERMAT_INTERNAL_ACCESS
#include "numz_multiply_fft_fermat.h"

static size_t checks, current_words;
static unsigned current_pattern;
static uint64_t state = UINT64_C(0x5b2c98e3f07914a6);

static void require(bool ok, const char *message)
{
    ++checks;
    if (!ok) {
        fprintf(stderr, "Fermat point failure: %s; words=%zu pattern=%u\n", message, current_words, current_pattern);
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

static void check_case(size_t words, unsigned pattern)
{
    if (!words || words > 1056)
        abort();
    current_words = words;
    current_pattern = pattern;
    size_t scratch_count = numz_multiply_fft_fermat_mod_workspace_words(words);
    require(scratch_count != SIZE_MAX, "supported modular scratch");
    uint64_t *a = malloc((words + 3) * sizeof(*a)), *b = malloc((words + 3) * sizeof(*b));
    uint64_t *saved_a = malloc((words + 3) * sizeof(*a)), *saved_b = malloc((words + 3) * sizeof(*b));
    uint64_t *out = malloc((words + 3) * sizeof(*out)), *scratch = malloc((scratch_count + 2) * sizeof(*scratch));
    require(a && b && saved_a && saved_b && out && scratch, "point fixture allocation");
    const uint64_t sentinel = UINT64_C(0x75bc021de93a468f);
    for (size_t i = 0; i < words + 3; ++i)
        a[i] = b[i] = sentinel;
    memset(a + 1, 0, words * sizeof(*a));
    memset(b + 1, 0, words * sizeof(*b));
    for (size_t i = 0; i < words; ++i) {
        if (pattern == 1)
            a[i + 1] = b[i + 1] = UINT64_MAX;
        if (pattern == 7) {
            a[i + 1] = random_word();
            b[i + 1] = random_word();
        }
    }
    if (pattern == 2)
        a[words] = b[words] = UINT64_C(1) << 63;
    if (pattern >= 3 && pattern <= 5 && words % 3 == 0) {
        size_t h = words / 3;
        if (pattern == 3) {
            a[1] = a[h + 1] = b[1] = 1;
            for (size_t i = h; i < 2 * h; ++i)
                b[i + 1] = UINT64_MAX;
        } else {
            a[2 * h + 1] = 1;
            b[(pattern == 4 ? h : 2 * h) + 1] = 1;
        }
    }
    if (pattern == 6)
        a[1] = b[1] = 1;
    memcpy(saved_a, a, (words + 3) * sizeof(*a));
    memcpy(saved_b, b, (words + 3) * sizeof(*b));
    mpz_t x, y, modulus, expected;
    mpz_inits(x, y, modulus, expected, NULL);
    mpz_setbit(modulus, 64 * words);
    mpz_add_ui(modulus, modulus, 1);
    mpz_import(x, words, -1, sizeof(*a), 0, 0, a + 1);
    mpz_import(y, words, -1, sizeof(*b), 0, 0, b + 1);
    for (unsigned square = 0; square < 2; ++square) {
        mpz_mul(expected, x, square ? x : y);
        mpz_fdiv_r(expected, expected, modulus);
        for (unsigned alias = 0; alias < 3; ++alias) {
            memcpy(a, saved_a, (words + 3) * sizeof(*a));
            memcpy(b, saved_b, (words + 3) * sizeof(*b));
            for (size_t i = 0; i < words + 3; ++i)
                out[i] = sentinel;
            for (size_t i = 0; i < scratch_count + 2; ++i)
                scratch[i] = sentinel ^ i;
            uint64_t *destination = alias == 1 ? a + 1 : alias == 2 ? b + 1 : out + 1;
            numz_multiply_fft_fermat_mod(destination, a + 1, square ? a + 1 : b + 1,
                                         words, square != 0, scratch + 1);
            for (size_t i = 0; i <= words; ++i)
                require(destination[i] == mpz_getlimbn(expected, i), "complete canonical modular residue");
            require(destination[-1] == sentinel && destination[words + 1] == sentinel, "exact output sentinels");
            require(scratch[0] == sentinel && scratch[scratch_count + 1] == (sentinel ^ (scratch_count + 1)),
                    "exact modular workspace bound");
            if (alias != 1)
                require(!memcmp(a, saved_a, (words + 3) * sizeof(*a)), "borrowed first input unchanged");
            if (alias != 2)
                require(!memcmp(b, saved_b, (words + 3) * sizeof(*b)), "borrowed second input unchanged");
        }
    }
    mpz_clears(x, y, modulus, expected, NULL);
    free(a);
    free(b);
    free(saved_a);
    free(saved_b);
    free(out);
    free(scratch);
}

/* Keep scalar boundaries, both strategy cutovers and factorised zero/minus-one cases independently checked. */
int main(void)
{
    require(numz_multiply_fft_fermat_mod_workspace_words(0) == SIZE_MAX, "zero modulus exponent is rejected");
    require(numz_multiply_fft_fermat_mod_workspace_words(SIZE_MAX) == SIZE_MAX, "overflowing modulus is rejected");
    const size_t counts[] = {1, 2, 3, 7, 16, 47, 48, 49, 63, 64, 65, 68, 69, 71, 72, 73, 96, 130,
                              143, 144, 145, 255, 256, 264, 272, 288, 512, 513, 768, 1040, 1056};
    for (size_t i = 0; i < sizeof(counts) / sizeof(*counts); ++i)
        for (unsigned pattern = 0; pattern < 8; ++pattern)
            check_case(counts[i], pattern);
    printf("PASS exact Fermat point products: %zu assertions\n", checks);
    return 0;
}
