/**
 * @file test_number2_dms.c
 * @brief Native sexagesimal presentation checks with independently persisted complete expectations.
 *
 * The original degree, radian, signed-zero, Cartesian-axis and carry fixtures run in all four host
 * rounding modes. Optional reference generation captures decimal sources independently and requires
 * two wider budgets to agree; ordinary tests read only the stored answers. Stateful cases retain
 * source precision, named cancellation, range failures and typed presentation checks. Case teardown
 * releases strings and database cursors and restores the caller's precision and host mode.
 */
#include <errno.h>
#include <fenv.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static string_t *texts[3];
static size_t saved_precision;
static int saved_mode;

static bool setup_case(void)
{
    saved_precision = num2_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original caller host mode");
}

static bool teardown_case(void)
{
    for (unsigned i = 0; i < 3; ++i) {
        string_free(texts[i]);
        texts[i] = NULL;
    }
    int finalised = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    return test_assert_true(finalised == SQLITE_OK && closed == SQLITE_OK &&
            !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode), __FILE__, __LINE__,
            "release DMS fixtures and restore caller context");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static number2_t literal(const char *source)
{
    number2_t result = {0};
    if (source && *source == '@')
        num2_constant_value(source + 1, &result);
    else if (source)
        result = num2_create_from_string(source);
    return result;
}

static void fixtures(int mode)
{
    TEST_ASSERT_TRUE(!fesetround(mode), "original external host rounding direction");
    TEST_ASSERT_TRUE(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "existing persistent angle database");
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(database,
            "SELECT c.id,c.bits,c.real,c.imaginary,c.radians,c.places,c.expected,c.domain_error,r.expected "
            "FROM dms_case c LEFT JOIN dms_reference_expected r ON r.id=c.id "
            "WHERE (?1=0 OR c.id=?2) ORDER BY c.id", -1, &rows, NULL) == SQLITE_OK,
            "original identities and independent complete DMS answers");
    const char *only = getenv("NUMBER2_DMS_CASE");
    unsigned selected = only ? (unsigned)strtoul(only, NULL, 10) : 0;
    TEST_ASSERT_TRUE(sqlite3_bind_int(rows, 1, only != NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 2, selected) == SQLITE_OK, "retain the original isolated identity selector");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        NUM2_SCOPE(scope);
        TEST_ASSERT_TRUE(scope != NULL, "ordinary source ownership scope");
        unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
        size_t bits = (size_t)sqlite3_column_int64(rows, 1);
        TEST_ASSERT_TRUE(!num2_set_default_prec_bits(bits), "original angle precision");
        number2_t real = literal((const char *)sqlite3_column_text(rows, 2)), imaginary = {0}, angle = real;
        TEST_ASSERT_TRUE(num2_is_valid(real), "original scalar angle");
        if (sqlite3_column_type(rows, 3) != SQLITE_NULL) {
            imaginary = literal((const char *)sqlite3_column_text(rows, 3));
            TEST_ASSERT_TRUE(num2_is_valid(imaginary), "original Cartesian coordinate");
            angle = num2_create_from_parts(real, imaginary);
        }
        number2_t before = num2_clone(angle);
        int places = sqlite3_column_int(rows, 5);
        bool radians = sqlite3_column_int(rows, 4) != 0, failure = sqlite3_column_int(rows, 7) != 0;
        errno = 0;
        texts[0] = num2_to_dms(angle, radians, places);
        if (failure) {
            TEST_ASSERT_TRUE(!texts[0] && errno == EINVAL, "original invalid angle or places rejected");
            TEST_ASSERT_TRUE(sqlite3_column_type(rows, 8) == SQLITE_NULL, "invalid inputs have no numerical expectation");
        } else {
            const char *existing = (const char *)sqlite3_column_text(rows, 6);
            const char *reference = (const char *)sqlite3_column_text(rows, 8);
            if (!texts[0] || !reference || strcmp(string_c_str(texts[0]), reference))
                fprintf(stderr, "DMS case=%u mode=%d expected=[%s] actual=[%s]\n", identity, mode,
                        reference ? reference : "<missing>", texts[0] ? string_c_str(texts[0]) : "<invalid>");
            TEST_ASSERT_TRUE(texts[0] && reference && !strcmp(string_c_str(texts[0]), reference),
                    "two independently agreeing stored references match all output bytes");
            TEST_ASSERT_TRUE(!existing || !strcmp(existing, reference), "original literal answer remains unchanged");
            if (radians && places <= 10000) {
                char specification[64];
                int written = snprintf(specification, sizeof(specification), "{angle:.%ddms}", places);
                TEST_ASSERT_TRUE(written > 0 && (size_t)written < sizeof(specification), "complete typed specification");
                texts[1] = places < 0 ? fmt_string("{angle:dms}", FMT(angle)) : fmt_string(specification, FMT(angle));
                TEST_ASSERT_TRUE(texts[1] && !strcmp(string_c_str(texts[1]), reference), "typed radian presentation");
            }
        }
        TEST_ASSERT_TRUE(num2_eq(angle, before) && num2_get_default_prec_bits() == bits && fegetround() == mode,
                "source owner, precision and external host mode remain unchanged");
        string_free(texts[0]);
        string_free(texts[1]);
        texts[0] = texts[1] = NULL;
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (only ? 1u : 38u), "complete original selected angle inventory");
}

static void nearest_mode(void)
{
    fixtures(FE_TONEAREST);
}

static void downward_mode(void)
{
    fixtures(FE_DOWNWARD);
}

static void upward_mode(void)
{
    fixtures(FE_UPWARD);
}

static void toward_zero_mode(void)
{
    fixtures(FE_TOWARDZERO);
}

static void source_precision(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope && !fesetround(FE_TOWARDZERO) && !num2_set_default_prec_bits(53),
            "original post-catalogue source precision and host mode");
    number2_t point = num2_create_from_string("3.141592653589793"), original = num2_clone(point);
    TEST_ASSERT_TRUE(num2_is_valid(point) && !num2_constant_name(point), "ordinary point has no named identity");
    texts[0] = num2_to_dms(point, true, 30);
    TEST_ASSERT_TRUE(!num2_set_default_prec_bits(512), "raise only the construction default");
    texts[1] = num2_to_dms(point, true, 30);
    texts[2] = num2_to_dms(NUM2_PI, true, 30);
    TEST_ASSERT_TRUE(texts[0] && texts[1] && texts[2] && !strcmp(string_c_str(texts[0]), string_c_str(texts[1])) &&
            strcmp(string_c_str(texts[1]), string_c_str(texts[2])),
            "ordinary digits persist and named cancellation remains distinct");
    TEST_ASSERT_TRUE(num2_eq(point, original) && num2_get_prec_bits(point) == 53 && num2_get_default_prec_bits() == 512,
            "presentation preserves stored source and newer default");
}

static void range_and_typed_output(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope && !fesetround(FE_TOWARDZERO) && !num2_set_default_prec_bits(512),
            "original range and presentation context");
    number2_t one = num2_create_from_double(1.0), huge = num2_ldexp(one, 1048577), tiny = num2_ldexp(one, -1048577);
    TEST_ASSERT_TRUE(num2_is_valid(huge) && num2_is_valid(tiny), "compact exponent boundary fixtures");
    errno = 0;
    texts[0] = num2_to_dms(huge, false, 0);
    TEST_ASSERT_TRUE(!texts[0] && errno == EOVERFLOW, "large exponent fails before exact expansion");
    errno = 0;
    texts[0] = num2_to_dms(tiny, true, 0);
    TEST_ASSERT_TRUE(!texts[0] && errno == EOVERFLOW, "small exponent follows the original resource bound");
    errno = 0;
    texts[0] = num2_to_dms((number2_t){0}, false, 0);
    TEST_ASSERT_TRUE(!texts[0] && errno == EINVAL, "invalid source rejected");
    errno = 0;
    texts[0] = num2_to_dms(NUM2_ZERO, false, 100001);
    TEST_ASSERT_TRUE(!texts[0] && errno == EINVAL, "zero shortcut retains place validation");
    number2_t angle = NUM2_PI;
    texts[0] = fmt_string("{angle:mask:dms}", FMT(angle));
    texts[1] = fmt_string("{angle:>20dms}", FMT(angle));
    TEST_ASSERT_TRUE(texts[0] && !strcmp(string_c_str(texts[0]), "32354"), "explicit spreadsheet date mask");
    TEST_ASSERT_TRUE(texts[1] && !strcmp(string_c_str(texts[1]), "          180°00′00″"),
            "native suffix with character alignment");
}

/* Preserve every original host-mode and stateful family in the sequential native harness. */
int tests_main(void)
{
    TEST_SECTION("Number2 degree, minute and second presentation");
    TEST_RUN_IN_GROUP(nearest_mode, tests, "number2,dms,nearest");
    TEST_RUN_IN_GROUP(downward_mode, tests, "number2,dms,downward");
    TEST_RUN_IN_GROUP(upward_mode, tests, "number2,dms,upward");
    TEST_RUN_IN_GROUP(toward_zero_mode, tests, "number2,dms,toward_zero");
    if (!getenv("NUMBER2_DMS_CASE")) {
        TEST_RUN_IN_GROUP(source_precision, tests, "number2,dms,precision");
        TEST_RUN_IN_GROUP(range_and_typed_output, tests, "number2,dms,range");
    }
    return TEST_EXIT_CODE();
}
