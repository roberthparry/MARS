/**
 * @file test_numz_div_recursive.c
 * @brief Differential quotient-block division checks with aliases and poisoned bounded workspace.
 *
 * GMP independently checks exact quotient, remainder and the reconstruction identity.
 * Structured and deterministic random inputs cover normalisation shifts, odd-length
 * divisors, recursive boundaries, zero low blocks, maximum quotient blocks and
 * multiple numerator blocks. All input words and surrounding sentinels are checked.
 * Odd leaf lengths also cover unequal recursive halves at every normalisation extreme.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gmp.h>

#define MARS_NUMZ_DIVIDE_INTERNAL_ACCESS
#include "numz_divide.h"

static size_t checks;
static uint64_t state = UINT64_C(0xa3407f549edb6219);

static void require(bool ok, const char *message)
{
    ++checks;
    if (!ok) {
        fprintf(stderr, "Recursive division failure after %zu checks: %s\n", checks, message);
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

/* Independent quotient comparisons check the selected surplus, including its tighter recursive radius. */
static void check_bounded(const mpz_t a, const mpz_t b)
{
    size_t divisor_count = mpz_size(b);
    if (divisor_count < 3 || divisor_count > NUM2_INTEGER_BOUNDED_DIVISOR_WORDS ||
        mpz_size(a) > NUM2_INTEGER_BOUNDED_DIVIDEND_WORDS)
        return;
    mpz_t left, right, reference, actual, excess;
    mpz_inits(left, right, reference, actual, excess, NULL);
    unsigned shift = (64 - mpz_sizeinbase(b, 2) % 64) % 64;
    mpz_mul_2exp(left, a, shift);
    mpz_mul_2exp(right, b, shift);
    size_t count = mpz_size(left);
    if (count > NUM2_INTEGER_BOUNDED_DIVIDEND_WORDS) {
        mpz_clears(left, right, reference, actual, excess, NULL);
        return;
    }
    size_t digits = count - divisor_count + 1;
    uint64_t dividend[count + 3], divisor[divisor_count], quotient[digits + 4];
    memset(dividend, 0, sizeof(dividend));
    memset(quotient, 0xa5, sizeof(quotient));
    size_t used;
    mpz_export(dividend + 1, &used, -1, sizeof(*dividend), 0, 0, left);
    mpz_export(divisor, &used, -1, sizeof(*divisor), 0, 0, right);
    const uint64_t guard = UINT64_C(0xac1789402edf593b);
    dividend[0] = dividend[count + 2] = quotient[0] = quotient[digits + 2] = guard;
    used = num2_integer_divide_bounded_words(quotient + 1, dividend + 1, count, divisor, divisor_count);
    require(used <= digits + 1, "bounded quotient length");
    mpz_import(actual, used, -1, sizeof(*quotient), 0, 0, quotient + 1);
    mpz_fdiv_q(reference, a, b);
    mpz_sub(excess, actual, reference);
    if (mpz_sgn(excess) < 0 || mpz_cmp_ui(excess, numz_divide_bounded_surplus(count, divisor_count)) > 0) {
        fprintf(stderr, "Bounded division count=%zu divisor=%zu bound=%zu\n", count, divisor_count,
                numz_divide_bounded_surplus(count, divisor_count));
        gmp_fprintf(stderr, "surplus=%Zd\ndividend=%Zx\ndivisor=%Zx\n", excess, left, right);
    }
    require(mpz_sgn(excess) >= 0 && mpz_cmp_ui(excess, numz_divide_bounded_surplus(count, divisor_count)) <= 0,
            "bounded quotient lies inside the independently checked surplus");
    require(dividend[0] == guard && dividend[count + 2] == guard &&
            quotient[0] == guard && quotient[digits + 2] == guard, "bounded quotient guards");
    mpz_import(actual, divisor_count, -1, sizeof(*divisor), 0, 0, divisor);
    require(mpz_cmp(actual, right) == 0, "bounded divisor remains unchanged");
    mpz_clears(left, right, reference, actual, excess, NULL);
}

static void check(const mpz_t a, const mpz_t b)
{
    size_t na = mpz_size(a), nb = mpz_size(b), nq = na - nb + 1;
    size_t ns = numz_divide_recursive_storage_words(na);
    require(ns != SIZE_MAX, "fixture scratch bound");
    uint64_t *left = calloc(na + 2, sizeof(*left)), *right = calloc(nb + 2, sizeof(*right));
    uint64_t *q = calloc(nq + 2, sizeof(*q)), *r = calloc(nb + 2, sizeof(*r));
    uint64_t *scratch = malloc((ns + 2) * sizeof(*scratch));
    require(left && right && q && r && scratch, "fixture allocations");
    mpz_t expected_q, expected_r, actual_q, actual_r, rebuilt;
    mpz_inits(expected_q, expected_r, actual_q, actual_r, rebuilt, NULL);
    mpz_tdiv_qr(expected_q, expected_r, a, b);
    for (size_t alias = 0; alias < 3; ++alias) {
        memset(left, 0, (na + 2) * sizeof(*left));
        memset(right, 0, (nb + 2) * sizeof(*right));
        size_t count;
        mpz_export(left + 1, &count, -1, sizeof(*left), 0, 0, a);
        mpz_export(right + 1, &count, -1, sizeof(*right), 0, 0, b);
        left[0] = left[na + 1] = UINT64_C(0x49a7f856321cc011);
        right[0] = right[nb + 1] = left[0];
        q[0] = q[nq + 1] = r[0] = r[nb + 1] = left[0];
        for (size_t i = 0; i < ns + 2; ++i)
            scratch[i] = UINT64_C(0xdededeadedededea);
        uint64_t *out_q = alias == 1 ? left + 1 : q + 1;
        uint64_t *out_r = alias == 2 ? right + 1 : r + 1;
        size_t nr;
        size_t used = numz_divide_recursive(out_q, out_r, left + 1, na, right + 1, nb, scratch + 1, &nr);
        mpz_import(actual_q, used, -1, sizeof(*out_q), 0, 0, out_q);
        mpz_import(actual_r, nr, -1, sizeof(*out_r), 0, 0, out_r);
        require(mpz_cmp(actual_q, expected_q) == 0, "quotient equals independent reference");
        require(mpz_cmp(actual_r, expected_r) == 0, "remainder equals independent reference");
        mpz_mul(rebuilt, actual_q, b);
        mpz_add(rebuilt, rebuilt, actual_r);
        require(mpz_cmp(rebuilt, a) == 0, "exact quotient/remainder reconstruction");
        require(mpz_cmp(actual_r, b) < 0, "remainder strictly below divisor");
        require(scratch[0] == UINT64_C(0xdededeadedededea) && scratch[ns + 1] == scratch[0],
                "recursive scratch sentinels");
        require(left[0] == left[na + 1] && right[0] == right[nb + 1] && q[0] == q[nq + 1] && r[0] == r[nb + 1],
                "input and output boundary sentinels");
        if (alias != 1) {
            mpz_import(rebuilt, na, -1, sizeof(*left), 0, 0, left + 1);
            require(mpz_cmp(rebuilt, a) == 0, "borrowed numerator unchanged");
        }
        if (alias != 2) {
            mpz_import(rebuilt, nb, -1, sizeof(*right), 0, 0, right + 1);
            require(mpz_cmp(rebuilt, b) == 0, "borrowed divisor unchanged");
        }
    }
    check_bounded(a, b);
    mpz_clears(expected_q, expected_r, actual_q, actual_r, rebuilt, NULL);
    free(scratch);
    free(r);
    free(q);
    free(right);
    free(left);
}

/* Exercise division directly, preserving all existing ordinary division/GCD fixtures. */
int main(void)
{
    const size_t lengths[] = {2, 3, 31, 32, 33, 63, 64, 65, 127, 128, 129, 255, 256, 257,
                              511, 512, 513, 1023, 1024, 2048};
    uint64_t words[10243];
    mpz_t a, b, q, r;
    mpz_inits(a, b, q, r, NULL);
    for (size_t length = 0; length < sizeof(lengths) / sizeof(*lengths); ++length) {
        size_t n = lengths[length];
        const size_t quotient_words[] = {1, 2, n / 2, n, 2 * n + 1};
        for (size_t width = 0; width < sizeof(quotient_words) / sizeof(*quotient_words); ++width) {
            for (size_t pattern = 0; pattern < 10; ++pattern) {
                for (size_t i = 0; i < n; ++i)
                    words[i] = pattern == 1 ? UINT64_MAX : pattern == 2 ? 0 : random_word();
                words[n - 1] = pattern == 1 ? UINT64_MAX : UINT64_MAX >> (pattern * 7 % 64);
                mpz_import(b, n, -1, sizeof(*words), 0, 0, words);
                size_t nq = quotient_words[width];
                for (size_t i = 0; i < nq; ++i)
                    words[i] = pattern & 1 ? UINT64_MAX : random_word();
                words[nq - 1] |= 1;
                mpz_import(q, nq, -1, sizeof(*words), 0, 0, words);
                if (pattern == 3 || pattern == 6)
                    mpz_set_ui(r, 0);
                else if (pattern == 4 || pattern == 7)
                    mpz_sub_ui(r, b, 1);
                else {
                    for (size_t i = 0; i < n; ++i)
                        words[i] = random_word();
                    mpz_import(r, n, -1, sizeof(*words), 0, 0, words);
                    mpz_mod(r, r, b);
                }
                mpz_mul(a, b, q);
                mpz_add(a, a, r);
                check(a, b);
            }
        }
        mpz_set(a, b);
        check(a, b);
    }
    /* Odd divisor lengths retain exact carries through unequal halves at each normalisation extreme. */
    const size_t leaves[] = {17, 19, 23, 29, 31, 32};
    const unsigned shifts[] = {0, 1, 31, 63};
    for (size_t leaf = 0; leaf < sizeof(leaves) / sizeof(*leaves); ++leaf) {
        for (size_t scale = 2; scale <= 32; scale *= 2) {
            size_t n = leaves[leaf] * scale - 1;
            for (size_t shift = 0; shift < sizeof(shifts) / sizeof(*shifts); ++shift) {
                for (size_t j = 0; j < n; ++j)
                    words[j] = (j & 1) ? UINT64_MAX : UINT64_C(0x12345678abcdef01);
                words[n - 1] = UINT64_MAX >> shifts[shift];
                mpz_import(b, n, -1, sizeof(*words), 0, 0, words);
                mpz_set_ui(q, 1);
                mpz_mul_2exp(q, q, 64 * (n / 2 + 1));
                mpz_sub_ui(q, q, 1);
                mpz_sub_ui(r, b, 1);
                mpz_mul(a, b, q);
                mpz_add(a, a, r);
                check(a, b);
            }
        }
    }
    require(numz_divide_recursive_storage_words(SIZE_MAX) == SIZE_MAX, "scratch bound overflow");
    mpz_clears(a, b, q, r, NULL);
    printf("PASS: %zu recursive division assertions\n", checks);
    return 0;
}
