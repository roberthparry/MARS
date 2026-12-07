/**
 * @file test_format_interval.c
 * @brief SQL-backed checks for stable rendering of outward-rounded decimal intervals.
 *
 * A native numeric adapter probes compiled mask conditions without exposing the mask representation.
 * Cases cover equality thresholds, signed zero, calendar conversions, exact fraction choices and malformed coefficients.
 * All captured coefficients are borrowed only until the synchronous render completes.
 */
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "test_harness.h"
#include "test_database.h"
#define MARS_TEST_FORMAT_INTERNAL_ACCESS
#include "test_format_internal.h"

typedef struct {
    string_t *first;
    string_t *last;
    int first_point;
    int last_point;
    bool first_negative;
    bool last_negative;
} test_interval_t;

static string_t *interval_render(const void *data, const fmt_options_t *options, fmt_error_t *error)
{
    test_interval_t interval;
    memcpy(&interval, data, sizeof interval);
    (void)error;
    bool stable = fmt_mask_interval_stable(options,
        string_c_str(interval.first), interval.first_point, interval.first_negative,
        string_c_str(interval.last), interval.last_point, interval.last_negative);
    return string_new_with(stable ? "stable" : "crossing");
}

static void interval_case(const void *data)
{
    const test_database_case_t *row = data;
    test_interval_t interval = {0};
    bool ok = fmt_scan(row->input, "{first} {first_point} {first_negative} {last} {last_point} {last_negative}",
                       SCAN(first, interval.first), SCAN(first_point, interval.first_point),
                       SCAN(first_negative, interval.first_negative), SCAN(last, interval.last),
                       SCAN(last_point, interval.last_point), SCAN(last_negative, interval.last_negative));
    static const fmt_adapter_t adapter = {.render = interval_render, .numeric = true};
    fmt_arg_t probe = fmt_named("probe", fmt_arg_adapter(&adapter, &interval, sizeof interval));
    string_t *text = ok ? fmt_string(string_c_str(row->operation), probe) : NULL;
    test_format_text(string_c_str(row->name), text);
    ok = text && !strcmp(string_c_str(text), string_c_str(row->expected)) && ok;
    string_free(text);
    string_free(interval.first);
    string_free(interval.last);
    TEST_ASSERT_TRUE(ok, "interval adapters reject every section crossing even when endpoint outputs would match");
}

/* Run decimal interval fixtures before the format README output examples. */
void test_format_interval(void)
{
    test_run_database_cases(__FILE__, __LINE__, "format.interval", "tests.test_format_interval.records", interval_case);
}
