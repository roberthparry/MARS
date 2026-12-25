/**
 * @file test_lab_math_support.c
 * @brief Worker execution, owned fixtures and assertions for native mathematical regressions.
 *
 * Retains each worker response and constructed string until the current test ends.
 * The arena is deliberately single-threaded, matching mandatory sequential tests.
 * Numerical parsing delegates complete native output to the public number API; reference quadrature is independent
 * of the native expression implementation. File access uses the public file API.
 */
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "file-t.h"
#include "number-t.h"
#include "regex-t.h"
#include "lab_process.h"
#define MARS_SHARED_LAB_EVALUATE_INTERNAL_ACCESS
#include "../src/internal/lab_evaluate_internal.h"
#include "test_database.h"
#include "test_lab_math_support.h"

typedef struct math_resource {
    string_t *text;
    json_t *fields;
    struct math_resource *next;
} math_resource_t;

static math_resource_t *resources;

/* Includes the documented branch-verification allowance under a 50% CPU quota. */
enum { lab_math_worker_timeout_ms = 120000 };

static const char *lab_math_retain(string_t *text, json_t *fields)
{
    math_resource_t *entry = malloc(sizeof(*entry));
    if (!lab_math_check(entry != NULL, "allocate mathematical test fixture")) {
        string_free(text);
        json_free(fields);
        return "";
    }
    *entry = (math_resource_t){text, fields, resources};
    resources = entry;
    return text ? string_c_str(text) : "";
}

/* Free test-owned storage after every registered test, including failed assertions. */
void lab_math_reset(void)
{
    while (resources) {
        math_resource_t *entry = resources;
        resources = entry->next;
        string_free(entry->text);
        json_free(entry->fields);
        free(entry);
    }
}

/* Preserve protocol fields without UI rewriting or external TeX rendering. */
const json_t *lab_math_worker(const char *worker, const char *source, const char *variable, const char *action,
                             unsigned precision, int *status, const char **raw)
{
    test_detail_bytes("Mathematical worker source", source, strlen(source));
    string_t *digits = string_sprintf("%u", precision < 17 ? 17 : precision);
    string_t *output = NULL;
    const char *expression_args[] = {worker, source, variable, digits ? string_c_str(digits) : "40", action, NULL};
    const char *equation_args[] = {worker, source, digits ? string_c_str(digits) : "40", NULL};
    bool equation = !strcmp(worker, "equation_lab");
    bool ok = digits && lab_proc_run_worker(equation ? equation_args : expression_args, NULL, NULL,
                                            lab_math_worker_timeout_ms, 4u * 1024u * 1024u, &output, status);
    if (!ok)
        fmt_print("Mathematical worker failed: errno={:d}, deadline={:d} ms, source={:s}\n",
            FMT(errno),
            FMT(lab_math_worker_timeout_ms),
            FMT(source));
    lab_math_check(ok, source);
    json_t *fields = output ? lab_eval_fields(output) : NULL;
    lab_math_check(fields != NULL, "decode mathematical worker fields");
    const char *text = lab_math_retain(output, fields);
    if (raw)
        *raw = text;
    string_free(digits);
    return fields;
}

/* Standard successful mathematical evaluation. */
const json_t *lab_math_fields(const char *source, const char *variable, const char *action, unsigned precision)
{
    int status = -1;
    const char *raw = "";
    const json_t *fields = lab_math_worker("mars_lab", source, variable, action, precision, &status, &raw);
    if (status)
        fmt_print("worker source: {:s}\n{:s}\n", FMT(source), FMT(raw));
    lab_math_check(status == 0, source);
    return fields;
}

/* Missing fields must fail instead of accidentally passing negative assertions. */
const char *lab_math_text(const json_t *fields, const char *key)
{
    const json_t *value = lab_eval_get(fields, key);
    lab_math_check(value && json_type(value) == JSON_STRING, key);
    return lab_eval_text(fields, key);
}

/* Allocate dynamically sized formatted input, preserving full UTF-8 text. */
const char *lab_math_format(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    string_t *text = string_new();
    bool ok = text && string_append_vformat(text, format, arguments) >= 0;
    va_end(arguments);
    lab_math_check(ok, "format mathematical regression input");
    return lab_math_retain(text, NULL);
}

/* Literal replacement mirrors copied-expression operations in the original tests. */
const char *lab_math_replace(const char *text, const char *old, const char *replacement)
{
    string_t *copy = string_new_with(text);
    lab_math_check(copy && string_replace(copy, old, replacement) >= 0, "replace copied expression fragment");
    return lab_math_retain(copy, NULL);
}

/* Strip only the test fixture's binding envelope. */
const char *lab_math_algebra(const json_t *fields)
{
    string_t *text = string_new_with(lab_math_text(fields, "expression"));
    string_offset_t end = string_find(text, " | ");
    size_t start = string_starts_with(text, "{ ") ? 2 : 0;
    size_t length = end < 0 ? string_byte_length(text) : (size_t)end;
    string_t *body = string_substr(text, start, length >= start ? length - start : 0);
    string_free(text);
    return lab_math_retain(body, NULL);
}

/* Locate the primitive right-hand side without interpreting mathematics. */
const char *lab_math_after(const char *text, const char *delimiter)
{
    string_t *input = string_new_with(text), *separator = string_new_with(delimiter);
    string_offset_t position = string_find_string(input, separator);
    lab_math_check(position >= 0, delimiter);
    size_t start = position < 0 ? string_byte_length(input) : (size_t)position + string_byte_length(separator);
    string_t *tail = string_substr(input, start, string_byte_length(input) - start);
    string_free(separator);
    string_free(input);
    return lab_math_retain(tail, NULL);
}

/* Read documentation/source fixtures using the public file abstraction. */
const char *lab_math_read(const char *path)
{
    file_t *file = file_new_cstr(path);
    string_t *text = file ? file_read_all_text(file) : NULL;
    lab_math_check(text != NULL, path);
    file_free(file);
    return lab_math_retain(text, NULL);
}

/* Execute generated Function text, preserving its stdout and checking the exit. */
const char *lab_math_programme(const char *source, unsigned precision)
{
    test_detail_bytes("Mathematical programme source", source, strlen(source));
    string_t *input = string_new_with(source);
    const char *digits = lab_math_format("%u", precision);
    const char *args[] = {"ophelia", digits, NULL};
    string_t *output = NULL;
    int status = -1;
    bool ok = input && lab_proc_run_worker(args, NULL, input, lab_math_worker_timeout_ms,
                                           4u * 1024u * 1024u, &output, &status);
    if (!ok)
        fmt_print("Mathematical function worker failed: errno={:d}, deadline={:d} ms, source={:s}\n",
            FMT(errno),
            FMT(lab_math_worker_timeout_ms),
            FMT(source));
    lab_math_check(ok && status == 0, source);
    string_free(input);

    if (output)
        string_trim(output);
    return lab_math_retain(output, NULL);
}

static bool lab_math_read_number(const char *text, double complex *result)
{
    *result = CMPLX(NAN, NAN);
    if (!text)
        return false;
    string_t *normal = string_new_with(text);
    if (!normal)
        return false;
    string_replace(normal, "−", "-");
    string_replace(normal, "INF", "inf");
    string_replace(normal, " ", "");
    string_trim(normal);
    number_t value = NUM_ZERO;
    bool ok = num_set_from_text(&value, normal) == 0;
    if (ok) {
        number_t real = num_real_part(value), imaginary = num_imag_part(value);
        *result = CMPLX(num_to_double(real), num_to_double(imaginary));
        num_destroy(&real);
        num_destroy(&imaginary);
    }
    num_destroy(&value);
    string_free(normal);
    return ok;
}

/* Parse native fractions, decimals and complex output through the owning numeric API. */
double complex lab_math_parse_number(const char *text)
{
    double complex result;
    lab_math_check(lab_math_read_number(text, &result), text ? text : "missing numerical input");
    return result;
}

static bool lab_math_component_equal(double actual, double expected)
{
    if (isnan(expected))
        return isnan(actual);
    return actual == expected && (expected != 0.0 || (signbit(actual) != 0) == (signbit(expected) != 0));
}

static void lab_math_number_parse_row(const void *data)
{
    const test_database_case_t *row = data;
    json_t *expected = json_from_text(row->expected);
    double complex actual;
    bool valid = lab_math_read_number(string_c_str(row->input), &actual);
    bool wanted = expected && json_type(expected) == JSON_ARRAY;
    bool ok = expected && valid == wanted;
    if (wanted) {
        ok = ok && json_array_size(expected) == 2;
        const double components[] = {creal(actual), cimag(actual)};
        for (size_t i = 0; i < 2; ++i) {
            const string_t *text = json_string_value(json_array_get(expected, i));
            char *end = NULL;
            double value = text ? strtod(string_c_str(text), &end) : NAN;
            ok = ok && text && end && end != string_c_str(text) && !*end &&
                 lab_math_component_equal(components[i], value);
        }
    } else {
        ok = ok && json_type(expected) == JSON_NULL && isnan(creal(actual)) && isnan(cimag(actual));
    }
    if (!ok)
        test_set_failure_detailf("input %s: parsed=%d; actual %.17g%+.17gi; expected %s",
                                 string_c_str(row->input), valid, creal(actual), cimag(actual),
                                 string_c_str(row->expected));
    json_free(expected);
    TEST_ASSERT_TRUE(ok, string_c_str(row->input));
}

static void test_lab_math_number_parsing(void)
{
    test_run_database_cases(__FILE__, __LINE__, "mars_lab.math_number_parsing", NULL, lab_math_number_parse_row);
}

/* Register independent component expectations for every supported native numerical output family. */
void test_lab_math_support_cases(void)
{
    TEST_RUN_IN_GROUP(test_lab_math_number_parsing, tests, "math,numeric-output,parse");
}

/* Numerical field convenience for complex and real checks. */
double complex lab_math_number(const json_t *fields, const char *key)
{
    return lab_math_parse_number(lab_math_text(fields, key));
}

/* Presentation comparisons remain explicit harness assertions. */
void lab_math_equal(const char *actual, const char *expected)
{
    test_assert_cstr_eq(actual, expected, __FILE__, __LINE__);
}

/* Record assertion failures while allowing fixture cleanup and remaining cases. */
bool lab_math_check(bool condition, const char *detail)
{
    return test_assert_true(condition, __FILE__, __LINE__, detail);
}

/* Check exact literal fragments, including Unicode symbols and TeX escapes. */
void lab_math_contains(const char *actual, const char *fragment, bool present)
{
    bool found = strstr(actual, fragment) != NULL;
    TEST_ASSERT_TRUE(found == present, lab_math_format("%s fragment [%s] in [%s]", present ? "required" : "forbidden",
                                                     fragment, actual));
}

/* Match native worker text through the shared regular-expression module. */
void lab_math_regex(const char *actual, const char *pattern, bool present)
{
    string_t *source = string_new(), *subject = string_new();
    bool ready = source && subject && string_append_utf8_exact(source, pattern, strlen(pattern)) == 0 &&
                 string_append_utf8_exact(subject, actual, strlen(actual)) == 0;
    regex_options_t options = regex_options_default();
    options.multiline = true;
    regex_t *expression = ready ? regex_new(source, &options, NULL) : NULL;
    regex_status_t result = expression ? regex_test(expression, subject, NULL) : REGEX_ERROR;
    regex_free(expression);
    string_free(subject);
    string_free(source);
    TEST_ASSERT_TRUE(result != REGEX_ERROR, pattern);
    TEST_ASSERT_TRUE((result == REGEX_MATCH) == present, lab_math_format("pattern [%s] in [%s]", pattern, actual));
}

/* Reject NaN explicitly through the strict comparison. */
void lab_math_close(double complex actual, double complex expected, double tolerance)
{
    double error = cabs(actual - expected);
    TEST_ASSERT_TRUE(error < tolerance, lab_math_format("error %.17g < %.17g; actual %.17g%+.17gi expected %.17g%+.17gi",
                                                       error, tolerance, creal(actual), cimag(actual),
                                                       creal(expected), cimag(expected)));
}

/* Match decimal-place checks at the half-unit rounding threshold. */
void lab_math_places(double complex actual, double complex expected, unsigned places)
{
    double tolerance = 0.5 * pow(10.0, -(double)places);
    TEST_ASSERT_TRUE(actual == expected || cabs(actual - expected) <= tolerance,
                     lab_math_format("%u-place comparison: actual %.17g%+.17gi expected %.17g%+.17gi",
                                     places, creal(actual), cimag(actual), creal(expected), cimag(expected)));
}

/* Independent composite Simpson references retain their original interval count. */
double complex lab_math_simpson(double complex (*function)(double, void *), void *context,
                                double left, double right, size_t steps)
{
    if (!lab_math_check(steps && !(steps % 2), "positive even Simpson interval count"))
        return NAN;
    double step = (right - left) / (double)steps;
    double complex total = function(left, context) + function(right, context);
    for (size_t i = 1; i < steps; ++i)
        total += (i % 2 ? 4 : 2) * function(left + (double)i * step, context);
    return total * step / 3;
}
