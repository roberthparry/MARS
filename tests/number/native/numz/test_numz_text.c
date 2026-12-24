/**
 * @file test_numz_text.c
 * @brief Native exact decimal, lifetime and promotion checks in MARS's sequential harness.
 *
 * Original signed word streams, recursive boundaries and decimal literals are
 * retained. An independent base-ten Horner accumulator supplies wide expectations
 * without a numerical oracle; an optional benchmark verifies that accumulator.
 * Literal round trips and original word views independently check preservation.
 */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#include "test_harness.h"
#include "integer_text_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static num2_scope_t *case_scope;
static char *pending_text[4];

static char *keep_text(char *text, unsigned slot)
{
    free(pending_text[slot]);
    pending_text[slot] = text;
    return text;
}

static void release_text(unsigned slot)
{
    free(pending_text[slot]);
    pending_text[slot] = NULL;
}

static bool setup_text_case(void)
{
    case_scope = num2_scope_enter();
    return test_assert_true(case_scope != NULL, __FILE__, __LINE__, "ordinary numerical lifetime scope");
}

static bool teardown_text_case(void)
{
    num2_scope_leave(&case_scope);
    for (unsigned slot = 0; slot < sizeof(pending_text) / sizeof(*pending_text); ++slot)
        release_text(slot);
    return true;
}

TEST_FIXTURE_SETUP(setup_text_case);
TEST_FIXTURE_TEARDOWN(teardown_text_case);

static void check_text(const char *text)
{
    number2_t value = num2_create_from_string(text);
    TEST_ASSERT_TRUE(num2_is_valid(value), "independent integer decimal invariant");
    char *result = keep_text(num2_to_c_string(value), 2), *again = keep_text(num2_to_c_string(value), 3);
    TEST_ASSERT_TRUE(result && again && result != again && !strcmp(text, result) && !strcmp(text, again),
            "independent integer decimal invariant");
    number2_t parsed = num2_create_from_string(result), difference = num2_sub(parsed, value);
    TEST_ASSERT_TRUE(num2_is_valid(difference) && num2_sign(difference) == 0, "independent integer decimal invariant");
    num2_destroy(&difference);
    num2_destroy(&parsed);
    num2_destroy(&value);
    TEST_ASSERT_TRUE(!strcmp(text, result), "independent integer decimal invariant");
    release_text(2);
    release_text(3);
}

static void random_words(void)
{
    uint64_t state = UINT64_C(0x23510a129ef87);
    uint64_t words[128];
    for (size_t count = 1; count <= 128; ++count) {
        for (size_t trial = 0; trial < 12; ++trial) {
            for (size_t i = 0; i < count; ++i) {
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                words[i] = state;
            }
            char *expected = keep_text(test_integer_decimal_text(words, count, trial & 1), 0);
            TEST_ASSERT_TRUE(expected != NULL, "independent native decimal expectation");
            number2_t value = num2_new();
            TEST_ASSERT_TRUE(num2_is_valid(value) && num2_set_words(&value, words, count, trial & 1),
                    "independent integer decimal invariant");
            char *text = keep_text(num2_to_c_string(value), 1);
            TEST_ASSERT_TRUE(text && !strcmp(expected, text), "independent integer decimal invariant");
            TEST_ASSERT_TRUE(num2_word_count(&value) == count, "independent integer decimal invariant");
            for (size_t i = 0; i < count; ++i)
                TEST_ASSERT_TRUE(num2_word(&value, i) == words[i], "independent integer decimal invariant");
            num2_destroy(&value);
            check_text(expected);
            release_text(1);
            release_text(0);
        }
    }
}

static void recursive_boundaries(void)
{
    const size_t lengths[] = {33, 63, 64, 65, 127, 128, 129, 255, 256, 257, 511, 512, 513, 1023, 1024, 4096};
    uint64_t words[4096];
    for (size_t i = 0; i < sizeof(lengths) / sizeof(*lengths); ++i) {
        for (unsigned pattern = 0; pattern < 4; ++pattern) {
            for (size_t j = 0; j < lengths[i]; ++j)
                words[j] = pattern & 2 ? UINT64_MAX : 0;
            words[lengths[i] - 1] = pattern & 2 ? UINT64_MAX : 1;
            char *expected = keep_text(test_integer_decimal_text(words, lengths[i], pattern & 1), 0);
            TEST_ASSERT_TRUE(expected != NULL, "independent recursive-boundary expectation");
            number2_t value = num2_new();
            TEST_ASSERT_TRUE(num2_set_words(&value, words, lengths[i], pattern & 1), "independent integer decimal invariant");
            char *text = keep_text(num2_to_c_string(value), 1);
            TEST_ASSERT_TRUE(text && !strcmp(text, expected), "independent integer decimal invariant");
            num2_destroy(&value);
            TEST_ASSERT_TRUE(!strcmp(text, expected), "independent integer decimal invariant");
            release_text(1);
            release_text(0);
        }
    }
    for (unsigned digits = 19; digits <= 19456; digits *= 2) {
        char *expected = keep_text(malloc((size_t)digits + 2), 0);
        TEST_ASSERT_TRUE(expected != NULL, "literal power-of-ten boundary storage");
        for (int adjustment = -1; adjustment <= 1; ++adjustment) {
            if (adjustment < 0) {
                memset(expected, '9', digits);
                expected[digits] = '\0';
            } else {
                expected[0] = '1';
                memset(expected + 1, '0', digits);
                expected[digits] = adjustment ? '1' : '0';
                expected[digits + 1] = '\0';
            }
            check_text(expected);
        }
        release_text(0);
    }
}

static void check_promotion(void)
{
    const char *maxima[] = {"65535", "4294967295", "18446744073709551615",
                            "340282366920938463463374607431768211455"};
    const char *powers[] = {"65536", "4294967296", "18446744073709551616",
                            "340282366920938463463374607431768211456"};
    number2_t one = num2_create_from_long(1);
    for (size_t i = 0; i < sizeof(maxima) / sizeof(*maxima); ++i) {
        number2_t value = num2_create_from_string(maxima[i]);
        number2_t result = num2_add(value, one);
        char *text = keep_text(num2_to_c_string(result), 1);
        TEST_ASSERT_TRUE(text && !strcmp(text, powers[i]), "independent integer decimal invariant");
        release_text(1);
        num2_destroy(&result);
        num2_destroy(&value);
    }
    const char *minima[] = {"-32768", "-2147483648", "-9223372036854775808",
                            "-170141183460469231731687303715884105728"};
    const char *below[] = {"-32769", "-2147483649", "-9223372036854775809",
                            "-170141183460469231731687303715884105729"};
    number2_t minus_one = num2_create_from_long(-1);
    for (size_t i = 0; i < sizeof(minima) / sizeof(*minima); ++i) {
        number2_t value = num2_create_from_string(minima[i]);
        number2_t result = num2_sub(value, one), quotient = {0}, remainder = {0};
        char *text = keep_text(num2_to_c_string(result), 1);
        TEST_ASSERT_TRUE(text && !strcmp(text, below[i]), "independent integer decimal invariant");
        release_text(1);
        TEST_ASSERT_TRUE(num2_divmod(value, minus_one, &quotient, &remainder) == 0, "independent integer decimal invariant");
        text = keep_text(num2_to_c_string(quotient), 1);
        TEST_ASSERT_TRUE(text && !strcmp(text, minima[i] + 1) && num2_sign(remainder) == 0,
                "independent integer decimal invariant");
        release_text(1);
        num2_destroy(&result);
        num2_destroy(&quotient);
        num2_destroy(&remainder);
        num2_destroy(&value);
    }
    num2_destroy(&minus_one);
    num2_destroy(&one);
}

/* Literal expectations exercise parsing and rendering without an independent numerical engine. */
static void literal_cases(void)
{
    const char *cases[] = {"0", "1", "-1", "9999999999999999999", "10000000000000000000",
                          "18446744073709551615", "18446744073709551616", "-9223372036854775808",
                          "340282366920938463463374607431768211455",
                          "-170141183460469231731687303715884105728"};
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
        check_text(cases[i]);
    char native[64];
    for (long value = -10000; value <= 10000; ++value) {
        TEST_ASSERT_TRUE(snprintf(native, sizeof(native), "%ld", value) > 0, "independent integer decimal invariant");
        check_text(native);
    }
    TEST_ASSERT_TRUE(snprintf(native, sizeof(native), "%ld", LONG_MAX) > 0, "independent integer decimal invariant");
    check_text(native);
    char long_text[10003];
    long_text[0] = '-';
    long_text[1] = '1';
    memset(long_text + 2, '0', 10000);
    long_text[10002] = '\0';
    check_text(long_text);
}

static void invalid_and_zero_cases(void)
{
    errno = 0;
    char *invalid = test_integer_decimal_text(NULL, 1, false);
    TEST_ASSERT_TRUE(invalid == NULL && errno == EINVAL, "native expectation rejects an absent word span");
    uint64_t native_words[4] = {0};
    errno = 0;
    invalid = test_integer_decimal_text(native_words, SIZE_MAX, false);
    TEST_ASSERT_TRUE(invalid == NULL && errno == EOVERFLOW, "native expectation checks lengths before reading");
    char *native_zero = keep_text(test_integer_decimal_text(NULL, 0, true), 0);
    TEST_ASSERT_TRUE(native_zero && !strcmp(native_zero, "0"), "empty native expectation has canonical zero");
    release_text(0);
    native_zero = keep_text(test_integer_decimal_text(native_words, 4, true), 0);
    TEST_ASSERT_TRUE(native_zero && !strcmp(native_zero, "0"), "native expectation discards signed zero padding");
    release_text(0);
    native_words[0] = UINT64_C(4294967296);
    char *boundary = keep_text(test_integer_decimal_text(native_words, 4, true), 0);
    TEST_ASSERT_TRUE(boundary && !strcmp(boundary, "-4294967296"), "native expectation preserves both 32-bit digits");
    release_text(0);
    errno = 0;
    TEST_ASSERT_TRUE(num2_to_c_string((number2_t){0}) == NULL && errno == EINVAL, "independent integer decimal invariant");
    errno = 0;
    TEST_ASSERT_TRUE(numz_decimal_text(NULL, 1, false) == NULL && errno == EINVAL, "independent integer decimal invariant");
    uint64_t padding[3] = {0};
    errno = 0;
    TEST_ASSERT_TRUE(numz_decimal_text(padding, SIZE_MAX, false) == NULL && errno == EOVERFLOW,
            "independent integer decimal invariant");
    char *padded_zero = keep_text(numz_decimal_text(padding, 3, true), 1);
    TEST_ASSERT_TRUE(padded_zero && !strcmp(padded_zero, "0"), "independent integer decimal invariant");
    release_text(1);
    number2_t zero = num2_create_from_string("-00000");
    char *text = keep_text(num2_to_c_string(zero), 1);
    TEST_ASSERT_TRUE(text && !strcmp(text, "0"), "independent integer decimal invariant");
    release_text(1);
    num2_destroy(&zero);
}

/* Preserve each original family as an ordinary independently selectable MARS case. */
int tests_main(void)
{
    TEST_SECTION("Exact integer decimal conversion");
    TEST_RUN_IN_GROUP(literal_cases, tests, "number2,numz,text,literals");
    TEST_RUN_IN_GROUP(random_words, tests, "number2,numz,text,words");
    TEST_RUN_IN_GROUP(recursive_boundaries, tests, "number2,numz,text,boundaries");
    TEST_RUN_IN_GROUP(check_promotion, tests, "number2,numz,text,promotion");
    TEST_RUN_IN_GROUP(invalid_and_zero_cases, tests, "number2,numz,text,invalid");
    return TEST_EXIT_CODE();
}
