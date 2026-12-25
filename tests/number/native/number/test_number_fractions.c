/**
 * @file test_number_fractions.c
 * @brief Public fraction API parity, exact arithmetic, conversion and ownership regressions.
 *
 * Rational and binary64 expectations are independently persisted; native checks
 * retain complete exact values and encodings across all host modes. Generated signed and
 * wide operands exercise mixed integer/rational dispatch, compaction, aliasing,
 * rounding and ordinary temporary scopes. Optional string bridges are tested too.
 * Stored established-Number expectations check integer-domain eligibility; an independent
 * rational recurrence checks generalised binomials without a floating-point oracle.
 * The original eleven families and owning-division lifetime and failure regressions are ordinary
 * cases in MARS's shared sequential harness. Complete stored expectations replace runtime numerical oracles;
 * optional reference utilities reproduce the original exact and conversion answers independently.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <math.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core_internal.h"
#define MARS_NUMBER_DISPATCH_INTERNAL_ACCESS
#include "number_dispatch_internal.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"
#include "test_harness.h"
#include "root_capture_fixture.h"

static const char *context;

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static void check_text(number_t actual, const char *expected)
{
    TEST_ASSERT_TRUE(num_is_valid(actual), context ? context : "fraction invariant");
    char *a = num_to_c_string(actual);
    bool matched = a && expected && !strcmp(a, expected);
    if (!matched)
        fprintf(stderr, "actual=%s expected=%s\n", a ? a : "<invalid>", expected ? expected : "<missing>");
    free(a);
    TEST_ASSERT_TRUE(matched, context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_is_exact(actual) && num_is_real(actual) && num_is_finite(actual),
            context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_is_integer(actual) == (strchr(expected, '/') == NULL),
            context ? context : "fraction invariant");
    int sign = !strcmp(expected, "0") ? 0 : *expected == '-' ? -1 : 1;
    TEST_ASSERT_TRUE(num_sign(actual) == sign, context ? context : "fraction invariant");
    number_t n = {0}, d = {0};
    bool parts = num_get_fraction_parts(actual, &n, &d);
    bool integral_parts = parts && num_is_integer(n) && num_is_integer(d) && num_sign(d) > 0;
    num_destroy(&n);
    num_destroy(&d);
    TEST_ASSERT_TRUE(parts, context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(integral_parts, context ? context : "fraction invariant");
}

static void consume_text(number_t actual, const char *expected)
{
    check_text(actual, expected);
    num_destroy(&actual);
}

static number_t (*const methods[])(number_t, number_t) = {
    num_add, num_sub, num_mul, num_div, num_add_slow, num_sub_slow, num_mul_slow, num_div_slow
};

static sqlite3 *kernel_database;
static sqlite3_stmt *kernel_rows, *kernel_answers, *kernel_dividends;
static uint64_t *kernel_source_words[2], *kernel_answer_words[7], *kernel_dividend_words;
static test_root_dyadic_t kernel_sources[2], kernel_expected[7];
static number_t kernel_gcd;
static bool kernel_row_complete;

static size_t kernel_word_count(test_root_dyadic_t value)
{
    size_t count = value.count;
    while (count && !value.words[count - 1])
        --count;
    return count;
}

static bool kernel_matches(const uint64_t *words, size_t count, bool negative, test_root_dyadic_t expected)
{
    count = kernel_word_count((test_root_dyadic_t){words, count, 0, negative});
    return test_root_dyadic_equal((test_root_dyadic_t){words, count, 0, count && negative}, expected);
}

static bool load_kernel_answers(unsigned identity, bool division)
{
    if (!test_assert_true(sqlite3_reset(kernel_answers) == SQLITE_OK &&
            sqlite3_bind_int64(kernel_answers, 1, identity) == SQLITE_OK, __FILE__, __LINE__,
            "select independent exact integer kernel answers"))
        return false;
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(kernel_answers)) == SQLITE_ROW) {
        if (!test_assert_true(count < 7 && sqlite3_column_int(kernel_answers, 0) == (int)count &&
                test_root_dyadic_load_hex(kernel_answers, 1, kernel_answer_words + count, kernel_expected + count) &&
                kernel_expected[count].scale == 0, __FILE__, __LINE__, "complete signed integer kernel expectation"))
            return false;
        ++count;
    }
    return test_assert_true(status == SQLITE_DONE && count == (division ? 7u : 5u),
            __FILE__, __LINE__, "all original applicable integer kernel answers retained");
}

static void check_kernel_row(unsigned identity)
{
    kernel_row_complete = false;
    TEST_ASSERT_TRUE(test_root_dyadic_load_hex(kernel_rows, 1, kernel_source_words, kernel_sources) &&
            test_root_dyadic_load_hex(kernel_rows, 4, kernel_source_words + 1, kernel_sources + 1) &&
            kernel_sources[0].scale == 0 && kernel_sources[1].scale == 0,
            "complete independently generated original integer sources");
    size_t na = kernel_word_count(kernel_sources[0]), nb = kernel_word_count(kernel_sources[1]);
    TEST_ASSERT_TRUE(na == identity % 66 && nb == identity * 13 % 66, "original signed word dimensions");
    if (!load_kernel_answers(identity, nb && na >= nb))
        return;
    uint64_t aw[66], bw[66], output[134];
    for (unsigned i = 0; i < 66; ++i) {
        aw[i] = UINT64_C(0xd3a965b7f41e082c);
        bw[i] = UINT64_C(0x3c7e0a426d95b18f);
    }
    if (na)
        memcpy(aw, kernel_sources[0].words, na * sizeof(*aw));
    if (nb)
        memcpy(bw, kernel_sources[1].words, nb * sizeof(*bw));
    number_integer_view_t left = {.words = aw, .count = na, .negative = kernel_sources[0].negative};
    number_integer_view_t right = {.words = bw, .count = nb, .negative = kernel_sources[1].negative};
    kernel_gcd = num_integer_gcd_views(&left, &right);
    number_integer_view_t gcd_view;
    TEST_ASSERT_TRUE(num_is_valid(kernel_gcd) && num_integer_borrow(&kernel_gcd, &gcd_view),
            context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(!gcd_view.negative, context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(kernel_matches(gcd_view.words, gcd_view.count, gcd_view.negative, kernel_expected[0]),
            context ? context : "fraction invariant");
    num_destroy(&kernel_gcd);
    for (unsigned operation = 0; operation < 4; ++operation) {
        for (size_t i = 0; i < sizeof(output) / sizeof(*output); ++i)
            output[i] = UINT64_C(0xaec351720d54b689);
        bool negative = operation == 3 ? false : left.negative != right.negative;
        size_t capacity = operation == 3 ? 2 * na : operation == 0 ? na + nb : (na > nb ? na : nb) + 1;
        size_t used;
        if (!operation || operation == 3)
            used = num_integer_product_words(output + 1, &left, operation == 3 ? &left : &right);
        else
            used = num_integer_sum_words(output + 1, &left, &right, operation == 2, &negative);
        TEST_ASSERT_TRUE(used != SIZE_MAX && used <= capacity, context ? context : "fraction invariant");
        TEST_ASSERT_TRUE(output[0] == UINT64_C(0xaec351720d54b689) &&
                output[capacity + 1] == UINT64_C(0xaec351720d54b689), context ? context : "fraction invariant");
        TEST_ASSERT_TRUE(kernel_matches(output + 1, used, negative, kernel_expected[operation + 1]),
                context ? context : "fraction invariant");
    }
    if (nb && na >= nb) {
        uint64_t remainder[68];
        for (size_t i = 0; i < sizeof(remainder) / sizeof(*remainder); ++i)
            remainder[i] = UINT64_C(0x1a2bc9530e47d68f);
        size_t capacity = na - nb + 1;
        output[0] = output[capacity + 1] = UINT64_C(0xaec351720d54b689);
        size_t used = num_integer_divide_words(output + 1, remainder + 1, &left, &right);
        TEST_ASSERT_TRUE(used != SIZE_MAX && used <= capacity, context ? context : "fraction invariant");
        TEST_ASSERT_TRUE(output[0] == UINT64_C(0xaec351720d54b689) &&
                output[capacity + 1] == UINT64_C(0xaec351720d54b689), context ? context : "fraction invariant");
        TEST_ASSERT_TRUE(remainder[0] == UINT64_C(0x1a2bc9530e47d68f) &&
                remainder[nb + 1] == UINT64_C(0x1a2bc9530e47d68f), context ? context : "fraction invariant");
        TEST_ASSERT_TRUE(kernel_matches(output + 1, used, false, kernel_expected[5]), context ? context : "fraction invariant");
        TEST_ASSERT_TRUE(kernel_matches(remainder + 1, nb, false, kernel_expected[6]), context ? context : "fraction invariant");
    }
    TEST_ASSERT_TRUE(sqlite3_reset(kernel_dividends) == SQLITE_OK &&
            sqlite3_bind_int64(kernel_dividends, 1, identity) == SQLITE_OK, "original exact-word-division inputs");
    const uint64_t divisors[] = {1, 2, 3, 17, UINT64_MAX};
    unsigned position = 0;
    int status;
    while ((status = sqlite3_step(kernel_dividends)) == SQLITE_ROW) {
        test_root_dyadic_t source;
        TEST_ASSERT_TRUE(position < 5 && sqlite3_column_int(kernel_dividends, 0) == (int)position &&
                test_root_dyadic_load_hex(kernel_dividends, 1, &kernel_dividend_words, &source) &&
                source.scale == 0 && !source.negative, "complete original exact-word dividend");
        size_t count = kernel_word_count(source);
        TEST_ASSERT_TRUE(count <= sizeof(aw) / sizeof(*aw), "original exact-word dividend span");
        if (count)
            memcpy(aw, source.words, count * sizeof(*aw));
        number_integer_view_t dividend = {.words = aw, .count = count};
        output[0] = output[count + 1] = UINT64_C(0xaec351720d54b689);
        size_t used = num_integer_divide_word(output + 1, &dividend, divisors[position]);
        TEST_ASSERT_TRUE(used != SIZE_MAX && used <= count, context ? context : "fraction invariant");
        TEST_ASSERT_TRUE(output[0] == UINT64_C(0xaec351720d54b689) &&
                output[count + 1] == UINT64_C(0xaec351720d54b689), context ? context : "fraction invariant");
        test_root_dyadic_t magnitude = kernel_sources[0];
        magnitude.negative = false;
        TEST_ASSERT_TRUE(kernel_matches(output + 1, used, false, magnitude), context ? context : "fraction invariant");
        TEST_ASSERT_TRUE(num_integer_gcd_span_word(aw, count, divisors[position]) == divisors[position],
                context ? context : "fraction invariant");
        if (count && divisors[position] > 2) {
            aw[0] ^= 1;
            errno = 0;
            TEST_ASSERT_TRUE(num_integer_divide_word(output + 1, &dividend, divisors[position]) == SIZE_MAX,
                    context ? context : "fraction invariant");
            TEST_ASSERT_TRUE(errno == EDOM, context ? context : "fraction invariant");
            TEST_ASSERT_TRUE(output[0] == UINT64_C(0xaec351720d54b689) &&
                    output[count + 1] == UINT64_C(0xaec351720d54b689), context ? context : "fraction invariant");
            aw[0] ^= 1;
        }
        ++position;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && position == 5, "all original exact-word divisors retained");
    kernel_row_complete = true;
}

static bool open_kernel_catalogue(void)
{
    return test_assert_true(sqlite3_open_v2("tests/tests.db", &kernel_database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(kernel_database, "SELECT * FROM fraction_kernel_case ORDER BY id",
                    -1, &kernel_rows, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(kernel_database, "SELECT operation,significand,scale,negative "
                    "FROM fraction_kernel_expected WHERE id=?1 ORDER BY operation", -1, &kernel_answers, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(kernel_database, "SELECT position,significand,scale,negative "
                    "FROM fraction_kernel_dividend WHERE id=?1 ORDER BY position", -1, &kernel_dividends, NULL) == SQLITE_OK,
            __FILE__, __LINE__, "read-only original borrowed-word stream and independent exact answers");
}

static void capture_kernel_cases(void)
{
    context = "borrowed magnitude products and signed sums retain exact span bounds";
    if (!open_kernel_catalogue())
        return;
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(kernel_rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(kernel_rows, 0);
        TEST_ASSERT_TRUE(identity == count, "original seeded integer-kernel identity");
        check_kernel_row(identity);
        if (!kernel_row_complete) {
            fprintf(stderr, "Fraction integer kernel identity=%u\n", identity);
            return;
        }
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 132, "complete original borrowed-word kernel stream");
    TEST_ASSERT_TRUE(num_integer_gcd_pair(0, 0) == 0, context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_integer_gcd_pair((unsigned __int128)1 << 127, 0) == (unsigned __int128)1 << 127,
            context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_integer_gcd_pair(0, (unsigned __int128)1 << 127) == (unsigned __int128)1 << 127,
            context ? context : "fraction invariant");
}

static bool owning_matches(number_t actual, test_root_dyadic_t expected, bool negative)
{
    number_integer_view_t view;
    expected.negative = kernel_word_count(expected) && negative;
    return num_is_valid(actual) && num_is_exact(actual) && num_is_integer(actual) &&
            num_integer_borrow(&actual, &view) && kernel_matches(view.words, view.count, view.negative, expected);
}

static void owning_division_cases(void)
{
    context = "complete owning public quotient and remainder, including both destination aliases";
    if (!open_kernel_catalogue())
        return;
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(kernel_rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(kernel_rows, 0);
        TEST_ASSERT_TRUE(identity == count &&
                test_root_dyadic_load_hex(kernel_rows, 1, kernel_source_words, kernel_sources) &&
                test_root_dyadic_load_hex(kernel_rows, 4, kernel_source_words + 1, kernel_sources + 1),
                "complete independently persisted owning-division sources");
        size_t na = kernel_word_count(kernel_sources[0]), nb = kernel_word_count(kernel_sources[1]);
        bool division = nb && na >= nb;
        if (!load_kernel_answers(identity, division))
            return;
        test_root_dyadic_t expected_q = division ? kernel_expected[5] : (test_root_dyadic_t){0};
        test_root_dyadic_t expected_r = division ? kernel_expected[6] : kernel_sources[0];
        for (unsigned signs = 0; signs < 4; ++signs) {
            for (unsigned alias = 0; alias < 3; ++alias) {
                NUM_SCOPE(scope);
                TEST_ASSERT_TRUE(scope != NULL, "ordinary complete result-lifetime scope");
                number_t left = num_integer_from_words(kernel_sources[0].words, na, signs & 1);
                number_t right = num_integer_from_words(kernel_sources[1].words, nb, signs & 2);
                number_t q = num_create_from_long(17), r = num_create_from_long(-29);
                TEST_ASSERT_TRUE(num_is_valid(left) && num_is_valid(right), "owning original signed sources");
                if (!nb) {
                    TEST_ASSERT_TRUE(num_divmod(left, right, &q, &r) == -1 &&
                            num_eq(q, num_create_from_long(17)) && num_eq(r, num_create_from_long(-29)),
                            "zero divisor preserves both previous result owners");
                    continue;
                }
                if (!alias) {
                    q = num_new_with_prec_bits(79);
                    r = num_create_from_parts(NUM_ONE, NUM_ONE);
                    TEST_ASSERT_TRUE(num_is_valid(q) && num_is_valid(r),
                            "successful owning division replaces previous floating and Cartesian result owners");
                }
                number_t *quotient = alias == 1 ? &left : alias == 2 ? &right : &q;
                number_t *remainder = alias == 1 ? &right : alias == 2 ? &left : &r;
                TEST_ASSERT_TRUE(!num_divmod(left, right, quotient, remainder), "complete public owning division");
                TEST_ASSERT_TRUE(owning_matches(*quotient, expected_q, !!(signs & 1) != !!(signs & 2)) &&
                        owning_matches(*remainder, expected_r, signs & 1),
                        "every independently known signed quotient and remainder bit");
                if (!alias) {
                    TEST_ASSERT_TRUE(owning_matches(left, kernel_sources[0], signs & 1) &&
                            owning_matches(right, kernel_sources[1], signs & 2), "complete original sources unchanged");
                }
                number_t retained = num_clone(*remainder);
                num_destroy(quotient);
                TEST_ASSERT_TRUE(num_is_valid(*remainder) && num_eq(*remainder, retained),
                        "quotient destruction preserves the independently owned remainder");
            }
        }
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 132, "complete owning-division boundary stream through 65 words");
}

static void owning_division_failures(void)
{
    NUM_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary owning-division failure scope");
    number_t q = num_new_with_prec_bits(79), r = num_create_from_parts(NUM_ONE, NUM_ONE);
    number_t before_q = num_clone(q), before_r = num_clone(r), fraction = num_create_from_frac(1, 2);
    TEST_ASSERT_TRUE(num_is_valid(q) && num_is_valid(r) && num_is_valid(before_q) && num_is_valid(before_r),
            "independently owned heterogeneous prior destinations");
    number_t invalid = {0};
    const number_t pairs[][2] = {
        {invalid, NUM_ONE}, {NUM_ONE, invalid}, {NUM_ONE, NUM_ZERO},
        {fraction, NUM_ONE}, {NUM_ONE, fraction}, {r, NUM_ONE}
    };
    for (size_t i = 0; i < sizeof(pairs) / sizeof(*pairs); ++i) {
        TEST_ASSERT_TRUE(num_divmod(pairs[i][0], pairs[i][1], &q, &r) == -1,
                "invalid source, zero divisor and non-integer categories are rejected");
        TEST_ASSERT_TRUE(num_eq(q, before_q) && num_eq(r, before_r) && num_get_prec_bits(q) == 79,
                "failed owning construction preserves complete prior outputs and precision");
    }
    TEST_ASSERT_TRUE(num_divmod(NUM_ONE, NUM_ONE, NULL, &r) == -1 &&
            num_divmod(NUM_ONE, NUM_ONE, &q, NULL) == -1 &&
            num_divmod(NUM_ONE, NUM_ONE, &q, &q) == -1 &&
            num_eq(q, before_q) && num_eq(r, before_r), "invalid output slots preserve both prior owners");
    num_destroy(&r);
    r = q;
    TEST_ASSERT_TRUE(num_divmod(NUM_ONE, NUM_ONE, &q, &r) == -1 &&
            num_eq(q, before_q) && num_eq(r, before_q), "distinct slots with one shared prior owner are rejected");
    r = (number_t){0};
    num_destroy(&q);
    TEST_ASSERT_TRUE(num_divmod(NUM_ONE, NUM_ZERO, &q, &r) == -1 &&
            !num_is_valid(q) && !num_is_valid(r), "zero divisor preserves independently cleared output slots");
    TEST_ASSERT_TRUE(num_divmod(invalid, NUM_ONE, &q, &r) == -1 &&
            !num_is_valid(q) && !num_is_valid(r), "invalid source preserves independently cleared output slots");
    TEST_ASSERT_TRUE(num_divmod(fraction, NUM_ONE, &q, &r) == -1 &&
            !num_is_valid(q) && !num_is_valid(r), "non-integer source preserves independently cleared output slots");
}

static sqlite3 *rational_database;
static sqlite3_stmt *rational_cases, *rational_answers;
static char *rational_expected[17];
static number_t rational_left, rational_right;
static unsigned rational_family;

static void clear_rational_expected(void)
{
    for (unsigned i = 0; i < sizeof(rational_expected) / sizeof(*rational_expected); ++i) {
        free(rational_expected[i]);
        rational_expected[i] = NULL;
    }
}

static bool open_rational_catalogue(unsigned family)
{
    rational_family = family;
    return test_assert_true(sqlite3_open_v2("tests/tests.db", &rational_database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(rational_database, "SELECT id,left_text,right_text,left_numerator,left_denominator,comparison "
                    "FROM fraction_rational_case WHERE family=?1 ORDER BY id", -1, &rational_cases, NULL) == SQLITE_OK &&
            sqlite3_bind_int(rational_cases, 1, (int)family) == SQLITE_OK &&
            sqlite3_prepare_v2(rational_database, "SELECT operation,value FROM fraction_rational_expected "
                    "WHERE family=?1 AND id=?2 ORDER BY operation", -1, &rational_answers, NULL) == SQLITE_OK,
            __FILE__, __LINE__, "read-only original rational inputs and independent exact answers");
}

/* Every applicable operation is loaded once; numerical checks use direct slot indexing. */
static bool load_rational_expected(unsigned identity, unsigned wanted)
{
    clear_rational_expected();
    if (!test_assert_true(sqlite3_reset(rational_answers) == SQLITE_OK &&
            sqlite3_bind_int(rational_answers, 1, (int)rational_family) == SQLITE_OK &&
            sqlite3_bind_int64(rational_answers, 2, identity) == SQLITE_OK,
            __FILE__, __LINE__, "original rational identity selection"))
        return false;
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rational_answers)) == SQLITE_ROW) {
        unsigned operation = (unsigned)sqlite3_column_int(rational_answers, 0);
        const char *text = (const char *)sqlite3_column_text(rational_answers, 1);
        if (!test_assert_true(operation < sizeof(rational_expected) / sizeof(*rational_expected) &&
                !rational_expected[operation] && text, __FILE__, __LINE__, "one complete independent operation answer"))
            return false;
        rational_expected[operation] = strdup(text);
        if (!test_assert_true(rational_expected[operation] != NULL, __FILE__, __LINE__,
                "retain complete independent answer while checking the original operands"))
            return false;
        ++count;
    }
    return test_assert_true(status == SQLITE_DONE && count == wanted, __FILE__, __LINE__,
            "complete original applicable rational operation inventory");
}

static void run_rational_family(unsigned family)
{
    if (!open_rational_catalogue(family))
        return;
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rational_cases)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(rational_cases, 0);
        const char *a = (const char *)sqlite3_column_text(rational_cases, 1);
        const char *b = (const char *)sqlite3_column_text(rational_cases, 2);
        TEST_ASSERT_TRUE(identity == count && a && b, "complete original source identity and canonical values");
        bool zero_a = !strcmp(a, "0"), zero_b = !strcmp(b, "0");
        unsigned wanted = family ? 4 : 17 - 4 * zero_a - zero_b;
        if (!load_rational_expected(identity, wanted))
            return;
        rational_left = family ? num_create_from_string(a) :
            num_create_from_frac((long)sqlite3_column_int64(rational_cases, 3),
                                 (long)sqlite3_column_int64(rational_cases, 4));
        rational_right = num_create_from_string(b);
        TEST_ASSERT_TRUE(num_is_valid(rational_left) && num_is_valid(rational_right), context ? context : "fraction invariant");
        if (!family) {
            check_text(rational_left, a);
            check_text(rational_right, b);
        }
        if (family == 2 && identity % 20 == 0) {
            string_t *text = num_to_string(rational_left);
            number_t restored = num_create_from_text(text);
            TEST_ASSERT_TRUE(text && num_eq(rational_left, restored), context ? context : "fraction invariant");
            TEST_ASSERT_TRUE(fmt_scan(text, "{restored}", SCAN(restored)) && num_eq(rational_left, restored),
                    context ? context : "fraction invariant");
            string_free(text);
            num_destroy(&restored);
        }
        for (unsigned operation = 0; operation < sizeof(methods) / sizeof(*methods); ++operation) {
            unsigned kind = operation % 4;
            if (kind == 3 && zero_b)
                continue;
            consume_text(methods[operation](rational_left, rational_right), rational_expected[kind]);
        }
        int order = sqlite3_column_int(rational_cases, 5);
        if (family != 1) {
            TEST_ASSERT_TRUE(num_eq(rational_left, rational_right) == (order == 0), context ? context : "fraction invariant");
            TEST_ASSERT_TRUE(num_lt(rational_left, rational_right) == (order < 0), context ? context : "fraction invariant");
        }
        if (!family) {
            TEST_ASSERT_TRUE(num_le(rational_left, rational_right) == (order <= 0), context ? context : "fraction invariant");
            TEST_ASSERT_TRUE(num_gt(rational_left, rational_right) == (order > 0), context ? context : "fraction invariant");
            TEST_ASSERT_TRUE(num_ge(rational_left, rational_right) == (order >= 0), context ? context : "fraction invariant");
            int actual = num_cmp(rational_left, rational_right);
            TEST_ASSERT_TRUE((actual > 0) - (actual < 0) == order, context ? context : "fraction invariant");
            consume_text(num_neg(rational_left), rational_expected[4]);
            consume_text(num_abs(rational_left), rational_expected[5]);
            if (!zero_a)
                consume_text(num_inv(rational_left), rational_expected[6]);
            for (int exponent = -3; exponent <= 4; ++exponent) {
                if (exponent < 0 && zero_a)
                    continue;
                consume_text(num_pow_int(rational_left, exponent), rational_expected[10 + exponent]);
            }
            consume_text(num_ldexp(rational_left, 5), rational_expected[15]);
            consume_text(num_ldexp(rational_left, -5), rational_expected[16]);
        }
        if (family == 1) {
            check_text(rational_left, a);
            check_text(rational_right, b);
        }
        num_destroy(&rational_left);
        num_destroy(&rational_right);
        ++count;
    }
    unsigned wanted = family == 0 ? 800 : family == 1 ? 512 : 120;
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == wanted, "complete original rational source inventory");
}

static void short_component_cases(void)
{
    context = "full-word rational carries, shared denominators and cross cancellation";
    run_rational_family(1);
}

static void arithmetic_cases(void)
{
    context = "signed native fractions, mixed arithmetic and comparisons";
    run_rational_family(0);
}

static void wide_cases(void)
{
    context = "wide reduced parts, common denominators and cancellation";
    run_rational_family(2);
}

static sqlite3 *simple_database;
static sqlite3_stmt *simple_rows, *simple_answers;

static bool open_simple_catalogue(const char *query)
{
    return test_assert_true(sqlite3_open_v2("tests/tests.db", &simple_database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(simple_database, query, -1, &simple_rows, NULL) == SQLITE_OK,
            __FILE__, __LINE__, "read-only original dispatch, rounding or binomial expectations");
}

static void dispatch_cases(void)
{
    context = "every integer row with rational inputs and reusable aliases";
    NUM_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, context ? context : "fraction invariant");
    if (!open_simple_catalogue("SELECT direction,operation,value FROM fraction_dispatch_expected ORDER BY direction,operation"))
        return;
    clear_rational_expected();
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(simple_rows)) == SQLITE_ROW) {
        TEST_ASSERT_TRUE(count < 8 && sqlite3_column_int(simple_rows, 0) == (int)(count / 4) &&
                sqlite3_column_int(simple_rows, 1) == (int)(count % 4), "complete independent dispatch direction and operation");
        const char *text = (const char *)sqlite3_column_text(simple_rows, 2);
        TEST_ASSERT_TRUE(text && (rational_expected[count] = strdup(text)), "retain the exact independent dispatch answer");
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 8, "all original dispatch expectations retained");
    number_t fraction = num_create_from_frac(-5, 7);
    for (unsigned kind = NUMBER_INTEGER; kind <= NUMBER_I128; ++kind) {
        const number_backend_t *row = num_backend_for_kind((number_kind_t)kind);
        number_t integer = row->from_long(11), output = row->from_long(13);
        for (unsigned operation = 0; operation < sizeof(methods) / sizeof(*methods); ++operation) {
            consume_text(methods[operation](fraction, integer), rational_expected[operation % 4]);
            consume_text(methods[operation](integer, fraction), rational_expected[4 + operation % 4]);
        }
        TEST_ASSERT_TRUE(num_add_into(&fraction, &integer, &output), context ? context : "fraction invariant");
        check_text(output, rational_expected[0]);
        TEST_ASSERT_TRUE(num_sub_into(&output, &integer, &output), context ? context : "fraction invariant");
        check_text(output, "-5/7");
        TEST_ASSERT_TRUE(num_copy(&output, &integer), context ? context : "fraction invariant");
        check_text(output, "11");
        TEST_ASSERT_TRUE(num_copy(&output, &fraction), context ? context : "fraction invariant");
        check_text(output, "-5/7");
        num_destroy(&integer);
        num_destroy(&output);
    }
    num_destroy(&fraction);
}

static void rounding_cases(void)
{
    context = "exact floor, ceiling, halves-away and decimal rounding";
    NUM_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, context ? context : "fraction invariant");
    if (!open_simple_catalogue("SELECT id,numerator,denominator,floor_value,ceil_value,round_value "
            "FROM fraction_rounding_case ORDER BY id"))
        return;
    static number_t (*const operations[])(number_t) = {num_floor, num_ceil, num_round};
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(simple_rows)) == SQLITE_ROW) {
        TEST_ASSERT_TRUE(sqlite3_column_int(simple_rows, 0) == (int)count, "original signed rounding identity");
        number_t actual = num_create_from_frac((long)sqlite3_column_int64(simple_rows, 1),
                                                (long)sqlite3_column_int64(simple_rows, 2));
        for (unsigned operation = 0; operation < sizeof(operations) / sizeof(*operations); ++operation)
            consume_text(operations[operation](actual), (const char *)sqlite3_column_text(simple_rows, 3 + operation));
        num_destroy(&actual);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 2613, "complete original floor, ceiling and half-away inventory");
    TEST_ASSERT_TRUE(sqlite3_finalize(simple_rows) == SQLITE_OK, "release original integer-rounding cursor");
    simple_rows = NULL;
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(simple_database, "SELECT id,kind,input,places,value "
            "FROM fraction_rounding_extra_case ORDER BY id", -1, &simple_rows, NULL) == SQLITE_OK,
            "original decimal and significant-figure rounding expectations");
    count = 0;
    while ((status = sqlite3_step(simple_rows)) == SQLITE_ROW) {
        unsigned kind = (unsigned)sqlite3_column_int(simple_rows, 1);
        TEST_ASSERT_TRUE(sqlite3_column_int(simple_rows, 0) == (int)count && kind < 2, "original extra rounding identity");
        number_t input = num_create_from_string((const char *)sqlite3_column_text(simple_rows, 2));
        int places = sqlite3_column_int(simple_rows, 3);
        consume_text(kind ? num_rounds(input, places) : num_roundn(input, places),
                (const char *)sqlite3_column_text(simple_rows, 4));
        num_destroy(&input);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 6, "complete original additional rounding inventory");
}

static bool conversion_bits(int column, uint64_t *result)
{
    const char *text = (const char *)sqlite3_column_text(simple_rows, column);
    char *end = NULL;
    int saved = errno;
    errno = 0;
    unsigned long long value = text ? strtoull(text, &end, 16) : 0;
    bool valid = text && strlen(text) == 16 && end && !*end && !errno;
    errno = saved;
    if (valid)
        *result = (uint64_t)value;
    return test_assert_true(valid, __FILE__, __LINE__, "complete independent binary64 encoding");
}

static void conversion_cases(void)
{
    context = "binary64 rounding, subnormal ties and separate exponents";
    NUM_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, context ? context : "fraction invariant");
    if (!open_simple_catalogue("SELECT id,input,double_bits,mantissa_bits,exponent FROM fraction_conversion_case ORDER BY id"))
        return;
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "selected rational conversion host mode");
        unsigned count = 0;
        int status;
        while ((status = sqlite3_step(simple_rows)) == SQLITE_ROW) {
            TEST_ASSERT_TRUE(sqlite3_column_int(simple_rows, 0) == (int)count, "original rational conversion identity");
            uint64_t expected_point, expected_mantissa, actual_point, actual_mantissa;
            if (!conversion_bits(2, &expected_point) || !conversion_bits(3, &expected_mantissa))
                return;
            const char *text = (const char *)sqlite3_column_text(simple_rows, 1);
            number_t input = num_create_from_string(text);
            check_text(input, text);
            double point = num_to_double(input);
            memcpy(&actual_point, &point, sizeof(actual_point));
            long exponent = 0;
            double mantissa = num_to_double_exp(input, &exponent);
            memcpy(&actual_mantissa, &mantissa, sizeof(actual_mantissa));
            if (actual_point != expected_point || actual_mantissa != expected_mantissa)
                fprintf(stderr, "Fraction conversion case=%u mode=%u point_match=%d mantissa_match=%d\n",
                        count, mode, actual_point == expected_point, actual_mantissa == expected_mantissa);
            TEST_ASSERT_TRUE(actual_point == expected_point, context ? context : "fraction invariant");
            TEST_ASSERT_TRUE(actual_mantissa == expected_mantissa &&
                    exponent == (long)sqlite3_column_int64(simple_rows, 4), context ? context : "fraction invariant");
            check_text(input, text);
            TEST_ASSERT_TRUE(fegetround() == modes[mode], "rational conversion preserves caller host mode");
            num_destroy(&input);
            ++count;
        }
        TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 144 && sqlite3_reset(simple_rows) == SQLITE_OK,
                "complete original rational conversion stream");
    }
    TEST_ASSERT_TRUE(!fesetround(original_mode), "restore rational conversion host mode");
}

static void check_continued_binomial(number_t n, number_t k, unsigned identity)
{
    NUM_SCOPE(scope);
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    size_t saved = num_get_default_prec_bits();
    bool opened = scope && sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(database, "SELECT precision,expected FROM fraction_binomial_continuation_case WHERE id=?1",
                          -1, &row, NULL) == SQLITE_OK &&
        sqlite3_bind_int64(row, 1, identity) == SQLITE_OK && sqlite3_step(row) == SQLITE_ROW;
    bool matched = false;
    if (opened) {
        size_t precision = (size_t)sqlite3_column_int64(row, 0);
        const char *text = (const char *)sqlite3_column_text(row, 1);
        if (text && !num_set_default_prec_bits(precision)) {
            number_t actual = num_binomial(n, k);
            if (!strcmp(text, "undefined"))
                matched = num_is_nan(actual);
            else {
                number_t expected = num_create_from_string(text);
                matched = num_is_valid(actual) && num_is_valid(expected) && num_eq(actual, expected);
                if (!matched) {
                    char *observed = num_to_c_string(actual);
                    fprintf(stderr, "continued binomial id=%u actual=%s expected=%s errno=%d\n",
                            identity, observed ? observed : "<invalid>", text, errno);
                    free(observed);
                }
            }
        }
    }
    bool restored = !num_set_default_prec_bits(saved);
    bool closed = sqlite3_finalize(row) == SQLITE_OK;
    closed = sqlite3_close(database) == SQLITE_OK && closed;
    TEST_ASSERT_TRUE(opened && restored && closed && matched,
            "original fractional lower argument matches the independently widened Gamma ratio");
}

static void ownership_cases(void)
{
    context = "public replacement, fraction extraction, scopes and integer-domain rejection";
    number_t value = num_create_from_frac(5, 6), copy = num_clone(value);
    number_t alias = value;
    TEST_ASSERT_TRUE(!num_get_fraction_parts(value, &value, &alias), context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_set_frac(&value, 1, 0) == -1 && num_eq(value, copy), context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_set_from_string(&value, "2//3") == -1 && num_eq(value, copy),
        context ? context : "fraction invariant");
    string_t *embedded = string_new_with("1/2");
    const char suffix[] = {'\0', '3'};
    TEST_ASSERT_TRUE(embedded && !string_append_bytes(embedded, suffix, sizeof(suffix)),
        context ? context : "fraction invariant");
    number_t invalid_text = num_create_from_text(embedded);
    TEST_ASSERT_TRUE(!num_is_valid(invalid_text), context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_set_from_text(&value, embedded) == -1 && num_eq(value, copy),
        context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(!fmt_scan(embedded, "{value}", SCAN(value)) && num_eq(value, copy),
        context ? context : "fraction invariant");
    num_destroy(&invalid_text);
    string_free(embedded);
    number_t denominator = {0};
    TEST_ASSERT_TRUE(num_get_fraction_parts(value, &value, &denominator), context ? context : "fraction invariant");
    long n, d;
    TEST_ASSERT_TRUE(num_to_long(value, &n) && n == 5 && num_to_long(denominator, &d) && d == 6,
        context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_mul_into(&copy, &copy, &copy), context ? context : "fraction invariant");
    number_t expected = num_create_from_frac(25, 36);
    TEST_ASSERT_TRUE(num_eq(copy, expected), context ? context : "fraction invariant");
    num_destroy(&expected);
    number_t one = num_create_from_long(1);
    number_t rejected[] = {num_gcd(copy, one), num_gcd(one, copy), num_bit_and(copy, one),
                            num_bit_or(one, copy), num_bit_xor(copy, copy), number_complement(copy),
                            num_set_bit(copy, 0), num_clear_bit(copy, 0), num_toggle_bit(copy, 0),
                            num_isqrt(copy), number_shl_floor(copy, 1), number_shr_floor(copy, 1), num_lcm(copy, one),
                            num_mod(copy, one), num_mod(one, copy), num_modinv(copy, one),
                            num_modinv(one, copy), num_powmod(copy, one, one), num_powmod(one, copy, one),
                            num_powmod(one, one, copy), num_powmod_sec(copy, one, one),
                            num_powmod_sec(one, copy, one), num_powmod_sec(one, one, copy),
                            num_partition(copy),
                            num_next_prime(copy), num_prev_prime(copy)};
    for (size_t i = 0; i < sizeof(rejected) / sizeof(*rejected); ++i) {
        TEST_ASSERT_TRUE(!num_is_valid(rejected[i]), context ? context : "fraction invariant");
        num_destroy(rejected + i);
    }
    check_continued_binomial(one, copy, 7);
    TEST_ASSERT_TRUE(!num_is_prime(copy) && num_prove_prime(copy) == NUMBER_PRIMALITY_UNKNOWN,
        context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_factors(copy) == NULL, context ? context : "fraction invariant");
    number_t quotient = num_create_from_long(11), remainder = num_create_from_long(13);
    TEST_ASSERT_TRUE(num_divmod(copy, one, &quotient, &remainder) == -1, context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_to_long(quotient, &n) && n == 11 && num_to_long(remainder, &d) && d == 13,
        context ? context : "fraction invariant");
    number_t coefficient = num_create_from_long(17);
    TEST_ASSERT_TRUE(num_gcdext(copy, one, &quotient, &remainder, &coefficient) == -1, context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_to_long(quotient, &n) && n == 11 && num_to_long(remainder, &d) && d == 13,
        context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_to_long(coefficient, &n) && n == 17, context ? context : "fraction invariant");
    num_destroy(&quotient);
    num_destroy(&remainder);
    num_destroy(&coefficient);
    num_random_t *random = num_random_new(17);
    TEST_ASSERT_TRUE(random != NULL, context ? context : "fraction invariant");
    number_t rejected_random = num_random_below(random, copy);
    TEST_ASSERT_TRUE(!num_is_valid(rejected_random), context ? context : "fraction invariant");
    num_random_free(random);
    num_destroy(&one);
    num_destroy(&value);
    num_destroy(&copy);
    num_destroy(&denominator);
    number_t retained = {0};
    {
        NUM_SCOPE(scope);
        TEST_ASSERT_TRUE(scope != NULL, context ? context : "fraction invariant");
        number_t a = num_create_from_frac(7, 13), b = num_create_from_string("17/19");
        number_t product = num_mul(a, b);
        retained = num_scope_detach(product);
        num_destroy(&a);
    }
    string_t *text = string_new_with("119/247");
    number_t parsed = num_create_from_text(text);
    TEST_ASSERT_TRUE(num_eq(parsed, retained), context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(!num_set_from_text(&retained, text) && num_eq(retained, parsed),
            context ? context : "fraction invariant");
    string_t *rendered = num_to_string(retained);
    TEST_ASSERT_TRUE(rendered && !strcmp(string_c_str(rendered), "¹¹⁹⁄₂₄₇"), context ? context : "fraction invariant");
    string_free(rendered);
    string_free(text);
    num_destroy(&parsed);
    num_destroy(&retained);
}

static void unicode_cases(void)
{
    context = "Unicode fraction input, malformed encoding and exact text round trips";
    static const struct {const char *input; const char *canonical;} cases[] = {
        {"¼", "1/4"}, {"½", "1/2"}, {"¾", "3/4"}, {"⅐", "1/7"}, {"⅑", "1/9"}, {"⅒", "1/10"},
        {"⅓", "1/3"}, {"⅔", "2/3"}, {"⅕", "1/5"}, {"⅖", "2/5"}, {"⅗", "3/5"}, {"⅘", "4/5"},
        {"⅙", "1/6"}, {"⅚", "5/6"}, {"⅛", "1/8"}, {"⅜", "3/8"}, {"⅝", "5/8"}, {"⅞", "7/8"},
        {"↉", "0"}, {"-⅔", "-2/3"}, {"+⅚", "5/6"}, {"¹⁷⁄₆", "17/6"}, {"¹⁷/₆", "17/6"},
        {"-²⁴⁄₁₈", "-4/3"}, {"−²⁄₃", "-2/3"}, {"⁺²⁄₃", "2/3"}, {"⁻²⁄₃", "-2/3"},
        {"¹²³⁴⁵⁶⁷⁸⁹⁰⁄₁₇", "1234567890/17"}, {"⁰⁄₉", "0"},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        number_t value = num_create_from_string(cases[i].input);
        char *canonical = num_to_c_string(value);
        TEST_ASSERT_TRUE(canonical && !strcmp(canonical, cases[i].canonical), context ? context : "fraction invariant");
        free(canonical);
        string_t *text = num_to_string(value);
        number_t restored = num_create_from_text(text);
        TEST_ASSERT_TRUE(num_eq(value, restored), context ? context : "fraction invariant");
        TEST_ASSERT_TRUE(!num_set_from_text(&restored, text), context ? context : "fraction invariant");
        string_free(text);
        num_destroy(&value);
        num_destroy(&restored);
    }
    const char *invalid[] = {"⅔x", "¹⁄₀", "¹/₀", "¹⁷⁄", "⁄₆", "¹⁄₂⁄₃", "¹/2", "1/₂",
                             "\xc2", "\xe2\x81", "\xe2\x81\xff", "\xc0\xbd", "⅟", "⁺"};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i) {
        number_t value = num_create_from_string(invalid[i]);
        TEST_ASSERT_TRUE(!num_is_valid(value), context ? context : "fraction invariant");
        num_destroy(&value);
    }
    number_t a = num_create_from_long(11), b = num_create_from_long(13);
    int last = 17;
    string_t *input = string_new_with("⅔;-¹⁷⁄₆;19");
    TEST_ASSERT_TRUE(fmt_scan(input, "{a};{b};{last}", SCAN(a), SCAN(b), SCAN(last)) && last == 19,
        context ? context : "fraction invariant");
    number_t two_thirds = num_create_from_frac(2, 3), minus = num_create_from_frac(-17, 6);
    TEST_ASSERT_TRUE(num_eq(a, two_thirds) && num_eq(b, minus), context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(!fmt_scan("⅚;½;bad", "{a};{b};{last}", SCAN(a), SCAN(b), SCAN(last)),
        context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_eq(a, two_thirds) && num_eq(b, minus) && last == 19, context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(!fmt_scan("⅚;¹⁄₀;20", "{a};{b};{last}", SCAN(a), SCAN(b), SCAN(last)),
        context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(num_eq(a, two_thirds) && num_eq(b, minus) && last == 19, context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(!fmt_scan("⅔", "{a:x}", SCAN(a)) && fmt_last_error()->code == FMT_ERROR_TYPE,
        context ? context : "fraction invariant");
    TEST_ASSERT_TRUE(!fmt_scan("⅔;⅚", "{a};{other}", SCAN(a), SCAN(other, a)), context ? context : "fraction invariant");
    string_free(input);
    num_destroy(&a);
    num_destroy(&b);
    num_destroy(&two_thirds);
    num_destroy(&minus);
}

static sqlite3 *domain_database;
static sqlite3_stmt *domain_requests, *domain_expected;
static number_t domain_input, domain_modulus, domain_result;

static int fraction_saved_rounding;

static bool setup_fraction_case(void)
{
    fraction_saved_rounding = fegetround();
    return test_assert_true(fraction_saved_rounding != -1, __FILE__, __LINE__, "original fraction host rounding mode");
}

static bool teardown_fraction_case(void)
{
    num_destroy(&kernel_gcd);
    for (unsigned i = 0; i < 2; ++i) {
        free(kernel_source_words[i]);
        kernel_source_words[i] = NULL;
    }
    for (unsigned i = 0; i < 7; ++i) {
        free(kernel_answer_words[i]);
        kernel_answer_words[i] = NULL;
    }
    free(kernel_dividend_words);
    kernel_dividend_words = NULL;
    int kernel_rows_status = sqlite3_finalize(kernel_rows), kernel_answers_status = sqlite3_finalize(kernel_answers);
    int kernel_dividends_status = sqlite3_finalize(kernel_dividends);
    kernel_rows = kernel_answers = kernel_dividends = NULL;
    int kernel_closed = sqlite3_close(kernel_database);
    kernel_database = NULL;
    int simple_rows_status = sqlite3_finalize(simple_rows), simple_answers_status = sqlite3_finalize(simple_answers);
    simple_rows = simple_answers = NULL;
    int simple_closed = sqlite3_close(simple_database);
    simple_database = NULL;
    num_destroy(&rational_left);
    num_destroy(&rational_right);
    clear_rational_expected();
    int rational_cases_status = sqlite3_finalize(rational_cases), rational_answers_status = sqlite3_finalize(rational_answers);
    rational_cases = rational_answers = NULL;
    int rational_closed = sqlite3_close(rational_database);
    rational_database = NULL;
    num_destroy(&domain_result);
    num_destroy(&domain_input);
    num_destroy(&domain_modulus);
    int requests_status = sqlite3_finalize(domain_requests), expected_status = sqlite3_finalize(domain_expected);
    domain_requests = domain_expected = NULL;
    int closed = sqlite3_close(domain_database);
    domain_database = NULL;
    return test_assert_true(requests_status == SQLITE_OK && expected_status == SQLITE_OK && closed == SQLITE_OK &&
            rational_cases_status == SQLITE_OK && rational_answers_status == SQLITE_OK && rational_closed == SQLITE_OK &&
            simple_rows_status == SQLITE_OK && simple_answers_status == SQLITE_OK && simple_closed == SQLITE_OK &&
            kernel_rows_status == SQLITE_OK && kernel_answers_status == SQLITE_OK &&
            kernel_dividends_status == SQLITE_OK && kernel_closed == SQLITE_OK && !fesetround(fraction_saved_rounding),
            __FILE__, __LINE__, "release fraction domain observations and independent fixture cursors");
}

TEST_FIXTURE_SETUP(setup_fraction_case);
TEST_FIXTURE_TEARDOWN(teardown_fraction_case);

static bool select_domain_expected(unsigned operation)
{
    return test_assert_true(sqlite3_step(domain_expected) == SQLITE_ROW &&
            sqlite3_column_int(domain_expected, 0) == (int)operation,
            __FILE__, __LINE__, "original domain operation and independent expected answer");
}

static bool compare_domain_result(unsigned operation)
{
    if (!select_domain_expected(operation))
        return false;
    bool valid = sqlite3_column_int(domain_expected, 1);
    bool matched = num_is_valid(domain_result) == valid;
    if (matched && valid && operation != 7) {
        char *literal = num_to_c_string(domain_result);
        const char *expected = (const char *)sqlite3_column_text(domain_expected, 2);
        matched = literal && expected && !strcmp(literal, expected);
        free(literal);
    }
    num_destroy(&domain_result);
    return test_assert_true(matched, __FILE__, __LINE__, context ? context : "fraction invariant");
}

static void integer_domain_parity_cases(void)
{
    context = "native exact-integer eligibility versus valid non-integral fractions";
    static number_t (*const unary[])(number_t) = {
        num_partition, num_next_prime, num_prev_prime, num_isqrt
    };
    static number_t (*const binary[])(number_t, number_t) = {num_gcd, num_lcm, num_modinv};
    TEST_ASSERT_TRUE(sqlite3_open_v2("tests/tests.db", &domain_database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(domain_database, "SELECT id,input FROM fraction_integer_domain_case ORDER BY id",
                    -1, &domain_requests, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(domain_database, "SELECT operation,valid,integer_value "
                    "FROM fraction_integer_domain_expected WHERE id=?1 ORDER BY operation",
                    -1, &domain_expected, NULL) == SQLITE_OK, "read-only original fraction domain cases");
    domain_modulus = num_create_from_long(3);
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(domain_requests)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(domain_requests, 0);
        TEST_ASSERT_TRUE(identity == count && sqlite3_reset(domain_expected) == SQLITE_OK &&
                sqlite3_bind_int64(domain_expected, 1, identity) == SQLITE_OK, "original signed domain input identity");
        domain_input = num_create_from_string((const char *)sqlite3_column_text(domain_requests, 1));
        TEST_ASSERT_TRUE(num_is_valid(domain_input), "complete original signed fraction input");
        for (unsigned operation = 0; operation < sizeof(unary) / sizeof(*unary); ++operation) {
            domain_result = unary[operation](domain_input);
            if (!compare_domain_result(operation))
                return;
        }
        for (unsigned operation = 0; operation < sizeof(binary) / sizeof(*binary); ++operation) {
            domain_result = binary[operation](domain_input, domain_modulus);
            if (!compare_domain_result(operation + 4))
                return;
        }
        domain_result = num_mod(domain_input, domain_modulus);
        if (!compare_domain_result(7))
            return;
        const number_t arguments[][3] = {
            {domain_input, domain_modulus, domain_modulus},
            {domain_modulus, domain_input, domain_modulus},
            {domain_modulus, domain_modulus, domain_input}
        };
        for (unsigned operation = 0; operation < sizeof(arguments) / sizeof(*arguments); ++operation) {
            domain_result = num_powmod(arguments[operation][0], arguments[operation][1], arguments[operation][2]);
            if (!compare_domain_result(operation + 8))
                return;
        }
        if (!select_domain_expected(11))
            return;
        TEST_ASSERT_TRUE(num_is_prime(domain_input) == sqlite3_column_int(domain_expected, 2),
                context ? context : "fraction invariant");
        if (!select_domain_expected(12))
            return;
        TEST_ASSERT_TRUE((int)num_prove_prime(domain_input) == sqlite3_column_int(domain_expected, 2),
                context ? context : "fraction invariant");
        TEST_ASSERT_TRUE(sqlite3_step(domain_expected) == SQLITE_DONE, "all thirteen original domain operations retained");
        num_destroy(&domain_input);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 4, "complete original signed fraction domain inventory");
    num_destroy(&domain_modulus);
}

static void binomial_cases(void)
{
    context = "generalised exact binomial with rational upper argument and integral lower argument";
    NUM_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, context ? context : "fraction invariant");
    if (!open_simple_catalogue("SELECT id,input FROM fraction_binomial_case ORDER BY id"))
        return;
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(simple_database, "SELECT k,value FROM fraction_binomial_expected "
            "WHERE id=?1 ORDER BY k<0,k", -1, &simple_answers, NULL) == SQLITE_OK, "independent binomial recurrence answers");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(simple_rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(simple_rows, 0);
        TEST_ASSERT_TRUE(identity == count && sqlite3_reset(simple_answers) == SQLITE_OK &&
                sqlite3_bind_int64(simple_answers, 1, identity) == SQLITE_OK, "original generalised-binomial source identity");
        number_t n = num_create_from_string((const char *)sqlite3_column_text(simple_rows, 1));
        unsigned steps = 0;
        int next;
        while ((next = sqlite3_step(simple_answers)) == SQLITE_ROW) {
            long expected_k = steps < 25 ? (long)steps : -1L;
            long k_value = (long)sqlite3_column_int64(simple_answers, 0);
            TEST_ASSERT_TRUE(steps < 26 && k_value == expected_k, "original positive then negative lower arguments");
            number_t k = num_create_from_long(k_value);
            consume_text(num_binomial(n, k), (const char *)sqlite3_column_text(simple_answers, 1));
            num_destroy(&k);
            ++steps;
        }
        TEST_ASSERT_TRUE(next == SQLITE_DONE && steps == 26, "all original positive and negative binomial answers retained");
        number_t fractional = num_create_from_frac(1, 2);
        check_continued_binomial(n, fractional, identity);
        num_destroy(&fractional);
        num_destroy(&n);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 7, "complete original rational binomial source inventory");
    number_t n = num_create_from_frac(1, 2);
    number_t huge = num_create_from_string("340282366920938463463374607431768211456");
    number_t rejected = num_binomial(n, huge);
    TEST_ASSERT_TRUE(!num_is_valid(rejected) && errno == EOVERFLOW, context ? context : "fraction invariant");
    num_destroy(&rejected);
    num_destroy(&huge);
    char limit[sizeof(unsigned long) * 3 + 1];
    int written = snprintf(limit, sizeof(limit), "%lu", ULONG_MAX);
    TEST_ASSERT_TRUE(written > 0 && (size_t)written < sizeof(limit), "complete original unsigned-long boundary");
    huge = num_create_from_string(limit);
    rejected = num_binomial(n, huge);
    TEST_ASSERT_TRUE(!num_is_valid(rejected) && errno == EOVERFLOW, context ? context : "fraction invariant");
    num_destroy(&rejected);
    num_destroy(&huge);
    num_destroy(&n);
}

/* Preserve each existing family as a separately reported ordinary regression case. */
int tests_main(void)
{
    TEST_SECTION("Public Number fractions");
    TEST_RUN_IN_GROUP(arithmetic_cases, tests, "number,fractions,arithmetic");
    TEST_RUN_IN_GROUP(short_component_cases, tests, "number,fractions,components");
    TEST_RUN_IN_GROUP(capture_kernel_cases, tests, "number,fractions,capture");
    TEST_RUN_IN_GROUP(owning_division_cases, tests, "number,fractions,owning_division");
    TEST_RUN_IN_GROUP(owning_division_failures, tests, "number,fractions,owning_division_failure");
    TEST_RUN_IN_GROUP(wide_cases, tests, "number,fractions,wide");
    TEST_RUN_IN_GROUP(dispatch_cases, tests, "number,fractions,dispatch");
    TEST_RUN_IN_GROUP(rounding_cases, tests, "number,fractions,rounding");
    TEST_RUN_IN_GROUP(conversion_cases, tests, "number,fractions,conversion");
    TEST_RUN_IN_GROUP(ownership_cases, tests, "number,fractions,ownership");
    TEST_RUN_IN_GROUP(unicode_cases, tests, "number,fractions,unicode");
    TEST_RUN_IN_GROUP(integer_domain_parity_cases, tests, "number,fractions,domains");
    TEST_RUN_IN_GROUP(binomial_cases, tests, "number,fractions,binomial");
    return TEST_EXIT_CODE();
}
