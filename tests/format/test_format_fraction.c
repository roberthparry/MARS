/**
 * @file test_format_fraction.c
 * @brief Precision-bound and independent-reference checks for exact fraction masks.
 *
 * SQL cases cover ordinary renderings. These executable fixtures generate the maximum permitted denominator
 * width, compare small bounds against exhaustive integer arithmetic, and check reusable compiled plans.
 * The runnable fraction-mask README example follows ordinary tests and prints the guide's exact output.
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "number-t.h"
#include "test_harness.h"
#define MARS_TEST_FORMAT_INTERNAL_ACCESS
#include "test_format_internal.h"

static bool fraction_small_reference(void)
{
    bool ok = true;
    for (int64_t n = 0; ok && n < 201; ++n) {
        int64_t top = 0, bottom = 1, best_error = n;
        /* A nine-denominator exhaustive reference is deliberately independent of continued fractions. */
        for (int64_t q = 1; q <= 9; ++q) {
            int64_t p = (n * q + 105) / 211;
            int64_t error = llabs(p * 211 - n * q);
            if (error * bottom < best_error * q) {
                top = p;
                bottom = q;
                best_error = error;
            }
        }
        string_t *input = fmt_string("{n}/211", FMT(n));
        number_t value = input ? num_create_from_text(input) : NUM_NAN;
        string_t *actual = fmt_string("{value:0/0}", FMT(value));
        string_t *expected = fmt_string("{top}/{bottom}", FMT(top), FMT(bottom));
        ok = actual && expected && !strcmp(string_c_str(actual), string_c_str(expected));
        string_free(input);
        string_free(actual);
        string_free(expected);
        num_destroy(&value);
    }
    return ok;
}

/* Exercise the field-width boundary and preserve the caller's numeric context. */
void test_format_fraction_limits(void)
{
    TEST_ASSERT_TRUE(fraction_small_reference(), "fraction masks match an independent exhaustive denominator search");
    const size_t width = 10000;
    char *denominator = malloc(width + 1), *pattern = malloc(width + 12);
    bool ok = denominator && pattern;
    if (ok) {
        memset(denominator, '0', width);
        denominator[0] = '1';
        denominator[width - 1] = '7';
        denominator[width] = '\0';
        memcpy(pattern, "{value:0/", 9);
        memset(pattern + 9, '#', width);
        memcpy(pattern + 9 + width, "}", 2);
    }
    string_t *input = ok ? fmt_string("1/{denominator}", FMT(denominator)) : NULL;
    size_t saved_precision = num_get_default_prec_bits();
    num_set_default_prec_digits(width + 16);
    number_t value = input ? num_create_from_text(input) : NUM_NAN;
    num_set_default_prec_bits(saved_precision);
    fmt_arg_t arguments[] = {FMT(value)};
    fmt_t *compiled = ok ? fmt_compile(pattern, arguments, 1, NULL) : NULL;
    string_t *first = compiled ? fmt_render(compiled, arguments, 1, NULL) : NULL;
    if (!first) test_format_error("Maximum fraction width");
    if (first && input && strcmp(string_c_str(first), string_c_str(input)))
        fmt_print("Maximum fraction width: {actual} bytes; expected {expected} bytes\n",
                   FMT(actual, string_byte_length(first)), FMT(expected, string_byte_length(input)));
    ok = first && input && !strcmp(string_c_str(first), string_c_str(input)) && ok;
    num_destroy(&value);
    value = num_create_from_string("17/6");
    arguments[0] = FMT(value);
    string_t *second = compiled ? fmt_render(compiled, arguments, 1, NULL) : NULL;
    test_format_text("Reused maximum-width fraction", second);
    ok = second && !strcmp(string_c_str(second), "17/6") && ok;
    bool rejected = false;
    if (pattern) {
        pattern[9 + width] = '#';
        memcpy(pattern + 10 + width, "}", 2);
        string_t *excess = fmt_string(pattern, FMT(value));
        rejected = !excess && fmt_last_error()->code == FMT_ERROR_RANGE;
        string_free(excess);
    }
    fmt_free(compiled);
    string_free(first);
    string_free(second);
    string_free(input);
    num_destroy(&value);
    free(denominator);
    free(pattern);
    TEST_ASSERT_TRUE(ok, "10000-place denominators remain exact and a compiled mask accepts changed values");
    TEST_ASSERT_TRUE(rejected, "a fraction wider than 10000 denominator places reports a range error");
}

/* Keep this runnable programme synchronised with the fraction masks in docs/format.md. */
void example_format_fraction_masks(void)
{
    number_t value = num_create_from_string("17/6");
    string_t *text = fmt_string("Improper: {value:0/0}\nMixed: {value:# 0/0}\n", FMT(value));
    int bytes = text ? fmt_print("{text}", FMT(text)) : -1;
    bool ok = text && !strcmp(string_c_str(text), "Improper: 17/6\nMixed: 2 5/6\n") && bytes > 0;
    string_free(text);
    num_destroy(&value);
    TEST_ASSERT_TRUE(ok, "fraction-mask README preserves the exact value in improper and mixed views");
}
