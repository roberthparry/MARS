/**
 * @file test_number2_printf.c
 * @brief Native printf, bounded-output, independent decimal-rounding and typography regressions.
 *
 * The original catalogue runs in all four host modes. Complete persisted MPFR roundings preserve
 * ordinary source precision and named identities, while established exact typography remains a
 * separate stored expectation. Stateful checks retain variadic arguments, length queries, truncation,
 * failure preservation and stdout output. Ordinary tests call no reference numerical implementation;
 * fixture teardown restores host context and stream state even when an assertion returns early.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <sqlite3.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows, *answers;
static string_t *texts[2];
static FILE *capture;
static int saved_stdout = -1, saved_mode;
static size_t saved_precision;

static bool setup_case(void)
{
    saved_precision = num2_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original printf host mode");
}

static bool teardown_case(void)
{
    bool stream_ok = true;
    if (saved_stdout >= 0) {
        int flushed = fflush(stdout), restored = dup2(saved_stdout, STDOUT_FILENO);
        stream_ok = flushed == 0 && restored >= 0;
        if (close(saved_stdout))
            stream_ok = false;
        saved_stdout = -1;
    }
    if (capture && fclose(capture))
        stream_ok = false;
    capture = NULL;
    for (unsigned i = 0; i < 2; ++i) {
        string_free(texts[i]);
        texts[i] = NULL;
    }
    int finalised_rows = sqlite3_finalize(rows), finalised_answers = sqlite3_finalize(answers);
    rows = answers = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    return test_assert_true(stream_ok && finalised_rows == SQLITE_OK && finalised_answers == SQLITE_OK &&
            closed == SQLITE_OK && !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode),
            __FILE__, __LINE__, "release printf fixtures and restore stream, precision and host context");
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

static string_t *variadic_text(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    string_t *result = num2_vsprintf_text(format, arguments);
    va_end(arguments);
    return result;
}

static int variadic_buffer(char *output, size_t capacity, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int result = num2_vsprintf(output, capacity, format, arguments);
    va_end(arguments);
    return result;
}

static void fixtures(int mode)
{
    TEST_ASSERT_TRUE(!fesetround(mode), "original external host direction");
    TEST_ASSERT_TRUE(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "existing persistent printf database");
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(database,
            "SELECT id,bits,real,imaginary,format,expected FROM printf_case WHERE (?1=0 OR id=?2) ORDER BY id",
            -1, &rows, NULL) == SQLITE_OK, "original output fixture identities");
    const char *only = getenv("NUMBER2_PRINTF_CASE");
    unsigned selected = only ? (unsigned)strtoul(only, NULL, 10) : 0;
    TEST_ASSERT_TRUE(sqlite3_bind_int(rows, 1, only != NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 2, selected) == SQLITE_OK, "original isolated printf selection");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        NUM2_SCOPE(scope);
        size_t bits = (size_t)sqlite3_column_int64(rows, 1);
        TEST_ASSERT_TRUE(scope && !num2_set_default_prec_bits(bits), "fixture source precision and ownership");
        number2_t real = literal((const char *)sqlite3_column_text(rows, 2));
        TEST_ASSERT_TRUE(num2_is_valid(real), "original real coordinate");
        number2_t value;
        if (sqlite3_column_type(rows, 3) != SQLITE_NULL) {
            number2_t imaginary = literal((const char *)sqlite3_column_text(rows, 3));
            TEST_ASSERT_TRUE(num2_is_valid(imaginary), "original imaginary coordinate");
            value = num2_create_from_parts(real, imaginary);
        } else
            value = num2_clone(real);
        number2_t before = num2_clone(value);
        const char *format = (const char *)sqlite3_column_text(rows, 4);
        const char *expected = (const char *)sqlite3_column_text(rows, 5);
        TEST_ASSERT_TRUE(format && expected && num2_is_valid(value) && num2_is_valid(before),
                "complete original input and output expectation");
        texts[0] = num2_sprintf_text(format, value);
        texts[1] = variadic_text(format, value);
        if (!texts[0] || strcmp(string_c_str(texts[0]), expected))
            fprintf(stderr, "printf case=%d mode=%d format=%s expected=[%s] actual=[%s]\n",
                    sqlite3_column_int(rows, 0), mode, format, expected, texts[0] ? string_c_str(texts[0]) : "<invalid>");
        TEST_ASSERT_TRUE(texts[0] && !strcmp(string_c_str(texts[0]), expected), "complete literal output bytes");
        TEST_ASSERT_TRUE(texts[1] && !strcmp(string_c_str(texts[1]), expected), "va_list text output");
        char buffer[512];
        int needed = num2_sprintf(buffer, sizeof(buffer), format, value);
        TEST_ASSERT_TRUE(needed == (int)strlen(expected) && !strcmp(buffer, expected), "bounded bytes and required length");
        TEST_ASSERT_TRUE(variadic_buffer(buffer, 5, format, value) == needed && !strncmp(buffer, expected, 4) &&
                buffer[needed < 4 ? needed : 4] == '\0', "truncation retains complete required length");
        TEST_ASSERT_TRUE(num2_sprintf(NULL, 0, format, value) == needed, "zero-capacity length query");
        TEST_ASSERT_TRUE(num2_eq(value, before) && num2_get_default_prec_bits() == bits && fegetround() == mode,
                "source, precision and host mode remain unchanged");
        string_free(texts[0]);
        string_free(texts[1]);
        texts[0] = texts[1] = NULL;
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (only ? 1u : 42u), "all original selected printf fixtures");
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

static void independent_rounding(void)
{
    TEST_ASSERT_TRUE(!fesetround(FE_TOWARDZERO), "original post-catalogue host mode");
    TEST_ASSERT_TRUE(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,literal FROM printf_oracle_case ORDER BY id",
            -1, &rows, NULL) == SQLITE_OK && sqlite3_prepare_v2(database,
            "SELECT digits,scientific,expected FROM printf_reference_expected WHERE id=?1 ORDER BY digits,scientific",
            -1, &answers, NULL) == SQLITE_OK, "existing original decimal sources and independent complete roundings");
    const int digits[] = {0, 1, 2, 6, 17, 38, 90, 310};
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        NUM2_SCOPE(scope);
        size_t bits = (size_t)sqlite3_column_int64(rows, 1);
        TEST_ASSERT_TRUE(scope && !num2_set_default_prec_bits(bits), "original independent source precision");
        number2_t value = literal((const char *)sqlite3_column_text(rows, 2));
        TEST_ASSERT_TRUE(num2_is_valid(value) && sqlite3_reset(answers) == SQLITE_OK &&
                sqlite3_bind_int64(answers, 1, sqlite3_column_int64(rows, 0)) == SQLITE_OK,
                "complete original source and indexed stored reference selection");
        unsigned item = 0;
        int next;
        while ((next = sqlite3_step(answers)) == SQLITE_ROW) {
            TEST_ASSERT_TRUE(item < 16 && sqlite3_column_int(answers, 0) == digits[item / 2] &&
                    sqlite3_column_int(answers, 1) == (int)(item % 2), "all original decimal budgets and styles");
            const char *expected = (const char *)sqlite3_column_text(answers, 2);
            texts[0] = num2_sprintf_text(item % 2 ? "%.*N" : "%.*n", digits[item / 2], value);
            if (!texts[0] || !expected || strcmp(string_c_str(texts[0]), expected))
                fprintf(stderr, "Independent printf case=%d digits=%d scientific=%u expected=[%s] actual=[%s]\n",
                        sqlite3_column_int(rows, 0), digits[item / 2], item % 2, expected ? expected : "<missing>",
                        texts[0] ? string_c_str(texts[0]) : "<invalid>");
            TEST_ASSERT_TRUE(texts[0] && expected && !strcmp(string_c_str(texts[0]), expected),
                    "independent nearest-even decimal output from the original input precision");
            string_free(texts[0]);
            texts[0] = NULL;
            ++item;
        }
        TEST_ASSERT_TRUE(next == SQLITE_DONE && item == 16, "all original decimal answers per source");
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 23, "complete original independent source inventory");
}

static void typography(void)
{
    TEST_ASSERT_TRUE(!fesetround(FE_TOWARDZERO) && !num2_set_default_prec_bits(2048) &&
            sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT c.id,c.literal,e.expected FROM printf_typography_case c "
            "LEFT JOIN printf_typography_expected e ON e.id=c.id ORDER BY c.id", -1, &rows, NULL) == SQLITE_OK,
            "original exact typography and established independent complete expectations");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        NUM2_SCOPE(scope);
        TEST_ASSERT_TRUE(scope != NULL, "exact typography ownership scope");
        number2_t value = literal((const char *)sqlite3_column_text(rows, 1));
        const char *expected = (const char *)sqlite3_column_text(rows, 2);
        TEST_ASSERT_TRUE(num2_is_finite(value) && num2_is_exact(value) && expected, "complete original exact source");
        texts[0] = num2_to_string(value);
        TEST_ASSERT_TRUE(texts[0] && !strcmp(string_c_str(texts[0]), expected), "independent glyph and long-script bytes");
        string_free(texts[0]);
        texts[0] = NULL;
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 22, "all original exact typography sources");
}

static void variadic_and_failure_cases(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope && !fesetround(FE_TOWARDZERO) && !num2_set_default_prec_bits(128),
            "original variadic fixture context");
    number2_t value = num2_create_from_double(1.25);
    texts[0] = num2_sprintf_text("%s=%*.*n; %d; %.*N", "x", -8, 2, value, 7, -1, value);
    TEST_ASSERT_TRUE(texts[0] && !strncmp(string_c_str(texts[0]), "x=1.2     ; 7; 1.25000", 22),
            "mixed conversions, dynamic width and precision");
    char output[8] = "retain";
    errno = 0;
    TEST_ASSERT_TRUE(num2_sprintf(output, sizeof(output), "%ln", value) == -1 && !strcmp(output, "retain") &&
            errno == EINVAL, "invalid modifier preserves output");
    TEST_ASSERT_TRUE(num2_sprintf(NULL, 1, "%n", value) == -1, "non-zero capacity requires storage");
    TEST_ASSERT_TRUE(num2_sprintf(output, sizeof(output), NULL) == -1 && !strcmp(output, "retain"),
            "NULL format preserves output");
    TEST_ASSERT_TRUE(num2_sprintf(output, sizeof(output), "%n", (number2_t){0}) == -1 && !strcmp(output, "retain"),
            "invalid numerical owner preserves output");
    errno = 0;
    TEST_ASSERT_TRUE(num2_sprintf(output, sizeof(output), "%*n", INT_MIN, value) == -1 && errno == EOVERFLOW,
            "negative dynamic width cannot overflow");
    TEST_ASSERT_TRUE(num2_sprintf(output, 1, "%n", value) == 4 && output[0] == '\0', "capacity one only terminates");
}

static void stdout_output(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope && !fesetround(FE_TOWARDZERO) && !num2_set_default_prec_bits(128),
            "original stdout source precision and host mode");
    number2_t value = num2_create_from_double(1.25);
    TEST_ASSERT_TRUE(fflush(stdout) == 0, "flush original stdout before capture");
    saved_stdout = dup(STDOUT_FILENO);
    capture = tmpfile();
    TEST_ASSERT_TRUE(saved_stdout >= 0 && capture && dup2(fileno(capture), STDOUT_FILENO) >= 0,
            "capture the ordinary stdout stream");
    int bytes = num2_printf("value=%.2n\n", value);
    TEST_ASSERT_TRUE(fflush(stdout) == 0 && dup2(saved_stdout, STDOUT_FILENO) >= 0, "restore ordinary stdout");
    int closed = close(saved_stdout);
    saved_stdout = -1;
    TEST_ASSERT_TRUE(closed == 0 && fseek(capture, 0, SEEK_SET) == 0, "reopen captured bytes for inspection");
    char line[32] = {0};
    TEST_ASSERT_TRUE(bytes == 10 && fgets(line, sizeof(line), capture) && !strcmp(line, "value=1.2\n"),
            "complete printf byte count and stream output");
}

/* Run every original ordinary family before the separate documentation example programmes. */
int tests_main(void)
{
    TEST_SECTION("Number2 printf and exact typography");
    TEST_RUN_IN_GROUP(nearest_mode, tests, "number2,printf,nearest");
    TEST_RUN_IN_GROUP(downward_mode, tests, "number2,printf,downward");
    TEST_RUN_IN_GROUP(upward_mode, tests, "number2,printf,upward");
    TEST_RUN_IN_GROUP(toward_zero_mode, tests, "number2,printf,toward_zero");
    if (!getenv("NUMBER2_PRINTF_CASE")) {
        TEST_RUN_IN_GROUP(independent_rounding, tests, "number2,printf,rounding");
        TEST_RUN_IN_GROUP(typography, tests, "number2,printf,typography");
        TEST_RUN_IN_GROUP(variadic_and_failure_cases, tests, "number2,printf,variadic");
        TEST_RUN_IN_GROUP(stdout_output, tests, "number2,printf,stdout");
    }
    return TEST_EXIT_CODE();
}
