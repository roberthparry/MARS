/**
 * @file test_numz_bounds.c
 * @brief Guard-page proof that bounded arithmetic reads only significant borrowed words.
 *
 * Each input ends immediately before an inaccessible page. Zero inputs point
 * directly into an inaccessible page; non-zero inputs become read-only before
 * arithmetic. An exactly bounded result span precedes another guard page.
 * Pair/triple arithmetic and ordered unequal inputs through nine words cover
 * both sides of native carry-chain cutovers, complete borrows and both operand orders.
 * Short products and signed copies also guard every readable input and the complete result boundary.
 * Reusable product dispatch additionally covers both operand orders through 129 words,
 * including direct one-/two-word multipliers and their original capacity/growth fallback.
 * Negation additionally checks every low-zero prefix, incoming borrow and exact alias through129 words.
 * Unit increments and decrements guard both exact spans through every propagation prefix.
 * Larger word combinations additionally guard every length through 129 words,
 * including carry/borrow resolution midway through the input and at its last word.
 * Synthetic large capacities keep exact physical result bounds while exercising full-size fallback decisions.
 * General wide combinations cover equal/unequal sizes, complete cancellation and
 * differences confined to the lowest digit after a long common high prefix.
 * The owner supplies its opaque fixture setup; tests retain assertions and an
 * independent exact reference, without duplicating private storage layouts.
 * Low fixed-address fixtures also exercise inconclusive combined pointer checks
 * through the complete C validation path, without dereferencing NULL handles.
 */
#define _GNU_SOURCE
#include <gmp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMZ_WORDS_INTERNAL_ACCESS
#include "numz_words.h"
#define MARS_NUMZ_BITS_INTERNAL_ACCESS
#include "numz_bits.h"
#define MARS_NUMZ_TEST_INTERNAL_ACCESS
#include "numz_test.h"

typedef struct {
    unsigned char *mapping;
    size_t page;
} guarded_t;

static size_t checks;

static void require(bool ok)
{
    ++checks;
    if (!ok) {
        fprintf(stderr, "Bounded arithmetic failure after %zu checks\n", checks);
        exit(1);
    }
}

static guarded_t guard_new(void)
{
    long page = sysconf(_SC_PAGESIZE);
    require(page > 0 && (unsigned long)page <= SIZE_MAX / 3);
    void *mapping = mmap(NULL, 3 * (size_t)page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    require(mapping != MAP_FAILED);
    require(mprotect((unsigned char *)mapping + page, (size_t)page, PROT_READ | PROT_WRITE) == 0);
    return (guarded_t){mapping, (size_t)page};
}

static uint64_t *guard_end(guarded_t *guard, size_t words)
{
    return (uint64_t *)(guard->mapping + 2 * guard->page) - words;
}

static void guard_write(guarded_t *guard)
{
    require(mprotect(guard->mapping + guard->page, guard->page, PROT_READ | PROT_WRITE) == 0);
}

static void guard_read(guarded_t *guard)
{
    require(mprotect(guard->mapping + guard->page, guard->page, PROT_READ) == 0);
}

static void guard_free(guarded_t *guard)
{
    require(munmap(guard->mapping, 3 * guard->page) == 0);
}

static void fill(uint64_t *words, size_t count, unsigned pattern)
{
    static const uint64_t values[] = {1, 2, UINT64_MAX, UINT64_C(0x8000000000000000),
                                      UINT64_C(0x5555555555555555), UINT64_C(0xaaaaaaaaaaaaaaaa)};
    for (size_t i = 0; i < count; ++i)
        words[i] = pattern == 6 ? 1 : pattern == 7 ? UINT64_MAX : pattern == 8 ?
                   (i + 1 < count ? 0 : 1) : values[(pattern + i) % (sizeof(values) / sizeof(*values))];
}

/* Cover the selected callback's long/short routes with immutable, exactly bounded operands and destination. */
static void check_guarded_product_dispatch(void)
{
    guarded_t first = guard_new(), second = guard_new(), result = guard_new();
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    for (size_t na = 1; na <= 129; ++na) {
        if (na == 2)
            continue;
        for (size_t nb = 1; nb <= 2; ++nb) {
            for (unsigned pattern = 0; pattern < 9; ++pattern) {
                guard_write(&first);
                guard_write(&second);
                uint64_t *left = guard_end(&first, na), *right = guard_end(&second, nb);
                fill(left, na, pattern);
                fill(right, nb, pattern < 6 ? 5 - pattern : pattern);
                guard_read(&first);
                guard_read(&second);
                for (unsigned signs = 0; signs < 4; ++signs) {
                    mpz_import(a, na, -1, sizeof(*left), 0, 0, left);
                    mpz_import(b, nb, -1, sizeof(*right), 0, 0, right);
                    if (signs & 1) mpz_neg(a, a);
                    if (signs & 2) mpz_neg(b, b);
                    mpz_mul(expected, a, b);
                    numz_test_span_t av = {left, na, (signs & 1) != 0}, bv = {right, nb, (signs & 2) != 0};
                    uint64_t *output = guard_end(&result, na + nb);
                    for (unsigned reverse = 0; reverse < 2; ++reverse) {
                        size_t used = SIZE_MAX;
                        int sign = 9;
                        require(numz_test_product_bounded(reverse ? &bv : &av, reverse ? &av : &bv,
                                                          output, &used, &sign));
                        require(used == mpz_size(expected) && sign == mpz_sgn(expected));
                        for (size_t i = 0; i < used; ++i)
                            require(output[i] == mpz_getlimbn(expected, (mp_size_t)i));
                    }
                }
            }
        }
    }
    mpz_clears(a, b, expected, NULL);
    guard_free(&result);
    guard_free(&second);
    guard_free(&first);
}

static void check_guarded_negation(void)
{
    guarded_t input = guard_new(), result = guard_new();
    mpz_t source, expected;
    mpz_inits(source, expected, NULL);
    for (size_t count = 0; count <= 129; ++count) {
        for (size_t prefix = 0; prefix <= count; ++prefix) {
            for (uint64_t incoming = 0; incoming < 2; ++incoming) {
                for (unsigned alias = 0; alias < 2; ++alias) {
                    guard_write(&input);
                    uint64_t *words = guard_end(&input, count);
                    for (size_t i = 0; i < count; ++i)
                        words[i] = i < prefix ? 0 : (i & 1 ? UINT64_MAX : UINT64_C(1) << 63);
                    mpz_import(source, count, -1, sizeof(*words), 0, 0, words);
                    mpz_neg(expected, source);
                    mpz_sub_ui(expected, expected, incoming);
                    uint64_t borrow = mpz_sgn(expected) < 0;
                    mpz_fdiv_r_2exp(expected, expected, 64 * count);
                    if (!alias)
                        guard_read(&input);
                    uint64_t *output = alias ? words : guard_end(&result, count);
                    require(numz_words_negate(output, words, count, incoming) == borrow);
                    for (size_t i = 0; i < count; ++i)
                        require(output[i] == mpz_getlimbn(expected, (mp_size_t)i));
                }
            }
        }
    }
    mpz_clears(source, expected, NULL);
    guard_free(&result);
    guard_free(&input);
}

/* Bound the unit-kernel propagation and shared tail copy independently of all owning wrappers. */
static void check_guarded_units(void)
{
    guarded_t input = guard_new(), result = guard_new();
    mpz_t source, expected;
    mpz_inits(source, expected, NULL);
    for (size_t count = 1; count <= 129; ++count) {
        for (size_t prefix = 0; prefix <= count; ++prefix) {
            for (unsigned subtract = 0; subtract < 2; ++subtract) {
                guard_write(&input);
                uint64_t *words = guard_end(&input, count);
                for (size_t i = 0; i < count; ++i)
                    words[i] = i < prefix ? (subtract ? 0 : UINT64_MAX) : (UINT64_C(1) << 63) | i;
                if (!words[count - 1])
                    words[count - 1] = 1;
                mpz_import(source, count, -1, sizeof(*words), 0, 0, words);
                if (subtract)
                    mpz_sub_ui(expected, source, 1);
                else
                    mpz_add_ui(expected, source, 1);
                guard_read(&input);
                uint64_t *output = guard_end(&result, count + !subtract);
                size_t used = subtract ? numz_words_decrement(output, words, count) :
                                         numz_words_increment(output, words, count);
                require(used == mpz_size(expected));
                for (size_t i = 0; i < used; ++i)
                    require(output[i] == mpz_getlimbn(expected, i));
            }
        }
    }
    mpz_clears(source, expected, NULL);
    guard_free(&result);
    guard_free(&input);
}

/* The result must remain independent after its implementation-only borrowed descriptor has gone out of scope. */
static void consume_owned(number2_t result, mpz_srcptr expected)
{
    require(num2_is_valid(result) && num2_sign(result) == mpz_sgn(expected));
    require(num2_word_count(&result) == mpz_size(expected));
    for (size_t i = 0; i < mpz_size(expected); ++i)
        require(num2_word(&result, i) == mpz_getlimbn(expected, i));
    num2_destroy(&result);
}

/* Prove the native owner's two-/three-word guards and every low-zero-prefix bit identity against read-only pages. */
static void check_guarded_owned_bits(void)
{
    const size_t positions[] = {0, 1, 15, 31, 63, 64, 73, 127, 128, 191, 192, 255, 511, 512, 575, 576};
    guarded_t input = guard_new();
    mpz_t source, expected;
    mpz_inits(source, expected, NULL);
    for (size_t count = 0; count <= 9; ++count) {
        for (size_t pattern = 0; pattern < count + 2; ++pattern) {
            guard_write(&input);
            uint64_t *words = guard_end(&input, count);
            for (size_t i = 0; i < count; ++i)
                words[i] = pattern == 0 ? UINT64_MAX : pattern == 1 ? 1 :
                           i + 2 < pattern ? 0 : (i & 1 ? UINT64_MAX : 1);
            guard_read(&input);
            for (unsigned negative = 0; negative < 2; ++negative) {
                mpz_import(source, count, -1, sizeof(*words), 0, 0, words);
                if (negative)
                    mpz_neg(source, source);
                for (unsigned scoped = 0; scoped < 2; ++scoped) {
                    num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
                    require(!scoped || scope);
                    numz_test_span_t span = {words, count, negative != 0};
                    mpz_com(expected, source);
                    consume_owned(numz_test_owned_bits(&span, NUMZ_TEST_COMPLEMENT, 0), expected);
                    for (size_t i = 0; i < sizeof(positions) / sizeof(*positions); ++i) {
                        mpz_set(expected, source);
                        mpz_setbit(expected, positions[i]);
                        consume_owned(numz_test_owned_bits(&span, NUMZ_TEST_SET_BIT, positions[i]), expected);
                        mpz_set(expected, source);
                        mpz_clrbit(expected, positions[i]);
                        consume_owned(numz_test_owned_bits(&span, NUMZ_TEST_CLEAR_BIT, positions[i]), expected);
                    }
                    num2_scope_leave(&scope);
                    require(scope == NULL);
                }
            }
        }
    }
    mpz_clears(source, expected, NULL);
    guard_free(&input);
}

/* Exercise the complete shared-copy tail without exposing or duplicating the owner's storage layout. */
static void check_guarded_short_combinations(size_t small_count)
{
    guarded_t first = guard_new(), second = guard_new(), result = guard_new();
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    for (size_t count = 10; count <= 129; ++count) {
        for (unsigned pattern = 0; pattern < 11; ++pattern) {
            guard_write(&first);
            guard_write(&second);
            uint64_t *large = guard_end(&first, count), *small = guard_end(&second, small_count);
            if (pattern < 9) {
                fill(large, count, pattern);
            } else {
                size_t prefix = count / 2;
                for (size_t i = 0; i < count; ++i)
                    large[i] = i < prefix ? (pattern == 9 ? UINT64_MAX : 0) : i == prefix ? 1 : i + 1;
            }
            fill(small, small_count, pattern < 9 ? pattern : 2);
            guard_read(&first);
            guard_read(&second);
            for (unsigned signs = 0; signs < 4; ++signs) {
                mpz_import(a, count, -1, sizeof(*large), 0, 0, large);
                mpz_import(b, small_count, -1, sizeof(*small), 0, 0, small);
                if (signs & 1)
                    mpz_neg(a, a);
                if (signs & 2)
                    mpz_neg(b, b);
                mpz_add(expected, a, b);
                numz_test_span_t av = {large, count, (signs & 1) != 0};
                numz_test_span_t bv = {small, small_count, (signs & 2) != 0};
                for (unsigned reverse = 0; reverse < 2; ++reverse) {
                    uint64_t *output = guard_end(&result, count + 1);
                    size_t used = SIZE_MAX;
                    int sign = 9;
                    require(numz_test_combine_bounded(reverse ? &bv : &av, reverse ? &av : &bv,
                                                    output, &used, &sign));
                    require(used == mpz_size(expected) && sign == mpz_sgn(expected));
                    for (size_t i = 0; i < used; ++i)
                        require(output[i] == mpz_getlimbn(expected, (mp_size_t)i));
                }
            }
        }
    }
    mpz_clears(a, b, expected, NULL);
    guard_free(&result);
    guard_free(&second);
    guard_free(&first);
}

/* Guard general owner hand-offs, including comparison down to the final readable low word. */
static void check_guarded_wide_combinations(void)
{
    guarded_t first = guard_new(), second = guard_new(), result = guard_new();
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    const size_t lengths[] = {4, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129};
    for (size_t n = 0; n < sizeof(lengths) / sizeof(*lengths); ++n) {
        size_t na = lengths[n];
        for (unsigned shape = 0; shape < 3; ++shape) {
            size_t nb = shape == 0 ? na : shape == 1 ? na - 1 : na / 2;
            if (nb < 4)
                continue;
            for (unsigned pattern = 0; pattern < 11; ++pattern) {
                guard_write(&first);
                guard_write(&second);
                uint64_t *left = guard_end(&first, na), *right = guard_end(&second, nb);
                fill(left, na, pattern < 9 ? pattern : 7);
                fill(right, nb, pattern < 6 ? 5 - pattern : pattern < 9 ? pattern : 7);
                if (pattern >= 9) {
                    left[0] = pattern == 9 ? 1 : UINT64_MAX - 1;
                    right[0] = pattern == 9 ? 2 : UINT64_MAX;
                }
                guard_read(&first);
                guard_read(&second);
                for (unsigned signs = 0; signs < 4; ++signs) {
                    mpz_import(a, na, -1, sizeof(*left), 0, 0, left);
                    mpz_import(b, nb, -1, sizeof(*right), 0, 0, right);
                    if (signs & 1)
                        mpz_neg(a, a);
                    if (signs & 2)
                        mpz_neg(b, b);
                    mpz_add(expected, a, b);
                    numz_test_span_t av = {left, na, (signs & 1) != 0};
                    numz_test_span_t bv = {right, nb, (signs & 2) != 0};
                    for (unsigned reverse = 0; reverse < 2; ++reverse) {
                        uint64_t *output = guard_end(&result, na + 1);
                        size_t used = SIZE_MAX;
                        int sign = 9;
                        require(numz_test_combine_bounded(reverse ? &bv : &av, reverse ? &av : &bv,
                                                         output, &used, &sign));
                        require(used == mpz_size(expected) && sign == mpz_sgn(expected));
                        for (size_t i = 0; i < used; ++i)
                            require(output[i] == mpz_getlimbn(expected, (mp_size_t)i));
                    }
                }
            }
        }
    }
    mpz_clears(a, b, expected, NULL);
    guard_free(&result);
    guard_free(&second);
    guard_free(&first);
}

static void check_guarded_combination_capacities(void)
{
    guarded_t first = guard_new(), second = guard_new(), result = guard_new();
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    const size_t capacities[] = {0, UINT32_MAX, UINT64_C(0x100000000), UINT64_C(0x100000001),
                                 UINT64_C(0x100000002), UINT64_C(0x100000003), UINT64_C(0x100000081),
                                 UINT64_C(0x100000082), SIZE_MAX / sizeof(uint64_t)};
    const size_t lengths[] = {0, 1, 2, 3, 4, 5, 7, 127, 128, 129};
    for (size_t n = 0; n < sizeof(lengths) / sizeof(*lengths); ++n) {
        size_t na = lengths[n];
        for (size_t nb = 0; nb <= 9; ++nb) {
            if (na < 2 && nb < 2)
                continue;
            for (unsigned pattern = 0; pattern < 9; ++pattern) {
                guard_write(&first);
                guard_write(&second);
                uint64_t *left = guard_end(&first, na), *right = guard_end(&second, nb);
                fill(left, na, pattern);
                fill(right, nb, pattern < 6 ? 5 - pattern : pattern);
                guard_read(&first);
                guard_read(&second);
                for (unsigned signs = 0; signs < 4; ++signs) {
                    mpz_import(a, na, -1, sizeof(*left), 0, 0, left);
                    mpz_import(b, nb, -1, sizeof(*right), 0, 0, right);
                    if (signs & 1)
                        mpz_neg(a, a);
                    if (signs & 2)
                        mpz_neg(b, b);
                    mpz_add(expected, a, b);
                    numz_test_span_t av = {left, na, (signs & 1) != 0};
                    numz_test_span_t bv = {right, nb, (signs & 2) != 0};
                    for (size_t c = 0; c < sizeof(capacities) / sizeof(*capacities); ++c) {
                        size_t bound = (na > nb ? na : nb) + 1;
                        uint64_t *output = guard_end(&result, bound);
                        size_t used = SIZE_MAX;
                        int sign = 9;
                        require(numz_test_combine_capacity(&av, &bv, output,
                                                          capacities[c] ? capacities[c] : bound, &used, &sign));
                        require(used == mpz_size(expected) && sign == mpz_sgn(expected));
                        for (size_t i = 0; i < used; ++i)
                            require(output[i] == mpz_getlimbn(expected, (mp_size_t)i));
                    }
                }
            }
        }
    }
    mpz_clears(a, b, expected, NULL);
    guard_free(&result);
    guard_free(&second);
    guard_free(&first);
}

#if defined(MAP_FIXED_NOREPLACE)
static void check_disjoint_address_bits(void)
{
    size_t page = (size_t)sysconf(_SC_PAGESIZE);
    number2_t *values[3];
    for (unsigned i = 0; i < 3; ++i) {
        void *address = (void *)((uintptr_t)1 << (24 + i));
        values[i] = mmap(address, page, PROT_READ | PROT_WRITE,
                         MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
        if (values[i] == MAP_FAILED) {
            for (unsigned j = 0; j < i; ++j)
                require(munmap(values[j], page) == 0);
            fputs("NOTE: low-address pointer-validation fixture unavailable\n", stderr);
            return;
        }
    }
    require(((uintptr_t)values[0] & (uintptr_t)values[1] & (uintptr_t)values[2]) == 0);
    bool (*const methods[])(const number2_t *, const number2_t *, number2_t *) = {
        num2_add_into, num2_sub_into, num2_mul_into, num2_gcd_into,
    };
    const long expected[] = {59, 25, 714, 1};
    for (unsigned heap = 0; heap < 2; ++heap) {
        for (unsigned i = 0; i < 3; ++i)
            *values[i] = heap ? num2_new_with_arena(NULL) : num2_new();
        require(num2_set_long_into(values[0], 42) && num2_set_long_into(values[1], 17));
        for (unsigned operation = 0; operation < 4; ++operation) {
            require(methods[operation](values[0], values[1], values[2]));
            require(num2_eq(*values[2], num2_create_from_long(expected[operation])));
            require(!methods[operation](NULL, values[1], values[2]));
            require(!methods[operation](values[0], NULL, values[2]));
            require(!methods[operation](values[0], values[1], NULL));
            require(num2_eq(*values[2], num2_create_from_long(expected[operation])));
        }
        for (unsigned i = 0; i < 3; ++i)
            num2_destroy(values[i]);
    }
    for (unsigned i = 0; i < 3; ++i)
        require(munmap(values[i], page) == 0);
}
#endif

int main(void)
{
    guarded_t first = guard_new(), second = guard_new(), result = guard_new();
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    puts("Checking significant input spans and exactly bounded output against guard pages");
    fflush(stdout);
    for (size_t na = 0; na <= 9; ++na) {
        for (size_t nb = 0; nb <= 9; ++nb) {
            if ((na < 2 && nb < 2) || (na > 3 && nb > 3))
                continue;
            for (unsigned pattern = 0; pattern < 9; ++pattern) {
                guard_write(&first);
                guard_write(&second);
                uint64_t *left = guard_end(&first, na), *right = guard_end(&second, nb);
                fill(left, na, pattern);
                fill(right, nb, pattern < 6 ? 5 - pattern : pattern);
                guard_read(&first);
                guard_read(&second);
                for (unsigned signs = 0; signs < 4; ++signs) {
                    mpz_import(a, na, -1, sizeof(*left), 0, 0, left);
                    mpz_import(b, nb, -1, sizeof(*right), 0, 0, right);
                    if (signs & 1)
                        mpz_neg(a, a);
                    if (signs & 2)
                        mpz_neg(b, b);
                    mpz_add(expected, a, b);
                    numz_test_span_t av = {left, na, (signs & 1) != 0};
                    numz_test_span_t bv = {right, nb, (signs & 2) != 0};
                    size_t used = SIZE_MAX;
                    int sign = 9;
                    uint64_t *output = guard_end(&result, (na > nb ? na : nb) + 1);
                    require(numz_test_combine_bounded(&av, &bv, output, &used, &sign));
                    require(used == mpz_size(expected) && sign == mpz_sgn(expected));
                    for (size_t i = 0; i < used; ++i)
                        require(output[i] == mpz_getlimbn(expected, (mp_size_t)i));
                }
            }
        }
    }
    for (size_t nb = 1; nb <= 2; ++nb) {
        for (unsigned pattern = 0; pattern < 9; ++pattern) {
            guard_write(&first);
            guard_write(&second);
            uint64_t *left = guard_end(&first, 2), *right = guard_end(&second, nb);
            fill(left, 2, pattern);
            fill(right, nb, pattern < 6 ? 5 - pattern : pattern);
            guard_read(&first);
            guard_read(&second);
            for (unsigned signs = 0; signs < 4; ++signs) {
                mpz_import(a, 2, -1, sizeof(*left), 0, 0, left);
                mpz_import(b, nb, -1, sizeof(*right), 0, 0, right);
                if (signs & 1)
                    mpz_neg(a, a);
                if (signs & 2)
                    mpz_neg(b, b);
                mpz_mul(expected, a, b);
                numz_test_span_t av = {left, 2, (signs & 1) != 0}, bv = {right, nb, (signs & 2) != 0};
                uint64_t *output = guard_end(&result, 2 + nb);
                size_t used = SIZE_MAX;
                int sign = 9;
                require(numz_test_product_bounded(&av, &bv, output, &used, &sign));
                require(used == mpz_size(expected) && sign == mpz_sgn(expected));
                for (size_t i = 0; i < used; ++i)
                    require(output[i] == mpz_getlimbn(expected, (mp_size_t)i));
            }
        }
    }
    for (size_t count = 0; count <= 9; ++count) {
        for (unsigned pattern = 0; pattern < 9; ++pattern) {
            guard_write(&first);
            uint64_t *source = guard_end(&first, count);
            fill(source, count, pattern);
            guard_read(&first);
            for (unsigned negative = 0; negative < 2; ++negative) {
                mpz_import(expected, count, -1, sizeof(*source), 0, 0, source);
                if (negative)
                    mpz_neg(expected, expected);
                numz_test_span_t view = {source, count, negative != 0};
                uint64_t *output = guard_end(&result, count);
                size_t used = SIZE_MAX;
                int sign = 9;
                require(numz_test_copy_bounded(&view, output, &used, &sign));
                require(used == mpz_size(expected) && sign == mpz_sgn(expected));
                for (size_t i = 0; i < used; ++i)
                    require(output[i] == mpz_getlimbn(expected, (mp_size_t)i));
            }
        }
    }
    /* Sign-specific methods must respect their exact capacity, including rare full-width carries. */
    for (size_t count = 1; count <= 65; ++count) {
        for (unsigned pattern = 0; pattern < 9; ++pattern) {
            guard_write(&first);
            guard_write(&second);
            uint64_t *left = guard_end(&first, count), *right = guard_end(&second, count);
            fill(left, count, pattern);
            fill(right, count, 7 - pattern);
            if (pattern == 6)
                for (size_t i = 0; i < count; ++i)
                    right[i] = ~left[i];
            if (pattern == 7)
                for (size_t i = 0; i < count; ++i)
                    right[i] = left[i];
            if (pattern == 8) {
                for (size_t i = 0; i < count; ++i) {
                    left[i] = UINT64_C(0xaaaaaaaaaaaaaaaa);
                    right[i] = UINT64_C(0x5555555555555555);
                }
                ++left[0];
                ++right[0];
            }
            guard_read(&first);
            guard_read(&second);
            for (unsigned operation = 0; operation < NUMBER2_BITWISE_COUNT; ++operation) {
                for (unsigned signs = 1; signs < 4; ++signs) {
                    const numz_dense_bit_plan_t *plan = &numz_dense_bit_plans[operation][signs - 1];
                    mpz_import(a, count, -1, sizeof(*left), 0, 0, left);
                    mpz_import(b, count, -1, sizeof(*right), 0, 0, right);
                    if (signs & 1)
                        mpz_neg(a, a);
                    if (signs & 2)
                        mpz_neg(b, b);
                    void (*const references[])(mpz_ptr, mpz_srcptr, mpz_srcptr) = {mpz_and, mpz_ior, mpz_xor};
                    references[operation](expected, a, b);
                    uint64_t *output = guard_end(&result, count + plan->extra);
                    size_t used = plan->method(output, plan->reverse ? right : left, count,
                                               plan->reverse ? left : right, count);
                    require(used == mpz_size(expected));
                    require(!used || plan->sign == mpz_sgn(expected));
                    for (size_t i = 0; i < used; ++i)
                        require(output[i] == mpz_getlimbn(expected, (mp_size_t)i));
                }
            }
        }
    }
    /* Sparse and unequal logical spans obey independently derived result-length bounds. */
    const size_t widths[] = {0, 1, 2, 3, 4, 5, 8, 17, 65};
    for (size_t row = 0; row < sizeof(widths) / sizeof(*widths); ++row) {
        for (size_t column = 1; column < sizeof(widths) / sizeof(*widths); ++column) {
            size_t na = widths[row], nb = widths[column];
            for (unsigned pattern = 0; pattern < 11; ++pattern) {
                guard_write(&first);
                guard_write(&second);
                uint64_t *left = guard_end(&first, na), *right = guard_end(&second, nb);
                fill(left, na, pattern);
                fill(right, nb, pattern < 6 ? 5 - pattern : pattern);
                if (pattern == 9) {
                    for (size_t i = 0; i < na; ++i)
                        left[i] = i + 1 == na ? UINT64_MAX : 0;
                    for (size_t i = 0; i < nb; ++i)
                        right[i] = i + 1 == nb ? 1 : 0;
                } else if (pattern == 10) {
                    for (size_t i = 0; i < na; ++i)
                        left[i] = UINT64_C(0xaaaaaaaaaaaaaaaa);
                    for (size_t i = 0; i < nb; ++i)
                        right[i] = UINT64_C(0x5555555555555555);
                    if (na)
                        ++left[0];
                    ++right[0];
                }
                guard_read(&first);
                guard_read(&second);
                for (unsigned signs = na ? 1 : 2; signs < (na ? 4u : 3u); ++signs) {
                    mpz_import(a, na, -1, sizeof(*left), 0, 0, left);
                    mpz_import(b, nb, -1, sizeof(*right), 0, 0, right);
                    if (signs & 1)
                        mpz_neg(a, a);
                    if (signs & 2)
                        mpz_neg(b, b);
                    size_t maximum = na > nb ? na : nb, minimum = na < nb ? na : nb;
                    const size_t capacities[3][3] = {
                        {nb, na, maximum + 1},
                        {na, nb, minimum},
                        {maximum + 1, maximum + 1, maximum},
                    };
                    void (*const references[])(mpz_ptr, mpz_srcptr, mpz_srcptr) = {mpz_and, mpz_ior, mpz_xor};
                    for (unsigned operation = 0; operation < 3; ++operation) {
                        references[operation](expected, a, b);
                        const numz_dense_bit_plan_t *plan = &numz_dense_bit_plans[operation][signs - 1];
                        uint64_t *output = guard_end(&result, capacities[operation][signs - 1]);
                        size_t used = plan->reverse ? plan->general(output, right, nb, left, na) :
                                                     plan->general(output, left, na, right, nb);
                        require(used == mpz_size(expected));
                        require(!used || plan->sign == mpz_sgn(expected));
                        for (size_t i = 0; i < used; ++i)
                            require(output[i] == mpz_getlimbn(expected, (mp_size_t)i));
                    }
                }
            }
        }
    }
    mpz_clears(a, b, expected, NULL);
    guard_free(&result);
    guard_free(&second);
    guard_free(&first);
    check_guarded_product_dispatch();
    check_guarded_negation();
    check_guarded_units();
    check_guarded_owned_bits();
    check_guarded_short_combinations(1);
    check_guarded_short_combinations(2);
    check_guarded_short_combinations(3);
    check_guarded_wide_combinations();
    check_guarded_combination_capacities();
#if defined(MAP_FIXED_NOREPLACE)
    check_disjoint_address_bits();
#endif
    printf("PASS guarded bounded arithmetic: %zu assertions\n", checks);
    return 0;
}
