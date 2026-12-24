/**
 * @file test_binary64.c
 * @brief Native MARS binary64 conversion boundaries and independent complete source captures.
 *
 * Catalogue rows retain source literals, binary scaling and exact expected encodings. Persisted
 * independently generated neighbours check normal, subnormal and overflow rounding. Stateful
 * compact extreme exponents, named snapshots and Cartesian axes verify ownership and host-mode
 * preservation without memory instrumentation or a runtime numerical oracle. Reference generation
 * remains an explicit optional utility and never creates fixtures merely by building or launching.
 */
#include <errno.h>
#include <fenv.h>
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_harness.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static unsigned selected;
static unsigned wanted;
static sqlite3 *database;
static sqlite3_stmt *statement;
static uint64_t *source_words;
static size_t saved_precision;
static int saved_mode;
static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};

static bool setup_case(void)
{
    saved_precision = num2_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original host rounding mode");
}

static bool teardown_case(void)
{
    free(source_words);
    source_words = NULL;
    int finalized = sqlite3_finalize(statement);
    statement = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release conversion fixtures and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static bool open_rows(const char *query)
{
    const char *path = getenv("NUMBER2_BINARY64_DATABASE");
    return sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
           sqlite3_prepare_v2(database, query, -1, &statement, NULL) == SQLITE_OK;
}

static bool expected_encoding(int column, uint64_t *output)
{
    const char *text = (const char *)sqlite3_column_text(statement, column);
    if (!text || strlen(text) != 16)
        return false;
    char *end;
    errno = 0;
    uint64_t bits = strtoull(text, &end, 16);
    if (errno == ERANGE || *end)
        return false;
    *output = bits;
    return true;
}

static uint64_t encoding(double value)
{
    uint64_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static void check(number2_t source, uint64_t expected)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary conversion lifetime scope");
    TEST_ASSERT_TRUE(num2_is_valid(source), "valid original source");
    number2_t before = num2_clone(source);
    TEST_ASSERT_TRUE(num2_is_valid(before), "independent source snapshot");
    size_t precision = num2_get_default_prec_bits();
    int original_mode = fegetround();
    for (unsigned mode = 0; mode < 4; ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "select host rounding direction");
        double actual = num2_to_double(source);
        if (encoding(actual) != expected)
            fprintf(stderr, "conversion case=%u got=%016" PRIx64 " expected=%016" PRIx64 " mode=%d\n",
                    selected, encoding(actual), expected, modes[mode]);
        TEST_ASSERT_TRUE(encoding(actual) == expected, "nearest-even binary64 encoding independent of host mode");
        TEST_ASSERT_TRUE(fegetround() == modes[mode] && num2_get_default_prec_bits() == precision,
                "conversion preserves host mode and precision default");
        TEST_ASSERT_TRUE(num2_eq(source, before), "conversion preserves original numerical storage");
    }
    TEST_ASSERT_TRUE(!fesetround(original_mode), "restore host rounding direction");
    num2_destroy(&before);
}

static void catalogue(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL && open_rows("SELECT id,precision,real,shift,expected FROM binary64_case "
                                               "WHERE (?1=0 OR id=?1) ORDER BY id") &&
            sqlite3_bind_int64(statement, 1, wanted) == SQLITE_OK, "select persistent conversion fixtures");
    size_t original_precision = num2_get_default_prec_bits();
    unsigned rows = 0;
    int status;
    while ((status = sqlite3_step(statement)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int64(statement, 0);
        size_t precision = (size_t)sqlite3_column_int64(statement, 1);
        const char *text = (const char *)sqlite3_column_text(statement, 2);
        int shift = sqlite3_column_int(statement, 3);
        uint64_t expected = 0;
        TEST_ASSERT_TRUE(expected_encoding(4, &expected), "independently recorded IEEE encoding");
        TEST_ASSERT_TRUE(!num2_set_default_prec_bits(precision), "select recorded capture precision");
        number2_t original = num2_create_from_string(text);
        number2_t source = shift ? num2_ldexp(original, shift) : num2_clone(original);
        check(source, expected);
        num2_destroy(&original); num2_destroy(&source);
        ++rows;
    }
    TEST_ASSERT_TRUE(rows == (wanted ? 1 : 38) && status == SQLITE_DONE, "all selected persistent cases inspected");
    TEST_ASSERT_TRUE(!num2_set_default_prec_bits(original_precision), "restore construction precision");
}

static void independent_sources(void)
{
    selected = 1000;
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL && open_rows("SELECT id,precision,significand,scale,negative,expected "
                                               "FROM binary64_source_expected ORDER BY id"),
            "read-only independently captured original source-neighbour stream");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(statement)) == SQLITE_ROW) {
        test_root_dyadic_t source = {0};
        size_t precision = (size_t)sqlite3_column_int64(statement, 1);
        uint64_t expected = 0;
        TEST_ASSERT_TRUE((unsigned)sqlite3_column_int(statement, 0) == count + 1 && precision &&
                test_root_dyadic_load_hex(statement, 2, &source_words, &source) && expected_encoding(5, &expected),
                "complete retained neighbour identity, physical budget, source words and independent encoding");
        number2_t value = num2_float_publish(numf_from_words(source.words, source.count, source.scale,
                                                            source.negative, precision));
        TEST_ASSERT_TRUE(test_numeric_dyadic_matches(value, precision, source), "every independently captured source bit");
        check(value, expected);
        num2_destroy(&value);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 648, "complete original source-neighbour inventory");
}

static void compact_exponents(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary extreme-exponent lifetime scope");
    selected = 1001;
    static const int64_t scales[] = {INT64_MIN, -1075, INT64_MAX};
    uint64_t magnitude = 1;
    for (unsigned i = 0; i < 3; ++i) {
        for (unsigned negative = 0; negative < 2; ++negative) {
            numf_t *finite = numf_from_words(&magnitude, 1, scales[i], negative, 128);
            number2_t value = num2_float_publish(finite);
            uint64_t expected = (negative ? UINT64_C(1) << 63 : 0) |
                (i == 2 ? UINT64_C(0x7ff0000000000000) : 0);
            check(value, expected);
            num2_destroy(&value);
        }
    }
}

static void named_sources(void)
{
    selected = 1002;
    size_t original_precision = num2_get_default_prec_bits();
    TEST_ASSERT_TRUE(open_rows("SELECT id,precision,expected FROM binary64_named_expected ORDER BY id"),
            "read-only ordered independent named-precision generations");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(statement)) == SQLITE_ROW) {
        uint64_t expected = 0;
        size_t precision = (size_t)sqlite3_column_int64(statement, 1);
        TEST_ASSERT_TRUE((unsigned)sqlite3_column_int(statement, 0) == count + 1 && expected_encoding(2, &expected) &&
                !num2_set_default_prec_bits(precision), "select retained named precision generation and encoding");
        check(NUM2_PI, expected);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 5, "all ordered growth and short-budget named generations");
    TEST_ASSERT_TRUE(!num2_set_default_prec_bits(original_precision), "restore named precision policy");
}

static void cartesian_and_invalid(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary Cartesian conversion lifetime scope");
    selected = 1003;
    TEST_ASSERT_TRUE(isnan(num2_to_double((number2_t){0})), "invalid conversion returns NaN");
    number2_t real = num2_create_from_double(-0.0), zero = num2_create_from_double(0.0);
    number2_t axial = num2_create_from_parts(real, zero);
    check(axial, UINT64_C(0x8000000000000000));
    num2_destroy(&axial);
    axial = num2_create_from_parts(num2_create_from_frac(1, 3), zero);
    check(axial, UINT64_C(0x3fd5555555555555));
    number2_t nonreal = num2_create_from_parts(real, NUM2_ONE);
    TEST_ASSERT_TRUE(isnan(num2_to_double(nonreal)) && errno == EDOM, "non-real conversion rejects imaginary loss");
    num2_destroy(&nonreal); num2_destroy(&axial); num2_destroy(&real); num2_destroy(&zero);
}

static void native_patterns(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary native-pattern lifetime scope");
    selected = 1004;
    uint64_t state = UINT64_C(0x4d41525362797465);
    for (unsigned i = 0; i < 1024; ++i) {
        state ^= state << 13; state ^= state >> 7; state ^= state << 17;
        if (((state >> 52) & 2047) == 2047) continue;
        double original;
        memcpy(&original, &state, sizeof(original));
        number2_t value = num2_create_from_double(original);
        check(value, state);
        num2_destroy(&value);
    }
}

static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select an original nonzero binary64 selector"); }

/* Ordinary conversion checks are independently selectable before the synchronised README programmes. */
int tests_main(void)
{
    const char *selector = getenv("NUMBER2_BINARY64_CASE");
    bool valid = true;
    if (selector) {
        char *end = NULL;
        unsigned long parsed = strtoul(selector, &end, 10);
        valid = *selector && end && !*end && parsed && parsed <= 1004;
        wanted = (unsigned)parsed;
    }
    TEST_SECTION("Native binary64 boundaries, named values and interchange");
    if (!valid) {
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number2,binary64,isolated");
        return TEST_EXIT_CODE();
    }
    if (!wanted || wanted < 1000)
        TEST_RUN_IN_GROUP(catalogue, tests, "number2,binary64,catalogue");
    if (!wanted || wanted == 1000)
        TEST_RUN_IN_GROUP(independent_sources, tests, "number2,binary64,neighbours");
    if (!wanted || wanted == 1001)
        TEST_RUN_IN_GROUP(compact_exponents, tests, "number2,binary64,exponents");
    if (!wanted || wanted == 1002)
        TEST_RUN_IN_GROUP(named_sources, tests, "number2,binary64,named");
    if (!wanted || wanted == 1003)
        TEST_RUN_IN_GROUP(cartesian_and_invalid, tests, "number2,binary64,Cartesian");
    if (!wanted || wanted == 1004)
        TEST_RUN_IN_GROUP(native_patterns, tests, "number2,binary64,patterns");
    return TEST_EXIT_CODE();
}
