/**
 * @file test_numz_root.c
 * @brief Independent differential and rounding-direction checks for exact integer roots of varied widths.
 *
 * Fixed scalar fixtures, every small integer, random two-word inputs and square
 * neighbours check both kernel and public dispatch. Odd modular roots compare
 * independent exponent inverses and complete generated residue identities.
 * Bounded Newton frames check optional remainders, guards and unchanged inputs.
 * Rounded wide-root prefixes additionally compare exact midpoint neighbours and fractional tails
 * against independent integer square roots, including automatic and dynamic scratch boundaries.
 * All IEEE rounding directions
 * are exercised without using the implementation's approximation as a reference.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gmp.h>

#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer.h"
#define MARS_NUMZ_ROOT_INTERNAL_ACCESS
#include "numz_root.h"

static size_t assertions;
static uint64_t state = UINT64_C(0xb4e39703d2519a6f);
static size_t wide_count;
static unsigned long wide_degree;

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "Exact root failure after %zu assertions; words=%zu degree=%lu mode=%d\n",
                assertions, wide_count, wide_degree, fegetround());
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

static void check_odd_roots(void)
{
    const unsigned long degrees[] = {3, 5, 7, 9, 13, 15, 31, 63, 127, 257, 547, ULONG_MAX - 2, ULONG_MAX};
    const uint64_t boundaries[] = {1, 3, 7, 15, UINT32_MAX, (UINT64_C(1) << 63) + 1, UINT64_MAX};
    mpz_t modulus, order, value, exponent, inverse, reference, root;
    mpz_inits(modulus, order, value, exponent, inverse, reference, root, NULL);
    mpz_setbit(modulus, 64);
    mpz_setbit(order, 62);
    for (size_t i = 0; i < sizeof(degrees) / sizeof(*degrees); ++i) {
        unsigned long degree = degrees[i];
        mpz_set_ui(exponent, degree);
        require(mpz_invert(inverse, exponent, order) != 0);
        for (size_t j = 0; j < 4096; ++j) {
            uint64_t input = j < sizeof(boundaries) / sizeof(*boundaries) ? boundaries[j] : random_word() | 1;
            mpz_set_ui(value, input);
            mpz_powm(reference, value, inverse, modulus);
            uint64_t actual = numz_root_odd_word(input, degree);
            require(actual == mpz_get_ui(reference));
            mpz_set_ui(root, actual);
            mpz_powm(reference, root, exponent, modulus);
            require(mpz_cmp(reference, value) == 0);
            /* Independently generated powers must recover the unique original odd word. */
            mpz_powm(reference, value, exponent, modulus);
            require(numz_root_odd_word(mpz_get_ui(reference), degree) == input);
        }
    }
    mpz_clears(modulus, order, value, exponent, inverse, reference, root, NULL);
}

static void check_normalised_enclosures(void)
{
    uint64_t previous_state = state;
    mpz_t input_value, reference, estimate, delta;
    mpz_inits(input_value, reference, estimate, delta, NULL);
    for (size_t count = 6; count <= 16; count += 2) {
        for (unsigned trial = 0; trial < 256; ++trial) {
            uint64_t input[16] = {0}, saved[16], output[10];
            for (size_t i = 0; i < count; ++i)
                input[i] = trial == 0 ? UINT64_MAX : trial == 1 ? 0 : random_word();
            input[count - 1] |= UINT64_C(1) << 62;
            mpz_import(input_value, count, -1, sizeof(uint64_t), 0, 0, input);
            if (trial % 4 == 2) {
                mpz_fdiv_q_2exp(reference, input_value, count * 32);
                mpz_setbit(reference, count * 32 - 1);
                mpz_mul(input_value, reference, reference);
                if (trial & 4)
                    mpz_sub_ui(input_value, input_value, 1);
                else if (trial & 8)
                    mpz_add_ui(input_value, input_value, 1);
                size_t used;
                mpz_export(input, &used, -1, sizeof(uint64_t), 0, 0, input_value);
                require(used == count);
            }
            for (size_t i = 0; i < count; ++i)
                saved[i] = input[i];
            output[0] = output[count / 2 + 1] = UINT64_C(0xadba7e5f1002e971);
            num_integer_sqrt_normalised_estimate_words(output + 1, input, count);
            require(output[0] == UINT64_C(0xadba7e5f1002e971) &&
                    output[count / 2 + 1] == UINT64_C(0xadba7e5f1002e971));
            for (size_t i = 0; i < count; ++i)
                require(input[i] == saved[i]);
            mpz_sqrt(reference, input_value);
            mpz_import(estimate, count / 2, -1, sizeof(uint64_t), 0, 0, output + 1);
            mpz_sub(delta, estimate, reference);
            require(!mpz_sgn(delta) || mpz_cmp_ui(delta, 1) == 0);
        }
    }
    mpz_clears(input_value, reference, estimate, delta, NULL);
    state = previous_state;
}

/* Independently rounded exact roots check output guards and source preservation in every fixture. */
static void check_rounded_root_span(const uint64_t *input, size_t count, unsigned drop, bool tail,
                                    mpz_srcptr floor_root, mpz_srcptr remainder)
{
    size_t n = count / 2;
    const uint64_t guard = UINT64_C(0x9c7538e4a16b02df);
    uint64_t saved[count], output[n + 3];
    memcpy(saved, input, sizeof(saved));
    mpz_t expected, actual;
    mpz_inits(expected, actual, NULL);
    mpz_fdiv_q_2exp(expected, floor_root, drop);
    bool sticky = mpz_scan1(floor_root, 0) < drop - 1 || mpz_sgn(remainder) || tail;
    if (mpz_tstbit(floor_root, drop - 1) && (sticky || mpz_odd_p(expected)))
        mpz_add_ui(expected, expected, 1);
    output[0] = output[n + 2] = guard;
    size_t length = num_integer_sqrt_rounded_words(input, count, drop, tail, output + 1);
    require(length <= n + 1 && output[0] == guard && output[n + 2] == guard);
    mpz_import(actual, length, -1, sizeof(*output), 0, 0, output + 1);
    if (mpz_cmp(actual, expected)) {
        fprintf(stderr, "Rounded root: count=%zu drop=%u tail=%u\n", count, drop, tail);
        gmp_fprintf(stderr, "actual=%Zx\nexpected=%Zx\n", actual, expected);
    }
    require(mpz_cmp(actual, expected) == 0);
    require(!memcmp(input, saved, sizeof(saved)));
    if (drop == 1 && !tail && count >= 4) {
        size_t workspace_count = n + 1 + numz_root_workspace_words(count);
        uint64_t *workspace = malloc((workspace_count + 2) * sizeof(*workspace));
        require(workspace != NULL);
        workspace[0] = workspace[workspace_count + 1] = guard;
        output[0] = output[n + 1] = guard;
        length = numz_isqrt_floor_prefix(input, count, output + 1, workspace + 1);
        mpz_fdiv_q_2exp(expected, floor_root, 64);
        mpz_import(actual, length, -1, sizeof(*output), 0, 0, output + 1);
        require(length < n && mpz_cmp(actual, expected) == 0);
        require(output[0] == guard && output[n + 1] == guard);
        require(workspace[0] == guard && workspace[workspace_count + 1] == guard);
        require(!memcmp(input, saved, sizeof(saved)));
        free(workspace);
    }
    mpz_clears(expected, actual, NULL);
}

/* Exact floor roots and their independently computed remainders decide every coarse midpoint. */
static void check_rounded_square_roots(void)
{
    uint64_t previous_state = state;
    const size_t counts[] = {2, 4, 6, 8, 10, 16, 18, 30, 32, 34, 64, 128, 210, 254, 256, 258,
                             510, 512, 514, 1024, 1026, 2046, 2048, 2050, 2052, 4096, 4098};
    const unsigned discarded[] = {1, 2, 3, 7, 8, 9, 10, 11, 12, 15, 16, 17, 31, 32, 63, 64,
                                   65, 66, 67, 71, 72, 79, 80, 95, 96, 127, 128};
    const int offsets[] = {-2048, -1024, -32, -2, -1, 0, 1, 2, 32, 1024, 2048};
    const uint64_t guard = UINT64_C(0x9c7538e4a16b02df);
    mpz_t input_value, centre, floor_root, remainder;
    mpz_inits(input_value, centre, floor_root, remainder, NULL);
    for (size_t c = 0; c < sizeof(counts) / sizeof(*counts); ++c) {
        size_t count = counts[c], n = count / 2;
        wide_count = count;
        wide_degree = 2;
        for (size_t d = 0; d < sizeof(discarded) / sizeof(*discarded); ++d) {
            unsigned drop = discarded[d];
            if (drop > n * 64)
                continue;
            for (size_t o = 0; o < sizeof(offsets) / sizeof(*offsets); ++o) {
                int offset = offsets[o];
                uint64_t digits[n];
                for (size_t word = 0; word < n; ++word)
                    digits[word] = random_word();
                digits[n - 1] |= UINT64_C(1) << 63;
                mpz_import(centre, n, -1, sizeof(*digits), 0, 0, digits);
                mpz_fdiv_q_2exp(centre, centre, drop);
                mpz_mul_2exp(centre, centre, drop);
                mpz_setbit(centre, drop - 1);
                if (offset < 0)
                    mpz_sub_ui(centre, centre, (unsigned)-offset);
                else
                    mpz_add_ui(centre, centre, (unsigned)offset);
                if (mpz_sizeinbase(centre, 2) != n * 64)
                    continue;
                for (int side = -1; side <= 1; ++side) {
                    mpz_mul(input_value, centre, centre);
                    if (side < 0)
                        mpz_sub_ui(input_value, input_value, 1);
                    else
                        mpz_add_ui(input_value, input_value, (unsigned)side);
                    uint64_t input[count];
                    size_t used;
                    mpz_export(input, &used, -1, sizeof(*input), 0, 0, input_value);
                    require(used == count);
                    /* The lower neighbour of the smallest normalised square belongs to the next
                     * binary binade. The finite caller renormalises it; this interface requires B/4. */
                    if (input[count - 1] < (UINT64_C(1) << 62))
                        continue;
                    mpz_sqrtrem(floor_root, remainder, input_value);
                    for (unsigned tail = 0; tail < 2; ++tail)
                        check_rounded_root_span(input, count, drop, tail, floor_root, remainder);
                }
            }
        }
        /* Maximum roots exercise quotient carries; sparse and dense values cover ordinary acceptance. */
        for (unsigned pattern = 0; pattern < 4; ++pattern) {
            uint64_t input[count];
            for (size_t i = 0; i < count; ++i)
                input[i] = pattern == 0 ? UINT64_MAX : pattern == 1 ? 0 : random_word();
            input[count - 1] |= UINT64_C(1) << 62;
            mpz_import(input_value, count, -1, sizeof(*input), 0, 0, input);
            mpz_sqrtrem(floor_root, remainder, input_value);
            for (unsigned drop = 1; drop <= 128 && drop <= n * 64; ++drop)
                for (unsigned tail = 0; tail < 2; ++tail)
                    check_rounded_root_span(input, count, drop, tail, floor_root, remainder);
        }
    }
    uint64_t input[] = {0, UINT64_C(1) << 62}, output[3] = {guard, guard, guard};
    errno = 0;
    require(num_integer_sqrt_rounded_words(input, SIZE_MAX - 1, 64, false, output) == SIZE_MAX &&
            errno == EOVERFLOW);
    require(output[0] == guard && output[1] == guard && output[2] == guard);
    require(num_integer_sqrt_rounded_words(input, 2, 0, false, output) == 1 &&
            output[0] == (UINT64_C(1) << 63) && output[1] == guard && output[2] == guard);
    output[0] = guard;
    require(num_integer_sqrt_rounded_words(input, 2, 0, true, output) == SIZE_MAX && errno == EINVAL);
    require(num_integer_sqrt_rounded_words(input, 2, 65, false, output) == SIZE_MAX && errno == EINVAL);
    require(num_integer_sqrt_rounded_words(input, 2, 129, false, output) == SIZE_MAX && errno == EINVAL);
    mpz_clears(input_value, centre, floor_root, remainder, NULL);
    state = previous_state;
}

static void check_bounded_roots(void)
{
    /* New fixtures must not advance the pre-existing differential cases' deterministic stream. */
    uint64_t previous_state = state;
    const unsigned long degrees[] = {3, 4, 5, 7, 13, 31, 63, 127, 511, ULONG_MAX};
    const uint64_t guard = UINT64_C(0xadba7e5f1002e971);
    uint64_t input[NUMZ_ROOT_BOUNDED_WORDS], root[NUMZ_ROOT_BOUNDED_WORDS + 2];
    uint64_t remainder[NUMZ_ROOT_BOUNDED_WORDS + 2], root_only[NUMZ_ROOT_BOUNDED_WORDS + 2];
    mpz_t n, want, rest;
    mpz_inits(n, want, rest, NULL);
    for (size_t count = 0; count <= NUMZ_ROOT_BOUNDED_WORDS; ++count) {
        for (unsigned trial = 0; trial < 16; ++trial) {
            for (size_t i = 0; i < count; ++i)
                input[i] = trial == 0 ? 0 : trial == 1 ? UINT64_MAX : random_word();
            if (count)
                input[count - 1] = trial == 0 ? 1 :
                    (input[count - 1] | (UINT64_C(1) << 63)) >> ((trial * 17) % 64);
            mpz_import(n, count, -1, sizeof(*input), 0, 0, input);
            for (size_t degree = 0; degree < sizeof(degrees) / sizeof(*degrees); ++degree) {
                mpz_rootrem(want, rest, n, degrees[degree]);
                size_t nr_want = mpz_sgn(want) ? (mpz_sizeinbase(want, 2) + 63) / 64 : 0;
                size_t nm_want = mpz_sgn(rest) ? (mpz_sizeinbase(rest, 2) + 63) / 64 : 0;
                size_t capacity = count ? count : 1;
                root[0] = remainder[0] = root_only[0] = guard;
                root[capacity + 1] = remainder[count + 1] = root_only[capacity + 1] = guard;
                size_t nm = SIZE_MAX, omitted = SIZE_MAX;
                size_t nr = numz_root_words(input, count, degrees[degree], root + 1, remainder + 1, &nm, NULL);
                size_t only = numz_root_words(input, count, degrees[degree], root_only + 1, NULL, &omitted, NULL);
                require(nr == nr_want && only == nr && nm == nm_want && omitted == 0);
                for (size_t i = 0; i < nr; ++i)
                    require(root[i + 1] == mpz_getlimbn(want, (mp_size_t)i) && root_only[i + 1] == root[i + 1]);
                for (size_t i = 0; i < nm; ++i)
                    require(remainder[i + 1] == mpz_getlimbn(rest, (mp_size_t)i));
                require(root[0] == guard && remainder[0] == guard && root_only[0] == guard);
                require(root[capacity + 1] == guard && remainder[count + 1] == guard &&
                        root_only[capacity + 1] == guard);
                for (size_t i = 0; i < count; ++i)
                    require(input[i] == mpz_getlimbn(n, (mp_size_t)i));
            }
        }
    }
    mpz_clears(n, want, rest, NULL);
    state = previous_state;
}

static void check(uint64_t low, uint64_t high, mpz_ptr input, mpz_ptr reference)
{
    uint64_t words[] = {low, high};
    mpz_import(input, 2, -1, sizeof(*words), 0, 0, words);
    mpz_sqrt(reference, input);
    uint64_t want = mpz_get_ui(reference), root = numz_isqrt_pair(low, high);
    require(root == want);
    if (!high)
        require(numz_isqrt_word(low) == want);
    number_t value = num_new();
    require(num_set_words(&value, words, high ? 2 : low ? 1 : 0, false));
    number_t actual = num_isqrt(value);
    require(num_is_valid(actual) && num_sign(actual) >= 0);
    require(num_word_count(&actual) == (want != 0) && num_word(&actual, 0) == want);
    num_destroy(&actual);
    num_destroy(&value);
    /* Independent exact inequalities guard against a reference/import mistake. */
    unsigned __int128 n = ((unsigned __int128)high << 64) | low;
    require((unsigned __int128)root * root <= n);
    require(root == UINT64_MAX || (unsigned __int128)(root + 1) * (root + 1) > n);
}

/* Independent powers and their neighbours cross automatic, recursive product and division boundaries. */
static void check_wide_roots(void)
{
    const size_t lengths[] = {1, 2, 3, 4, 6, 7, 8, 9, 13, 15, 16, 17, 24, 31, 48, 64, 97, 128,
                              193, 313, 385, 386, 511, 512, 513, 769};
    const unsigned long degrees[] = {3, 4, 7, 17, 67, ULONG_MAX};
    const uint64_t guard = UINT64_C(0x5af31d827bc4e609);
    uint64_t previous_state = state;
    uint64_t input[769], root[771], remainder[771], only[771];
    mpz_t n, seed, expected, rest, rounded;
    mpz_inits(n, seed, expected, rest, rounded, NULL);
    for (size_t i = 0; i < sizeof(lengths) / sizeof(*lengths); ++i) {
        for (unsigned trial = 0; trial < 6; ++trial) {
            size_t count = lengths[i];
            for (size_t j = 0; j < count; ++j)
                input[j] = trial == 0 ? UINT64_MAX : trial == 1 ? j == count - 1 : random_word();
            input[count - 1] |= 1;
            mpz_import(n, count, -1, sizeof(*input), 0, 0, input);
            if (trial >= 3) {
                mpz_set_ui(seed, 17);
                mpz_setbit(seed, (count * 64 - 4) / 3);
                mpz_pow_ui(n, seed, 3);
                if (trial == 4)
                    mpz_add_ui(n, n, 1);
                else if (trial == 5)
                    mpz_sub_ui(n, n, 1);
                mpz_export(input, &count, -1, sizeof(*input), 0, 0, n);
            }
            wide_count = count;
            for (size_t d = 0; d < sizeof(degrees) / sizeof(*degrees); ++d) {
                wide_degree = degrees[d];
                mpz_rootrem(expected, rest, n, degrees[d]);
                root[0] = remainder[0] = only[0] = guard;
                root[count + 1] = remainder[count + 1] = only[count + 1] = guard;
                size_t nr_expected = mpz_sgn(expected) ? (mpz_sizeinbase(expected, 2) + 63) / 64 : 0;
                size_t nm_expected = mpz_sgn(rest) ? (mpz_sizeinbase(rest, 2) + 63) / 64 : 0;
                size_t nm = SIZE_MAX, omitted = SIZE_MAX;
                bool inexact = false, witness = false;
                size_t nr = numz_root_words(input, count, degrees[d], root + 1, remainder + 1, &nm, &inexact);
                size_t no = numz_root_words(input, count, degrees[d], only + 1, NULL, &omitted, &witness);
                require(nr == nr_expected && no == nr && nm == nm_expected && omitted == 0);
                require(inexact == (mpz_sgn(rest) != 0) && witness == inexact);
                for (size_t j = 0; j < nr; ++j)
                    require(root[j + 1] == mpz_getlimbn(expected, (mp_size_t)j) && only[j + 1] == root[j + 1]);
                for (size_t j = 0; j < nm; ++j)
                    require(remainder[j + 1] == mpz_getlimbn(rest, (mp_size_t)j));
                require(root[0] == guard && remainder[0] == guard && only[0] == guard);
                require(root[count + 1] == guard && remainder[count + 1] == guard && only[count + 1] == guard);
                for (size_t j = 0; j < count; ++j)
                    require(input[j] == mpz_getlimbn(n, (mp_size_t)j));
                if (degrees[d] <= 100) {
                    const unsigned discarded[] = {2, 16, 63};
                    number_integer_view_t view = {.words = input, .count = count};
                    for (size_t b = 0; b < sizeof(discarded) / sizeof(*discarded); ++b) {
                        unsigned bits = discarded[b];
                        for (unsigned source_tail = 0; source_tail < 2; ++source_tail) {
                            bool upward = mpz_tstbit(expected, bits - 1) &&
                                (mpz_scan1(expected, 0) < bits - 1 || mpz_sgn(rest) || source_tail ||
                                 mpz_tstbit(expected, bits));
                            mpz_fdiv_q_2exp(rounded, expected, bits);
                            if (upward)
                                mpz_add_ui(rounded, rounded, 1);
                            size_t used = num_integer_root_rounded_words(&view, degrees[d], bits, source_tail, only + 1);
                            size_t want = mpz_sgn(rounded) ? (mpz_sizeinbase(rounded, 2) + 63) / 64 : 0;
                            require(used == want && only[0] == guard && only[count + 1] == guard);
                            for (size_t j = 0; j < used; ++j)
                                require(only[j + 1] == mpz_getlimbn(rounded, (mp_size_t)j));
                            for (size_t j = 0; j < count; ++j)
                                require(input[j] == mpz_getlimbn(n, (mp_size_t)j));
                        }
                    }
                }
            }
        }
    }
    mpz_clears(n, seed, expected, rest, rounded, NULL);
    state = previous_state;
    wide_count = wide_degree = 0;
}

/* Exact integer-powered halfways exercise the final correction, independently of approximate-root references. */
static void check_general_root_midpoints(void)
{
    static const unsigned lengths[] = {128, 256, 513}, discarded[] = {2, 16, 63};
    static const unsigned long degrees[] = {4, 5, 7, 16, 31, 100};
    const uint64_t guard = UINT64_C(0x7c916fa3208b5ed4);
    mpz_t base, midpoint, power, input_value, expected;
    mpz_inits(base, midpoint, power, input_value, expected, (mpz_ptr)0);
    for (size_t k = 0; k < sizeof(lengths) / sizeof(*lengths); ++k) {
        for (size_t d = 0; d < sizeof(degrees) / sizeof(*degrees); ++d) {
            wide_degree = degrees[d];
            for (size_t b = 0; b < sizeof(discarded) / sizeof(*discarded); ++b) {
                unsigned bits = discarded[b];
                for (unsigned parity = 0; parity < 2; ++parity) {
                    mpz_set_ui(base, 16 + parity);
                    mpz_setbit(base, lengths[k] - 1);
                    mpz_mul_2exp(midpoint, base, bits);
                    mpz_setbit(midpoint, bits - 1);
                    mpz_pow_ui(power, midpoint, degrees[d]);
                    for (int offset = -1; offset <= 1; ++offset) {
                        mpz_set(input_value, power);
                        if (offset < 0)
                            mpz_sub_ui(input_value, input_value, 1);
                        else if (offset > 0)
                            mpz_add_ui(input_value, input_value, 1);
                        size_t count = (mpz_sizeinbase(input_value, 2) + 63) / 64;
                        uint64_t *input = calloc(count + 2, sizeof(*input));
                        uint64_t *output = calloc(count + 2, sizeof(*output));
                        require(input && output);
                        size_t exported;
                        mpz_export(input + 1, &exported, -1, sizeof(*input), 0, 0, input_value);
                        require(exported == count);
                        wide_count = count;
                        input[0] = input[count + 1] = output[0] = output[count + 1] = guard;
                        number_integer_view_t view = {.words = input + 1, .count = count};
                        for (unsigned tail = 0; tail < 2; ++tail) {
                            mpz_set(expected, base);
                            if (offset > 0 || (!offset && (parity || tail)))
                                mpz_add_ui(expected, expected, 1);
                            size_t used = num_integer_root_rounded_words(&view, degrees[d], bits, tail, output + 1);
                            require(used == (mpz_sizeinbase(expected, 2) + 63) / 64);
                            require(output[0] == guard && output[count + 1] == guard);
                            for (size_t j = 0; j < used; ++j)
                                require(output[j + 1] == mpz_getlimbn(expected, (mp_size_t)j));
                            for (size_t j = 0; j < count; ++j)
                                require(input[j + 1] == mpz_getlimbn(input_value, (mp_size_t)j));
                            require(input[0] == guard && input[count + 1] == guard);
                        }
                        free(output);
                        free(input);
                    }
                }
            }
        }
    }
    mpz_clears(base, midpoint, power, input_value, expected, (mpz_ptr)0);
    wide_count = wide_degree = 0;
}

static void check_quad(uint64_t *words, mpz_ptr input, mpz_ptr reference)
{
    uint64_t root[2], remainder[3];
    mpz_import(input, 4, -1, sizeof(*words), 0, 0, words);
    mpz_t want_remainder;
    mpz_init(want_remainder);
    mpz_sqrtrem(reference, want_remainder, input);
    unsigned __int128 estimate = num_integer_sqrt_quad_estimate(words);
    unsigned __int128 floor_root = (unsigned __int128)mpz_getlimbn(reference, 1) << 64 |
                                    mpz_getlimbn(reference, 0);
    require(estimate >= floor_root && estimate - floor_root <= 1);
    unsigned __int128 coarse = num_integer_sqrt_quad_coarse(words);
    require(num_integer_sqrt_quad_prefix(words[1], words[2], words[3]) == coarse);
    bool coarse_ok = coarse < floor_root ? floor_root - coarse <= 1 : coarse - floor_root <= 16;
    if (!coarse_ok)
        fprintf(stderr, "Coarse root mode=%d input=%016llx %016llx %016llx %016llx "
                        "seed=%016llx %016llx root=%016llx %016llx\n", fegetround(),
                (unsigned long long)words[3], (unsigned long long)words[2],
                (unsigned long long)words[1], (unsigned long long)words[0],
                (unsigned long long)(coarse >> 64), (unsigned long long)coarse,
                (unsigned long long)(floor_root >> 64), (unsigned long long)floor_root);
    require(coarse_ok);
    numz_isqrt_quad(words, root, remainder);
    for (size_t i = 0; i < 2; ++i)
        require(root[i] == mpz_getlimbn(reference, (mp_size_t)i));
    for (size_t i = 0; i < 3; ++i)
        require(remainder[i] == mpz_getlimbn(want_remainder, (mp_size_t)i));
    uint64_t alias[] = {words[0], words[1], words[2], words[3]};
    numz_isqrt_quad(alias, alias, NULL);
    require(alias[0] == root[0] && alias[1] == root[1]);
    number_t value = num_new();
    require(num_set_words(&value, words, 4, false));
    number_t actual = num_isqrt(value);
    require(num_is_valid(actual) && num_sign(actual) > 0 && num_word_count(&actual) == 2);
    require(num_word(&actual, 0) == root[0] && num_word(&actual, 1) == root[1]);
    num_destroy(&actual);
    num_destroy(&value);
    mpz_clear(want_remainder);
}

static void check_oct(uint64_t *words, mpz_ptr input, mpz_ptr reference)
{
    uint64_t root[4], remainder[5];
    mpz_import(input, 8, -1, sizeof(*words), 0, 0, words);
    mpz_t want_remainder;
    mpz_init(want_remainder);
    mpz_sqrtrem(reference, want_remainder, input);
    numz_isqrt_oct(words, root, remainder);
    for (size_t i = 0; i < 4; ++i)
        require(root[i] == mpz_getlimbn(reference, (mp_size_t)i));
    for (size_t i = 0; i < 5; ++i)
        require(remainder[i] == mpz_getlimbn(want_remainder, (mp_size_t)i));
    uint64_t alias[8];
    for (size_t i = 0; i < 8; ++i)
        alias[i] = words[i];
    numz_isqrt_oct(alias, alias, NULL);
    for (size_t i = 0; i < 4; ++i)
        require(alias[i] == root[i]);
    number_t value = num_new();
    require(num_set_words(&value, words, 8, false));
    number_t actual = num_isqrt(value);
    require(num_is_valid(actual) && num_sign(actual) > 0 && num_word_count(&actual) == 4);
    for (size_t i = 0; i < 4; ++i)
        require(num_word(&actual, i) == root[i]);
    num_destroy(&actual);
    num_destroy(&value);
    mpz_clear(want_remainder);
}

static void check_recursive(size_t count, unsigned pattern, mpz_ptr input, mpz_ptr reference)
{
    uint64_t words[256], root[129], remainder[130];
    for (size_t i = 0; i < count; ++i)
        words[i] = pattern == 1 ? UINT64_MAX : random_word();
    words[count - 1] |= UINT64_C(1) << 62;
    if (pattern >= 2) {
        words[count / 2 - 1] |= UINT64_C(1) << 63;
        mpz_import(input, count / 2, -1, sizeof(*words), 0, 0, words);
        mpz_mul(input, input, input);
        if (pattern == 3)
            mpz_sub_ui(input, input, 1);
        else if (pattern == 4)
            mpz_add_ui(input, input, 1);
        size_t exported;
        mpz_export(words, &exported, -1, sizeof(*words), 0, 0, input);
        require(exported == count);
    }
    mpz_import(input, count, -1, sizeof(*words), 0, 0, words);
    mpz_t want_remainder;
    mpz_init(want_remainder);
    mpz_sqrtrem(reference, want_remainder, input);
    size_t work_count = numz_root_workspace_words(count);
    require(work_count != SIZE_MAX);
    uint64_t *guard = malloc((work_count + 2) * sizeof(*guard));
    require(guard != NULL);
    guard[0] = guard[work_count + 1] = UINT64_C(0xc4729113b5e60adf);
    root[count / 2] = remainder[count / 2 + 1] = guard[0];
    numz_isqrt_recursive(words, count, root, remainder, guard + 1);
    require(guard[0] == UINT64_C(0xc4729113b5e60adf) && guard[work_count + 1] == guard[0]);
    require(root[count / 2] == guard[0] && remainder[count / 2 + 1] == guard[0]);
    for (size_t i = 0; i < count / 2; ++i)
        require(root[i] == mpz_getlimbn(reference, (mp_size_t)i));
    for (size_t i = 0; i <= count / 2; ++i)
        require(remainder[i] == mpz_getlimbn(want_remainder, (mp_size_t)i));
    number_t value = num_new();
    require(num_set_words(&value, words, count, false));
    number_t actual = num_isqrt(value);
    require(num_is_valid(actual) && num_word_count(&actual) == count / 2);
    for (size_t i = 0; i < count / 2; ++i)
        require(num_word(&actual, i) == root[i]);
    num_destroy(&actual);
    num_destroy(&value);
    free(guard);
    mpz_clear(want_remainder);
}

static void check_public_width(size_t count, unsigned top_shift, mpz_ptr input, mpz_ptr reference)
{
    uint64_t words[512];
    for (size_t i = 0; i < count; ++i)
        words[i] = random_word();
    words[count - 1] = (words[count - 1] | (UINT64_C(1) << 63)) >> top_shift;
    mpz_import(input, count, -1, sizeof(*words), 0, 0, words);
    mpz_sqrt(reference, input);
    number_t value = num_new();
    require(num_set_words(&value, words, count, false));
    number_t result = num_isqrt(value);
    size_t expected_count = (mpz_sizeinbase(reference, 2) + 63) / 64;
    require(num_is_valid(result) && num_word_count(&result) == expected_count);
    for (size_t i = 0; i < expected_count; ++i)
        require(num_word(&result, i) == mpz_getlimbn(reference, (mp_size_t)i));
    for (size_t i = 0; i < count; ++i)
        require(num_word(&value, i) == words[i]);
    num_destroy(&result);
    num_destroy(&value);
}

/* A native extended seed must not depend on, or leave behind, the caller's x87 precision setting. */
static void check_precision_control(mpz_ptr input, mpz_ptr reference)
{
#if defined(__x86_64__)
    unsigned short saved;
    __asm__ volatile("fnstcw %0" : "=m"(saved));
    const unsigned short precisions[] = {0, 0x200, 0x300};
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        unsigned short changed = (saved & ~0x300u) | precisions[p];
        __asm__ volatile("fldcw %0" : : "m"(changed));
        for (unsigned sample = 0; sample < 128; ++sample) {
            check(random_word(), random_word(), input, reference);
            unsigned short actual;
            __asm__ volatile("fnstcw %0" : "=m"(actual));
            require(actual == changed);
        }
    }
    __asm__ volatile("fldcw %0" : : "m"(saved));
#else
    (void)input;
    (void)reference;
#endif
}

/* A full-word output grid retains the same exact quarter-unit midpoint, including carry growth. */
static void check_unshifted_square_roots(void)
{
    uint64_t previous_state = state;
    static const size_t counts[] = {2, 4, 6, 8, 10, 12, 16, 18, 20, 24, 26, 30, 32, 34, 48, 64, 128, 256};
    const uint64_t guard = UINT64_C(0xa825e3df749bb32f);
    mpz_t input, expected, remainder, seed;
    mpz_inits(input, expected, remainder, seed, NULL);
    for (size_t shape = 0; shape < sizeof counts / sizeof *counts; ++shape) {
        size_t count = counts[shape], n = count / 2;
        wide_count = count;
        for (unsigned trial = 0; trial < 192; ++trial) {
            uint64_t words[256], original[256], root[130];
            for (size_t i = 0; i < count; ++i) words[i] = random_word();
            if (trial % 4 == 0) {
                words[count - 1] |= UINT64_C(1) << 62;
                mpz_import(input, count, -1, sizeof(*words), 0, 0, words);
            } else {
                if (trial < 4)
                    for (size_t i = 0; i < n; ++i) words[i] = UINT64_MAX;
                words[n - 1] |= UINT64_C(1) << 63;
                mpz_import(seed, n, -1, sizeof(*words), 0, 0, words);
                mpz_mul(input, seed, seed);
                mpz_add(input, input, seed);
                if (trial % 4 == 1) mpz_sub_ui(input, input, 1);
                if (trial % 4 == 3) mpz_add_ui(input, input, 1);
                size_t written = 0;
                mpz_export(words, &written, -1, sizeof(*words), 0, 0, input);
                require(written == count);
            }
            memcpy(original, words, count * sizeof(*words));
            for (size_t i = 0; i < n + 2; ++i) root[i] = guard;
            mpz_sqrtrem(expected, remainder, input);
            if (mpz_cmp(remainder, expected) > 0) mpz_add_ui(expected, expected, 1);
            size_t used = num_integer_sqrt_rounded_words(words, count, 0, false, root);
            require(used == mpz_size(expected));
            for (size_t i = 0; i < used; ++i) require(root[i] == mpz_getlimbn(expected, (mp_size_t)i));
            require(root[n + 1] == guard && !memcmp(words, original, count * sizeof(*words)));
            errno = 0;
            root[0] = guard;
            require(num_integer_sqrt_rounded_words(words, count, 0, true, root) == SIZE_MAX && errno == EINVAL);
            require(root[0] == guard);
        }
    }
    mpz_clears(input, expected, remainder, seed, NULL);
    state = previous_state;
}

/* Verify exact output independently of the floating-point rounding mode used by a seed. */
int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "rounded_sqrt")) {
        check_rounded_square_roots();
        int saved_mode = fegetround();
        const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
        for (size_t mode = 0; mode < sizeof modes / sizeof *modes; ++mode) {
            require(fesetround(modes[mode]) == 0);
            check_unshifted_square_roots();
        }
        require(fesetround(saved_mode) == 0);
        printf("PASS isolated rounded square roots: %zu assertions\n", assertions);
        return 0;
    }
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    const uint64_t roots[] = {
        0, 1, 2, 3, 15, 16, 255, 256, 65535, 65536, UINT64_C(1) << 31,
        UINT32_MAX, UINT64_C(1) << 32, (UINT64_C(1) << 63) - 1, UINT64_C(1) << 63, UINT64_MAX
    };
    int original = fegetround();
    mpz_t input, reference;
    mpz_inits(input, reference, NULL);
    for (size_t count = 2; count <= NUMZ_ROOT_WORKSPACE_LIMIT; count += 2)
        require(numz_root_workspace_words(count) == numz_root_workspace_general_words(count));
    check_odd_roots();
    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(fesetround(modes[mode]) == 0);
        check_precision_control(input, reference);
        check_bounded_roots();
        check_wide_roots();
        check_general_root_midpoints();
        check_normalised_enclosures();
        check_rounded_square_roots();
        check_unshifted_square_roots();
        uint64_t coarse_boundary[] = {UINT64_C(0x3b046134cae77ead), UINT64_C(0xcd7d57698358bb10),
                                      UINT64_C(0xe8c665e90ddece66), UINT64_C(0x418751ae254e2a7a)};
        check_quad(coarse_boundary, input, reference);
        for (uint64_t offset = 0; offset < 16; ++offset) {
            uint64_t lower_boundary[] = {offset, UINT64_MAX, UINT64_MAX,
                                         (UINT64_C(1) << 62) + offset};
            check_quad(lower_boundary, input, reference);
            uint64_t upper_boundary[] = {offset, UINT64_MAX, UINT64_MAX,
                                         UINT64_MAX - offset};
            check_quad(upper_boundary, input, reference);
        }
        for (uint64_t n = 0; n <= UINT16_MAX; ++n)
            check(n, 0, input, reference);
        for (size_t i = 0; i < sizeof(roots) / sizeof(*roots); ++i) {
            unsigned __int128 square = (unsigned __int128)roots[i] * roots[i];
            for (unsigned j = 0; j < 3; ++j) {
                if (!square && j == 0)
                    continue;
                unsigned __int128 n = j == 0 ? square - 1 : j == 1 ? square : square + 1;
                check((uint64_t)n, (uint64_t)(n >> 64), input, reference);
            }
        }
        for (size_t i = 0; i < 20000; ++i) {
            uint64_t low = random_word(), high = random_word();
            check(low, high, input, reference);
            check(low, 0, input, reference);
            check(low, UINT64_MAX, input, reference);
            high = (i & 1) ? UINT64_MAX - i / 2 : i / 2 + 1;
            check(low, high, input, reference);
            uint64_t quad[] = {random_word(), random_word(), random_word(), random_word() | (UINT64_C(1) << 62)};
            check_quad(quad, input, reference);
            uint64_t oct[8];
            for (size_t j = 0; j < 8; ++j)
                oct[j] = random_word();
            oct[7] |= UINT64_C(1) << 62;
            check_oct(oct, input, reference);
        }
        for (size_t i = 0; i < 16; ++i) {
            uint64_t s = UINT64_MAX - i;
            unsigned __int128 high = (unsigned __int128)s * s + (unsigned __int128)2 * s;
            uint64_t quad[] = {i & 1 ? UINT64_MAX : 0, i & 2 ? UINT64_MAX : i, (uint64_t)high, (uint64_t)(high >> 64)};
            check_quad(quad, input, reference);
        }
        uint64_t maximum[] = {UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX,
                              UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX};
        check_oct(maximum, input, reference);
        const size_t recursive_counts[] = {2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 30, 32, 34,
                                          46, 48, 50, 62, 64, 104, 128, 130, 210, 254, 256};
        for (size_t i = 0; i < sizeof(recursive_counts) / sizeof(*recursive_counts); ++i)
            for (size_t j = 0; j < 128; ++j)
                check_recursive(recursive_counts[i], (unsigned)(j % 5), input, reference);
        require(numz_root_workspace_words(0) == SIZE_MAX);
        require(numz_root_workspace_words(1) == SIZE_MAX);
        require(numz_root_workspace_words(3) == SIZE_MAX);
        require(numz_root_workspace_words(SIZE_MAX) == SIZE_MAX);
        require(numz_root_workspace_words((SIZE_MAX >> 1) + 1) == SIZE_MAX);
        const unsigned top_shifts[] = {0, 1, 2, 31, 62, 63};
        for (size_t width = 1; width <= 65; ++width)
            for (size_t j = 0; j < sizeof(top_shifts) / sizeof(*top_shifts); ++j)
                check_public_width(width, top_shifts[j], input, reference);
        const size_t large_widths[] = {127, 128, 129, 255, 256, 257, 511, 512};
        for (size_t i = 0; i < sizeof(large_widths) / sizeof(*large_widths); ++i)
            for (size_t j = 0; j < sizeof(top_shifts) / sizeof(*top_shifts); ++j)
                check_public_width(large_widths[i], top_shifts[j], input, reference);
        require(fegetround() == modes[mode]);
    }
    require(fesetround(original) == 0);
    mpz_clears(input, reference, NULL);
    printf("PASS exact integer roots: %zu assertions; all four rounding directions\n", assertions);
    return 0;
}
