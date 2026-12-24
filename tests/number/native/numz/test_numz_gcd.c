/**
 * @file test_numz_gcd.c
 * @brief Stateful and GMP differential checks for integer GCD, aliases and scratch failures.
 *
 * Independent Euclidean scalar expectations and GMP magnitudes cover zero, signs,
 * shared factors, long Fibonacci chains, uneven widths and leading-word boundaries.
 * Sentinels protect raw spans; restricted arenas verify transactional failures.
 */
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMZ_ARENA_INTERNAL_ACCESS
#include "numz_arena.h"
#define MARS_NUMZ_GCD_INTERNAL_ACCESS
#include "numz_gcd.h"
#define MARS_NUMZ_DIVIDE_INTERNAL_ACCESS
#include "numz_divide.h"
#include "test_numz_support.h"

static size_t checks;
static uint64_t state = UINT64_C(0x8c429be15431da7f);

static void require(bool condition, const char *message)
{
    ++checks;
    if (!condition) {
        fprintf(stderr, "GCD failure after %zu checks: %s\n", checks, message);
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

static void set_value(number2_t *value, const mpz_t reference)
{
    uint64_t words[1024];
    size_t count = 0;
    require(mpz_sizeinbase(reference, 2) <= sizeof(words) * 8, "reference fits import fixture");
    mpz_export(words, &count, -1, sizeof(*words), 0, 0, reference);
    require(num2_set_words(value, words, count, mpz_sgn(reference) < 0), "import exact fixture");
}

static void equal(const number2_t *value, const mpz_t reference)
{
    int sign = mpz_sgn(reference);
    require(num2_sign_of(value) == sign, "result sign agrees with GMP");
    size_t count = sign ? (mpz_sizeinbase(reference, 2) + 63) / 64 : 0;
    require(num2_word_count(value) == count, "result length agrees with GMP");
    for (size_t i = 0; i < count; ++i)
        require(num2_word(value, i) == mpz_getlimbn(reference, (mp_size_t)i), "result word agrees with GMP");
}

static void check_pair(const mpz_t first, const mpz_t second)
{
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    number2_t left = test_numz_new(), right = test_numz_new(), result = test_numz_new();
    require(num2_is_valid(left) && num2_is_valid(right) && num2_is_valid(result), "construct fixture handles");
    for (size_t signs = 0; signs < 4; ++signs) {
        mpz_abs(a, first);
        mpz_abs(b, second);
        if (signs & 1)
            mpz_neg(a, a);
        if (signs & 2)
            mpz_neg(b, b);
        mpz_gcd(expected, a, b);
        set_value(&left, a);
        set_value(&right, b);
        number2_t owned = num2_gcd(left, right);
        require(num2_is_valid(owned), "public GCD returns independent owned result");
        equal(&owned, expected);
        equal(&left, a);
        equal(&right, b);
        num2_destroy(&owned);
        for (size_t alias = 0; alias < 3; ++alias) {
            set_value(&left, a);
            set_value(&right, b);
            number2_t *output = alias == 1 ? &left : alias == 2 ? &right : &result;
            require(num2_gcd_into(&left, &right, output), "reusable GCD accepts every exact output alias");
            equal(output, expected);
            if (alias != 1)
                equal(&left, a);
            if (alias != 2)
                equal(&right, b);
        }
    }
    num2_destroy(&result);
    num2_destroy(&right);
    num2_destroy(&left);
    mpz_clears(a, b, expected, NULL);
}

static void check_words(void)
{
    for (uint64_t a = 0; a < 512; ++a) {
        for (uint64_t b = 0; b < 512; ++b) {
            uint64_t x = a, y = b;
            while (y) {
                uint64_t remainder = x % y;
                x = y;
                y = remainder;
            }
            require(numz_gcd_word(a, b) == x, "exhaustive small words agree with independent Euclidean reduction");
            if ((a & 1) && b < a)
                require(numz_gcd_finish_word(a, b) == x, "bounded odd finishing agrees with independent Euclid");
        }
    }
    mpz_t a, b;
    mpz_inits(a, b, NULL);
    for (size_t i = 0; i < 512; ++i) {
        uint64_t x = random_word(), y = random_word();
        mpz_import(a, 1, -1, sizeof(x), 0, 0, &x);
        mpz_import(b, 1, -1, sizeof(y), 0, 0, &y);
        check_pair(a, b);
        uint64_t divisor = x | 1, remainder = y % divisor;
        uint64_t first = divisor, second = remainder;
        while (second) {
            uint64_t next = first % second;
            first = second;
            second = next;
        }
        require(numz_gcd_finish_word(divisor, remainder) == first,
                "full-width odd finishing preserves the exact independent GCD");
    }
    for (unsigned bit = 0; bit < 64; ++bit) {
        mpz_set_ui(a, 1);
        mpz_mul_2exp(a, a, bit);
        mpz_sub_ui(b, a, 1);
        check_pair(a, b);
        mpz_add_ui(b, a, 1);
        check_pair(a, b);
        check_pair(a, a);
    }
    mpz_set_ui(a, 0);
    mpz_set_ui(b, 0);
    check_pair(a, b);
    mpz_set_ui(b, 42);
    check_pair(a, b);
    check_pair(b, a);
    mpz_clears(a, b, NULL);
}

static void check_large(void)
{
    mpz_t a, b, factor;
    mpz_inits(a, b, factor, NULL);
    const size_t lengths[] = {2, 3, 4, 8, 16, 32, 64, 128};
    for (size_t n = 0; n < sizeof(lengths) / sizeof(*lengths); ++n) {
        for (size_t pattern = 0; pattern < 32; ++pattern) {
            uint64_t first[128], second[128];
            size_t count = lengths[n], other = pattern & 1 ? count / 2 : count;
            for (size_t i = 0; i < count; ++i) {
                first[i] = random_word();
                second[i] = random_word();
            }
            first[count - 1] = pattern & 2 ? 1 : first[count - 1] | (UINT64_C(1) << 63);
            second[other - 1] = pattern & 2 ? 1 : second[other - 1] | (UINT64_C(1) << 63);
            mpz_import(a, count, -1, sizeof(*first), 0, 0, first);
            mpz_import(b, other, -1, sizeof(*second), 0, 0, second);
            if (pattern & 4) {
                mpz_set_ui(factor, 65537);
                mpz_mul_2exp(factor, factor, pattern * 3);
                mpz_mul(a, a, factor);
                mpz_mul(b, b, factor);
            }
            check_pair(a, b);
            check_pair(b, a);
            if (!pattern) {
                check_pair(a, a);
                mpz_set_ui(factor, 0);
                check_pair(a, factor);
                check_pair(factor, a);
            }
        }
    }
    for (unsigned n = 128; n <= 16384; n *= 2) {
        mpz_fib2_ui(a, b, n);
        check_pair(a, b);
    }
    mpz_set_ui(a, 3);
    mpz_mul_2exp(a, a, 8192);
    mpz_set_ui(b, 5);
    mpz_mul_2exp(b, b, 4096);
    check_pair(a, b);
    const unsigned shifts[] = {0, 1, 31, 63, 64, 65, 127, 128, 4096};
    const unsigned powers[] = {0, 1, 31, 63};
    for (size_t i = 0; i < sizeof(shifts) / sizeof(*shifts); ++i) {
        for (size_t j = 0; j < sizeof(powers) / sizeof(*powers); ++j) {
            mpz_set_ui(a, 3);
            mpz_mul_2exp(a, a, shifts[i]);
            mpz_set_ui(b, 1);
            mpz_mul_2exp(b, b, powers[j]);
            check_pair(a, b);
            check_pair(b, a);
        }
    }
    mpz_clears(a, b, factor, NULL);
}

static void check_spans(void)
{
    const uint64_t marker = UINT64_C(0xf92b618cda374e05);
    uint64_t left[18], right[18], output[18], workspace[6 * 17 + 2];
    mpz_t a, b, gcd;
    mpz_inits(a, b, gcd, NULL);
    for (size_t count = 2; count <= 16; ++count) {
        for (size_t alias = 0; alias < 3; ++alias) {
            for (size_t i = 0; i < 18; ++i)
                left[i] = right[i] = output[i] = marker;
            for (size_t i = 1; i <= count; ++i) {
                left[i] = random_word();
                right[i] = random_word();
            }
            left[count] |= UINT64_C(1) << 63;
            right[count] |= UINT64_C(1) << 63;
            mpz_import(a, count, -1, sizeof(*left), 0, 0, left + 1);
            mpz_import(b, count, -1, sizeof(*right), 0, 0, right + 1);
            mpz_gcd(gcd, a, b);
            size_t boundary = 6 * (count + 1) + 1;
            workspace[0] = workspace[boundary] = marker;
            uint64_t *out = alias == 1 ? left + 1 : alias == 2 ? right + 1 : output + 1;
            size_t used = numz_gcd_magnitudes(out, left + 1, count, right + 1, count, workspace + 1);
            require(used == (mpz_sizeinbase(gcd, 2) + 63) / 64, "raw GCD result length");
            for (size_t i = 0; i < used; ++i)
                require(out[i] == mpz_getlimbn(gcd, (mp_size_t)i), "raw GCD word");
            require(workspace[0] == marker && workspace[boundary] == marker, "scratch sentinels survive");
            require(left[0] == marker && left[count + 1] == marker && right[0] == marker &&
                    right[count + 1] == marker && output[0] == marker && output[count + 1] == marker,
                    "every output/input span sentinel survives");
        }
    }
    mpz_clears(a, b, gcd, NULL);
}

static void check_pair_boundaries(void)
{
    const uint64_t high[] = {1, 2, UINT64_C(1) << 31, UINT64_C(1) << 63, UINT64_MAX};
    const uint64_t low[] = {0, 1, UINT64_C(1) << 63, UINT64_MAX};
    mpz_t a, b;
    mpz_inits(a, b, NULL);
    for (size_t i = 0; i < sizeof(high) / sizeof(*high); ++i) {
        for (size_t j = 0; j < sizeof(high) / sizeof(*high); ++j) {
            for (size_t k = 0; k < sizeof(low) / sizeof(*low); ++k) {
                uint64_t first[] = {low[k], high[i]}, second[] = {low[k], high[j]};
                mpz_import(a, 2, -1, sizeof(*first), 0, 0, first);
                mpz_import(b, 2, -1, sizeof(*second), 0, 0, second);
                check_pair(a, b);
            }
        }
    }
    for (unsigned bit = 64; bit < 128; ++bit) {
        mpz_set_ui(a, 1);
        mpz_mul_2exp(a, a, bit);
        check_pair(a, a);
    }
    mpz_clears(a, b, NULL);
}

static void check_failures(void)
{
    number2_arena_t *arena = num2_arena_new();
    require(arena && num2_arena_set_limit(arena, num2_arena_capacity(arena)), "restrict scratch budget");
    number2_t left = num2_new_with_arena(arena), right = num2_new(), result = num2_new_with_arena(arena);
    uint64_t words[16];
    for (size_t i = 0; i < 16; ++i)
        words[i] = random_word() | 1;
    require(num2_set_words(&left, words, 16, true), "construct restricted aliased input");
    words[0] ^= 2;
    require(num2_set_words(&right, words, 16, false), "construct distinct large divisor");
    require(num2_set_long(&result, 99) == 0, "set independent failure sentinel");
    number2_t saved = num2_clone(left), invalid = {0};
    require(!num2_gcd_into(&left, &right, &result), "budget failure preserves independent destination");
    require(num2_word(&result, 0) == 99 && num2_sign(result) == 1, "independent sentinel unchanged");
    require(!num2_gcd_into(&left, &right, &left), "budget failure preserves aliased destination");
    number2_t delta = num2_sub(left, saved);
    require(num2_is_valid(delta) && num2_sign(delta) == 0, "aliased operand unchanged on failure");
    require(!num2_gcd_into(NULL, &right, &result) && !num2_gcd_into(&left, NULL, &result) &&
            !num2_gcd_into(&left, &right, NULL), "reject every NULL argument");
    require(!num2_gcd_into(&invalid, &right, &result), "reject invalid operand");
    number2_t bad = num2_gcd(left, invalid);
    require(!num2_is_valid(bad), "public invalid operand returns invalid result");
    require(num2_gcd_into(&left, &left, &left), "identical operand fast path needs no scratch");
    require(num2_sign(left) == 1, "identical signed operand becomes absolute value");
    numz_arena_view_t view;
    require(numz_arena_inspect(arena, &view) && !view.live_words, "failed GCD retains no live scope");
    num2_destroy(&bad);
    num2_destroy(&delta);
    num2_destroy(&saved);
    num2_destroy(&result);
    num2_destroy(&right);
    num2_destroy(&left);
    num2_arena_free(arena);
}

/* Independently verify both matrix identities, its determinant and every scratch boundary. */
static void check_half_pair(mpz_srcptr first, mpz_srcptr second)
{
    const uint64_t marker = UINT64_C(0x96cfd37ae480152b);
    mpz_t a, b, c, d, matrix[4], p, q, determinant, expected;
    mpz_inits(a, b, c, d, p, q, determinant, expected, NULL);
    for (size_t i = 0; i < 4; ++i)
        mpz_init(matrix[i]);
    mpz_abs(a, first);
    mpz_abs(b, second);
    if (mpz_cmp(a, b) < 0)
        mpz_swap(a, b);
    size_t na = (mpz_sizeinbase(a, 2) + 63) / 64;
    size_t nb = (mpz_sizeinbase(b, 2) + 63) / 64;
    require(na >= 2 && nb >= 2, "half reduction fixture meets multiword preconditions");
    size_t stride = na + 2, words = numz_hgcd_storage_words(na);
    require(words != SIZE_MAX && numz_hgcd_storage_words(SIZE_MAX) == SIZE_MAX,
            "recursive scratch query rejects overflow");
    uint64_t *buffers = malloc((4 * stride + words + 2) * sizeof(*buffers));
    require(buffers != NULL, "allocate guarded half-GCD spans");
    for (size_t i = 0; i < 4 * stride + words + 2; ++i)
        buffers[i] = marker;
    uint64_t *left = buffers + 1, *right = left + stride, *out_a = right + stride, *out_b = out_a + stride;
    uint64_t *scratch = out_b + stride;
    size_t exported;
    mpz_export(left, &exported, -1, sizeof(*left), 0, 0, a);
    mpz_export(right, &exported, -1, sizeof(*right), 0, 0, b);
    numz_hgcd_view_t result = numz_hgcd_reduce(out_a, out_b, left, na, right, nb, scratch);
    require(result.first_count <= na && result.second_count <= na / 2 + 1, "half-GCD stopping bound");
    mpz_import(c, result.first_count, -1, sizeof(*out_a), 0, 0, out_a);
    mpz_import(d, result.second_count, -1, sizeof(*out_b), 0, 0, out_b);
    require(mpz_cmp(c, d) >= 0 && mpz_sgn(c) > 0, "half-GCD preserves positive ordered remainders");
    for (size_t i = 0; i < 4; ++i) {
        require(result.count[i] <= stride, "bounded inverse matrix entry");
        mpz_import(matrix[i], result.count[i], -1, sizeof(uint64_t), 0, 0, result.entry[i]);
    }
    mpz_mul(p, matrix[0], c);
    mpz_addmul(p, matrix[1], d);
    require(mpz_cmp(p, a) == 0, "first inverse matrix identity");
    mpz_mul(p, matrix[2], c);
    mpz_addmul(p, matrix[3], d);
    require(mpz_cmp(p, b) == 0, "second inverse matrix identity");
    mpz_mul(determinant, matrix[0], matrix[3]);
    mpz_mul(q, matrix[1], matrix[2]);
    mpz_sub(determinant, determinant, q);
    require(mpz_cmp_si(determinant, result.negative ? -1 : 1) == 0, "unimodular determinant and sign");
    mpz_gcd(expected, a, b);
    mpz_gcd(p, c, d);
    require(mpz_cmp(p, expected) == 0, "recursive reduction preserves the complete GCD");
    mpz_import(p, na, -1, sizeof(uint64_t), 0, 0, left);
    require(mpz_cmp(p, a) == 0, "first borrowed input remains unchanged");
    mpz_import(p, nb, -1, sizeof(uint64_t), 0, 0, right);
    require(mpz_cmp(p, b) == 0, "second borrowed input remains unchanged");
    require(buffers[0] == marker && scratch[words] == marker && left[na] == marker && right[nb] == marker &&
            out_a[na] == marker && out_b[na] == marker, "recursive input, output and scratch sentinels");
    if (na >= NUMZ_HGCD_DISPATCH_WORDS) {
        result = numz_hgcd_step(out_a, out_b, left, na, right, nb, scratch);
        if (result.count[1]) {
            mpz_import(c, result.first_count, -1, sizeof(uint64_t), 0, 0, out_a);
            mpz_import(d, result.second_count, -1, sizeof(uint64_t), 0, 0, out_b);
            require(mpz_cmp(c, a) < 0 && mpz_cmp(d, b) < 0 && mpz_cmp(c, d) >= 0,
                    "outer leading-third step strictly reduces ordered complete values");
            for (size_t j = 0; j < 4; ++j)
                mpz_import(matrix[j], result.count[j], -1, sizeof(uint64_t), 0, 0, result.entry[j]);
            mpz_mul(p, matrix[0], c);
            mpz_addmul(p, matrix[1], d);
            require(mpz_cmp(p, a) == 0, "outer step first inverse identity");
            mpz_mul(p, matrix[2], c);
            mpz_addmul(p, matrix[3], d);
            require(mpz_cmp(p, b) == 0, "outer step second inverse identity");
            mpz_mul(p, matrix[0], matrix[3]);
            mpz_mul(q, matrix[1], matrix[2]);
            mpz_sub(p, p, q);
            require(mpz_cmp_si(p, result.negative ? -1 : 1) == 0, "outer step unimodular determinant");
        }
        require(scratch[words] == marker, "outer step respects half-GCD scratch bound");
    }
    size_t full_words = numz_gcd_storage_words(na);
    uint64_t *full = malloc((full_words + 2) * sizeof(*full));
    require(full != NULL, "guarded complete GCD workspace");
    for (size_t alias = 0; alias < 3; ++alias) {
        for (size_t j = 0; j < full_words + 2; ++j)
            full[j] = marker;
        mpz_export(left, &exported, -1, sizeof(*left), 0, 0, a);
        mpz_export(right, &exported, -1, sizeof(*right), 0, 0, b);
        uint64_t *destination = alias == 1 ? left : alias == 2 ? right : out_a;
        size_t used = numz_gcd_magnitudes(destination, left, na, right, nb, full + 1);
        mpz_import(p, used, -1, sizeof(*destination), 0, 0, destination);
        require(mpz_cmp(p, expected) == 0, "recursive complete GCD supports all exact input aliases");
        require(full[0] == marker && full[full_words + 1] == marker, "complete GCD scratch sentinels");
    }
    free(full);
    free(buffers);
    for (size_t i = 0; i < 4; ++i)
        mpz_clear(matrix[i]);
    mpz_clears(a, b, c, d, p, q, determinant, expected, NULL);
}

static void check_half_reductions(void)
{
    const size_t lengths[] = {3, 47, 48, 49, 63, 64, 65, 127, 128, 129, 255, 256, 257, 511, 512, 513, 1023};
    mpz_t a, b;
    mpz_inits(a, b, NULL);
    for (size_t i = 0; i < sizeof(lengths) / sizeof(*lengths); ++i) {
        size_t n = lengths[i];
        uint64_t first[1024], second[1024];
        for (size_t pattern = 0; pattern < 8; ++pattern) {
            for (size_t j = 0; j < n; ++j) {
                first[j] = random_word();
                second[j] = random_word();
            }
            first[n - 1] = pattern & 1 ? 1 : UINT64_MAX;
            second[n - 1] = first[n - 1];
            mpz_import(a, n, -1, sizeof(*first), 0, 0, first);
            mpz_import(b, n, -1, sizeof(*second), 0, 0, second);
            if (pattern == 2)
                mpz_fib2_ui(a, b, (unsigned long)(n * 92));
            if (pattern == 3)
                mpz_sub_ui(b, a, 1);
            if (pattern == 4)
                mpz_set(b, a);
            if (pattern == 5) {
                mpz_fdiv_q_2exp(a, a, (mp_bitcnt_t)(n * 16));
                mpz_fdiv_q_2exp(b, b, (mp_bitcnt_t)(n * 16));
                mpz_mul_2exp(a, a, (mp_bitcnt_t)(n * 16));
                mpz_mul_2exp(b, b, (mp_bitcnt_t)(n * 16));
            }
            if (pattern == 6)
                mpz_fdiv_q_2exp(b, b, (mp_bitcnt_t)((n / 2) * 64));
            if (pattern == 7) {
                mpz_set_ui(b, 1);
                mpz_mul_2exp(b, b, 64);
                mpz_add_ui(b, b, 3);
                mpz_mul(a, a, b);
            }
            check_half_pair(a, b);
            if (n <= 513)
                check_pair(a, b);
        }
    }
    require(numz_gcd_storage_words(SIZE_MAX) == SIZE_MAX, "owning GCD bound rejects overflow");
    mpz_clears(a, b, NULL);
}

static void check_prefix_matrices(void)
{
    const uint64_t tops[] = {0, 1, 2, 3, UINT64_C(0x7fffffff), UINT64_C(0x1fffffffffffffff),
                              UINT64_C(0x3fffffffffffffff)};
    mpz_t a, b, first, second, p, q, determinant, before, after;
    mpz_inits(a, b, first, second, p, q, determinant, before, after, NULL);
    for (size_t trial = 0; trial < 12024; ++trial) {
        uint64_t left[3] = {random_word(), random_word(), random_word()};
        uint64_t right[3] = {random_word(), random_word(), random_word()};
        if (trial < 4 * sizeof(tops) / sizeof(*tops)) {
            left[2] = tops[(trial / 4) % (sizeof(tops) / sizeof(*tops))];
            right[2] = left[2] ? left[2] - (trial & 1) : 0;
            left[1] = trial & 2 ? UINT64_MAX : 0;
            right[1] = trial & 2 ? 0 : UINT64_MAX;
        }
        if (trial % 5 == 0) {
            mpz_fib2_ui(a, b, 90 + trial % 92);
            mpz_fdiv_q_2exp(a, a, mpz_sizeinbase(a, 2) > 128 ? mpz_sizeinbase(a, 2) - 128 : 0);
            mpz_fdiv_q_2exp(b, b, mpz_sizeinbase(b, 2) > 128 ? mpz_sizeinbase(b, 2) - 128 : 0);
            left[1] = mpz_getlimbn(a, 0); left[2] = mpz_getlimbn(a, 1);
            right[1] = mpz_getlimbn(b, 0); right[2] = mpz_getlimbn(b, 1);
        }
        if (trial >= 12000) {
            const uint64_t edges[] = {UINT64_C(0xffffffff), UINT64_C(0x100000000),
                                       UINT64_C(0x7fffffffffffffff), UINT64_C(0x8000000000000000),
                                       UINT64_MAX - 1, UINT64_MAX};
            left[2] = edges[(trial - 12000) / 4];
            right[2] = trial & 1 ? 2 : left[2];
            left[1] = trial & 2 ? UINT64_MAX : 0;
            right[1] = trial & 2 ? 0 : UINT64_MAX;
            left[0] = trial & 1 ? 0 : UINT64_MAX;
            right[0] = trial & 1 ? UINT64_MAX : 0;
        }
        mpz_import(a, 3, -1, sizeof(*left), 0, 0, left);
        mpz_import(b, 3, -1, sizeof(*right), 0, 0, right);
        if (mpz_cmp(a, b) < 0) {
            mpz_swap(a, b);
            for (size_t i = 0; i < 3; ++i) {
                uint64_t word = left[i]; left[i] = right[i]; right[i] = word;
            }
        }
        numz_gcd_matrix_t m = numz_gcd_prefix_matrix(left[1], left[2], right[1], right[2]);
        const int64_t entries[] = {m.a, m.b, m.c, m.d};
        for (size_t i = 0; i < 4; ++i)
            require(entries[i] > INT64_MIN,
                    "prefix coefficient is within its proved signed bound");
        mpz_set_si(p, m.a); mpz_mul_si(p, p, m.d);
        mpz_set_si(q, m.b); mpz_mul_si(q, q, m.c);
        mpz_sub(determinant, p, q);
        require(mpz_cmp_si(determinant, 1) == 0 || mpz_cmp_si(determinant, -1) == 0,
                "prefix matrix determinant is a unit");
        mpz_mul_si(first, a, m.a); mpz_mul_si(p, b, m.b); mpz_add(first, first, p);
        mpz_mul_si(second, a, m.c); mpz_mul_si(p, b, m.d); mpz_add(second, second, p);
        require(mpz_sgn(first) >= 0 && mpz_sgn(second) >= 0, "prefix transformation stays non-negative");
        require(mpz_cmp(first, second) >= 0, "prefix transformation retains remainder order");
        mpz_gcd(before, a, b); mpz_gcd(after, first, second);
        require(mpz_cmp(before, after) == 0, "prefix transformation preserves complete-value GCD");
    }
    mpz_clears(a, b, first, second, p, q, determinant, before, after, NULL);
}

static void check_word_finish_boundaries(void)
{
    const uint64_t divisors[] = {UINT64_C(0x1000000000000001), UINT64_C(0x8000000000000001), UINT64_MAX};
    const unsigned quotients[] = {15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129};
    mpz_t a, b, remainder;
    mpz_inits(a, b, remainder, NULL);
    for (size_t i = 0; i < sizeof(divisors) / sizeof(*divisors); ++i) {
        for (size_t q = 0; q < sizeof(quotients) / sizeof(*quotients); ++q) {
            for (unsigned tail = 0; tail < 4; ++tail) {
                mpz_set_ui(b, divisors[i]);
                mpz_set_ui(remainder, tail);
                if (tail == 3)
                    mpz_sub_ui(remainder, b, 1);
                mpz_mul_ui(a, b, quotients[q]);
                mpz_add(a, a, remainder);
                mpz_mul_2exp(a, a, 5);
                mpz_mul_2exp(b, b, 5);
                check_pair(a, b);
                check_pair(b, a);
            }
        }
    }
    mpz_clears(a, b, remainder, NULL);
}

static void check_odd_word_reduction(void)
{
    uint64_t words[130], saved[130];
    const uint64_t marker = UINT64_C(0x4751e2b8af903dc6);
    mpz_t value, scaled, divisor, expected;
    mpz_inits(value, scaled, divisor, expected, NULL);
    for (size_t sample = 0; sample < 8192; ++sample) {
        size_t count = 1 + sample % 128;
        words[0] = words[count + 1] = marker;
        for (size_t i = 1; i <= count; ++i)
            words[i] = sample % 7 ? random_word() : UINT64_MAX;
        if (!(sample % 11))
            words[1] = 0;
        if (!(sample % 13))
            memset(words + 1, 0, count * sizeof(*words));
        uint64_t odd = random_word() | 1;
        if (!(sample % 5))
            odd = UINT64_MAX;
        if (!(sample % 17))
            odd = 1;
        memcpy(saved, words, (count + 2) * sizeof(*words));
        mpz_import(value, count, -1, sizeof(*words), 0, 0, words + 1);
        uint64_t residue = numz_gcd_odd_residue(words + 1, count, odd);
        require(residue < odd, "odd cancellation residue is strictly bounded");
        mpz_set_ui(scaled, residue);
        mpz_mul_2exp(scaled, scaled, 64 * count);
        mpz_add(scaled, scaled, value);
        require(mpz_divisible_ui_p(scaled, odd) != 0, "exact low-word cancellation identity");
        if (odd > 1) {
            mpz_set_ui(divisor, odd);
            mpz_gcd(expected, value, divisor);
            require(numz_gcd_word(odd, residue) == mpz_get_ui(expected),
                    "known odd-divisor tail preserves exact cancellation GCD");
        }
        uint64_t word = sample % 3 ? odd : (odd >> 1) + 1;
        if (!(sample % 19))
            word = UINT64_C(1) << (sample % 64);
        mpz_set_ui(divisor, word);
        mpz_gcd(expected, value, divisor);
        require(numz_gcd_span_word(words + 1, count, word) == mpz_get_ui(expected),
                "word GCD restores arbitrary common powers of two");
        require(numz_remainder_word(words + 1, count, word) == mpz_fdiv_ui(value, word),
                "four-word folding returns the ordinary exact remainder");
        require(memcmp(words, saved, (count + 2) * sizeof(*words)) == 0,
                "word GCD and cancellation leave every borrowed word and sentinel unchanged");
    }
    mpz_clears(value, scaled, divisor, expected, NULL);
}

static void check_pair_remainders(void)
{
    uint64_t words[130], saved[130];
    const uint64_t marker = UINT64_C(0x947e21c8a3f605bd);
    mpz_t a, d, expected;
    mpz_inits(a, d, expected, NULL);
    for (size_t sample = 0; sample < 16384; ++sample) {
        size_t count = sample % 129;
        words[0] = words[count + 1] = marker;
        for (size_t i = 1; i <= count; ++i)
            words[i] = sample % 7 ? random_word() : UINT64_MAX;
        if (!(sample % 11))
            memset(words + 1, 0, count * sizeof(*words));
        uint64_t low = random_word(), high = random_word() | 1;
        if (!(sample % 3))
            high = UINT64_C(1) << (sample % 64);
        if (!(sample % 17))
            low = high = UINT64_MAX;
        unsigned __int128 divisor = ((unsigned __int128)high << 64) | low;
        uint64_t divisor_words[2] = {low, high};
        mpz_import(a, count, -1, sizeof(*words), 0, 0, words + 1);
        mpz_import(d, 2, -1, sizeof(*words), 0, 0, divisor_words);
        mpz_mod(expected, a, d);
        memcpy(saved, words, (count + 2) * sizeof(*words));
        unsigned __int128 residue = numz_remainder_pair(count ? words + 1 : NULL, count, divisor);
        require((uint64_t)residue == mpz_getlimbn(expected, 0) &&
                    (uint64_t)(residue >> 64) == mpz_getlimbn(expected, 1), "exact two-word streaming remainder");
        require(residue < divisor, "two-word remainder is strictly bounded");
        mpz_gcd(expected, a, d);
        numz_gcd_pair_t gcd = numz_gcd_span_pair(count ? words + 1 : NULL, count, low, high);
        require(gcd.low == mpz_getlimbn(expected, 0) && gcd.high == mpz_getlimbn(expected, 1),
                "borrowed two-word GCD preserves every original divisor power of two");
        if (low & 1) {
            unsigned __int128 carry = numz_gcd_odd_pair_residue(count ? words + 1 : NULL, count, divisor);
            require(carry < divisor, "odd two-word cancellation is strictly bounded");
            mpz_set_ui(expected, (uint64_t)(carry >> 64));
            mpz_mul_2exp(expected, expected, 64);
            mpz_add_ui(expected, expected, (uint64_t)carry);
            mpz_mul_2exp(expected, expected, 64 * count);
            mpz_add(expected, expected, a);
            require(mpz_divisible_p(expected, d), "two-word scaled cancellation identity is exact");
        }
        require(memcmp(words, saved, (count + 2) * sizeof(*words)) == 0, "two-word reduction preserves borrowed spans");
    }
    mpz_clears(a, d, expected, NULL);
}

static void check_pair_span_factors(void)
{
    mpz_t a, divisor, base;
    mpz_inits(a, divisor, base, NULL);
    for (unsigned shift = 0; shift < 128; ++shift) {
        mpz_set_ui(divisor, 1);
        if (shift < 64) {
            mpz_mul_2exp(divisor, divisor, 127);
            mpz_setbit(divisor, shift);
        } else {
            if (shift != 127)
                mpz_set_ui(divisor, 3);
            mpz_mul_2exp(divisor, divisor, shift);
        }
        mpz_set_ui(base, 1);
        mpz_mul_2exp(base, base, 64 * (3 + shift % 4));
        mpz_add_ui(base, base, 17);
        mpz_mul(base, base, divisor);
        for (unsigned tail = 0; tail < 3; ++tail) {
            mpz_set(a, base);
            if (tail == 1)
                mpz_add_ui(a, a, 1);
            else if (tail == 2) {
                mpz_set_ui(a, 1);
                mpz_mul_2exp(a, a, shift ? shift - 1 : 0);
                mpz_add(a, a, base);
            }
            check_pair(a, divisor);
            check_pair(divisor, a);
        }
    }
    mpz_clears(a, divisor, base, NULL);
}

/* Exact products construct maximal quotient digits and carry boundaries independently of the reduction kernel. */
static void check_short_normalised_remainders(void)
{
    static const uint64_t lows[] = {0, 1, 2, UINT64_C(0x7fffffffffffffff),
                                    UINT64_C(0x8000000000000000), UINT64_MAX - 1, UINT64_MAX};
    static const uint64_t highs[] = {UINT64_C(0x8000000000000000), UINT64_C(0x8000000000000001),
                                     UINT64_C(0xaaaaaaaaaaaaaaaa), UINT64_MAX - 1, UINT64_MAX};
    const uint64_t marker = UINT64_C(0xd3ae491827b560cf);
    mpz_t dividend, divisor, quotient, remainder, expected_gcd;
    mpz_inits(dividend, divisor, quotient, remainder, expected_gcd, NULL);
    for (size_t hi = 0; hi < sizeof(highs) / sizeof(*highs); ++hi) {
        for (size_t lo = 0; lo < sizeof(lows) / sizeof(*lows); ++lo) {
            uint64_t pair[] = {lows[lo], highs[hi]};
            unsigned __int128 d = ((unsigned __int128)pair[1] << 64) | pair[0];
            mpz_import(divisor, 2, -1, sizeof(*pair), 0, 0, pair);
            for (unsigned bits = 0; bits <= 128; bits += 64) {
                for (unsigned pattern = 0; pattern < 4; ++pattern) {
                    mpz_set_ui(quotient, 1);
                    mpz_mul_2exp(quotient, quotient, bits);
                    if (pattern == 0)
                        mpz_sub_ui(quotient, quotient, 1);
                    else if (pattern == 1)
                        mpz_fdiv_q_2exp(quotient, quotient, 1);
                    else if (pattern == 2)
                        mpz_sub_ui(quotient, quotient, bits ? 2 : 1);
                    else
                        mpz_set_ui(quotient, 1);
                    for (unsigned tail = 0; tail < 4; ++tail) {
                        mpz_set_ui(remainder, tail);
                        if (tail == 2)
                            mpz_fdiv_q_2exp(remainder, divisor, 1);
                        else if (tail == 3)
                            mpz_sub_ui(remainder, divisor, 1);
                        mpz_mul(dividend, divisor, quotient);
                        mpz_add(dividend, dividend, remainder);
                        mpz_gcd(expected_gcd, dividend, divisor);
                        size_t used = mpz_sgn(dividend) ? (mpz_sizeinbase(dividend, 2) + 63) / 64 : 0;
                        require(used <= 4, "short remainder fixture stays within four words");
                        for (size_t count = used; count <= 5; ++count) {
                            uint64_t words[7] = {marker}, saved[7];
                            size_t exported = 0;
                            mpz_export(words + 1, &exported, -1, sizeof(*words), 0, 0, dividend);
                            words[count + 1] = marker;
                            memcpy(saved, words, sizeof(words));
                            unsigned __int128 rest = numz_remainder_pair(count ? words + 1 : NULL, count, d);
                            require((uint64_t)rest == mpz_getlimbn(remainder, 0) &&
                                        (uint64_t)(rest >> 64) == mpz_getlimbn(remainder, 1),
                                    "short normalised remainder retains maximal quotient and correction carries");
                            require(rest < d, "short normalised residue is bounded");
                            if (count <= 4) {
                                numz_gcd_pair_t gcd = numz_gcd_span_pair(count ? words + 1 : NULL, count,
                                                                          pair[0], pair[1]);
                                require(gcd.low == mpz_getlimbn(expected_gcd, 0) &&
                                            gcd.high == mpz_getlimbn(expected_gcd, 1),
                                        "short span GCD preserves maximal quotient and correction carries");
                            }
                            require(memcmp(words, saved, sizeof(words)) == 0,
                                    "short normalised reduction preserves every input and guard word");
                        }
                    }
                }
            }
        }
    }
    mpz_clears(dividend, divisor, quotient, remainder, expected_gcd, NULL);
}

/* Exercise both sides of the reduction crossover with independently constructed common factors and remainders. */
static void check_cancellation_crossovers(void)
{
    mpz_t dividend, divisor, quotient, remainder;
    mpz_inits(dividend, divisor, quotient, remainder, NULL);
    for (size_t count = NUMZ_GCD_PAIR_CANCELLATION_WORDS - 1;
         count <= NUMZ_GCD_PAIR_CANCELLATION_WORDS + 1; ++count) {
        for (unsigned shift = 0; shift < 128; ++shift) {
            mpz_set_ui(divisor, 1);
            mpz_mul_2exp(divisor, divisor, 127);
            if (shift < 127)
                mpz_setbit(divisor, shift);
            mpz_set_ui(quotient, 1);
            mpz_mul_2exp(quotient, quotient, 64 * (count - 2));
            mpz_add_ui(quotient, quotient, 7);
            for (unsigned tail = 0; tail < 3; ++tail) {
                mpz_set_ui(remainder, tail == 1);
                if (tail == 2)
                    mpz_fdiv_q_2exp(remainder, divisor, 1);
                mpz_mul(dividend, divisor, quotient);
                mpz_add(dividend, dividend, remainder);
                require(mpz_size(dividend) == count, "cancellation crossover fixture retains its intended width");
                check_pair(dividend, divisor);
                check_pair(divisor, dividend);
            }
        }
    }
    mpz_clears(dividend, divisor, quotient, remainder, NULL);
}

/* Run GCD before the existing integer suites; the same fixtures also run with a shared arena. */
int main(void)
{
    require(test_numz_setup(), "initialise selected scratch policy");
    check_words();
    check_large();
    check_spans();
    check_pair_boundaries();
    check_failures();
    check_half_reductions();
    check_prefix_matrices();
    check_word_finish_boundaries();
    check_odd_word_reduction();
    check_pair_remainders();
    check_pair_span_factors();
    check_short_normalised_remainders();
    check_cancellation_crossovers();
    require(test_numz_finish(), "all fixture values and scopes released");
    printf("PASS: %zu greatest-common-divisor assertions\n", checks);
    return 0;
}
