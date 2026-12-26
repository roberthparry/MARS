/**
 * @file test_numz_multiply.c
 * @brief Differential tests for recursive products, workspace bounds and owning aliases.
 *
 * GMP supplies independent expected integers for sparse, maximal, alternating and
 * random magnitudes around recursive cutovers and odd splits. Poisoned workspace
 * and sentinels check complete product construction and the advertised bound.
 * Owning-value tests reuse one destination across widths, signs and aliases so
 * cached workspace and storage-growth retries are exercised without private layouts.
 * Independent quotient fixtures exercise exact division by three, including both
 * modular thresholds, incoming carries, leading zeros and span sentinels.
 * Upper-third-only operands check evaluation reuse when the other blocks have no significant words.
 * Public returned products cover every bounded-owner admission edge independently of mutable destinations.
 * The explicit --interpolation-memory mode runs a bounded additional selection
 * through the same independent assertions; the default complete suite is unchanged.
 */
#include <gmp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer.h"
#define MARS_NUMZ_WORDS_INTERNAL_ACCESS
#include "numz_words.h"
#define MARS_NUMZ_MULTIPLY_INTERNAL_ACCESS
#include "numz_multiply.h"
#include "test_numz_support.h"

static size_t checks;
static size_t fixture_left;
static size_t fixture_right;
static size_t fixture_pattern;
static uint64_t state = UINT64_C(0x6d8a4732bc915ef);

static void require(bool ok, const char *message)
{
    ++checks;
    if (!ok) {
        fprintf(stderr, "Recursive product failure at %zu/%zu words, pattern %zu: %s\n",
                fixture_left, fixture_right, fixture_pattern, message);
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

static void check_number(const number_t *value, mpz_srcptr expected)
{
    int sign = mpz_sgn(expected);
    size_t count = sign ? (mpz_sizeinbase(expected, 2) + 63) / 64 : 0;
    require(num_sign_of(value) == sign, "owning product sign agrees with GMP");
    require(num_word_count(value) == count, "owning product length agrees with GMP");
    for (size_t i = 0; i < count; ++i)
        require(num_word(value, i) == mpz_getlimbn(expected, (mp_size_t)i), "owning word agrees with GMP");
}

static void check_case(number_t *reused, size_t left_count, size_t right_count, size_t pattern)
{
    fixture_left = left_count;
    fixture_right = right_count;
    fixture_pattern = pattern;
    size_t count = left_count + right_count;
    size_t scratch_count = numz_multiply_workspace_words(left_count, right_count);
    require(scratch_count != SIZE_MAX, "finite workspace bound");
    uint64_t *a = malloc(left_count * sizeof(*a));
    uint64_t *b = malloc(right_count * sizeof(*b));
    uint64_t *saved_a = malloc(left_count * sizeof(*saved_a));
    uint64_t *saved_b = malloc(right_count * sizeof(*saved_b));
    uint64_t *out = malloc((count + 2) * sizeof(*out));
    uint64_t *scratch = malloc((scratch_count + 2) * sizeof(*scratch));
    require(a && b && saved_a && saved_b && out && scratch, "allocate fixture spans");
    for (size_t i = 0; i < left_count; ++i)
        a[i] = pattern == 0 ? 0 : pattern == 1 || pattern == 5 ? UINT64_MAX : random_word();
    for (size_t i = 0; i < right_count; ++i)
        b[i] = pattern == 0 ? 0 : pattern == 1 || pattern == 5 ? UINT64_MAX : random_word();
    if (pattern == 2) {
        for (size_t i = 0; i < left_count; ++i)
            a[i] = i & 1 ? UINT64_MAX : 0;
        for (size_t i = 0; i < right_count; ++i)
            b[i] = i & 1 ? 0 : UINT64_MAX;
    }
    if (pattern == 3) {
        for (size_t i = 0; i < left_count; ++i)
            if (i % 8)
                a[i] = 0;
        for (size_t i = 0; i < right_count; ++i)
            if (i % 8)
                b[i] = 0;
    }
    if (pattern >= 6 && pattern <= 9) {
        memset(a, 0, left_count * sizeof(*a));
        memset(b, 0, right_count * sizeof(*b));
        size_t left_block = left_count / 6, right_block = right_count / 6;
        for (size_t i = 0; i < 6; ++i) {
            uint64_t x = pattern == 6 ? 0 : pattern == 7 ? i == 0 :
                         pattern == 8 ? i + 1 : (i & 1 ? UINT64_MAX : 0);
            uint64_t y = pattern == 6 ? 0 : pattern == 7 ? i == 0 :
                         pattern == 8 ? 6 - i : (i & 1 ? 0 : UINT64_MAX);
            a[(i + 1) * left_block - 1] = x;
            b[(i + 1) * right_block - 1] = y;
        }
    }
    if (pattern == 10) {
        size_t left_block = left_count / 3 + (left_count % 3 != 0);
        size_t right_block = right_count / 3 + (right_count % 3 != 0);
        memset(a, 0, 2 * left_block * sizeof(*a));
        memset(b, 0, 2 * right_block * sizeof(*b));
    }
    a[left_count - 1] |= 1;
    b[right_count - 1] |= 1;
    if (pattern == 5)
        a[left_count - 1] = b[right_count - 1] = 1;
    memcpy(saved_a, a, left_count * sizeof(*a));
    memcpy(saved_b, b, right_count * sizeof(*b));
    mpz_t za, zb, want, signed_want;
    mpz_inits(za, zb, want, signed_want, NULL);
    mpz_import(za, left_count, -1, sizeof(*a), 0, 0, a);
    mpz_import(zb, right_count, -1, sizeof(*b), 0, 0, b);
    number_t left_value = test_numz_new();
    number_t *left = &left_value;
    require(num_is_valid(left_value), "construct live numerical handles");
    number_t right_value = test_numz_new();
    number_t *right = &right_value;
    require(num_is_valid(right_value), "construct live numerical handles");
    require(left && right, "allocate owning inputs");
    uint64_t sentinel = UINT64_C(0x973acf62d5b418e0);
    for (size_t mode = 0; mode < 3; ++mode) {
        if (mode == 1 && left_count == right_count)
            continue;
        if (mode == 2 && left_count != right_count)
            continue;
        const uint64_t *first = mode == 1 ? b : a;
        const uint64_t *second = mode == 2 || mode == 1 ? a : b;
        size_t first_count = mode == 1 ? right_count : left_count;
        size_t second_count = mode == 1 ? left_count : right_count;
        mpz_mul(want, za, mode == 2 ? za : zb);
        size_t expected_count = (mpz_sizeinbase(want, 2) + 63) / 64;
        for (size_t i = 0; i < count + 2; ++i)
            out[i] = sentinel;
        for (size_t i = 0; i < scratch_count + 2; ++i)
            scratch[i] = sentinel ^ i;
        uint64_t before = scratch[0];
        uint64_t after = scratch[scratch_count + 1];
        size_t used = numz_multiply_words(out + 1, first, first_count, second, second_count, scratch + 1);
        require(used == expected_count, "recursive length agrees with GMP");
        for (size_t i = 0; i < count; ++i)
            require(out[i + 1] == mpz_getlimbn(want, (mp_size_t)i), "recursive word agrees with GMP");
        require(out[0] == sentinel && out[count + 1] == sentinel, "product sentinels preserved");
        require(scratch[0] == before && scratch[scratch_count + 1] == after, "workspace bound preserved");
        require(memcmp(a, saved_a, left_count * sizeof(*a)) == 0, "raw left input unchanged");
        require(memcmp(b, saved_b, right_count * sizeof(*b)) == 0, "raw right input unchanged");
        if (mode == 2) {
            size_t square_words = numz_square_workspace_words(left_count);
            require(square_words != SIZE_MAX, "finite square workspace bound");
            uint64_t *square_scratch = malloc((square_words + 2) * sizeof(*square_scratch));
            require(square_scratch != NULL, "allocate independent square workspace");
            for (size_t path = 0; path < (left_count == 4 ? 3u : 2u); ++path) {
                for (size_t i = 0; i < count + 2; ++i)
                    out[i] = sentinel;
                for (size_t i = 0; i < square_words + 2; ++i)
                    square_scratch[i] = sentinel ^ i;
                if (path == 1) {
                    used = numz_multiply_square(out + 1, a, left_count, square_scratch + 1);
                    require(used == expected_count, "dedicated recursive square length agrees with GMP");
                } else {
                    uint64_t high = path == 2 ? numz_words_square_four(out + 1, a)
                                              : numz_words_square(out + 1, a, left_count);
                    require(high == mpz_getlimbn(want, (mp_size_t)count - 1), "base square high word agrees with GMP");
                }
                for (size_t i = 0; i < count; ++i)
                    require(out[i + 1] == mpz_getlimbn(want, (mp_size_t)i), "dedicated square word agrees with GMP");
                require(out[0] == sentinel && out[count + 1] == sentinel, "dedicated square boundaries preserved");
                require(square_scratch[0] == sentinel && square_scratch[square_words + 1] ==
                            (sentinel ^ (square_words + 1)), "square workspace bound preserved");
                require(memcmp(a, saved_a, left_count * sizeof(*a)) == 0, "square input unchanged");
            }
            if (left_count <= 9) {
                for (size_t path = 0; path < (left_count == 4 ? 2u : 1u); ++path) {
                    for (size_t i = 0; i < count + 2; ++i)
                        out[i] = sentinel;
                    memcpy(out + 1, a, left_count * sizeof(*a));
                    uint64_t high = path ? numz_words_square_four(out + 1, out + 1)
                                        : numz_words_square(out + 1, out + 1, left_count);
                    require(high == mpz_getlimbn(want, (mp_size_t)count - 1), "aliased base square high word agrees");
                    for (size_t i = 0; i < count; ++i)
                        require(out[i + 1] == mpz_getlimbn(want, (mp_size_t)i), "aliased base square word agrees");
                    require(out[0] == sentinel && out[count + 1] == sentinel, "aliased square boundaries preserved");
                }
            }
            free(square_scratch);
        }
        for (size_t signs = 0; signs < 4; ++signs) {
            require(num_set_words(left, a, left_count, signs & 1), "import signed left");
            require(num_set_words(right, b, right_count, signs & 2), "import signed right");
            number_t *first_value = mode == 1 ? right : left;
            number_t *second_value = mode == 1 || mode == 2 ? left : right;
            mpz_set(signed_want, want);
            if (mode != 2 && ((signs & 1) != ((signs >> 1) & 1)))
                mpz_neg(signed_want, signed_want);
            for (size_t alias = 0; alias < 4; ++alias) {
                if (alias == 3 && mode != 2)
                    continue;
                if (alias == 1 || alias == 3)
                    require(num_copy(reused, first_value), "restore first owning alias");
                if (alias == 2)
                    require(num_copy(reused, second_value), "restore second owning alias");
                require(num_mul_into(alias == 1 || alias == 3 ? reused : first_value,
                                    alias == 2 || alias == 3 ? reused : second_value, reused),
                        "owning multiplication succeeds");
                check_number(reused, signed_want);
            }
            mpz_set(signed_want, za);
            if (signs & 1)
                mpz_neg(signed_want, signed_want);
            check_number(left, signed_want);
            mpz_set(signed_want, zb);
            if (signs & 2)
                mpz_neg(signed_want, signed_want);
            check_number(right, signed_want);
        }
    }
    num_destroy(left);
    num_destroy(right);
    mpz_clears(za, zb, want, signed_want, NULL);
    free(a);
    free(b);
    free(saved_a);
    free(saved_b);
    free(out);
    free(scratch);
}

/* Construct the dividend with GMP so quotient thresholds and incoming borrows
 * are tested independently of the interpolation implementation. */
static void check_divide_three(size_t count, size_t pattern)
{
    const uint64_t third = UINT64_C(0x5555555555555555);
    const uint64_t edges[] = {0, 1, third - 1, third, third + 1, 2 * third - 1,
                              2 * third, 2 * third + 1, UINT64_MAX - 1, UINT64_MAX};
    fixture_left = count;
    fixture_right = 3;
    fixture_pattern = pattern;
    size_t capacity = count + 5;
    uint64_t *quotient = malloc(capacity * sizeof(*quotient));
    uint64_t *dividend = malloc(capacity * sizeof(*dividend));
    require(quotient && dividend, "allocate exact-division fixture");
    for (size_t i = 0; i < count; ++i)
        quotient[i] = edges[(i + pattern) % (sizeof(edges) / sizeof(*edges))];
    if (count && pattern >= 10)
        quotient[0] = pattern == 10 ? third + 1 : pattern == 13 ? UINT64_MAX : 2 * third + 1;
    if (count > 1 && pattern >= 10)
        quotient[1] = pattern == 11 ? 2 * third : pattern == 13 ? UINT64_MAX : third;
    mpz_t wanted, scaled;
    mpz_inits(wanted, scaled, NULL);
    mpz_import(wanted, count, -1, sizeof(*quotient), 0, 0, quotient);
    mpz_mul_ui(scaled, wanted, 3);
    size_t expected = mpz_sgn(wanted) ? (mpz_sizeinbase(wanted, 2) + 63) / 64 : 0;
    const uint64_t sentinel = UINT64_C(0x51c938d27a460bef);
    for (size_t padding = 0; padding <= 2; padding += 2) {
        for (size_t i = 0; i < capacity; ++i)
            dividend[i] = sentinel;
        size_t input_count = 0;
        mpz_export(dividend + 1, &input_count, -1, sizeof(*dividend), 0, 0, scaled);
        for (size_t i = 0; i < padding; ++i)
            dividend[input_count + 1 + i] = 0;
        input_count += padding;
        require(numz_multiply_divide_three_exact(dividend + 1, input_count) == expected,
                "exact division length agrees with independent quotient");
        for (size_t i = 0; i < input_count; ++i)
            require(dividend[i + 1] == mpz_getlimbn(wanted, (mp_size_t)i),
                    "exact division word agrees with independent quotient");
        require(dividend[0] == sentinel, "exact division lower boundary preserved");
        for (size_t i = input_count + 1; i < capacity; ++i)
            require(dividend[i] == sentinel, "exact division upper boundary preserved");
    }
    mpz_clears(wanted, scaled, NULL);
    free(quotient);
    free(dividend);
}

/* Compare the closed bound with the existing independently iterated recursion
 * requirement, using128-bit arithmetic for the reference allocation total. */
static void check_square_storage_count(size_t count)
{
    size_t workspace = numz_square_workspace_words(count);
    size_t limit = SIZE_MAX / sizeof(uint64_t);
    for (size_t alias = 0; alias < 2; ++alias) {
        size_t bound = numz_square_storage_words(count, alias != 0);
        if (count <= limit / 16)
            require(bound != SIZE_MAX, "ordinary square allocation bound is finite");
        if (bound == SIZE_MAX)
            continue;
        require(workspace != SIZE_MAX, "finite allocation has finite recursive workspace");
        __uint128_t needed = (__uint128_t)count * (alias ? 4 : 2) + workspace;
        require((__uint128_t)bound >= needed, "closed square bound covers iterated recursive requirement");
        require(bound <= limit, "closed square allocation respects byte limit");
    }
}

static void check_square_storage_bounds(void)
{
    for (size_t count = 0; count < 10; ++count)
        require(numz_square_storage_words(count, false) == SIZE_MAX &&
                numz_square_storage_words(count, true) == SIZE_MAX, "short owner rejects unused bound query");
    for (size_t count = 10; count <= 65536; ++count)
        check_square_storage_count(count);
    for (unsigned bit = 4; bit < 8 * sizeof(size_t); ++bit) {
        size_t centre = (size_t)1 << bit;
        for (size_t offset = 0; offset < 4; ++offset) {
            check_square_storage_count(centre - offset);
            if (offset && centre <= SIZE_MAX - offset)
                check_square_storage_count(centre + offset);
        }
    }
    size_t edge = SIZE_MAX / sizeof(uint64_t) / 8;
    for (size_t offset = 0; offset <= 64; ++offset) {
        check_square_storage_count(edge - offset);
        check_square_storage_count(edge + offset);
    }
    require(numz_square_storage_words(SIZE_MAX, false) == SIZE_MAX &&
            numz_square_storage_words(SIZE_MAX, true) == SIZE_MAX, "maximum square allocation overflows safely");
}

/* Leading zeroes in a padded lower coefficient must never become a significant subtraction width. */
static void check_sparse_evaluation(number_t *reused)
{
    const size_t widths[] = {337, 1010};
    for (size_t i = 0; i < sizeof(widths) / sizeof(*widths); ++i)
        check_case(reused, widths[i], widths[i], 10);
}

/* Fixed-radix products retain every zero word, rather than reporting a normalised magnitude length. */
static void check_padded_pair_products(void)
{
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    uint64_t random = UINT64_C(0x34265b8c1f970ade);
    for (unsigned sample = 0; sample < 2048; ++sample) {
        uint64_t left[2], right[2];
        for (unsigned i = 0; i < 2; ++i) {
            random = random * UINT64_C(6364136223846793005) + 1;
            left[i] = sample & (1u << i) ? random : sample & 16 ? UINT64_MAX : 0;
            random = random * UINT64_C(6364136223846793005) + 1;
            right[i] = sample & (4u << i) ? random : sample & 32 ? UINT64_MAX : 0;
        }
        uint64_t saved[4];
        memcpy(saved, left, sizeof(left));
        memcpy(saved + 2, right, sizeof(right));
        const uint64_t *other = sample % 3 ? right : left;
        mpz_import(a, 2, -1, sizeof(uint64_t), 0, 0, left);
        mpz_import(b, 2, -1, sizeof(uint64_t), 0, 0, other);
        mpz_mul(expected, a, b);
        uint64_t reference[4] = {0}, output[6];
        size_t count;
        mpz_export(reference, &count, -1, sizeof(uint64_t), 0, 0, expected);
        memset(output, 0xa7, sizeof(output));
        num_integer_multiply_pair_span(output + 1, left, other);
        require(!memcmp(output + 1, reference, sizeof(reference)), "padded pair writes all four exact words");
        require(output[0] == UINT64_C(0xa7a7a7a7a7a7a7a7) && output[5] == output[0],
                "padded pair respects both output sentinels");
        require(!memcmp(left, saved, sizeof(left)) && !memcmp(right, saved + 2, sizeof(right)),
                "padded pair preserves borrowed inputs and permits a square");
    }
    mpz_clears(a, b, expected, NULL);
}

/* Returned owners exercise the unscoped native path, including equal-owner squares and recursive fallbacks. */
static void check_public_owned_products(void)
{
    static const size_t lengths[] = {2, 3, 4, 7, 8, 9, 15, 16, 17, 18, 19, 20, 31};
    uint64_t a[31], b[31], saved_state = state;
    state = UINT64_C(0x8135117ceab91d5);
    mpz_t first, second, expected, square;
    mpz_inits(first, second, expected, square, NULL);
    for (size_t left = 0; left < sizeof lengths / sizeof *lengths; ++left) {
        for (size_t right = 0; right < sizeof lengths / sizeof *lengths; ++right) {
            size_t na = lengths[left], nb = lengths[right];
            for (unsigned pattern = 0; pattern < 6; ++pattern) {
                fixture_left = na; fixture_right = nb; fixture_pattern = pattern;
                for (size_t i = 0; i < na; ++i) a[i] = pattern == 0 ? 0 : pattern == 1 ? UINT64_MAX : random_word();
                for (size_t i = 0; i < nb; ++i) b[i] = pattern == 0 ? 0 : pattern == 1 ? UINT64_MAX : random_word();
                a[na - 1] |= 1; b[nb - 1] |= 1;
                for (unsigned signs = 0; signs < 4; ++signs) {
                    number_t x = num_new(), y = num_new();
                    require(num_set_words(&x, a, na, signs & 1) && num_set_words(&y, b, nb, signs & 2),
                            "capture public signed product inputs");
                    mpz_import(first, na, -1, sizeof *a, 0, 0, a);
                    mpz_import(second, nb, -1, sizeof *b, 0, 0, b);
                    if (signs & 1) mpz_neg(first, first);
                    if (signs & 2) mpz_neg(second, second);
                    mpz_mul(expected, first, second);
                    mpz_mul(square, first, first);
                    number_t product = num_mul(x, y), reversed = num_mul(y, x), squared = num_mul(x, x);
                    number_t copied = num_clone(x), copied_square = num_mul(x, copied);
                    check_number(&product, expected); check_number(&reversed, expected);
                    check_number(&squared, square); check_number(&copied_square, square);
                    check_number(&x, first); check_number(&y, second);
                    num_destroy(&x); num_destroy(&y); num_destroy(&copied);
                    check_number(&product, expected); check_number(&squared, square);
                    num_destroy(&product); num_destroy(&reversed); num_destroy(&squared); num_destroy(&copied_square);
                }
            }
        }
    }
    mpz_clears(first, second, expected, square, NULL);
    state = saved_state;
}

int main(int argc, char **argv)
{
    require(argc == 1 || (argc == 2 && (!strcmp(argv[1], "--interpolation-memory") ||
            !strcmp(argv[1], "--owned-products"))), "valid test selection");
    require(test_numz_setup(), "initialise scratch policy");
    if (argc == 2 && !strcmp(argv[1], "--owned-products")) {
        check_public_owned_products();
        require(test_numz_finish(), "returned product owners and scopes released");
        printf("PASS: %zu returned-product assertions\n", checks);
        return 0;
    }
    if (argc == 1)
        check_padded_pair_products();
    require(numz_multiply_workspace_words(SIZE_MAX, SIZE_MAX) == SIZE_MAX, "workspace overflow is reported");
    require(numz_square_workspace_words(SIZE_MAX) == SIZE_MAX, "square workspace overflow is reported");
    require(numz_square_workspace_words(0) == 0, "empty square needs no workspace");
    require(numz_multiply_workspace_words(0, 1024) == 0, "empty input needs no workspace");
    require(numz_multiply_words(NULL, NULL, 0, NULL, 1, NULL) == 0, "empty product permits NULL");
    require(numz_multiply_words(NULL, NULL, 1, NULL, 0, NULL) == 0, "empty right product permits NULL");
    require(numz_words_square(NULL, NULL, 0) == 0, "empty base square permits NULL");
    require(numz_multiply_square(NULL, NULL, 0, NULL) == 0, "empty recursive square permits NULL");
    number_t reused_value = test_numz_new();
    number_t *reused = &reused_value;
    require(num_is_valid(reused_value), "construct live numerical handles");
    require(reused != NULL, "allocate reusable destination");
    if (argc == 2) {
        const size_t widths[] = {254, 255, 256, 257, 383, 384, 385, 511, 512, 513, 767, 768, 769,
                                 1023, 1024, 1025};
        for (size_t i = 0; i < sizeof(widths) / sizeof(*widths); ++i) {
            size_t count = widths[i], block = count / 3 + (count % 3 != 0);
            for (size_t pattern = 0; pattern < 10; ++pattern) {
                check_case(reused, count, 2 * block + 1, pattern);
                check_case(reused, count, count, pattern);
            }
        }
        check_sparse_evaluation(reused);
        num_destroy(reused);
        require(test_numz_finish(), "all bounded memory fixtures and scopes released");
        printf("PASS: %zu bounded interpolation-memory assertions\n", checks);
        return 0;
    }
    const size_t lengths[] = {1, 2, 3, 23, 24, 25, 31, 32, 33, 47, 48, 49, 63, 64, 65, 95,
                              96, 97, 127, 128, 129, 191, 192, 193, 255, 256, 257, 511, 512, 513, 1023, 1024, 1025};
    for (size_t i = 0; i < sizeof(lengths) / sizeof(*lengths); ++i) {
        size_t count = lengths[i];
        const size_t shorter[] = {1, count > 1 ? 2 : 1, count / 4 ? count / 4 : 1,
                                   count / 2 ? count / 2 : 1, count > 1 ? count - 1 : 1, count};
        for (size_t j = 0; j < sizeof(shorter) / sizeof(*shorter); ++j)
            for (size_t pattern = 0; pattern < 6; ++pattern)
                check_case(reused, count, shorter[j], pattern);
    }
    for (size_t i = 0; i < sizeof(lengths) / sizeof(*lengths); ++i)
        if (lengths[i] >= 3)
            for (size_t pattern = 0; pattern < 6; ++pattern)
                check_case(reused, lengths[i], 3, pattern);
    for (size_t pattern = 0; pattern < 6; ++pattern)
        check_case(reused, 4, 4, pattern);
    const size_t unequal_lengths[] = {95, 96, 97, 127, 128, 129, 191, 192, 193, 255, 256, 257, 1023, 1024, 1025};
    for (size_t i = 0; i < sizeof(unequal_lengths) / sizeof(*unequal_lengths); ++i) {
        size_t count = unequal_lengths[i];
        size_t block = count / 4 + (count % 4 != 0);
        const size_t shorter[] = {block, block + 1, 2 * block - 1, 2 * block, 2 * block + 1};
        for (size_t j = 0; j < sizeof(shorter) / sizeof(*shorter); ++j)
            for (size_t pattern = 0; pattern < 6; ++pattern)
                check_case(reused, count, shorter[j], pattern);
    }
    /* Append the proposed lower crossover fixtures so every older random input
     * remains unchanged. Check both base/recursive sides and unequal parents. */
    const size_t lower_boundary[] = {14, 15, 16, 17, 18, 31, 32, 33};
    for (size_t i = 0; i < sizeof(lower_boundary) / sizeof(*lower_boundary); ++i)
        for (size_t shorter = 14; shorter <= 18 && shorter <= lower_boundary[i]; ++shorter)
            for (size_t pattern = 0; pattern < 6; ++pattern)
                check_case(reused, lower_boundary[i], shorter, pattern);
    for (size_t count = 1; count <= 17; ++count)
        for (size_t pattern = 0; pattern < 6; ++pattern)
            check_case(reused, count, count, pattern);
    for (size_t pattern = 0; pattern < 6; ++pattern)
        check_case(reused, 19, 19, pattern);
    for (size_t count = 20; count <= 21; ++count)
        for (size_t pattern = 0; pattern < 6; ++pattern)
            check_case(reused, count, count, pattern);
    require(numz_multiply_divide_three_exact(NULL, 0) == 0, "empty exact division permits NULL");
    for (size_t count = 0; count <= 17; ++count)
        for (size_t pattern = 0; pattern < 14; ++pattern)
            check_divide_three(count, pattern);
    const size_t division_lengths[] = {33, 64, 65, 129, 257, 1025};
    for (size_t i = 0; i < sizeof(division_lengths) / sizeof(*division_lengths); ++i)
        for (size_t pattern = 0; pattern < 14; ++pattern)
            check_divide_three(division_lengths[i], pattern);
    /* Append interpolation boundaries and aligned/unaligned three-way splits
     * after existing random fixtures so their original operands remain unchanged. */
    const size_t three_way_lengths[] = {254, 255, 256, 257, 383, 384, 385, 710, 711, 712, 713,
                                         1535, 1536, 1537, 5423, 5424, 5425};
    for (size_t i = 0; i < sizeof(three_way_lengths) / sizeof(*three_way_lengths); ++i) {
        size_t count = three_way_lengths[i], block = count / 3 + (count % 3 != 0);
        const size_t shorter[] = {2 * block, 2 * block + 1, count - 1, count};
        for (size_t j = 0; j < sizeof(shorter) / sizeof(*shorter); ++j)
            for (size_t pattern = 0; pattern < 6; ++pattern)
                check_case(reused, count, shorter[j], pattern);
    }
    const size_t six_way_lengths[] = {2047, 2048, 2049, 4095, 4096, 4097};
    for (size_t i = 0; i < sizeof(six_way_lengths) / sizeof(*six_way_lengths); ++i) {
        size_t count = six_way_lengths[i], block = count / 6 + (count % 6 != 0);
        const size_t shorter[] = {5 * block, 5 * block + 1, count - 1, count};
        for (size_t j = 0; j < sizeof(shorter) / sizeof(*shorter); ++j)
            for (size_t pattern = 0; pattern < 6; ++pattern)
                check_case(reused, count, shorter[j], pattern);
    }
    check_square_storage_bounds();
    /* Monomials and sparse radix polynomials produce zero divided differences,
     * while maximal alternating coefficients exercise interpolation carry chains. */
    const size_t sparse_lengths[] = {2052, 4098};
    for (size_t i = 0; i < sizeof(sparse_lengths) / sizeof(*sparse_lengths); ++i)
        for (size_t pattern = 6; pattern <= 9; ++pattern)
            check_case(reused, sparse_lengths[i], sparse_lengths[i], pattern);
    /* Append deeper six-way recursion without changing any existing random fixture. */
    const size_t deep_lengths[] = {8191, 8192, 8193};
    for (size_t i = 0; i < sizeof(deep_lengths) / sizeof(*deep_lengths); ++i)
        for (size_t pattern = 0; pattern < 10; ++pattern)
            check_case(reused, deep_lengths[i], deep_lengths[i], pattern);
    /* Keep the earlier fixtures intact while checking the product-only six-way crossover and aspect limit. */
    const size_t product_six_way_lengths[] = {1023, 1024, 1025};
    for (size_t i = 0; i < sizeof(product_six_way_lengths) / sizeof(*product_six_way_lengths); ++i) {
        size_t count = product_six_way_lengths[i], block = count / 6 + (count % 6 != 0);
        const size_t shorter[] = {5 * block, 5 * block + 1, count - 1, count};
        for (size_t j = 0; j < sizeof(shorter) / sizeof(*shorter); ++j)
            for (size_t pattern = 0; pattern < 6; ++pattern)
                check_case(reused, count, shorter[j], pattern);
    }
    /* Transform aspect boundaries and recursive parents exercise the same exact scratch and owner contracts. */
    const size_t transform_shapes[][2] = {{2048, 1535}, {2048, 1536}, {2049, 1537}, {3072, 2303}, {3072, 2304},
                                           {4096, 3071}, {4096, 3072}, {4097, 3073}, {8193, 6145},
                                           {16384, 4096}, {24576, 8192}};
    for (size_t i = 0; i < sizeof(transform_shapes) / sizeof(*transform_shapes); ++i)
        for (size_t pattern = 0; pattern < 6; ++pattern)
            check_case(reused, transform_shapes[i][0], transform_shapes[i][1], pattern);
    check_sparse_evaluation(reused);
    num_destroy(reused);
    check_public_owned_products();
    require(test_numz_finish(), "all arena fixtures and scopes released");
    printf("PASS: %zu recursive-product assertions\n", checks);
    return 0;
}
