/**
 * @file test_numz_words.c
 * @brief Direct differential and boundary tests shared by the C and assembly word backends.
 *
 * Checks the private kernels independently of the signed-value fast paths: lengths
 * zero through seventeen and group boundaries up to 4097 words, exact input/output
 * aliasing, carry/borrow outputs, sentinels and zero-length NULL-pointer calls.
 * Short-operand kernels also exercise propagation, unchanged-tail copying and
 * normalisation independently of the signed object wrappers.
 * Unit updates exhaust every carry/borrow prefix and exact alias through129 words.
 * Copy fixtures vary both buffer offsets, preserve sentinels and compare against
 * GMP copying independently of the value wrappers. No private number layout is exposed.
 * Halved arithmetic checks the full addition carry, wrapped subtraction borrow,
 * discarded parity and every exact alias against independent arbitrary-width values.
 * Butterfly fixtures check both results, both status bits and permitted exact aliases.
 * Doubled subtraction independently checks its two-bit outgoing correction and in-place aliases.
 */
#include <gmp.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MARS_NUMZ_WORDS_INTERNAL_ACCESS
#include "numz_words.h"
#define MARS_NUMZ_DIVIDE_INTERNAL_ACCESS
#include "numz_divide.h"
#define MARS_NUMZ_BITS_INTERNAL_ACCESS
#include "numz_bits.h"

static size_t checks;
static uint64_t state = 0x87a1c3327b96e41;

static void require(bool ok, const char *message)
{
    ++checks;
    if (!ok) {
        fprintf(stderr, "Word-kernel failure after %zu checks: %s\n", checks, message);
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

/* The high correction can be two: shifting and subtraction have independent outgoing bits. */
static void check_doubled_subtraction(size_t count)
{
    const uint64_t marker = UINT64_C(0xb496d17308c52aef);
    uint64_t *left = malloc((count + 2) * sizeof(*left)), *right = malloc((count + 2) * sizeof(*right));
    uint64_t *saved = malloc((count + 2) * sizeof(*saved));
    require(left && right && saved, "allocate doubled-subtraction fixtures");
    mpz_t a, b, expected, high;
    mpz_inits(a, b, expected, high, NULL);
    for (unsigned pattern = 0; pattern < 6; ++pattern) {
        for (unsigned fixture = 0; fixture < 4; ++fixture) {
            bool same = fixture & 1, reverse = fixture >> 1;
            left[0] = right[0] = left[count + 1] = right[count + 1] = marker;
            for (size_t i = 0; i < count; ++i) {
                left[i + 1] = pattern < 2 ? 0 : pattern < 4 ? UINT64_MAX :
                    UINT64_C(0x36f218d7ab904ce5) * (i + 1);
                right[i + 1] = pattern == 0 || pattern == 2 ? 0 : pattern < 4 ? UINT64_MAX :
                    UINT64_C(0x9c670428d3af15be) * (i + 3);
                if (pattern == 5 && i + 1 < count)
                    left[i + 1] = right[i + 1] = 0;
            }
            memcpy(saved, right, (count + 2) * sizeof(*saved));
            const uint64_t *rhs = same ? left + 1 : right + 1;
            mpz_import(a, count, -1, sizeof(*left), 0, 0, left + 1);
            mpz_import(b, count, -1, sizeof(*right), 0, 0, rhs);
            mpz_mul_2exp(reverse ? a : b, reverse ? a : b, 1);
            mpz_sub(expected, a, b);
            mpz_fdiv_q_2exp(high, expected, 64 * count);
            int64_t correction = mpz_get_si(high) * (reverse ? 1 : -1);
            mpz_fdiv_r_2exp(expected, expected, 64 * count);
            int64_t actual = reverse ? numz_words_twice_sub(count ? left + 1 : NULL, count ? rhs : NULL, count) :
                (int64_t)numz_words_sub_twice(count ? left + 1 : NULL, count ? rhs : NULL, count);
            require(actual == correction, "doubled subtraction returns shift carry plus full borrow");
            for (size_t i = 0; i < count; ++i)
                require(left[i + 1] == mpz_getlimbn(expected, (mp_size_t)i), "doubled subtraction preserves every word");
            require(left[0] == marker && left[count + 1] == marker, "doubled subtraction preserves output boundaries");
            require(!memcmp(right, saved, (count + 2) * sizeof(*right)), "doubled subtraction preserves borrowed source");
        }
    }
    mpz_clears(a, b, expected, high, NULL);
    free(left);
    free(right);
    free(saved);
}

/* Append deterministic operands without changing the established random differential stream. */
static void check_halved_arithmetic(size_t count)
{
    const uint64_t marker = UINT64_C(0xd46732510ab9ce8f);
    uint64_t *a = malloc((count + 2) * sizeof(*a)), *b = malloc((count + 2) * sizeof(*b));
    uint64_t *output = malloc((count + 2) * sizeof(*output));
    uint64_t *saved_a = malloc((count + 2) * sizeof(*saved_a));
    uint64_t *saved_b = malloc((count + 2) * sizeof(*saved_b));
    require(a && b && output && saved_a && saved_b, "allocate halved-arithmetic fixtures");
    mpz_t left, right, expected;
    mpz_inits(left, right, expected, NULL);
    for (unsigned pattern = 0; pattern < 6; ++pattern) {
        for (unsigned alias = 0; alias < 5; ++alias) {
            for (unsigned subtract = 0; subtract < 2; ++subtract) {
                for (size_t i = 0; i < count + 2; ++i)
                    a[i] = b[i] = output[i] = marker;
                for (size_t i = 0; i < count; ++i) {
                    a[i + 1] = pattern == 0 || pattern == 3 ? 0 : pattern <= 2 ? UINT64_MAX :
                        pattern == 4 ? (i & 1 ? UINT64_MAX : 0) :
                        UINT64_C(0x8167d5ea420bc93f) * (i + 1);
                    b[i + 1] = pattern == 0 || pattern == 2 ? 0 : pattern <= 3 ? UINT64_MAX :
                        pattern == 4 ? (i & 1 ? 0 : UINT64_MAX) :
                        UINT64_C(0xa56d0921edcf374b) * (i + 7);
                }
                memcpy(saved_a, a, (count + 2) * sizeof(*a));
                memcpy(saved_b, b, (count + 2) * sizeof(*b));
                const uint64_t *second = alias >= 3 ? a + 1 : b + 1;
                uint64_t *destination = alias == 1 || alias == 3 ? a + 1 : alias == 2 ? b + 1 : output + 1;
                mpz_import(left, count, -1, sizeof(*a), 0, 0, a + 1);
                mpz_import(right, count, -1, sizeof(*b), 0, 0, second);
                if (subtract)
                    mpz_sub(expected, left, right);
                else
                    mpz_add(expected, left, right);
                uint64_t borrow = mpz_sgn(expected) < 0;
                if (subtract)
                    mpz_fdiv_r_2exp(expected, expected, 64 * count);
                uint64_t parity = mpz_tstbit(expected, 0);
                mpz_fdiv_q_2exp(expected, expected, 1);
                uint64_t actual = subtract ? numz_words_sub_halve(count ? destination : NULL,
                    count ? a + 1 : NULL, count ? second : NULL, count) :
                    numz_words_add_halve(count ? destination : NULL, count ? a + 1 : NULL,
                                          count ? second : NULL, count);
                require(actual == (parity | (borrow << 1)), "halved arithmetic returns exact parity and borrow");
                for (size_t i = 0; i < count; ++i)
                    require(destination[i] == mpz_getlimbn(expected, (mp_size_t)i),
                            "halved arithmetic preserves every quotient digit and full addition carry");
                require(destination[-1] == marker && destination[count] == marker,
                        "halved arithmetic preserves destination sentinels");
                if (destination != a + 1)
                    require(!memcmp(a, saved_a, (count + 2) * sizeof(*a)), "halved arithmetic preserves left source");
                if (destination != b + 1)
                    require(!memcmp(b, saved_b, (count + 2) * sizeof(*b)), "halved arithmetic preserves right source");
            }
        }
    }
    mpz_clears(left, right, expected, NULL);
    free(a);
    free(b);
    free(output);
    free(saved_a);
    free(saved_b);
}

/* Check simultaneous sums and differences before either exact alias can conceal an overwritten input. */
static void check_butterfly(size_t count)
{
    const uint64_t marker = UINT64_C(0x86d49327efba105c);
    uint64_t *left = malloc((count + 2) * sizeof(*left)), *right = malloc((count + 2) * sizeof(*right));
    uint64_t *difference = malloc((count + 2) * sizeof(*difference));
    uint64_t *saved = malloc((count + 2) * sizeof(*saved));
    require(left && right && difference && saved, "allocate butterfly fixtures");
    mpz_t a, b, sum, delta;
    mpz_inits(a, b, sum, delta, NULL);
    for (unsigned pattern = 0; pattern < 6; ++pattern) {
        for (unsigned alias = 0; alias < 3; ++alias) {
            for (size_t i = 0; i < count + 2; ++i)
                left[i] = right[i] = difference[i] = marker;
            for (size_t i = 0; i < count; ++i) {
                left[i + 1] = pattern == 0 || pattern == 2 ? 0 : pattern <= 3 ? UINT64_MAX :
                    UINT64_C(0x894bd5c720fa163e) * (i + 3);
                right[i + 1] = pattern == 0 || pattern == 3 ? 0 : pattern <= 2 ? UINT64_MAX :
                    UINT64_C(0xd19c2587a346be02) * (i + 9);
                if (pattern == 5 && i + 1 < count)
                    left[i + 1] = right[i + 1] = 0;
            }
            memcpy(saved, right, (count + 2) * sizeof(*saved));
            const uint64_t *rhs = alias == 2 ? left + 1 : right + 1;
            uint64_t *out = alias == 1 ? right + 1 : difference + 1;
            mpz_import(a, count, -1, sizeof(*left), 0, 0, left + 1);
            mpz_import(b, count, -1, sizeof(*right), 0, 0, rhs);
            mpz_add(sum, a, b);
            mpz_sub(delta, a, b);
            uint64_t flags = mpz_tstbit(sum, 64 * count) | ((uint64_t)(mpz_sgn(delta) < 0) << 1);
            mpz_fdiv_r_2exp(sum, sum, 64 * count);
            mpz_fdiv_r_2exp(delta, delta, 64 * count);
            uint64_t actual = numz_words_butterfly(count ? left + 1 : NULL, count ? rhs : NULL,
                                                   count ? out : NULL, count);
            require(actual == flags, "butterfly returns independent full carry and borrow");
            for (size_t i = 0; i < count; ++i) {
                require(left[i + 1] == mpz_getlimbn(sum, (mp_size_t)i), "butterfly preserves every sum digit");
                require(out[i] == mpz_getlimbn(delta, (mp_size_t)i), "butterfly preserves every difference digit");
            }
            require(left[0] == marker && left[count + 1] == marker && out[-1] == marker && out[count] == marker,
                    "butterfly preserves both destination boundaries");
            if (alias != 1)
                require(!memcmp(right, saved, (count + 2) * sizeof(*right)), "butterfly preserves borrowed right span");
        }
    }
    mpz_clears(a, b, sum, delta, NULL);
    free(left);
    free(right);
    free(difference);
    free(saved);
}

/* Exact destination aliases exercise the specialised borrow kernel independently of owner dispatch. */
static void check_inplace_subtraction(void)
{
    const uint64_t marker = UINT64_C(0x19d5ac7e084b623f);
    uint64_t left[133], right[133], saved_left[133], saved_right[133];
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    for (size_t count = 0; count <= 129; ++count) {
        for (size_t offset = 0; offset < 2; ++offset) {
            size_t start = offset + 1;
            for (unsigned pattern = 0; pattern < 4; ++pattern) {
                for (unsigned same = 0; same < 2; ++same) {
                    for (size_t i = 0; i < 133; ++i)
                        left[i] = right[i] = marker;
                    for (size_t i = 0; i < count; ++i) {
                        left[start + i] = pattern == 0 ? 0 : pattern == 1 ? UINT64_MAX :
                            pattern == 2 ? UINT64_C(0x41a8c29e6d0537bf) * (i + 1) : 0;
                        right[start + i] = pattern == 0 ? UINT64_MAX : pattern == 1 ? 0 :
                            pattern == 2 ? UINT64_C(0xa6b294e13f78c05d) * (i + 3) : i == 0;
                    }
                    memcpy(saved_left, left, sizeof(left));
                    memcpy(saved_right, right, sizeof(right));
                    mpz_import(a, count, -1, sizeof(*left), 0, 0, left + start);
                    mpz_import(b, count, -1, sizeof(*right), 0, 0, (same ? left : right) + start);
                    bool borrow = mpz_cmp(a, b) < 0;
                    mpz_sub(expected, a, b);
                    mpz_fdiv_r_2exp(expected, expected, 64 * count);
                    uint64_t actual = numz_words_sub_inplace(count ? left + start : NULL,
                        count ? (same ? left : right) + start : NULL, count);
                    require(actual == (uint64_t)borrow, "in-place subtraction returns the complete borrow");
                    for (size_t i = 0; i < count; ++i)
                        require(left[start + i] == mpz_getlimbn(expected, (mp_size_t)i),
                                "in-place subtraction preserves every wrapped difference word");
                    require(!memcmp(left, saved_left, start * sizeof(*left)) &&
                            !memcmp(left + start + count, saved_left + start + count,
                                    (133 - start - count) * sizeof(*left)),
                            "in-place subtraction changes no word outside its destination span");
                    require(!memcmp(right, saved_right, sizeof(right)),
                            "in-place subtraction leaves the independent subtrahend unchanged");
                }
            }
        }
    }
    mpz_clears(a, b, expected, NULL);
}

/* Exhaust low propagation prefixes without consuming the established random differential stream. */
static void check_unit_updates(void)
{
    const uint64_t sentinel = UINT64_C(0xa296508c7d3be14f);
    uint64_t input[132], saved[132], output[132];
    mpz_t source, expected;
    mpz_inits(source, expected, NULL);
    for (size_t count = 1; count <= 129; ++count) {
        for (size_t prefix = 0; prefix <= count; ++prefix) {
            for (unsigned subtract = 0; subtract < 2; ++subtract) {
                for (unsigned alias = 0; alias < 2; ++alias) {
                    for (size_t i = 0; i < count + 3; ++i)
                        input[i] = output[i] = sentinel;
                    for (size_t i = 0; i < count; ++i)
                        input[i + 1] = i < prefix ? (subtract ? 0 : UINT64_MAX) :
                            (UINT64_C(0x15f6b0a82ec3497d) ^ (uint64_t)i * UINT64_C(0x982bca601d735ef4));
                    if (!input[count])
                        input[count] = 1;
                    memcpy(saved, input, (count + 3) * sizeof(*input));
                    mpz_import(source, count, -1, sizeof(*input), 0, 0, input + 1);
                    if (subtract)
                        mpz_sub_ui(expected, source, 1);
                    else
                        mpz_add_ui(expected, source, 1);
                    uint64_t *result = (alias ? input : output) + 1;
                    size_t used = subtract ? numz_words_decrement(result, input + 1, count) :
                                             numz_words_increment(result, input + 1, count);
                    require(used == mpz_size(expected), "unit update normalised length agrees with reference");
                    for (size_t i = 0; i < used; ++i)
                        require(result[i] == mpz_getlimbn(expected, i), "unit update preserves every exact result word");
                    require(result[-1] == sentinel && result[count + 1] == sentinel,
                            "unit update preserves both destination sentinels");
                    if (used <= count)
                        require(result[count] == sentinel, "unit update writes no unnecessary carry word");
                    if (!alias)
                        require(memcmp(input, saved, (count + 3) * sizeof(*input)) == 0,
                                "unit update leaves the complete borrowed source unchanged");
                }
            }
        }
    }
    mpz_clears(source, expected, NULL);
}

static void check_case(size_t count, size_t pattern)
{
    uint64_t *a = malloc((count + 2) * sizeof(*a));
    uint64_t *b = malloc((count + 2) * sizeof(*b));
    uint64_t *out = malloc((count + 2) * sizeof(*out));
    uint64_t *saved_a = malloc((count + 2) * sizeof(*saved_a));
    uint64_t *saved_b = malloc((count + 2) * sizeof(*saved_b));
    require(a && b && out && saved_a && saved_b, "allocate word fixture");
    uint64_t sentinel = 0x57c923d0be61a438;
    for (size_t i = 0; i < count; ++i) {
        a[i + 1] = pattern == 0 ? 0 : pattern <= 2 ? (uint64_t)-1 : random_word();
        b[i + 1] = pattern == 0 ? 0 : pattern == 1 ? (uint64_t)-1 : random_word();
        if (pattern == 2)
            b[i + 1] = i ? 0 : 1;
        if (pattern == 3) {
            a[i + 1] = i + 1 == count ? 1 : 0;
            b[i + 1] = i + 1 == count ? 0 : (uint64_t)-1;
        }
    }
    a[0] = a[count + 1] = sentinel;
    b[0] = b[count + 1] = sentinel;
    memcpy(saved_a, a, (count + 2) * sizeof(*a));
    memcpy(saved_b, b, (count + 2) * sizeof(*b));
    mpz_t left, right, want, low, high;
    mpz_inits(left, right, want, low, high, NULL);
    mpz_import(left, count, -1, sizeof(*a), 0, 0, a + 1);
    mpz_import(right, count, -1, sizeof(*b), 0, 0, b + 1);
    uint64_t (*operations[])(uint64_t *, const uint64_t *, const uint64_t *, size_t) = {
        numz_words_add, numz_words_sub
    };
    for (size_t operation = 0; operation < 2; ++operation) {
        for (size_t alias = 0; alias < 5; ++alias) {
            mpz_srcptr reference_right = alias >= 3 ? left : right;
            if (operation)
                mpz_sub(want, left, reference_right);
            else
                mpz_add(want, left, reference_right);
            mpz_fdiv_r_2exp(low, want, count * 64);
            mpz_fdiv_q_2exp(high, want, count * 64);
            uint64_t flag = operation ? mpz_cmp_d(want, 0.0) < 0 : mpz_get_ui(high);
            memcpy(a, saved_a, (count + 2) * sizeof(*a));
            memcpy(b, saved_b, (count + 2) * sizeof(*b));
            out[0] = out[count + 1] = sentinel;
            uint64_t *result = alias == 1 || alias == 4 ? a : alias == 2 ? b : out;
            const uint64_t *right_input = alias >= 3 ? a + 1 : b + 1;
            require(operations[operation](result + 1, a + 1, right_input, count) == flag,
                    "carry or borrow agrees with GMP");
            for (size_t i = 0; i < count; ++i)
                require(result[i + 1] == mpz_getlimbn(low, (mp_size_t)i), "output word agrees with GMP");
            require(result[0] == sentinel && result[count + 1] == sentinel, "output boundaries preserved");
            if (result != a)
                require(memcmp(a, saved_a, (count + 2) * sizeof(*a)) == 0, "left operand unchanged");
            if (result != b)
                require(memcmp(b, saved_b, (count + 2) * sizeof(*b)) == 0, "right operand unchanged");
        }
    }
    mpz_mul_2exp(want, left, 1);
    mpz_fdiv_r_2exp(low, want, count * 64);
    mpz_fdiv_q_2exp(high, want, count * 64);
    for (size_t alias = 0; alias < 2; ++alias) {
        memcpy(a, saved_a, (count + 2) * sizeof(*a));
        out[0] = out[count + 1] = sentinel;
        uint64_t *result = alias ? a : out;
        require(numz_words_double(result + 1, a + 1, count) == mpz_get_ui(high), "double carry agrees with GMP");
        for (size_t i = 0; i < count; ++i)
            require(result[i + 1] == mpz_getlimbn(low, (mp_size_t)i), "double word agrees with GMP");
        require(result[0] == sentinel && result[count + 1] == sentinel, "double output boundaries preserved");
        if (!alias)
            require(memcmp(a, saved_a, (count + 2) * sizeof(*a)) == 0, "double source remains unchanged");
    }
    mpz_clears(left, right, want, low, high, NULL);
    free(a);
    free(b);
    free(out);
    free(saved_a);
    free(saved_b);
}

static void check_double_magnitude(size_t count, size_t pattern)
{
    uint64_t *input = malloc((count + 3) * sizeof(*input));
    uint64_t *saved = malloc((count + 3) * sizeof(*saved));
    uint64_t *output = malloc((count + 3) * sizeof(*output));
    uint64_t *expected = malloc((count + 1) * sizeof(*expected));
    require(input && saved && output && expected, "allocate double magnitude fixture");
    uint64_t sentinel = UINT64_C(0x32c489a507b16efd);
    for (size_t i = 0; i < count + 3; ++i)
        input[i] = output[i] = sentinel;
    for (size_t i = 0; i < count; ++i)
        input[i + 1] = pattern == 0 ? UINT64_MAX : pattern == 1 ? 1 :
                           ((uint64_t)i + 1) * UINT64_C(0x9e3779b97f4a7c15);
    memcpy(saved, input, (count + 3) * sizeof(*input));
    uint64_t carry = count ? mpn_lshift(expected, input + 1, (mp_size_t)count, 1) : 0;
    expected[count] = carry;
    size_t length = count + carry;
    for (size_t alias = 0; alias < 2; ++alias) {
        memcpy(input, saved, (count + 3) * sizeof(*input));
        for (size_t i = 0; i < count + 3; ++i)
            output[i] = sentinel;
        uint64_t *result = alias ? input : output;
        require(numz_words_double_magnitude(result + 1, input + 1, count) == length,
                "double magnitude length agrees with GMP");
        for (size_t i = 0; i < length; ++i)
            require(result[i + 1] == expected[i], "double magnitude word agrees with GMP");
        require(result[0] == sentinel && result[count + 2] == sentinel, "double magnitude boundaries preserved");
        if (!carry)
            require(result[count + 1] == sentinel, "unused double carry word remains untouched");
        if (!alias)
            require(memcmp(input, saved, (count + 3) * sizeof(*input)) == 0,
                    "double magnitude source remains unchanged");
    }
    free(input);
    free(saved);
    free(output);
    free(expected);
}

static void check_magnitude_case(size_t count, size_t short_count, size_t pattern, bool short_kernel)
{
    uint64_t *a = malloc((count + 3) * sizeof(*a));
    uint64_t *b = malloc((count + 3) * sizeof(*b));
    uint64_t *out = malloc((count + 3) * sizeof(*out));
    uint64_t *saved_a = malloc((count + 3) * sizeof(*a));
    uint64_t *saved_b = malloc((count + 3) * sizeof(*b));
    require(a && b && out && saved_a && saved_b, "allocate short-word fixture");
    uint64_t sentinel = 0x2b57c923d0be61a4;
    for (size_t i = 0; i <= count; ++i) {
        a[i + 1] = pattern == 0 ? UINT64_MAX : pattern <= 2 ? 0 : random_word();
        b[i + 1] = pattern <= 1 ? UINT64_MAX : random_word();
    }
    a[count] |= 1;
    b[short_count] |= 1;
    if (pattern == 2) {
        memset(b + 1, 0, short_count * sizeof(*b));
        b[short_count] = 1;
    }
    if (pattern >= 8) {
        memset(a + 1, 0, count * sizeof(*a));
        memset(b + 1, 0, short_count * sizeof(*b));
        a[count] = pattern == 8 ? 2 : 1;
        b[1] = b[short_count] = 1;
        if (pattern == 9)
            a[count - 1] = 1; /* Borrow stops immediately before the normalised top word. */
        if (pattern == 10)
            a[short_count + 1] = 1; /* Borrow stops at the first high word. */
        if (pattern == 11) {
            a[1] = a[short_count] = 2; /* No initial borrow; the whole high tail is unchanged. */
        }
    }
    a[0] = a[count + 2] = sentinel;
    b[0] = b[count + 2] = sentinel;
    memcpy(saved_a, a, (count + 3) * sizeof(*a));
    memcpy(saved_b, b, (count + 3) * sizeof(*b));
    mpz_t large, small, shared_small, want;
    mpz_inits(large, small, shared_small, want, NULL);
    mpz_import(large, count, -1, sizeof(*a), 0, 0, a + 1);
    mpz_import(small, short_count, -1, sizeof(*b), 0, 0, b + 1);
    mpz_import(shared_small, short_count, -1, sizeof(*a), 0, 0, a + 1);
    size_t (*operations[])(uint64_t *, const uint64_t *, const uint64_t *, size_t, size_t) = {
        short_kernel ? numz_words_add_short : numz_words_add_magnitude,
        short_kernel ? numz_words_sub_short : numz_words_sub_magnitude
    };
    for (size_t operation = 0; operation < 2; ++operation) {
        for (size_t alias = 0; alias < 5; ++alias) {
            if (alias >= 3 && short_count && !saved_a[short_count])
                continue; /* Shared inputs must also satisfy the short magnitude's normalisation contract. */
            mpz_srcptr reference_small = alias >= 3 ? shared_small : small;
            bool reverse = operation && mpz_cmp(large, reference_small) < 0;
            if (operation)
                mpz_sub(want, reverse ? reference_small : large, reverse ? large : reference_small);
            else
                mpz_add(want, large, reference_small);
            size_t expected_count = mpz_sgn(want) ? (mpz_sizeinbase(want, 2) + 63) / 64 : 0;
            memcpy(a, saved_a, (count + 3) * sizeof(*a));
            memcpy(b, saved_b, (count + 3) * sizeof(*b));
            for (size_t i = 0; i < count + 3; ++i)
                out[i] = sentinel;
            uint64_t *result = alias == 1 || alias == 4 ? a : alias == 2 ? b : out;
            const uint64_t *small_input = alias >= 3 ? a + 1 : b + 1;
            const uint64_t *large_input = a + 1;
            if (reverse) {
                large_input = small_input;
                small_input = a + 1;
            }
            uint64_t unused = result[count + 1];
            size_t used = operations[operation](result + 1, large_input, small_input, count, short_count);
            require(used == expected_count, "short-kernel normalised count agrees with GMP");
            size_t written = operation ? count : used;
            for (size_t i = 0; i < written; ++i)
                require(result[i + 1] == mpz_getlimbn(want, (mp_size_t)i), "short-kernel word agrees with GMP");
            require(result[0] == sentinel && result[count + 2] == sentinel, "short-kernel boundaries preserved");
            if (operation)
                require(result[count + 1] == unused, "subtraction does not write an overflow word");
            if (result != a)
                require(memcmp(a, saved_a, (count + 3) * sizeof(*a)) == 0, "short-kernel large input unchanged");
            if (result != b)
                require(memcmp(b, saved_b, (count + 3) * sizeof(*b)) == 0, "short-kernel small input unchanged");
        }
    }
    mpz_clears(large, small, shared_small, want, NULL);
    free(a);
    free(b);
    free(out);
    free(saved_a);
    free(saved_b);
}

static void check_short_case(size_t count, size_t short_count, size_t pattern)
{
    check_magnitude_case(count, short_count, pattern, true);
}

static void check_copy_case(size_t count, size_t source_offset, size_t destination_offset, bool alias)
{
    size_t capacity = count + 8;
    uint64_t *source = malloc(capacity * sizeof(*source));
    uint64_t *output = malloc(capacity * sizeof(*output));
    uint64_t *expected = malloc(capacity * sizeof(*expected));
    require(source && output && expected, "allocate copy fixture");
    for (size_t i = 0; i < capacity; ++i) {
        source[i] = (uint64_t)i * UINT64_C(0x9e3779b97f4a7c15);
        output[i] = UINT64_C(0xb179ea352d64970c);
    }
    uint64_t *destination = alias ? source + source_offset : output + destination_offset;
    memcpy(expected, alias ? source : output, capacity * sizeof(*expected));
    if (count)
        mpn_copyi(expected + (alias ? source_offset : destination_offset), source + source_offset,
                  (mp_size_t)count);
    require(numz_words_copy(destination, source + source_offset, count), "copy acknowledges success");
    require(memcmp(alias ? source : output, expected, capacity * sizeof(*expected)) == 0,
            "copied words and surrounding sentinels agree with GMP");
    for (size_t i = 0; i < capacity; ++i)
        require(source[i] == (uint64_t)i * UINT64_C(0x9e3779b97f4a7c15), "copy leaves its source unchanged");
    free(source);
    free(output);
    free(expected);
}

static void check_product_case(size_t left_count, size_t right_count, size_t pattern)
{
    size_t count = left_count + right_count;
    uint64_t *a = malloc((count + 2) * sizeof(*a));
    uint64_t *b = malloc((count + 2) * sizeof(*b));
    uint64_t *saved_a = malloc((count + 2) * sizeof(*saved_a));
    uint64_t *saved_b = malloc((count + 2) * sizeof(*saved_b));
    uint64_t *out = malloc((count + 2) * sizeof(*out));
    require(a && b && saved_a && saved_b && out, "allocate product fixture");
    uint64_t sentinel = UINT64_C(0x8953a7cdbe641092);
    for (size_t i = 0; i < count + 2; ++i) {
        a[i] = pattern == 0 ? 0 : pattern == 1 ? UINT64_MAX : random_word();
        b[i] = pattern == 0 ? 0 : pattern == 1 ? UINT64_MAX : random_word();
    }
    if (pattern == 2)
        for (size_t i = 1; i <= left_count; ++i)
            a[i] = i & 1 ? UINT64_MAX : 0;
    a[left_count] |= 1;
    b[right_count] |= 1;
    a[0] = a[count + 1] = sentinel;
    b[0] = b[count + 1] = sentinel;
    memcpy(saved_a, a, (count + 2) * sizeof(*a));
    memcpy(saved_b, b, (count + 2) * sizeof(*b));
    mpz_t left, right, want;
    mpz_inits(left, right, want, NULL);
    mpz_import(left, left_count, -1, sizeof(*a), 0, 0, a + 1);
    mpz_import(right, right_count, -1, sizeof(*b), 0, 0, b + 1);
    for (size_t alias = 0; alias < 5; ++alias) {
        bool fixed_four = left_count == 4 && right_count == 4;
        if ((alias == 1 || alias == 2) && right_count > 3 && !fixed_four)
            continue;
        if (alias == 3 && left_count != right_count)
            continue;
        if (alias == 4 && (left_count != right_count || (right_count > 3 && !fixed_four)))
            continue;
        memcpy(a, saved_a, (count + 2) * sizeof(*a));
        memcpy(b, saved_b, (count + 2) * sizeof(*b));
        for (size_t i = 0; i < count + 2; ++i)
            out[i] = sentinel;
        uint64_t *result = alias == 1 || alias == 4 ? a : alias == 2 ? b : out;
        const uint64_t *right_words = alias >= 3 ? a + 1 : b + 1;
        mpz_mul(want, left, alias >= 3 ? left : right);
        size_t expected_count = (mpz_sizeinbase(want, 2) + 63) / 64;
        uint64_t product_high = numz_words_mul(result + 1, a + 1, left_count, right_words, right_count);
        require(product_high == mpz_getlimbn(want, (mp_size_t)(count - 1)), "product high word agrees with GMP");
        require(count - (product_high == 0) == expected_count, "product normalised count agrees with GMP");
        for (size_t i = 0; i < count; ++i)
            require(result[i + 1] == mpz_getlimbn(want, (mp_size_t)i), "product words agree with GMP");
        require(result[0] == sentinel && result[count + 1] == sentinel, "product boundaries preserved");
        if (result != a)
            require(memcmp(a, saved_a, (count + 2) * sizeof(*a)) == 0, "product left input unchanged");
        if (result != b)
            require(memcmp(b, saved_b, (count + 2) * sizeof(*b)) == 0, "product right input unchanged");
        if (right_count <= 3 || fixed_four) {
            memcpy(a, saved_a, (count + 2) * sizeof(*a));
            memcpy(b, saved_b, (count + 2) * sizeof(*b));
            for (size_t i = 0; i < count + 2; ++i)
                out[i] = sentinel;
            uint64_t high;
            if (right_count == 1)
                high = numz_words_mul_word(result + 1, a + 1, left_count, right_words[0]);
            else if (left_count == 2 && right_count == 2)
                high = numz_words_mul_pair(result + 1, a + 1, right_words);
            else if (right_count == 2) {
                size_t lengths[3] = {12345, SIZE_MAX, 67890};
                require(numz_words_mul_two(result + 1, a + 1, left_count, right_words, lengths + 1),
                        "two-word product reports success");
                require(lengths[1] == expected_count, "two-word product publishes the GMP length");
                require(lengths[0] == 12345 && lengths[2] == 67890, "product length boundaries preserved");
                high = result[count];
            }
            else if (right_count == 3)
                high = numz_words_mul_three(result + 1, a + 1, left_count, right_words);
            else
                high = numz_words_mul_four(result + 1, a + 1, right_words);
            require(high == mpz_getlimbn(want, (mp_size_t)(count - 1)), "narrow product high agrees with GMP");
            for (size_t i = 0; i < count; ++i)
                require(result[i + 1] == mpz_getlimbn(want, (mp_size_t)i), "narrow product agrees with GMP");
            require(result[0] == sentinel && result[count + 1] == sentinel, "narrow product sentinels preserved");
            if (result != a)
                require(memcmp(a, saved_a, (count + 2) * sizeof(*a)) == 0, "narrow left input unchanged");
            if (result != b)
                require(memcmp(b, saved_b, (count + 2) * sizeof(*b)) == 0, "narrow right input unchanged");
        }
        if (left_count == 2 && right_count == 2) {
            memcpy(a, saved_a, (count + 2) * sizeof(*a));
            memcpy(b, saved_b, (count + 2) * sizeof(*b));
            for (size_t i = 0; i < count + 2; ++i)
                out[i] = sentinel;
            size_t lengths[3] = {12345, SIZE_MAX, 67890};
            require(numz_words_mul_two(result + 1, a + 1, left_count, right_words, lengths + 1),
                    "pair product publishes its length successfully");
            require(lengths[1] == expected_count, "pair product publishes the GMP length");
            require(lengths[0] == 12345 && lengths[2] == 67890, "pair length boundaries preserved");
            for (size_t i = 0; i < count; ++i)
                require(result[i + 1] == mpz_getlimbn(want, (mp_size_t)i), "pair metadata product agrees with GMP");
            require(result[0] == sentinel && result[count + 1] == sentinel, "pair metadata product boundaries");
            if (result != a)
                require(memcmp(a, saved_a, (count + 2) * sizeof(*a)) == 0, "pair metadata left unchanged");
            if (result != b)
                require(memcmp(b, saved_b, (count + 2) * sizeof(*b)) == 0, "pair metadata right unchanged");
        }
    }
    mpz_clears(left, right, want, NULL);
    free(a);
    free(b);
    free(saved_a);
    free(saved_b);
    free(out);
}

/* A zero multiplier still writes the complete advertised product span, including its final high word. */
static void check_zero_word_product(size_t count)
{
    uint64_t sentinel = UINT64_C(0x579acd6830124bef);
    uint64_t *input = malloc((count + 3) * sizeof(*input));
    uint64_t *output = malloc((count + 3) * sizeof(*output));
    require(input && output, "allocate zero-multiplier fixture");
    for (size_t alias = 0; alias < 2; ++alias) {
        for (size_t i = 0; i < count + 3; ++i)
            input[i] = output[i] = sentinel;
        for (size_t i = 1; i <= count; ++i)
            input[i] = UINT64_MAX;
        uint64_t *result = alias ? input : output;
        require(numz_words_mul_word(result + 1, input + 1, count, 0) == 0, "zero multiplier has no high carry");
        for (size_t i = 1; i <= count + 1; ++i)
            require(result[i] == 0, "zero multiplier clears every product word");
        require(result[0] == sentinel && result[count + 2] == sentinel, "zero multiplier preserves boundaries");
        if (!alias)
            for (size_t i = 1; i <= count; ++i)
                require(input[i] == UINT64_MAX, "zero multiplier leaves separate source unchanged");
    }
    free(input);
    free(output);
}

static void check_positive_logical_spans(void)
{
    static const size_t widths[] = {0, 1, 2, 3, 4, 7, 8, 9, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129};
    static void (*const reference[NUMBER2_BITWISE_COUNT])(mpz_ptr, mpz_srcptr, mpz_srcptr) = {
        [NUMBER2_BITWISE_AND] = mpz_and,
        [NUMBER2_BITWISE_OR]  = mpz_ior,
        [NUMBER2_BITWISE_XOR] = mpz_xor,
    };
    const uint64_t marker = UINT64_C(0x85e9043726daf01b);
    uint64_t left[131], right[131], saved_left[131], saved_right[131], output[131];
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    for (size_t ai = 0; ai < sizeof(widths) / sizeof(*widths); ++ai) {
        for (size_t bi = 0; bi < sizeof(widths) / sizeof(*widths); ++bi) {
            size_t na = widths[ai], nb = widths[bi];
            for (unsigned pattern = 0; pattern < 3; ++pattern) {
                memset(left, 0, sizeof(left));
                memset(right, 0, sizeof(right));
                for (size_t i = 0; i < na; ++i)
                    left[i + 1] = pattern ? UINT64_MAX : random_word();
                for (size_t i = 0; i < nb; ++i)
                    right[i + 1] = pattern == 1 ? UINT64_MAX : pattern == 2 ? 0 : random_word();
                if (na)
                    left[na] |= 1;
                if (nb)
                    right[nb] |= 1;
                left[0] = left[na + 1] = marker;
                right[0] = right[nb + 1] = marker;
                memcpy(saved_left, left, sizeof(left));
                memcpy(saved_right, right, sizeof(right));
                mpz_import(a, na, -1, sizeof(*left), 0, 0, left + 1);
                mpz_import(b, nb, -1, sizeof(*right), 0, 0, right + 1);
                for (unsigned operation = 0; operation < NUMBER2_BITWISE_COUNT; ++operation) {
                    reference[operation](expected, a, b);
                    size_t limit = operation == NUMBER2_BITWISE_AND ? (na < nb ? na : nb) : (na > nb ? na : nb);
                    output[0] = output[limit + 1] = marker;
                    size_t count = numz_bitwise_positive(output + 1, na ? left + 1 : NULL, na,
                                                          nb ? right + 1 : NULL, nb, operation);
                    require(count == mpz_size(expected), "positive logical output has the exact significant length");
                    for (size_t i = 0; i < count; ++i)
                        require(output[i + 1] == mpz_getlimbn(expected, (mp_size_t)i),
                                "positive logical word agrees with independent reference");
                    require(output[0] == marker && output[limit + 1] == marker,
                            "positive logical vector and scalar tails remain within their output span");
                    if (na == nb && count == na) {
                        memset(output + 1, 0x5a, count * sizeof(*output));
                        size_t known = numz_positive_bit_methods[operation].equal_known(
                            output + 1, na ? left + 1 : NULL, na, nb ? right + 1 : NULL, nb);
                        require(known == count, "proved equal-width dispatch retains its exact result length");
                        for (size_t i = 0; i < count; ++i)
                            require(output[i + 1] == mpz_getlimbn(expected, (mp_size_t)i),
                                    "proved equal-width dispatch computes each word independently");
                        require(output[0] == marker && output[limit + 1] == marker,
                                "proved equal-width dispatch preserves both output sentinels");
                    }
                    require(!memcmp(left, saved_left, sizeof(left)) && !memcmp(right, saved_right, sizeof(right)),
                            "positive logical operations never change either borrowed input");
                }
            }
        }
    }
    for (unsigned operation = 0; operation < NUMBER2_BITWISE_COUNT; ++operation)
        require(numz_bitwise_positive(NULL, NULL, 0, NULL, 0, operation) == 0,
                "empty positive logical spans permit NULL pointers");
    mpz_clears(a, b, expected, NULL);
}

/* Check every low-zero prefix, incoming borrow and exact alias against independent fixed-width arithmetic. */
static void check_negation(void)
{
    uint64_t input[132], output[132], saved[132];
    const uint64_t sentinel = UINT64_C(0x612a43e9d75b8fc0);
    mpz_t source, expected;
    mpz_inits(source, expected, NULL);
    for (size_t count = 0; count <= 129; ++count) {
        for (size_t prefix = 0; prefix <= count; ++prefix) {
            input[0] = input[count + 1] = sentinel;
            for (size_t i = 0; i < count; ++i)
                input[i + 1] = i < prefix ? 0 : (UINT64_C(0x8953ad70c1e246ff) ^ (i * 197)) | 1;
            memcpy(saved, input, (count + 2) * sizeof(*input));
            mpz_import(source, count, -1, sizeof(*input), 0, 0, input + 1);
            for (uint64_t incoming = 0; incoming < 2; ++incoming) {
                mpz_neg(expected, source);
                mpz_sub_ui(expected, expected, incoming);
                uint64_t borrow = mpz_sgn(expected) < 0;
                mpz_fdiv_r_2exp(expected, expected, 64 * count);
                for (unsigned alias = 0; alias < 2; ++alias) {
                    memcpy(input, saved, (count + 2) * sizeof(*input));
                    for (size_t i = 0; i < count + 2; ++i)
                        output[i] = sentinel;
                    uint64_t *destination = alias ? input + 1 : output + 1;
                    require(numz_words_negate(destination, input + 1, count, incoming) == borrow,
                            "fixed-width negation returns the complete outgoing borrow");
                    for (size_t i = 0; i < count; ++i)
                        require(destination[i] == mpz_getlimbn(expected, (mp_size_t)i), "exact negated word");
                    require(input[0] == sentinel && input[count + 1] == sentinel && output[0] == sentinel &&
                            output[count + 1] == sentinel, "negation preserves both surrounding sentinels");
                    if (!alias)
                        require(!memcmp(input, saved, (count + 2) * sizeof(*input)), "negation preserves borrowed input");
                }
            }
        }
    }
    require(numz_words_negate(NULL, NULL, 0, 0) == 0 && numz_words_negate(NULL, NULL, 0, 1) == 1,
            "empty negation returns its incoming borrow without touching storage");
    mpz_clears(source, expected, NULL);
}

static void check_prepared_remainders(void)
{
    mpz_t value, divisor, reciprocal, radix;
    mpz_inits(value, divisor, reciprocal, radix, NULL);
    uint64_t words[65], digits[3], random = UINT64_C(0x179cdfabe0451237);
    for (unsigned trial = 0; trial < 256; ++trial) {
        random ^= random << 13;
        random ^= random >> 7;
        random ^= random << 17;
        uint64_t d = trial < 64 ? UINT64_C(1) << trial : random;
        unsigned shift = (unsigned)__builtin_clzll(d);
        mpz_set_ui(divisor, d << shift);
        mpz_set_ui(reciprocal, 1);
        mpz_mul_2exp(reciprocal, reciprocal, 192);
        mpz_sub_ui(reciprocal, reciprocal, 1);
        mpz_fdiv_q(reciprocal, reciprocal, divisor);
        memset(digits, 0, sizeof(digits));
        size_t used;
        mpz_export(digits, &used, -1, sizeof(*digits), 0, 0, reciprocal);
        numz_word_reciprocal_t prepared = {d << shift, digits[1], digits[0], shift};
        uint64_t powers[5];
        mpz_set_ui(radix, 1);
        for (size_t i = 0; i < 5; ++i) {
            mpz_mul_2exp(radix, radix, 64);
            powers[i] = mpz_fdiv_ui(radix, d);
        }
        for (size_t count = 0; count <= 65; ++count) {
            for (size_t i = 0; i < count; ++i) {
                random ^= random << 13;
                random ^= random >> 7;
                random ^= random << 17;
                words[i] = trial & 1 ? UINT64_MAX : random;
            }
            mpz_import(value, count, -1, sizeof(*words), 0, 0, words);
            uint64_t expected = mpz_fdiv_ui(value, d);
            require(numz_remainder_prepared_words(count ? words : NULL, count, &prepared) == expected,
                    "prepared reciprocal remainder matches independent division");
            require(numz_remainder_folded_words(count ? words : NULL, count, d, powers) == expected,
                    "prepared four-word folding matches independent division");
            require(numz_remainder_word(count ? words : NULL, count, d) == expected,
                    "ordinary remainder shares the exact full-width folding rules");
        }
    }
    mpz_clears(value, divisor, reciprocal, radix, NULL);
}

int main(void)
{
    check_inplace_subtraction();
    require(numz_words_add(NULL, NULL, NULL, 0) == 0, "empty addition accepts NULL pointers");
    require(numz_words_sub(NULL, NULL, NULL, 0) == 0, "empty subtraction accepts NULL pointers");
    for (size_t count = 0; count <= 17; ++count)
        for (size_t pattern = 0; pattern < 8; ++pattern)
            check_case(count, pattern);
    /* Append copy-cutover fixtures so existing random boundary inputs keep their original sequence. */
    const size_t boundaries[] = {31, 32, 33, 63, 64, 65, 127, 128, 129, 1023, 1024, 1025,
                                4095, 4096, 4097, 66, 67, 68, 69};
    for (size_t i = 0; i < sizeof(boundaries) / sizeof(*boundaries); ++i)
        for (size_t pattern = 0; pattern < 8; ++pattern)
            check_case(boundaries[i], pattern);
    for (size_t short_count = 1; short_count <= 3; ++short_count) {
        for (size_t count = short_count + 1; count <= 17; ++count)
            for (size_t pattern = 0; pattern < 8; ++pattern)
                check_short_case(count, short_count, pattern);
        for (size_t i = 0; i < sizeof(boundaries) / sizeof(*boundaries); ++i)
            for (size_t pattern = 0; pattern < 8; ++pattern)
                check_short_case(boundaries[i], short_count, pattern);
    }
    /* Append explicit borrow-stop positions without changing previous random fixtures. */
    for (size_t short_count = 1; short_count <= 3; ++short_count)
        for (size_t count = short_count + 2; count <= 17; ++count)
            for (size_t pattern = 8; pattern <= 11; ++pattern)
                check_short_case(count, short_count, pattern);
    require(numz_words_add_magnitude(NULL, NULL, NULL, 0, 0) == 0, "empty magnitude addition permits NULL");
    require(numz_words_sub_magnitude(NULL, NULL, NULL, 0, 0) == 0, "empty magnitude subtraction permits NULL");
    for (size_t count = 0; count <= 17; ++count)
        for (size_t small_count = 0; small_count <= count; ++small_count)
            for (size_t pattern = 0; pattern < 8; ++pattern)
                check_magnitude_case(count, small_count, pattern, false);
    for (size_t i = 0; i < sizeof(boundaries) / sizeof(*boundaries); ++i) {
        size_t count = boundaries[i];
        const size_t shorter[] = {0, 1, 3, 4, 5, count / 2, count - 1, count};
        for (size_t j = 0; j < sizeof(shorter) / sizeof(*shorter); ++j)
            for (size_t pattern = 0; pattern < 8; ++pattern)
                check_magnitude_case(count, shorter[j], pattern, false);
    }
    require(numz_words_copy(NULL, NULL, 0), "empty copy permits NULL pointers");
    require(numz_words_double(NULL, NULL, 0) == 0, "empty double permits NULL pointers");
    require(numz_words_double_magnitude(NULL, NULL, 0) == 0, "empty double magnitude permits NULL pointers");
    for (size_t count = 0; count <= 17; ++count)
        for (size_t pattern = 0; pattern < 3; ++pattern)
            check_double_magnitude(count, pattern);
    for (size_t i = 0; i < sizeof(boundaries) / sizeof(*boundaries); ++i)
        for (size_t pattern = 0; pattern < 3; ++pattern)
            check_double_magnitude(boundaries[i], pattern);
    for (size_t count = 0; count <= 257; ++count)
        for (size_t source_offset = 1; source_offset <= 4; ++source_offset)
            for (size_t destination_offset = 1; destination_offset <= 4; ++destination_offset) {
                check_copy_case(count, source_offset, destination_offset, false);
                check_copy_case(count, source_offset, destination_offset, true);
            }
    for (size_t i = 0; i < sizeof(boundaries) / sizeof(*boundaries); ++i)
        check_copy_case(boundaries[i], 1, 3, false);
    require(numz_words_mul(NULL, NULL, 0, NULL, 0) == 0, "empty product permits NULL pointers");
    require(numz_words_mul(NULL, NULL, 1, NULL, 0) == 0, "empty right product permits NULL pointers");
    require(numz_words_mul(NULL, NULL, 0, NULL, 1) == 0, "empty left product permits NULL pointers");
    require(numz_words_mul_two(NULL, NULL, 0, NULL, NULL), "empty two-word product permits NULL pointers");
    size_t empty_length = SIZE_MAX;
    require(numz_words_mul_two(NULL, NULL, 0, NULL, &empty_length) && empty_length == SIZE_MAX,
            "empty two-word product leaves the length destination untouched");
    require(numz_words_mul_three(NULL, NULL, 0, NULL) == 0, "empty three-word product permits NULL pointers");
    require(numz_words_mul_word(NULL, NULL, 0, UINT64_MAX) == 0, "empty word product permits NULL pointers");
    for (size_t left_count = 1; left_count <= 17; ++left_count)
        for (size_t right_count = 1; right_count <= left_count; ++right_count)
            for (size_t pattern = 0; pattern < 4; ++pattern)
                check_product_case(left_count, right_count, pattern);
    const size_t product_boundaries[] = {31, 32, 33, 63, 64, 65, 127, 128, 129};
    for (size_t i = 0; i < sizeof(product_boundaries) / sizeof(*product_boundaries); ++i) {
        size_t count = product_boundaries[i];
        const size_t shorter[] = {1, 2, 3, count / 2, count};
        for (size_t j = 0; j < sizeof(shorter) / sizeof(*shorter); ++j)
            for (size_t pattern = 0; pattern < 4; ++pattern)
                check_product_case(count, shorter[j], pattern);
    }
    for (size_t count = 1; count <= 17; ++count)
        check_zero_word_product(count);
    for (size_t i = 0; i < sizeof(product_boundaries) / sizeof(*product_boundaries); ++i)
        check_zero_word_product(product_boundaries[i]);
    /* Append every variable-loop remainder immediately above the fixed-window cutover. */
    for (size_t count = 18; count <= 33; ++count)
        for (size_t pattern = 0; pattern < 4; ++pattern)
            check_product_case(count, 2, pattern);
    /* Exercise every odd/even half split and rolling-window remainder of the two-lane method. */
    for (size_t count = 34; count <= 129; ++count)
        for (size_t pattern = 0; pattern < 4; ++pattern)
            check_product_case(count, 2, pattern);
    for (unsigned i = 0; i < 128; ++i) {
        uint64_t odd = 2 * i + 1;
        require(((odd * numz_odd_inverse_bytes[i]) & 255) == 1, "all odd byte inverse seeds are exact");
        for (unsigned j = 0; j < 32; ++j) {
            uint64_t divisor = (random_word() & ~UINT64_C(255)) | odd;
            uint64_t inverse = numz_odd_inverse_bytes[i];
            for (unsigned step = 0; step < 3; ++step)
                inverse *= 2 - divisor * inverse;
            require(divisor * inverse == 1, "three byte-seeded Newton steps invert every tested full word");
        }
    }
    check_positive_logical_spans();
    check_negation();
    check_unit_updates();
    /* Append the new copy boundary without consuming any earlier fixture's random words. */
    const size_t copy_boundaries[] = {255, 256, 257, 258, 259, 260, 261};
    for (size_t i = 0; i < sizeof(copy_boundaries) / sizeof(*copy_boundaries); ++i) {
        for (size_t pattern = 0; pattern < 8; ++pattern) {
            check_case(copy_boundaries[i], pattern);
            for (size_t short_count = 1; short_count <= 3; ++short_count)
                check_short_case(copy_boundaries[i], short_count, pattern);
        }
    }
    check_prepared_remainders();
    for (size_t count = 0; count <= 129; ++count) {
        check_halved_arithmetic(count);
        check_butterfly(count);
        check_doubled_subtraction(count);
    }
    const size_t halved_boundaries[] = {255, 256, 257, 4095, 4096, 4097};
    for (size_t i = 0; i < sizeof(halved_boundaries) / sizeof(*halved_boundaries); ++i) {
        check_halved_arithmetic(halved_boundaries[i]);
        check_butterfly(halved_boundaries[i]);
        check_doubled_subtraction(halved_boundaries[i]);
    }
    printf("PASS: %zu direct word-backend assertions\n", checks);
    return 0;
}
