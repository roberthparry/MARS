/**
 * @file test_lab_evaluation.c
 * @brief Native worker and browser response-contract integration regressions.
 *
 * Calls the public-to-tools evaluation and calendar adapters with real prebuilt
 * Lab workers. Mathematical modes must return native result fields and typed
 * binding arrays. Optional TeX rendering may fail without losing the result.
 * Validation avoids external weather requests. The ocean-height check loads configured shoreline data
 * in a separate process, leaving other fixtures independent of the user's settings and key store.
 * Deadline policy and failure-response cases call pure private helpers, without
 * spawning a worker or waiting for a real timeout.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

/* Keep the POSIX signal-stack typedef distinct from the MARS stack API. */
#define stack_t posix_signal_stack_t
#include <sys/wait.h>

#undef stack_t
#include <unistd.h>

#include "format-t.h"
#include "almanac-t.h"
#include "file-t.h"
#include "number-t.h"
#include "sqlite-t.h"
#include "mars_settings.h"
#include "lab_calendar.h"
#include "lab_evaluate.h"
#include "lab_presentation.h"
#include "lab_state.h"
#define MARS_SHARED_LAB_EVALUATE_INTERNAL_ACCESS
#include "internal/lab_evaluate_internal.h"
#define MARS_SHARED_LAB_CALENDAR_INTERNAL_ACCESS
#include "internal/lab_calendar_internal.h"
#define MARS_LAB_WORKER_INTERNAL_ACCESS
#include "worker/lab_worker_internal.h"
#include "test_harness.h"
#include "test_lab_support.h"

static json_t *evaluate(const char *path, const char *body, unsigned *status)
{
    string_t *route = string_new_with(path);
    json_t *payload = test_lab_json(body);
    json_t *response = route && payload ? lab_eval_request(route, payload, status) : NULL;
    json_free(payload);
    string_free(route);
    return response;
}

static void test_lab_math_modes(void)
{
    static const struct {
        const char *route;
        const char *payload;
        const char *mode;
        const char *field;
    } cases[] = {{"/eval", "{\"expression\":\"2+3\"}", "expression", "display_expression"},
                 {"/equation-eval", "{\"equation\":\"x=2\"}", "equation", "display_equation"},
                 {"/diffequation-eval", "{\"diffequation\":\"Dx(y)=y\"}", "diffequation", "display_TeX"},
                 {"/matrix-eval", "{\"matrix\":\"(1,2;3,4)\",\"operation\":\"det\"}", "matrix", "display_result"},
                 {"/integrator-eval", "{\"expression\":\"x\",\"bounds\":[{\"name\":\"x\",\"lo\":\"0\",\"hi\":\"1\"}]}",
                  "integrator", "value"},
                 {"/goal_seek", "{\"expression\":\"{x | x = 0}\",\"target\":\"2\",\"start\":{\"x\":\"0\"}}",
                  "goal_seek", "display_expression"}};
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        unsigned status = 0;
        json_t *response = evaluate(cases[i].route, cases[i].payload, &status);
        bool ok = status == 200 && test_lab_ok(response, true) && lab_presentation_adapt(response) &&
                  !strcmp(test_lab_text(response, "mode"), cases[i].mode) && *test_lab_text(response, "input") &&
                  *test_lab_text(response, cases[i].field) &&
                  json_type(test_lab_member(response, "binding_values")) == JSON_ARRAY &&
                  *test_lab_text(response, "calculation_time_ns") &&
                  *test_lab_text(test_lab_member(response, "presentation"), "calculation_time");
        if (!ok)
            fmt_print("native Lab route {:s} returned status {:d}: {:s}\n",
                FMT(cases[i].route),
                FMT(status),
                FMT(test_lab_text(response, "error")));
        json_free(response);
        TEST_ASSERT_TRUE(ok, "each mathematical mode returns the browser contract using its actual worker");
    }
}

static void test_lab_expression_contract(void)
{
    unsigned status = 0;
    json_t *response = evaluate("/eval", "{\"expression\":\"{x+1 | x=2}\"}", &status);
    bool ok =
        status == 200 && test_lab_ok(response, true) && !strcmp(test_lab_text(response, "value"), "3") &&
        string_find(json_string_value(test_lab_member(response, "display_expression")), "x") >= 0 &&
        string_find(json_string_value(test_lab_member(response, "display_function")), "x") >= 0 &&
        string_find(json_string_value(test_lab_member(response, "display_TeX")), "x") >= 0 &&
        !strcmp(test_lab_text(response, "display_expression"), test_lab_text(response, "full_display_expression"));
    const json_t *bindings = test_lab_member(response, "binding_values");
    ok = ok && json_array_size(bindings) == 1 && !strcmp(test_lab_text(json_array_get(bindings, 0), "name"), "x");
    json_free(response);
    TEST_ASSERT_TRUE(ok, "bindings evaluate only Value while symbolic cards and native binding arrays survive");
    response = evaluate("/eval", "{\"expression\":\"sin(x)^2+cos(x)^2\"}", &status);
    ok = status == 200 && test_lab_ok(response, true) && !strcmp(test_lab_text(response, "value"), "1");
    json_free(response);
    TEST_ASSERT_TRUE(ok, "binding-independent simplification exposes a numerical Value card");
}

static void test_lab_function_input(void)
{
    unsigned status = 0;
    json_t *response = evaluate("/function-run", "{\"source\":\"output(2+3).\",\"precision\":50}", &status);
    bool ok = status == 200 && test_lab_ok(response, true) && !strcmp(test_lab_text(response, "output"), "5\n") &&
              !*test_lab_text(response, "error");
    json_free(response);
    TEST_ASSERT_TRUE(ok, "Ophelia receives source on stdin and returns output/error fields");
}

static void test_lab_random(void)
{
    const struct {
        const char *source;
        long lower, upper;
        size_t calls;
    } cases[] = {
        {"rand()", 0, 1, 1},
        {"random()", 0, 1, 1},
        {"{x | x=rand()}", 0, 1, 1},
        {"{x | x=1-F_1(-1,1,1,2,rand(),0)}", 0, 1, 1},
        {"rand()+random()", 0, 2, 2},
        {"{x+x | x=rand()}", 0, 2, 1},
        {"{x*(rand()+1) | x=2}", 2, 4, 1},
        {"{x+(rand()-1) | x=2}", 1, 2, 1},
        {"{(x+y)*(rand()+1) | x=2,y=3}", 5, 10, 1}
    };
    for (size_t i = 0; i < sizeof cases / sizeof *cases; ++i) {
        unsigned status = 0;
        string_t *body = string_sprintf("{\"expression\":\"%s\",\"precision\":100}", cases[i].source);
        json_t *response = body ? evaluate("/eval", string_c_str(body), &status) : NULL;
        number_t value = num_create_from_string(test_lab_text(response, "value"));
        number_t lower = num_create_from_long(cases[i].lower), upper = num_create_from_long(cases[i].upper);
        bool ok = status == 200 && test_lab_ok(response, true) && num_is_finite(value) &&
                  num_ge(value, lower) && num_lt(value, upper);
        const char *cards[] = {"display_expression", "display_TeX"};
        for (size_t c = 0; c < sizeof cards / sizeof *cards; ++c) {
            const string_t *text = json_string_value(test_lab_member(response, cards[c]));
            ok = ok && text && string_byte_length(text) && string_find(text, "rand(") < 0 &&
                 string_find(text, "random(") < 0;
        }
        const string_t *function = json_string_value(test_lab_member(response, "display_function"));
        ok = ok && function && (string_find(function, "rand()") >= 0 || string_find(function, "random()") >= 0);
        size_t rand_parts = 0, random_parts = 0;
        string_t *rand_token = string_new_with("rand()"), *random_token = string_new_with("random()");
        string_t **rand_split = function && rand_token ? string_split_string(function, rand_token, &rand_parts) : NULL;
        string_t **random_split = function && random_token ? string_split_string(function, random_token, &random_parts) : NULL;
        ok = ok && rand_split && random_split && rand_parts + random_parts == cases[i].calls + 2;
        string_split_free(rand_split, rand_parts);
        string_split_free(random_split, random_parts);
        string_free(rand_token);
        string_free(random_token);
        string_t *route = string_new_with("/function-run"), *key = string_new_with("source");
        json_t *input = test_lab_json("{\"precision\":100}");
        const json_t *programme = test_lab_member(response, "display_function");
        bool ready = route && key && input && programme && json_object_set(input, key, programme);
        json_t *run = ready ? lab_eval_request(route, input, &status) : NULL;
        number_t output = num_create_from_string(test_lab_text(run, "output"));
        ok = ok && status == 200 && test_lab_ok(run, true) && num_is_finite(output) &&
             num_ge(output, lower) && num_lt(output, upper);
        if (!ok) {
            string_t *response_text = json_to_string(response), *run_text = json_to_string(run);
            fprintf(stderr, "Random Lab source %s, status %u\nResponse: %s\nReplay: %s\n", cases[i].source, status,
                    response_text ? string_c_str(response_text) : "null", run_text ? string_c_str(run_text) : "null");
            string_free(response_text);
            string_free(run_text);
        }
        TEST_ASSERT_TRUE(ok, "Lab retains its current sample while the executable Function card requests a fresh draw");
        num_destroy(&output);
        num_destroy(&value);
        num_destroy(&lower);
        num_destroy(&upper);
        json_free(run);
        json_free(input);
        json_free(response);
        string_free(key);
        string_free(route);
        string_free(body);
    }
    unsigned status = 0;
    json_t *run = evaluate("/function-run", "{\"source\":\"output(rand()).\",\"precision\":100}", &status);
    number_t draw = num_create_from_string(test_lab_text(run, "output"));
    TEST_ASSERT_TRUE(status == 200 && test_lab_ok(run, true) && num_is_finite(draw) &&
                     num_ge(draw, NUM_ZERO) && num_lt(draw, NUM_ONE), "Function programmes can request fresh random samples");
    num_destroy(&draw);
    json_free(run);
    json_t *matrix = evaluate("/matrix-eval",
        "{\"matrix\":\"(rand(),random();rand(),rand())\",\"precision\":100,\"operation\":\"eval\"}", &status);
    TEST_ASSERT_TRUE(status == 200 && test_lab_ok(matrix, true) && *test_lab_text(matrix, "display_result") &&
                     json_array_size(test_lab_member(matrix, "binding_values")) == 0,
                     "Matrix entries accept independent scalar random calls without creating spurious bindings");
    json_free(matrix);
}

static void test_lab_evaluation_validation(void)
{
    static const struct {
        const char *route;
        const char *payload;
    } cases[] = {{"/eval", "{}"},
                 {"/eval", "[]"},
                 {"/eval", "{\"expression\":\"x\",\"precision\":16}"},
                 {"/eval", "{\"expression\":\"x\",\"precision\":78915}"},
                 {"/eval", "{\"expression\":\"x\\u0000y\"}"},
                 {"/eval", "{\"expression\":\"x\",\"action\":\"unknown\"}"},
                 {"/matrix-eval", "{\"matrix\":\"[1]\",\"operation\":\"unknown\"}"},
                 {"/integrator-eval", "{\"expression\":\"x\",\"bounds\":\"invalid\"}"},
                 {"/function-run", "{\"source\":\"\"}"}};
    bool ok = true;
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        unsigned status = 0;
        json_t *response = evaluate(cases[i].route, cases[i].payload, &status);
        ok = status == 400 && test_lab_ok(response, false) && *test_lab_text(response, "error") && ok;
        json_free(response);
    }
    unsigned status = 201;
    json_t *response = evaluate("/not-a-route", "{}", &status);
    ok = !response && status == 201 && ok;
    json_free(response);
    response = evaluate("/eval", "{\"expression\":\"sin(\"}", &status);
    ok = status == 422 && test_lab_ok(response, false) && *test_lab_text(response, "error") && ok;
    json_free(response);
    response = evaluate("/render_TeX", "{\"tex\":\"\\\\input{/etc/passwd}\"}", &status);
    ok = status == 422 && test_lab_ok(response, false) && ok;
    json_free(response);
    TEST_ASSERT_TRUE(ok, "invalid inputs, native parse errors, unsafe TeX and unknown routes have distinct contracts");
}

static void test_lab_history_preview_render(void)
{
    unsigned status = 0;
    json_t *response = evaluate("/history-preview", "{\"text\":\"2+3\"}", &status);
    const char *svg = test_lab_text(response, "svg");
    bool ok = status == 200 && test_lab_ok(response, true) &&
              !strcmp(test_lab_text(response, "source"), "2+3") && !strcmp(test_lab_text(response, "TeX"), "2 + 3") &&
              (!*svg || strstr(svg, "<svg"));
    json_free(response);
    response = evaluate("/history-preview", "{\"text\":\"sin(\"}", &status);
    ok = ok && status == 200 && test_lab_ok(response, true) &&
         !strcmp(test_lab_text(response, "display"), "sin(") && !*test_lab_text(response, "svg");
    json_free(response);
    TEST_ASSERT_TRUE(ok, "native history rendering preserves operations and unfinished input retains a literal label");
}

static void calendar_validation_checks(void)
{
    const char *routes[] = {"/datetime-eval", "/datetime-weather", "/datetime-jurisdiction-location", "/almanac-eval", "/almanac-weather",
                            "/almanac-land-totality"};
    json_t *payload = test_lab_json("{\"date\":\"not-a-date\"}");
    bool ok = payload != NULL;
    for (size_t i = 0; i < sizeof(routes) / sizeof(*routes); ++i) {
        string_t *route = string_new_with(routes[i]);
        unsigned status = 0;
        json_t *response = lab_cal_request(route, payload, &status);
        ok = status == 400 && test_lab_ok(response, false) && *test_lab_text(response, "error") && ok;
        json_free(response);
        string_free(route);
    }
    json_free(payload);
    TEST_ASSERT_TRUE(ok, "calendar routes reject malformed dates before network or database access");
    unsigned status = 0;
    string_t *route = string_new_with("/almanac-eval");
    payload = test_lab_json("{\"date\":\"2000-01-01\",\"town\":\"Fixture\",\"elevation\":\"12000\"}");
    json_t *response = lab_cal_request(route, payload, &status);
    TEST_ASSERT_TRUE(status == 400 && strstr(test_lab_text(response, "error"), "elevation"),
                     "out-of-range observer elevation is rejected before requesting weather");
    json_free(response);
    json_free(payload);
    payload = test_lab_json("{\"date\":\"2000-01-01\",\"town\":\"\",\"latitude\":\"0\","
                            "\"longitude\":\"0\",\"elevation\":\"-10\"}");
    response = lab_cal_request(route, payload, &status);
    TEST_ASSERT_TRUE(status == 400 && strstr(test_lab_text(response, "error"), "height of eye"),
                     "confirmed ocean coordinates reject a negative height of eye");
    json_free(response);
    json_free(payload);
    string_free(route);
}

static void test_lab_calendar_validation(void)
{
    fflush(NULL);
    pid_t child = fork();
    if (!child) {
        mars_settings_key_provider(NULL);
        bool ready = mars_settings_isolate() && mars_settings_load();
        if (ready) calendar_validation_checks();
        mars_settings_isolation_close();
        fflush(NULL);
        _exit(ready ? TEST_EXIT_CODE() : 1);
    }
    int status = 0;
    pid_t waited = -1;
    if (child > 0)
        do { waited = waitpid(child, &status, 0); } while (waited < 0 && errno == EINTR);
    TEST_ASSERT_TRUE(waited == child && child > 0 && WIFEXITED(status) && !WEXITSTATUS(status),
                     "calendar validation loads the configured surface through the application bootstrap");
}

static void check_weather_local_day(void)
{
    const struct { const char *date, *clock; int first, last, shift; } cases[] = {
        {"2026-10-23", "23:06:19", -3600, 79200, 1},
        {"2026-10-23", "00:06:19", 25200, 108000, -1},
        {"2026-10-23", "23:06:19", 25200, 108000, 0},
        {"2026-10-23", "12:06:19", -3600, 79200, 0},
        {"2026-10-31", "23:06:19", -50400, 32400, 1},
        {"2027-01-01", "00:06:19", 43200, 126000, -1},
        {"2026-10-23", "23:59:59", 0, 82800, 0},
        {"2026-10-23", "00:00:00", 0, 82800, 0},
        {"2026-10-23", "23:06:19", -20700, 62100, 1},
        {"2026-10-25", "23:06:19", -3600, 82800, 0},
        {"2026-03-29", "22:30:00", 0, 79200, 0},
        {"2026-03-29", "23:30:00", 0, 79200, 1}
    };
    for (size_t i = 0; i < sizeof cases / sizeof *cases; ++i) {
        json_t *options = test_lab_json("{\"observing_conditions\":\"yes\",\"zone\":\"-12\"}");
        lab_cal_set(options, "date", cases[i].date); lab_cal_set(options, "time", cases[i].clock);
        double midnight = floor(lab_cal_weather_epoch(options) / 86400) * 86400;
        string_t *source = string_sprintf("{\"forecast\":{\"forecastday\":[{\"date\":\"%s\",\"hour\":["
            "{\"time_epoch\":%.0f},{\"time_epoch\":%.0f}]}]}}", cases[i].date,
            midnight + cases[i].first, midnight + cases[i].last);
        json_t *weather = json_from_text(source);
        TEST_ASSERT_INT_EQ(lab_cal_weather_day_shift(options, weather), cases[i].shift);
        lab_cal_set(options, "observing_conditions", "");
        TEST_ASSERT_INT_EQ(lab_cal_weather_day_shift(options, weather), 0);
        json_free(weather); string_free(source); json_free(options);
    }
    json_t *options = test_lab_json("{\"date\":\"2026-10-23\",\"time\":\"23:06:19\","
                                    "\"observing_conditions\":\"yes\",\"lat\":\"51.5\",\"elevation\":\"39\"}");
    json_t *weather = test_lab_json("{\"forecast\":{\"forecastday\":[{\"date\":\"2026-10-23\",\"hour\":["
        "{\"time_epoch\":1792710000},{\"time_epoch\":1792792800}]},{\"date\":\"2026-10-24\",\"hour\":["
        "{\"time_epoch\":1792796400,\"temp_c\":10,\"pressure_mb\":1008},"
        "{\"time_epoch\":1792800000,\"temp_c\":12,\"pressure_mb\":1009}]}]}}");
    TEST_ASSERT_INT_EQ(lab_cal_weather_day_shift(options, weather), 0);
    lab_cal_observing_conditions(options, weather);
    double pressure = 0;
    TEST_ASSERT_TRUE(strstr(lab_cal_text(options, "weather_source"), "hourly interpolation") &&
                     lab_cal_number(lab_cal_text(options, "pressure_hpa"), &pressure) &&
                     pressure > 1003.3 && pressure < 1003.5 &&
                     !strcmp(lab_cal_text(options, "date"), "2026-10-23") &&
                     !strcmp(lab_cal_text(options, "time"), "23:06:19"),
                     "next local day supplies conditions without changing the selected GMT moment");
    json_free(weather);
    weather = test_lab_json("{\"forecast\":{\"forecastday\":[{\"date\":\"2026-10-23\",\"hour\":["
        "{\"time_epoch\":1792789200},{\"time_epoch\":1792800000}]}]}}");
    TEST_ASSERT_INT_EQ(lab_cal_weather_day_shift(options, weather), 0);
    json_free(weather);
    weather = test_lab_json("{\"error\":{\"code\":2007}}");
    TEST_ASSERT_INT_EQ(lab_cal_weather_day_shift(options, weather), 0);
    TEST_ASSERT_INT_EQ(lab_cal_weather_day_shift(options, NULL), 0);
    json_free(weather); json_free(options);
}

/* Known highland and coastal cases distinguish sea-level input from the pressure used by refraction. */
static void check_weather_observer_pressure(void)
{
    json_t *options = test_lab_json(
        "{\"date\":\"2000-01-01\",\"time\":\"12:30:00\",\"lat\":\"-26.2023\",\"elevation\":\"1767\","
        "\"lon\":\"28.0436\",\"zone\":\"2\",\"visibility\":\"all\",\"defer_events\":\"true\"}");
    json_t *weather = test_lab_json(
        "{\"current\":{\"last_updated_epoch\":946729800,\"temp_c\":30.4,\"pressure_mb\":850},"
        "\"forecast\":{\"forecastday\":[{\"hour\":["
        "{\"time_epoch\":946728000,\"temp_c\":30,\"pressure_mb\":1012},"
        "{\"time_epoch\":946731600,\"temp_c\":30.8,\"pressure_mb\":1014}]}]}}");
    double pressure = 0;
    lab_cal_observing_conditions(options, weather);
    TEST_ASSERT_TRUE(lab_cal_number(lab_cal_text(options, "pressure_hpa"), &pressure) &&
                     pressure > 818.0 && pressure < 818.1 &&
                     !strcmp(lab_cal_text(options, "temperature_c"), "30.400000"),
                     "Johannesburg uses interpolated sea-level pressure and current temperature at 1767 metres");
    double refraction = almanac_refraction_degrees(5, 30.4, pressure);
    double sea_level_refraction = almanac_refraction_degrees(5, 30.4, 1013);
    TEST_ASSERT_TRUE(refraction > 0 && refraction < sea_level_refraction * 0.82 &&
                     refraction > sea_level_refraction * 0.80,
                     "observer pressure reduces Johannesburg refraction by about nineteen per cent");
    json_t *fields = test_lab_json("{\"snapshot\":\"MOON|Moon|moon|0|0|0|0|0|1|0.5|0|0|0|0|YES|0|0|0|10|20|0.5\"}");
    unsigned status = 200;
    json_t *response = lab_cal_almanac(fields, options, &status);
    const char *pressures = "818 hPa (observer)\n1013 hPa (sea level)";
    const json_t *cell = json_array_get(lab_cal_get(response, "observer_summary"), 7);
    TEST_ASSERT_TRUE(status == 200 && !strcmp(lab_cal_text(cell, "value"), pressures),
                     "summary distinguishes estimated observer pressure from sea-level pressure");
    const char *variants[] = {"all", "visible"};
    for (unsigned i = 0; i < sizeof variants / sizeof *variants; ++i) {
        const json_t *rendered = lab_cal_get(lab_cal_get(response, "almanac_presentation"), variants[i]);
        TEST_ASSERT_TRUE(strstr(lab_cal_text(rendered, "html"), pressures) &&
                         strstr(lab_cal_text(rendered, "copy_text"), pressures),
                         "both body-list variants and copied worksheet retain both pressure references");
    }
    json_free(response);
    json_free(fields);
    lab_cal_observing_conditions(options, weather);
    TEST_ASSERT_TRUE(lab_cal_number(lab_cal_text(options, "pressure_hpa"), &pressure) &&
                     pressure > 818.0 && pressure < 818.1,
                     "repeated evaluations do not apply elevation twice");
    lab_cal_set(options, "elevation", "0");
    lab_cal_observing_conditions(options, weather);
    TEST_ASSERT_TRUE(!strcmp(lab_cal_text(options, "pressure_hpa"), "1013.000000"),
                     "sea-level observer retains interpolated hourly pressure, not nearby station pressure");
    lab_cal_set(options, "elevation", "-400");
    lab_cal_observing_conditions(options, weather);
    TEST_ASSERT_TRUE(lab_cal_number(lab_cal_text(options, "pressure_hpa"), &pressure) && pressure > 1013,
                     "below-sea-level observer pressure increases");
    lab_cal_set(options, "elevation", "1767");
    lab_cal_set(options, "time", "15:00:00");
    lab_cal_observing_conditions(options, weather);
    TEST_ASSERT_TRUE(lab_cal_number(lab_cal_text(options, "pressure_hpa"), &pressure) &&
                     pressure > 818 && pressure < 819 &&
                     !*lab_cal_text(options, "pressure_msl_hpa") &&
                     strstr(lab_cal_text(options, "weather_source"), "standard atmosphere"),
                     "out-of-hour pressure falls back to the standard atmosphere at observer elevation");
    json_free(weather);
    json_free(options);
}

static void test_lab_observing_conditions(void)
{
    check_weather_local_day();
    check_weather_observer_pressure();
    json_t *options = test_lab_json(
        "{\"date\":\"2000-01-01\",\"time\":\"12:30:00\",\"lat\":\"50\",\"elevation\":\"2000\"}");
    json_t *weather = test_lab_json(
        "{\"forecast\":{\"forecastday\":[{\"hour\":["
        "{\"time_epoch\":946724400,\"temp_c\":40,\"pressure_mb\":1000},"
        "{\"time_epoch\":946728000,\"temp_c\":3,\"pressure_mb\":1000}]}]}}");
    lab_cal_observing_conditions(options, weather);
    double temperature = NAN, pressure = NAN;
    bool ok = lab_cal_number(lab_cal_text(options, "temperature_c"), &temperature) && temperature == 3 &&
              lab_cal_number(lab_cal_text(options, "pressure_hpa"), &pressure) &&
              pressure > 784.5 && pressure < 784.6 &&
              !strcmp(lab_cal_text(options, "atmosphere_note"),
                      "Temperature: 3.0 °C · Pressure: 785 hPa (observer)\n1000 hPa (sea level) · "
                      "Source: WeatherAPI hourly value\n"
                      "estimated pressure at observer altitude");
    TEST_ASSERT_TRUE(ok, "UTC hourly sea-level pressure is converted before display and refraction");
    json_free(weather);
    weather = test_lab_json("{\"forecast\":{\"forecastday\":[{\"hour\":["
                            "{\"time_epoch\":946728000,\"temp_c\":3,\"pressure_mb\":-1}]}]}}");
    lab_cal_observing_conditions(options, weather);
    ok = lab_cal_number(lab_cal_text(options, "temperature_c"), &temperature) && temperature == 3 &&
         lab_cal_number(lab_cal_text(options, "pressure_hpa"), &pressure) && pressure > 790 && pressure < 800 && ok;
    TEST_ASSERT_TRUE(ok, "missing pressure alone uses the elevation fallback");
    lab_cal_set(options, "time", "14:00:00");
    lab_cal_observing_conditions(options, weather);
    ok = strstr(lab_cal_text(options, "atmosphere_note"), "Rough seasonal assumption") && ok;
    TEST_ASSERT_TRUE(ok, "weather for a different hour is not reused");
    json_free(weather);
    weather = test_lab_json("{\"forecast\":{\"forecastday\":[{\"hour\":["
                            "{\"time_epoch\":946728000,\"temp_c\":999,\"pressure_mb\":1000}]}]}}");
    lab_cal_set(options, "time", "12:30:00");
    lab_cal_observing_conditions(options, weather);
    ok = lab_cal_number(lab_cal_text(options, "pressure_hpa"), &pressure) && pressure > 700 && pressure < 800 &&
         strstr(lab_cal_text(options, "weather_source"), "estimated pressure at observer altitude") &&
         strstr(lab_cal_text(options, "atmosphere_note"), "Rough seasonal assumption") && ok;
    TEST_ASSERT_TRUE(ok, "invalid temperature does not prevent the lapse-rate conversion of valid sea-level pressure");
    json_free(weather);
    weather = test_lab_json("{\"forecast\":{\"forecastday\":[{\"hour\":["
                            "{\"time_epoch\":946728000,\"temp_c\":10,\"pressure_mb\":1000}]},"
                            "{\"hour\":[{\"time_epoch\":946731600,\"temp_c\":20}]}]}}");
    lab_cal_observing_conditions(options, weather);
    TEST_ASSERT_TRUE(!strcmp(lab_cal_text(options, "temperature_c"), "15.000000") &&
                     strstr(lab_cal_text(options, "weather_source"), "hourly interpolation"),
                     "adjacent hourly epochs interpolate the selected half hour across provider day arrays");
    lab_cal_set(options, "time", "12:15:00");
    lab_cal_set(options, "zone", "10");
    lab_cal_observing_conditions(options, weather);
    TEST_ASSERT_TRUE(!strcmp(lab_cal_text(options, "temperature_c"), "12.500000"),
                     "selected GMT minutes matter and display zone does not shift weather epochs");
    lab_cal_set(options, "time", "15:00:00");
    lab_cal_observing_conditions(options, weather);
    TEST_ASSERT_TRUE(strstr(lab_cal_text(options, "weather_source"), "Rough seasonal assumption"),
                     "hourly temperatures are not extrapolated beyond available coverage");
    json_free(weather);
    lab_cal_set(options, "elevation", "0");
    weather = test_lab_json("{\"forecast\":{\"forecastday\":[{\"hour\":["
                            "{\"time_epoch\":946767600,\"temp_c\":10}]},{\"hour\":["
                            "{\"time_epoch\":946771200,\"temp_c\":14}]}]}}");
    lab_cal_set(options, "time", "23:30:00");
    lab_cal_observing_conditions(options, weather);
    TEST_ASSERT_TRUE(!strcmp(lab_cal_text(options, "temperature_c"), "12.000000"),
                     "temperature interpolates across actual UTC midnight");
    json_free(weather);
    weather = test_lab_json("{\"forecast\":{\"forecastday\":[{\"day\":{\"mintemp_c\":0,\"maxtemp_c\":30},"
                            "\"hour\":[{\"time_epoch\":946764000,\"temp_c\":10},"
                            "{\"time_epoch\":946771200,\"temp_c\":14}]}]}}");
    lab_cal_observing_conditions(options, weather);
    TEST_ASSERT_TRUE(strstr(lab_cal_text(options, "weather_source"), "Rough seasonal assumption"),
                     "missing hours and daily extrema do not invent an hourly temperature curve");
    json_free(weather);
    lab_cal_observing_conditions(options, NULL);
    double winter = 0, summer = 0, south_summer = 0;
    ok = lab_cal_number(lab_cal_text(options, "temperature_c"), &winter) && ok;
    lab_cal_set(options, "date", "2000-07-01");
    lab_cal_observing_conditions(options, NULL);
    ok = lab_cal_number(lab_cal_text(options, "temperature_c"), &summer) && summer > winter && ok;
    lab_cal_set(options, "date", "2000-01-01");
    lab_cal_set(options, "lat", "-50");
    /* This date is outside provider coverage, so this also checks the no-network fallback path. */
    lab_cal_atmosphere(options);
    ok = lab_cal_number(lab_cal_text(options, "temperature_c"), &south_summer) && south_summer > winter && ok;
    json_free(options);
    TEST_ASSERT_TRUE(ok, "hourly conditions match UTC; pressure is not corrected twice; fallbacks are independent");
}

static bool weather_cache_fixture(const char *directory)
{
    time_t now = time(NULL);
    struct tm utc = {0};
    gmtime_r(&now, &utc);
    char date[16], clock[16];
    strftime(date, sizeof date, "%Y-%m-%d", &utc);
    strftime(clock, sizeof clock, "%H:%M:%S", &utc);
    json_t *options = test_lab_json("{\"lat\":\"52.7077\",\"lon\":\"-2.7541\",\"elevation\":\"50\"}");
    lab_cal_set(options, "date", date);
    lab_cal_set(options, "time", clock);
    /* Preserve an observation from the former files before accepting any new weather. */
    string_t *location = string_new_with("52.708,-2.754");
    string_t *legacy_directory = string_sprintf("%s/lab/weather-cache", directory);
    string_t *legacy_path = string_sprintf("%S/%02lu.json", legacy_directory, string_hash(location) % 64);
    file_t *legacy_dir = file_new(legacy_directory), *legacy_file = file_new(legacy_path);
    string_t *legacy = string_sprintf("{\"location\":\"52.708,-2.754\",\"retrieved\":\"%lld\","
                                      "\"observed\":\"%lld\",\"temp_c\":\"7.2\"}", (long long)now, (long long)now);
    bool migrated = file_create_directory(legacy_dir, 0700, true) && file_write_all_text(legacy_file, legacy);
    string_t *blocked_path = lab_state_private_path("weather_cache.db");
    sqlite_t *blocked = sqlite_open_plain(blocked_path);
    migrated = migrated && blocked && sqlite_exec_cstr(blocked,
        "CREATE TABLE weather_cache(slot INTEGER PRIMARY KEY,record TEXT NOT NULL)");
    sqlite_stmt_t *legacy_insert = blocked ? sqlite_stmt_prepare(blocked,
        "INSERT INTO weather_cache VALUES(7,?1)") : NULL;
    migrated = migrated && legacy_insert && sqlite_stmt_bind_text(legacy_insert, 1, string_c_str(legacy)) &&
               sqlite_stmt_step(legacy_insert) == SQLITE_STEP_DONE;
    sqlite_stmt_finalize(legacy_insert);
    migrated = migrated && blocked && sqlite_exec_cstr(blocked, "BEGIN IMMEDIATE");
    json_t *unavailable = lab_cal_weather_recent(options, now);
    migrated = migrated && !unavailable && file_exists(legacy_file);
    json_free(unavailable);
    if (blocked) sqlite_exec_cstr(blocked, "ROLLBACK");
    sqlite_close(blocked);
    string_free(blocked_path);
    json_t *imported = migrated ? lab_cal_weather_recent(options, now) : NULL;
    migrated = migrated && imported && !strcmp(lab_cal_text(imported, "temp_c"), "7.2") &&
               !file_exists(legacy_dir);
    json_free(imported);
    file_free(legacy_file);
    file_free(legacy_dir);
    string_free(legacy);
    string_free(legacy_path);
    string_free(legacy_directory);
    string_free(location);
    string_t *source = string_sprintf("{\"current\":{\"last_updated_epoch\":%lld,\"temp_c\":8.3,\"pressure_mb\":1032}}",
                                      (long long)now);
    json_t *weather = json_from_text(source);
    string_free(source);
    lab_cal_observing_conditions(options, weather);
    bool ok = migrated && !strcmp(lab_cal_text(options, "weather_source"),
                      "WeatherAPI\nestimated pressure (standard atmosphere)") &&
              !strcmp(lab_cal_text(options, "temperature_c"), "8.300000");
    if (!ok) string_fprintf(stderr, "Current observation failed: %s\n", lab_cal_text(options, "weather_source"));
    lab_cal_weather_remember(options, weather, now);
    lab_cal_observing_conditions(options, NULL);
    ok = ok && !strcmp(lab_cal_text(options, "temperature_c"), "8.300000") &&
         strstr(lab_cal_text(options, "weather_source"), "Recent weather estimate (") &&
         strstr(lab_cal_text(options, "weather_source"), "min from selected time)");
    if (!ok) string_fprintf(stderr, "Cached observation failed: %s\n", lab_cal_text(options, "weather_source"));
    json_t *recent = lab_cal_weather_recent(options, now + 3599);
    ok = ok && recent && !strcmp(lab_cal_text(recent, "temp_c"), "8.3");
    if (!ok) string_fprintf(stderr, "Recent cache lookup failed\n");
    json_free(recent);
    string_t *cache_path = lab_state_private_path("weather_cache.db");
    sqlite_t *cache_db = sqlite_open_plain(cache_path);
    ok = ok && cache_db && sqlite_exec_cstr(cache_db, "BEGIN IMMEDIATE");
    /* Another worker holding the cache must cause an immediate miss, not a blocked evaluation. */
    recent = lab_cal_weather_recent(options, now);
    ok = ok && !recent;
    json_free(recent);
    if (cache_db) sqlite_exec_cstr(cache_db, "ROLLBACK");
    sqlite_stmt_t *limit = cache_db ? sqlite_stmt_prepare(cache_db, "SELECT count(*) FROM weather_records") : NULL;
    ok = ok && limit && sqlite_stmt_step(limit) == SQLITE_STEP_ROW && sqlite_stmt_column_int(limit, 0) == 1;
    sqlite_stmt_finalize(limit);
    ok = ok && !sqlite_stmt_prepare(cache_db, "SELECT record FROM weather_cache") &&
         !sqlite_exec_cstr(cache_db, "UPDATE weather_records SET latitude=100") &&
         !sqlite_exec_cstr(cache_db, "UPDATE weather_records SET source=zeroblob(257)");
    limit = sqlite_stmt_prepare(cache_db,
        "SELECT typeof(latitude),typeof(temperature_c),valid_utc FROM weather_readable");
    ok = ok && limit && sqlite_stmt_step(limit) == SQLITE_STEP_ROW &&
         !strcmp(sqlite_stmt_column_text(limit, 0), "real") &&
         !strcmp(sqlite_stmt_column_text(limit, 1), "real") && strlen(sqlite_stmt_column_text(limit, 2)) == 19;
    sqlite_stmt_finalize(limit);
    sqlite_close(cache_db);
    string_free(cache_path);
    recent = lab_cal_weather_recent(options, now + 3601);
    ok = ok && !recent;
    json_free(recent);
    recent = lab_cal_weather_recent(options, now - 1);
    ok = ok && !recent;
    json_free(recent);
    time_t later = now + 7200;
    struct tm later_utc = {0};
    char later_date[16], later_clock[16];
    gmtime_r(&later, &later_utc);
    strftime(later_date, sizeof later_date, "%Y-%m-%d", &later_utc);
    strftime(later_clock, sizeof later_clock, "%H:%M:%S", &later_utc);
    lab_cal_set(options, "date", later_date);
    lab_cal_set(options, "time", later_clock);
    recent = lab_cal_weather_recent(options, now);
    ok = ok && !recent;
    json_free(recent);
    lab_cal_set(options, "date", date);
    lab_cal_set(options, "time", clock);
    lab_cal_set(options, "lon", "-1.7541");
    recent = lab_cal_weather_recent(options, now);
    double distance = 0;
    ok = ok && recent && lab_cal_number(lab_cal_text(recent, "distance_km"), &distance) && distance > 60 && distance < 80;
    json_free(recent);
    lab_cal_set(options, "lat", "20");
    recent = lab_cal_weather_recent(options, now);
    ok = ok && !recent;
    json_free(recent);
    lab_cal_set(options, "lat", "52.7077");
    lab_cal_set(options, "lon", "-2.7541");
    lab_cal_set(options, "date", "2000-01-01");
    recent = lab_cal_weather_recent(options, now);
    ok = ok && !recent;
    json_free(recent);
    lab_cal_set(options, "date", date);
    json_t *invalid = test_lab_json("{\"current\":{\"last_updated_epoch\":0,\"temp_c\":999}}");
    lab_cal_weather_remember(options, invalid, now);
    json_free(invalid);
    recent = lab_cal_weather_recent(options, now);
    ok = ok && recent && !strcmp(lab_cal_text(recent, "temp_c"), "8.3");
    json_free(recent);
    /* The closest fresh observation wins, rather than always using the latest observation. */
    source = string_sprintf("{\"current\":{\"last_updated_epoch\":%lld,\"temp_c\":12.4}}", (long long)now - 1800);
    json_t *earlier = json_from_text(source);
    string_free(source);
    lab_cal_weather_remember(options, earlier, now);
    time_t selected = now - 1700;
    gmtime_r(&selected, &utc);
    strftime(date, sizeof date, "%Y-%m-%d", &utc);
    strftime(clock, sizeof clock, "%H:%M:%S", &utc);
    lab_cal_set(options, "date", date);
    lab_cal_set(options, "time", clock);
    recent = lab_cal_weather_recent(options, now);
    ok = ok && recent && !strcmp(lab_cal_text(recent, "temp_c"), "12.4");
    json_free(recent);
    /* More than 64 locations coexist, including keys that previously collided in the same slot. */
    for (unsigned i = 0; i < 70; ++i) {
        string_t *longitude = string_sprintf("%u", i);
        lab_cal_set(options, "lon", string_c_str(longitude));
        string_free(longitude);
        lab_cal_weather_remember(options, earlier, now);
    }
    lab_cal_set(options, "lon", "-2.7541");
    recent = lab_cal_weather_recent(options, now);
    ok = ok && recent && !strcmp(lab_cal_text(recent, "temp_c"), "12.4");
    json_free(recent);
    json_free(earlier);
    cache_path = lab_state_private_path("weather_cache.db");
    cache_db = sqlite_open_plain(cache_path);
    ok = ok && sqlite_exec_cstr(cache_db, "DELETE FROM weather_records");
    sqlite_close(cache_db);
    string_free(cache_path);
    lab_cal_set(options, "lat", "48.8566");
    lab_cal_set(options, "lon", "2.3522");
    lab_cal_weather_remember(options, weather, now);
    lab_cal_set(options, "lat", "51.5074");
    lab_cal_set(options, "lon", "-0.1278");
    recent = lab_cal_weather_recent(options, now);
    ok = ok && recent && lab_cal_number(lab_cal_text(recent, "distance_km"), &distance) &&
         distance > 340 && distance < 350;
    json_free(recent);
    lab_cal_weather_remember(options, weather, now);
    recent = lab_cal_weather_recent(options, now);
    ok = ok && recent && lab_cal_number(lab_cal_text(recent, "distance_km"), &distance) && distance < 0.1;
    json_free(recent);
    lab_cal_set(options, "lat", "0");
    lab_cal_set(options, "lon", "179.5");
    lab_cal_weather_remember(options, weather, now);
    lab_cal_set(options, "lon", "-179.5");
    recent = lab_cal_weather_recent(options, now);
    ok = ok && recent && lab_cal_number(lab_cal_text(recent, "distance_km"), &distance) &&
         distance > 110 && distance < 112;
    json_free(recent);
    lab_cal_observing_conditions(options, NULL);
    ok = ok && strstr(lab_cal_text(options, "weather_source"), "from 111 km away");
    lab_cal_set(options, "lat", "-45");
    for (unsigned i = 0; i < 520; ++i) {
        string_t *longitude = string_sprintf("%.1f", -130 + i * 0.5);
        lab_cal_set(options, "lon", string_c_str(longitude));
        string_free(longitude);
        lab_cal_weather_remember(options, weather, now);
    }
    cache_path = lab_state_private_path("weather_cache.db");
    cache_db = sqlite_open_plain(cache_path);
    limit = sqlite_stmt_prepare(cache_db, "SELECT count(*) FROM weather_records");
    ok = ok && limit && sqlite_stmt_step(limit) == SQLITE_STEP_ROW && sqlite_stmt_column_int(limit, 0) == 512;
    sqlite_stmt_finalize(limit);
    limit = sqlite_stmt_prepare(cache_db, "PRAGMA page_count");
    ok = ok && limit && sqlite_stmt_step(limit) == SQLITE_STEP_ROW && sqlite_stmt_column_int(limit, 0) <= 256;
    sqlite_stmt_finalize(limit);
    sqlite_close(cache_db);
    string_free(cache_path);
    recent = lab_cal_weather_recent(options, now);
    ok = ok && recent;
    json_free(recent);
    json_free(weather);
    json_free(options);
    return ok;
}

static void test_lab_weather_recent_estimate(void)
{
    TEST_ASSERT_TRUE(test_lab_isolated(weather_cache_fixture),
                     "SQLite migration preserves observations, removes old files and skips contention; estimates expire in one hour");
}

static bool weather_conditions_fixture(const char *directory)
{
    time_t now = time(NULL);
    json_t *options = test_lab_json("{\"lat\":\"58.30183\",\"lon\":\"-134.41972\",\"elevation\":\"18\","
                                    "\"date\":\"2026-10-25\",\"time\":\"10:13:46\",\"temperature_c\":\"-0.4\","
                                    "\"pressure_hpa\":\"1025\",\"pressure_msl_hpa\":\"1027\","
                                    "\"weather_source\":\"WeatherAPI hourly interpolation\","
                                    "\"atmosphere_note\":\"Provider conditions\"}");
    /* A legacy entry must be rejected even when fresh and otherwise matched exactly. */
    string_t *legacy_key = string_sprintf("%.17g|%.17g|%.17g|%.17g", 58.30183, -134.41972, 18.0,
                                          lab_cal_weather_epoch(options));
    string_t *cache_path = string_sprintf("%s/lab/weather-cache", directory);
    file_t *cache = file_new(cache_path);
    bool ok = file_create_directory(cache, 0700, true);
    string_t *legacy_path = string_sprintf("%s/conditions-%02lu.json", string_c_str(cache_path),
                                           string_hash(legacy_key) % 64);
    file_t *legacy_file = file_new(legacy_path);
    lab_cal_set(options, "key", string_c_str(legacy_key));
    string_t *retrieved = string_sprintf("%lld", (long long)now);
    lab_cal_set(options, "retrieved", string_c_str(retrieved));
    string_t *legacy_record = json_to_string(options);
    ok = ok && file_write_all_text(legacy_file, legacy_record) &&
         !lab_cal_weather_conditions_restore(options, now);
    file_free(legacy_file);
    file_free(cache);
    string_free(legacy_record);
    string_free(retrieved);
    string_free(legacy_path);
    string_free(cache_path);
    string_free(legacy_key);
    lab_cal_weather_conditions_remember(options, now);
    lab_cal_observing_conditions(options, NULL);
    ok = ok && lab_cal_weather_conditions_restore(options, now + 899) &&
              !strcmp(lab_cal_text(options, "temperature_c"), "-0.4") &&
              !strcmp(lab_cal_text(options, "pressure_hpa"), "1025") &&
              !strcmp(lab_cal_text(options, "pressure_msl_hpa"), "1027") &&
              !strcmp(lab_cal_text(options, "weather_source"), "WeatherAPI hourly interpolation");
    ok = ok && !lab_cal_weather_conditions_restore(options, now + 900) &&
         !lab_cal_weather_conditions_restore(options, now - 1);
    static const char *const keys[] = {"lat", "lon", "elevation", "date", "time"};
    static const char *const changed[] = {"58.30184", "-134.41973", "19", "2026-10-24", "10:13:47"};
    for (unsigned i = 0; i < sizeof keys / sizeof *keys; ++i) {
        string_t *saved = string_new_with(lab_cal_text(options, keys[i]));
        lab_cal_set(options, keys[i], changed[i]);
        ok = ok && !lab_cal_weather_conditions_restore(options, now);
        lab_cal_set(options, keys[i], string_c_str(saved));
        string_free(saved);
    }
    lab_cal_set(options, "weather_source", "Rough seasonal assumption");
    lab_cal_set(options, "temperature_c", "7");
    lab_cal_weather_conditions_remember(options, now + 100);
    ok = ok && lab_cal_weather_conditions_restore(options, now + 101) &&
         !strcmp(lab_cal_text(options, "temperature_c"), "-0.4") &&
         !lab_cal_weather_conditions_restore(options, now + 900);
    json_free(options);
    return ok;
}

static void test_lab_weather_conditions_cache(void)
{
    TEST_ASSERT_TRUE(test_lab_isolated(weather_conditions_fixture),
                     "exact provider conditions survive history revisits and failed refreshes, but expire after 15 minutes");
}

static void test_lab_integrator_deadline_policy(void)
{
    static const struct {
        unsigned precision;
        unsigned cap;
        unsigned milliseconds;
    } cases[] = {
        {0u, 0u, 30000u},
        {17u, 500u, 31000u},
        {17u, 5000u, 40000u},
        {96u, 5000u, 40000u},
        {97u, 5000u, 50000u},
        {96u, 20000u, 70000u},
        {384u, 5000u, 70000u},
        {385u, 5000u, 80000u},
        {386u, 500u, 71000u},
        {386u, 5000u, 80000u},
        {386u, 20000u, 110000u},
        {386u, 25000u, 120000u},
        {386u, 50000u, 120000u},
        {96u, 100000u, 120000u},
        {78914u, 500u, 120000u},
        {78914u, 5000u, 120000u},
        {78914u, 20000u, 120000u},
        {78914u, 100000u, 120000u},
        {UINT_MAX, 0u, 120000u},
        {0u, UINT_MAX, 120000u},
        {UINT_MAX, UINT_MAX, 120000u},
    };
    for (size_t i = 0u; i < sizeof(cases) / sizeof(*cases); ++i) {
        unsigned actual = lab_eval_integrator_timeout(cases[i].precision, cases[i].cap);
        if (actual != cases[i].milliseconds)
            fmt_print("integrator deadline: digits={:d} cap={:d} expected={:d} ms actual={:d} ms\n",
                FMT(cases[i].precision),
                FMT(cases[i].cap),
                FMT(cases[i].milliseconds),
                FMT(actual));
        TEST_ASSERT_TRUE(actual == cases[i].milliseconds && actual >= 30000u && actual <= 120000u,
                         "deadline preserves base and precision allowances and saturates without overflow");
    }
}

static void test_lab_integrator_error_visibility(void)
{
    static const struct {
        const char *value, *error;
        int digits;
        bool visible;
    } cases[] = {
        {"0.62432998854355087099", "1.23e-441", 386, false},
        {"0.625", "1/100", 2, true},
        {"0.625", "1/1000", 2, false},
        {"0.625", "1/10", 2, true},
        {"1e100", "1e59", 40, false},
        {"-1e100", "1e61", 40, true},
        {"1e-100", "1e-30", 40, true},
        {"1e-100", "1e-50", 40, false},
        {"3+4i", "1/20", 2, true},
        {"3+4i", "1/100", 2, false},
        {"0", "1/100", 2, true},
        {"0", "1/1000", 2, false},
        {"1", "0", 40, false},
        {"1", "-1/1000", 2, true},
        {"1", "NAN", 40, true},
        {"1", "inf", 40, true},
        {"NAN", "0", 40, true},
        {"1", "1e-100+1e-200i", 40, true},
        {"1", "1e-50", 0, false},
    };
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(40);
    bool ok = true;
    for (size_t i = 0; i < sizeof cases / sizeof *cases; ++i) {
        number_t value = num_create_from_string(cases[i].value), error = num_create_from_string(cases[i].error);
        bool shown = lab_worker_error_visible(value, error, cases[i].digits);
        if (shown != cases[i].visible)
            printf("Error visibility case %zu: result=%s error=%s digits=%d visible=%d\n", i,
                   cases[i].value, cases[i].error, cases[i].digits, shown);
        ok = ok && shown == cases[i].visible;
        num_destroy(&value);
        num_destroy(&error);
    }
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "error visibility respects requested absolute/relative accuracy and keeps uncertain estimates");
}

static void test_lab_integrator_error_text(void)
{
    static const struct {
        const char *value, *error, *display;
        int digits;
    } cases[] = {
        {"0.62432998854355", "1.054321987654321e-57", "1.05×10⁻⁵⁷", 386},
        {"0.625", "1/3", "0.333", 40},
        {"0.625", "0.12387654321", "0.124", 40},
        {"0.625", "9.996e-57", "1×10⁻⁵⁶", 386},
        {"0.625", "123456789", "1.23×10⁸", 40},
        {"0.625", "1.23456789e100", "1.23×10¹⁰⁰", 40},
        {"0.625", "0.009999", "", 2},
        {"0.625", "0.0100001", "0.01", 2},
        {"0.625", "1e-1000", "1×10⁻¹⁰⁰⁰", 1100},
        {"0.625", "0", "", 40},
        {"0.625", "-0.12387654321", "-0.124", 40},
        {"0.625", "0.333333333333+0.666666666667i", "0.333 + 0.667i", 40},
    };
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(80);
    size_t working = num_get_default_prec_bits();
    bool ok = true;
    for (size_t i = 0; i < sizeof cases / sizeof *cases; ++i) {
        number_t value = num_create_from_string(cases[i].value), error = num_create_from_string(cases[i].error);
        string_t *original = num_to_string(error);
        string_t *display = lab_worker_error_text(value, error, cases[i].digits), *after = num_to_string(error);
        bool matches = display && !strcmp(string_c_str(display), cases[i].display) && original && after &&
                       !string_compare(original, after) && num_get_default_prec_bits() == working;
        if (!matches)
            fmt_print("Error text case {:d}: expected={:s} actual={:s}\n",
                FMT(i),
                FMT(cases[i].display),
                FMT(display ? string_c_str(display) : "allocation failure"));
        ok = matches && ok;
        string_free(after);
        string_free(display);
        string_free(original);
        num_destroy(&error);
        num_destroy(&value);
    }
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "visible errors use three significant digits without changing raw estimates or precision");
}

static void test_lab_integrator_high_precision_deadline(void)
{
    unsigned status = 0u;
    json_t *response = evaluate("/integrator-eval",
                                "{\"expression\":\"exp(Li(x))\",\"precision\":386,\"max_intervals\":5000,"
                                "\"bounds\":[{\"name\":\"x\",\"lo\":\"0\",\"hi\":\"1\"}]}", &status);
    const char *prefix = "0.62432998854355087099";
    /* A successful integrator's error field is its numerical estimate, not a failure diagnostic. */
    number_t estimate = num_create_from_text(json_string_value(test_lab_member(response, "error")));
    bool ok = response && status == 200u && test_lab_ok(response, true) &&
              !strcmp(test_lab_text(response, "mode"), "integrator") &&
              !strcmp(test_lab_text(response, "status"), "converged") &&
              !strncmp(test_lab_text(response, "value"), prefix, strlen(prefix)) &&
              *test_lab_text(response, "work_units") && strcmp(test_lab_text(response, "work_units"), "0") &&
              !strcmp(test_lab_text(response, "work_cap"), "5000") &&
              !strcmp(test_lab_text(response, "max_intervals"), "5000") &&
              !test_lab_member(response, "error_code") && !*test_lab_text(response, "raw_error") &&
              test_lab_member(response, "display_error") && !*test_lab_text(response, "display_error") &&
              num_is_real(estimate) && num_is_finite(estimate) && !num_is_nan(estimate) && num_sign(estimate) >= 0;
    ok = ok && lab_presentation_adapt(response);
    const json_t *presentation = test_lab_member(test_lab_member(response, "presentation"), "integrator");
    ok = ok && !strcmp(test_lab_text(presentation, "value_text"), test_lab_text(response, "value"));
    if (!ok)
        fmt_print("386-digit exp(Li(x)) route: HTTP={:d} status={:s} value={:s} work={:s}/{:s} error={:s}\n",
            FMT(status),
            FMT(test_lab_text(response, "status")),
            FMT(test_lab_text(response, "value")),
            FMT(test_lab_text(response, "work_units")),
            FMT(test_lab_text(response, "work_cap")),
            FMT(test_lab_text(response, "error")));
    num_destroy(&estimate);
    json_free(response);
    TEST_ASSERT_TRUE(ok, "386-digit exp(Li(x)) on [0,1] converges through the native route with a 5000 work cap");

    response = evaluate("/integrator-eval",
                        "{\"expression\":\"exp(Li(x))\",\"precision\":386,\"max_intervals\":500,"
                        "\"bounds\":[{\"name\":\"x\",\"lo\":\"0\",\"hi\":\"1\"}]}", &status);
    estimate = num_create_from_text(json_string_value(test_lab_member(response, "error")));
    string_t *display = lab_worker_error_text(NUM_ONE, estimate, 386);
    ok = response && status == 200u && display && string_byte_length(display) > 0u &&
         string_byte_length(display) < 24u &&
         !strcmp(test_lab_text(response, "display_error"), string_c_str(display)) &&
         strcmp(test_lab_text(response, "error"), test_lab_text(response, "display_error")) &&
         lab_presentation_adapt(response);
    presentation = test_lab_member(test_lab_member(response, "presentation"), "integrator");
    string_t *expected = string_sprintf("%s\nerror ≈ %s", test_lab_text(response, "value"),
                                       test_lab_text(response, "display_error"));
    ok = ok && expected && !strcmp(test_lab_text(presentation, "value_text"), string_c_str(expected));
    string_free(expected);
    string_free(display);
    num_destroy(&estimate);
    json_free(response);
    TEST_ASSERT_TRUE(ok, "a limited-budget numerical integral displays a short error while retaining its full estimate");
}

static void test_lab_integrator_improper(void)
{
    unsigned status = 0u;
    json_t *response = evaluate("/integrator-eval",
        "{\"expression\":\"x*ln(e^x-1)/(e^x-1)\",\"precision\":482,\"max_intervals\":5000,"
        "\"bounds\":[{\"name\":\"x\",\"lo\":\"0\",\"hi\":\"inf\"}]}", &status);
    bool ok = response && status == 200u && test_lab_ok(response, true) &&
              !strcmp(test_lab_text(response, "status"), "closed-form fast path") &&
              !strncmp(test_lab_text(response, "value"), "1.20205690315959428539973816151144999", 35u) &&
              strstr(test_lab_text(response, "symbolic"), "ζ(3)") &&
              !strcmp(test_lab_text(response, "work_units"), "1") && !*test_lab_text(response, "raw_error");
    if (!ok) {
        string_t *text = json_to_string(response);
        printf("Improper integral response: %s\n", text ? string_c_str(text) : "NULL");
        string_free(text);
    }
    json_free(response);
    TEST_ASSERT_TRUE(ok, "482-digit improper logarithmic exponential integral returns a labelled exact zeta result");

    response = evaluate("/integrator-eval",
        "{\"expression\":\"exp(x^3)/(x-1)^2\",\"precision\":32,\"max_intervals\":500,"
        "\"bounds\":[{\"name\":\"x\",\"lo\":\"0\",\"hi\":\"2\"}]}", &status);
    const char *message = test_lab_text(response, "error");
    ok = response && status == 422u && !strcmp(message,
         "Numerical integration could not obtain a finite real result within the selected bounds.") &&
         !strstr(message, "bound_") && strstr(test_lab_text(response, "raw_error"), "bound_upper");
    json_free(response);
    TEST_ASSERT_TRUE(ok, "integration failure cards use a concise message while raw protocol records remain diagnostic");
}

static void test_lab_worker_deadline_diagnostic(void)
{
    unsigned status = 0u;
    json_t *response = lab_eval_worker_failure(&status, ETIMEDOUT, 80000u);
    const string_t *deadline = json_number_text(test_lab_member(response, "timeout_ms"));
    bool ok = response && status == 422u && test_lab_ok(response, false) &&
              !strcmp(test_lab_text(response, "error_code"), "ETIMEDOUT") && deadline &&
              !strcmp(string_c_str(deadline), "80000") &&
              !strcmp(test_lab_text(response, "error"), "Native worker timed out after 80000 ms (ETIMEDOUT)");
    json_free(response);
    TEST_ASSERT_TRUE(ok, "saved ETIMEDOUT produces a precise failure code, deadline and message without waiting");

    const int errors[] = {ENOENT, EOVERFLOW};
    for (size_t i = 0u; i < sizeof(errors) / sizeof(*errors); ++i) {
        response = lab_eval_worker_failure(&status, errors[i], 80000u);
        ok = response && status == 422u && test_lab_ok(response, false) &&
             !test_lab_member(response, "error_code") && !test_lab_member(response, "timeout_ms") &&
             !strcmp(test_lab_text(response, "error"),
                     "Native worker could not complete (unavailable or output limit)");
        json_free(response);
        TEST_ASSERT_TRUE(ok, "non-timeout process failures are not misreported as deadline expiry");
    }
    const int stops[] = {ECANCELED, E2BIG, EIO};
    const char *codes[] = {"ECANCELED", "E2BIG", "EIO"};
    for (size_t i = 0; i < sizeof(stops) / sizeof(*stops); ++i) {
        response = lab_eval_worker_failure(&status, stops[i], 80000u);
        ok = response && status == 422u && test_lab_ok(response, false) &&
             !strcmp(test_lab_text(response, "error_code"), codes[i]) && !test_lab_member(response, "timeout_ms");
        json_free(response);
        TEST_ASSERT_TRUE(ok, "control stops retain their precise reason without a false timeout");
    }
}

/* Run real workers sequentially through the native adapters. */
void test_lab_evaluation_cases(void)
{
    TEST_RUN_IN_GROUP(test_lab_integrator_deadline_policy, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_worker_deadline_diagnostic, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_integrator_error_visibility, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_integrator_error_text, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_integrator_high_precision_deadline, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_integrator_improper, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_math_modes, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_expression_contract, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_function_input, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_random, tests, "expression,random,precision");
    TEST_RUN_IN_GROUP(test_lab_evaluation_validation, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_history_preview_render, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_calendar_validation, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_observing_conditions, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_weather_recent_estimate, tests, NULL);
    TEST_RUN_IN_GROUP(test_lab_weather_conditions_cache, tests, NULL);
}
