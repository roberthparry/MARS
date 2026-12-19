/**
 * @file test_format_scan.c
 * @brief Typed scanner range, capacity, ownership and atomic-commit regressions.
 *
 * SQL supplies structured input, brace templates and independent output/error expectations. Native C
 * fixtures cover platform integer limits, destination aliasing, single evaluation and owned strings. The
 * runnable guide example executes after ordinary checks through the format suite's README lane.
 */
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "number-t.h"
#include "test_harness.h"
#include "test_database.h"
#define MARS_TEST_FORMAT_INTERNAL_ACCESS
#include "test_format_internal.h"

static void test_scan_case(const void *data)
{
    const test_database_case_t *row = data;
    char unit[16] = "old";
    unsigned places = 17;
    bool matched = fmt_scan(row->input, string_c_str(row->operation), SCAN(unit), SCAN(places));
    fmt_code_t code = fmt_last_error()->code;
    static const char *const names[] = {"ok", "argument", "memory", "syntax", "missing", "ambiguous", "type", "range", "io"};
    bool failure = string_starts_with(row->expected, "error:");
    string_t *actual = matched ? fmt_string("{unit}|{places}", FMT(unit), FMT(places)) :
                       fmt_string("error:{code}", FMT(code, code <= FMT_ERROR_IO ? names[code] : "unknown"));
    bool ok = actual && !string_compare(actual, row->expected) && matched != failure &&
              (matched || (!strcmp(unit, "old") && places == 17));
    test_detail_output("actual = %s\n        expected = %s", actual ? string_c_str(actual) : "unavailable",
                        string_c_str(row->expected));
    string_free(actual);
    TEST_ASSERT_TRUE(ok, "scanner matches complete input, respects capacity and preserves all destinations on failure");
}

static void test_scan_native_limits(void)
{
    signed char sc = 0;
    unsigned char uc = 0;
    short sh = 0;
    unsigned short us = 0;
    int si = 0;
    unsigned ui = 0;
    long sl = 0;
    unsigned long ul = 0;
    long long ll = 0;
    unsigned long long ull = 0;
    string_t *input = fmt_string("{};{};{};{};{};{};{};{};{};{}", FMT(SCHAR_MIN), FMT(UCHAR_MAX),
                                  FMT(SHRT_MIN), FMT(USHRT_MAX), FMT(INT_MIN), FMT(UINT_MAX),
                                  FMT(LONG_MIN), FMT(ULONG_MAX), FMT(LLONG_MIN), FMT(ULLONG_MAX));
    bool ok = input && fmt_scan(input, "{};{};{};{};{};{};{};{};{};{}", SCAN(sc), SCAN(uc),
                                SCAN(sh), SCAN(us), SCAN(si), SCAN(ui), SCAN(sl), SCAN(ul), SCAN(ll), SCAN(ull)) &&
              sc == SCHAR_MIN && uc == UCHAR_MAX && sh == SHRT_MIN && us == USHRT_MAX &&
              si == INT_MIN && ui == UINT_MAX && sl == LONG_MIN && ul == ULONG_MAX && ll == LLONG_MIN && ull == ULLONG_MAX;
    ok = !fmt_scan("128", "{sc}", SCAN(sc)) && sc == SCHAR_MIN &&
         !fmt_scan("256", "{uc}", SCAN(uc)) && uc == UCHAR_MAX && ok;
    bool flag = false;
    char character = '?';
    ok = fmt_scan("Q:true", "{character}:{flag}", SCAN(character), SCAN(flag)) && character == 'Q' && flag &&
         fmt_scan("R:0", "{character:c}:{flag:d}", SCAN(character), SCAN(flag)) && character == 'R' && !flag && ok;
    string_free(input);
    TEST_ASSERT_TRUE(ok, "every native integer rank accepts its own bounds and checks narrowing before committing");
}

static void test_scan_ownership_and_aliases(void)
{
    string_t *text = string_new_with("previous");
    unsigned count = 9;
    bool ok = text && fmt_scan("new🙂:12", "{text}:{count}", SCAN(text), SCAN(count)) &&
              !strcmp(string_c_str(text), "new🙂") && count == 12;
    string_t *previous = text;
    ok = !fmt_scan("changed:bad", "{text}:{count}", SCAN(text), SCAN(count)) && text == previous && count == 12 &&
         !strcmp(string_c_str(text), "new🙂") && ok;
    const char invalid[] = {'a', (char)0xff, ':', '1', '\0'};
    ok = !fmt_scan(invalid, "{text}:{count}", SCAN(text), SCAN(count)) &&
         fmt_last_error()->code == FMT_ERROR_ARGUMENT && text == previous && count == 12 && ok;
    ok = fmt_scan(text, "{text}", SCAN(text)) && !strcmp(string_c_str(text), "new🙂") && ok;
    string_t *embedded = string_new_with("12");
    const char suffix[] = {'\0', 'x'};
    ok = embedded && string_append_bytes(embedded, suffix, sizeof suffix) == 0 &&
         !fmt_scan(embedded, "{count}", SCAN(count)) && fmt_last_error()->code == FMT_ERROR_ARGUMENT && count == 12 && ok;
    string_free(embedded);
    char buffer[16] = "old";
    char *pointer = buffer;
    ok = !fmt_scan("unsafe", "{pointer}", SCAN(pointer)) && !strcmp(buffer, "old") && pointer == buffer && ok;
    ok = fmt_scan("safe", "{buffer}", fmt_scan_target("buffer", pointer, FMT_SCAN_TEXT, sizeof buffer)) &&
         !strcmp(buffer, "safe") && ok;
    ok = fmt_scan(buffer, "{buffer}", SCAN(buffer)) && !strcmp(buffer, "safe") && ok;
    ok = !fmt_scan("1:2", "{}:{}", SCAN(count), SCAN(count)) && fmt_last_error()->code == FMT_ERROR_AMBIGUOUS &&
         count == 12 && ok;
    fmt_scan_arg_t overlapping[] = {
        fmt_scan_target("first", buffer, FMT_SCAN_TEXT, sizeof buffer),
        fmt_scan_target("second", buffer + 1, FMT_SCAN_TEXT, sizeof buffer - 1)
    };
    ok = !fmt_scan_cstr_args("a:b", "{first}:{second}", overlapping, 2, NULL) &&
         fmt_last_error()->code == FMT_ERROR_AMBIGUOUS && !strcmp(buffer, "safe") && ok;
    unsigned values[2] = {0};
    size_t index = 0;
    ok = fmt_scan("42", "{}", SCAN(values[index++])) && index == 1 && values[0] == 42 && values[1] == 0 && ok;
    ok = fmt_scan("literal {text}", "literal {{text}}") && fmt_scan("", "") &&
         !fmt_scan("extra", "") && ok;
    string_free(text);
    TEST_ASSERT_TRUE(ok, "scanning owns staged strings, permits input aliases, rejects overlapping outputs and captures once");
}

static void test_scan_native_numbers(void)
{
    number_t first = num_create_from_long(11), second = num_create_from_long(13);
    number_t two_thirds = num_create_from_frac(2, 3), minus = num_create_from_frac(-17, 6);
    unsigned count = 17;
    string_t *input = string_new_with("⅔;-¹⁷⁄₆;19");
    bool ok = input && fmt_scan(input, "{first};{second};{count}", SCAN(first), SCAN(second), SCAN(count)) &&
              num_eq(first, two_thirds) && num_eq(second, minus) && count == 19;
    ok = !fmt_scan("⅚;½;bad", "{first};{second};{count}", SCAN(first), SCAN(second), SCAN(count)) &&
         num_eq(first, two_thirds) && num_eq(second, minus) && count == 19 && ok;
    number_t values[2] = {0};
    size_t index = 0;
    ok = fmt_scan("⅔", "{}", SCAN(values[index++])) && index == 1 && num_eq(values[0], two_thirds) && ok;
    ok = !fmt_scan("1", "{first:x}", SCAN(first)) && fmt_last_error()->code == FMT_ERROR_TYPE && ok;
    ok = fmt_scan("²/₃;↉", "{first};{second}", SCAN(first), SCAN(second)) && num_eq(first, two_thirds) &&
         num_is_zero(second) && ok;
    string_free(input);
    num_destroy(&first);
    num_destroy(&second);
    num_destroy(&two_thirds);
    num_destroy(&minus);
    num_destroy(values);
    num_destroy(values + 1);
    TEST_ASSERT_TRUE(ok, "native numerical adapters accept Unicode fractions and preserve every destination on failure");
}

static unsigned staged_inputs, released_inputs, committed_inputs;

static bool test_scan_adapter_parse(const string_t *text, const fmt_options_t *options,
                                     void **prepared, fmt_error_t *error)
{
    (void)options;
    int *stage = malloc(sizeof(*stage));
    if (!stage)
        return false;
    *prepared = stage;
    ++staged_inputs;
    if (!fmt_scan(text, "{}", SCAN(*stage))) {
        *error = *fmt_last_error();
        return false;
    }
    if (*stage < 0) {
        *error = (fmt_error_t){FMT_ERROR_ARGUMENT, SIZE_MAX, SIZE_MAX, "negative fixture value"};
        return false;
    }
    return true;
}

static void test_scan_adapter_commit(void *destination, void *prepared)
{
    memcpy(destination, prepared, sizeof(int));
    ++committed_inputs;
}

static void test_scan_adapter_release(void *prepared)
{
    free(prepared);
    ++released_inputs;
    unsigned ignored;
    (void)fmt_scan("bad", "{}", SCAN(ignored));
}

static void test_scan_adapter_transactions(void)
{
    static const fmt_scan_adapter_t adapter = {.size = sizeof(int), .parse = test_scan_adapter_parse,
                                              .commit = test_scan_adapter_commit, .release = test_scan_adapter_release};
    staged_inputs = released_inputs = committed_inputs = 0;
    int value = 11;
    unsigned other = 13;
    fmt_scan_arg_t target = fmt_scan_adapted_target("value", &value, &adapter);
    bool ok = fmt_scan("17;19", "{value};{other}", target, SCAN(other)) && value == 17 && other == 19 &&
              fmt_last_error()->code == FMT_OK;
    ok = !fmt_scan("23;bad", "{value};{other}", target, SCAN(other)) && value == 17 && other == 19 && ok;
    ok = !fmt_scan("-1;29", "{value};{other}", target, SCAN(other)) && value == 17 && other == 19 &&
         fmt_last_error()->code == FMT_ERROR_ARGUMENT && !strcmp(fmt_last_error()->message, "negative fixture value") && ok;
    ok = staged_inputs == 3 && released_inputs == 3 && committed_inputs == 1 && ok;
    TEST_ASSERT_TRUE(ok, "module input adapters stage atomically, release partial values and preserve enclosing diagnostics");
}

/* Register scanning checks before the format module's README examples. */
void test_format_scan(void)
{
    test_run_database_cases(__FILE__, __LINE__, "format.scan", "tests.test_format_scan", test_scan_case);
    RUN_TEST_CASE_TAGS(test_scan_native_limits, "format,scan,range");
    RUN_TEST_CASE_TAGS(test_scan_ownership_and_aliases, "format,scan,ownership,atomic");
    RUN_TEST_CASE_TAGS(test_scan_native_numbers, "format,scan,native,fractions,atomic");
    RUN_TEST_CASE_TAGS(test_scan_adapter_transactions, "format,scan,adapters,ownership,atomic");
}

/* Keep the input, API calls and output synchronised with docs/format.md. */
void example_format_scan(void)
{
    char unit[16] = "unchanged";
    unsigned places = 0;
    string_t *input = string_new_with("degrees:6");
    bool ok = input && fmt_scan(input, "{unit}:{places}", SCAN(unit), SCAN(places));
    string_free(input);
    fmt_print("Unit: {unit}; places: {places}\n", FMT(unit), FMT(places));
    bool rejected = !fmt_scan("radians:-1", "{unit}:{places}", SCAN(unit), SCAN(places));
    fmt_print("After rejected input: {unit}; places: {places}\n", FMT(unit), FMT(places));
    TEST_ASSERT_TRUE(ok && rejected && !strcmp(unit, "degrees") && places == 6,
                     "the scanner guide example keeps both outputs unchanged when unsigned input is negative");
}

/* Keep native fraction input and mathematical output synchronised with docs/format.md. */
void example_format_scan_fractions(void)
{
    number_t first = {0}, second = {0};
    bool ok = fmt_scan("⅔ + ¹⁷⁄₆", "{first} + {second}", SCAN(first), SCAN(second));
    number_t sum = ok ? num_add(first, second) : NUM_NAN;
    int bytes = ok ? fmt_print("{first} + {second} = {sum}\n", FMT(first), FMT(second), FMT(sum)) : -1;
    number_t expected = num_create_from_frac(7, 2);
    TEST_ASSERT_TRUE(ok && bytes >= 0 && num_eq(sum, expected), "the numerical scanner guide example adds exact fractions");
    num_destroy(&expected);
    num_destroy(&first);
    num_destroy(&second);
    num_destroy(&sum);
}
