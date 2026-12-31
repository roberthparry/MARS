/**
 * @file test_sampler.c
 * @brief Public sampler regression coverage and executable README examples.
 *
 * Verifies exact coordinates, callback ownership, adaptive gaps, resource limits,
 * cancellation and independent expression bindings. Examples execute last.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "computation-t.h"
#include "json-t.h"
#include "sampler-t.h"
#include "test_harness.h"
#include "test_database.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sampler_status_t square(number_t t, number_t *x, number_t *y, void *argument)
{
    (void)argument;
    *x = num_clone(t);
    *y = num_mul(t, t);
    return SAMPLER_VALUE;
}

static void test_sampler_uniform(void)
{
    sampler_options_t options = sampler_options_default();
    options.method = SAMPLER_UNIFORM;
    options.intervals = 4;
    sampler_t *sampler = sampler_new(square, NULL, NUM_ZERO, NUM_ONE, &options);
    TEST_ASSERT_NOT_NULL(sampler);
    bool ok = sampler_count(sampler) == 5 && sampler_evaluations(sampler) == 5;
    number_t expected = num_create_from_frac(1, 16);
    ok = ok && num_eq(sampler_point(sampler, 1)->y, expected) && sampler_point(sampler, 0)->break_before &&
         !sampler_point(sampler, 1)->break_before && num_eq(sampler_point(sampler, 4)->parameter, NUM_ONE);
    num_destroy(&expected);
    sampler_free(sampler);
    TEST_ASSERT_TRUE(ok, "uniform exact fractions and endpoint inclusion");
}

static void test_sampler_adaptive(void)
{
    sampler_options_t options = sampler_options_default();
    options.intervals = 1;
    sampler_t *sampler = sampler_new(square, NULL, NUM_ZERO, NUM_ONE, &options);
    TEST_ASSERT_NOT_NULL(sampler);
    bool ok = sampler_count(sampler) > 3 && sampler_evaluations(sampler) <= options.max_evaluations;
    for (size_t i = 1; i < sampler_count(sampler); ++i)
        ok = ok && num_lt(sampler_point(sampler, i - 1)->parameter, sampler_point(sampler, i)->parameter);
    sampler_free(sampler);
    options.max_depth = 0;
    sampler = sampler_new(square, NULL, NUM_ZERO, NUM_ONE, &options);
    ok = ok && sampler && sampler_count(sampler) == 3 && sampler_point(sampler, 1)->break_before &&
         sampler_point(sampler, 2)->break_before;
    sampler_free(sampler);
    TEST_ASSERT_TRUE(ok, "adaptive refinement is ordered and unresolved edges are disconnected");
}

static void test_sampler_derivatives(void)
{
    const char *sources[] = {"cos(4*pi*x)", "100/(1+10000*(x-0.371)^2)", "-(x-0.3)^4"};
    bool ok = true;
    for (size_t i = 0; i < 3; ++i) {
        expr_bindings_t *bindings = NULL;
        expr_t *expression = expr_from_string(sources[i], &bindings);
        sampler_options_t options = sampler_options_default();
        options.intervals = 1;
        options.max_depth = 16;
        sampler_t *samples = sampler_expression(expression, expr_bindings_get(bindings, "x"), NULL,
                                                 NUM_ZERO, NUM_ONE, &options);
        bool low = false, high = false, stationary = false;
        for (size_t j = 0; j < sampler_count(samples); ++j) {
            const sampler_point_t *p = sampler_point(samples, j);
            double y = num_to_double(p->y);
            low |= p->valid && y < -0.9;
            high |= p->valid && y > (i == 0 ? 0.9 : 99.9);
            stationary |= p->stationary;
            if (j)
                ok = ok && num_lt(sampler_point(samples, j - 1)->parameter, p->parameter);
        }
        ok = ok && samples && sampler_count(samples) > 3 &&
             (i == 0 ? low && high : i == 1 ? high && stationary : stationary);
        sampler_free(samples);
        expr_free(expression);
        expr_bindings_free(bindings);
    }
    TEST_ASSERT_TRUE(ok, "curvature resolves aliased oscillations; derivative brackets locate narrow and flat peaks");
}

static sampler_status_t unavailable_derivatives(number_t t, number_t *x, number_t *y,
                                                 number_t *dx, number_t *dy, number_t *ddx, number_t *ddy,
                                                 void *argument)
{
    (void)dy;
    (void)ddx;
    *dx = num_clone(NUM_INF);
    *ddy = num_clone(NUM_INF);
    return square(t, x, y, argument);
}

static void test_sampler_derivative_fallback(void)
{
    sampler_options_t options = sampler_options_default();
    options.intervals = 2;
    sampler_t *plain = sampler_new(square, NULL, NUM_ZERO, NUM_ONE, &options);
    sampler_t *fallback = sampler_new_with_derivatives(unavailable_derivatives, NULL, NUM_ZERO, NUM_ONE, &options);
    bool ok = plain && fallback && sampler_count(plain) == sampler_count(fallback);
    for (size_t i = 0; ok && i < sampler_count(plain); ++i)
        ok = num_eq(sampler_point(plain, i)->y, sampler_point(fallback, i)->y) &&
             sampler_point(plain, i)->break_before == sampler_point(fallback, i)->break_before;
    sampler_free(plain);
    sampler_free(fallback);
    TEST_ASSERT_TRUE(ok, "unavailable first and second derivatives retain value-only behaviour");
}

static sampler_status_t reciprocal(number_t t, number_t *x, number_t *y, void *argument)
{
    (void)argument;
    *x = num_clone(t);
    *y = num_is_zero(t) ? num_clone(NUM_NAN) : num_div(NUM_ONE, t);
    return SAMPLER_VALUE;
}

static void test_sampler_gaps(void)
{
    sampler_options_t options = sampler_options_default();
    options.intervals = 2;
    options.max_depth = 5;
    number_t low = num_create_from_long(-1);
    sampler_t *sampler = sampler_new(reciprocal, NULL, low, NUM_ONE, &options);
    TEST_ASSERT_NOT_NULL(sampler);
    bool gap = false, ok = true;
    for (size_t i = 0; i < sampler_count(sampler); ++i) {
        const sampler_point_t *point = sampler_point(sampler, i);
        if (!point->valid) {
            gap = true;
            ok = ok && point->break_before;
            if (i + 1 < sampler_count(sampler))
                ok = ok && sampler_point(sampler, i + 1)->break_before;
        }
    }
    sampler_free(sampler);
    num_destroy(&low);
    TEST_ASSERT_TRUE(ok && gap, "no segment through an evaluated pole");
}

static void test_sampler_unsampled_poles(void)
{
    size_t precision = num_get_default_prec_bits();
    num_set_default_prec_bits(128);
    const char *const sources[] = {"1/(x-1/3)", "zeta(x)", "tan(x)"};
    number_t pi = num_const(NUM_PI), pole[] = {num_create_from_frac(1, 3), NUM_ONE, num_mul(pi, NUM_HALF)};
    number_t lo = num_create_from_long(-10), hi = num_create_from_long(10);
    bool ok = true;
    for (size_t i = 0; i < 3; ++i) {
        expr_bindings_t *bindings = NULL;
        expr_t *expression = expr_from_string(sources[i], &bindings);
        sampler_options_t options = sampler_options_default();
        options.intervals = 64;
        options.max_depth = 8;
        options.relative_tolerance = 0.002;
        options.absolute_tolerance = 1e-5;
        sampler_t *samples = sampler_expression(expression, expr_bindings_get(bindings, "x"), NULL, lo, hi, &options);
        bool crossed = false;
        for (size_t j = 1; j < sampler_count(samples); ++j) {
            const sampler_point_t *a = sampler_point(samples, j - 1), *b = sampler_point(samples, j);
            if (num_lt(a->parameter, pole[i]) && num_gt(b->parameter, pole[i])) {
                crossed = true;
                ok = ok && (!a->valid || !b->valid || b->break_before);
            }
        }
        ok = ok && samples && crossed;
        sampler_free(samples);
        expr_free(expression);
        expr_bindings_free(bindings);
    }
    num_destroy(&hi);
    num_destroy(&lo);
    for (size_t i = 0; i < 3; ++i)
        num_destroy(&pole[i]);
    num_destroy(&pi);
    num_set_default_prec_bits(precision);
    TEST_ASSERT_TRUE(ok, "rational, zeta and tangent poles between grid points never become connecting segments");
}

static sampler_status_t fail_callback(number_t t, number_t *x, number_t *y, void *argument)
{
    (void)argument;
    *x = num_clone(t);
    *y = num_clone(t);
    errno = EACCES;
    return SAMPLER_ERROR;
}

static void test_sampler_failures(void)
{
    sampler_options_t options = sampler_options_default();
    options.intervals = 1;
    options.max_evaluations = 2;
    TEST_ASSERT_TRUE(!sampler_new(square, NULL, NUM_ZERO, NUM_ONE, &options) && errno == E2BIG, "evaluation cap");
    TEST_ASSERT_TRUE(!sampler_new(fail_callback, NULL, NUM_ZERO, NUM_ONE, NULL) && errno == EACCES, "callback errno");
    TEST_ASSERT_TRUE(!sampler_new(NULL, NULL, NUM_ZERO, NUM_ONE, NULL) && errno == EINVAL, "callback required");
    TEST_ASSERT_TRUE(!sampler_new(square, NULL, NUM_ONE, NUM_ZERO, NULL) && errno == EINVAL, "ordered range");
    options.max_depth = 25;
    TEST_ASSERT_TRUE(!sampler_new(square, NULL, NUM_ZERO, NUM_ONE, &options) && errno == EINVAL, "depth bounded");
    TEST_ASSERT_TRUE(!sampler_point(NULL, 0) && errno == EINVAL, "NULL point");
    sampler_free(NULL);
}

static bool sample_under_control(void *argument)
{
    sampler_t **result = argument;
    *result = sampler_new(square, NULL, NUM_ZERO, NUM_ONE, NULL);
    return *result != NULL;
}

static void test_sampler_control(void)
{
    computation_options_t options = {.work_limit = 2};
    computation_t *control = computation_new(&options);
    sampler_t *result = NULL;
    bool ok = control && !computation_run(control, sample_under_control, &result) && !result &&
              computation_status(control) == COMPUTATION_BUDGET_EXHAUSTED;
    computation_free(control);
    sampler_free(result);
    TEST_ASSERT_TRUE(ok, "cooperative limit discards partial samples");
}

static void test_sampler_expression(void)
{
    expr_bindings_t *bindings = NULL;
    expr_t *expr = expr_from_string("{x^2+a | x=7; a=3}", &bindings);
    TEST_ASSERT_NOT_NULL(expr);
    expr_t *x = expr_bindings_get(bindings, "x");
    sampler_options_t options = sampler_options_default();
    options.method = SAMPLER_UNIFORM;
    options.intervals = 2;
    sampler_t *samples = sampler_expression(expr, x, NULL, NUM_ZERO, NUM_ONE, &options);
    number_t before = expr_eval(x), three = num_create_from_long(3), four = num_create_from_long(4);
    number_t seven = num_create_from_long(7);
    bool ok = samples && num_eq(sampler_point(samples, 0)->y, three) &&
              num_eq(sampler_point(samples, 2)->y, four) && num_eq(before, seven);
    num_destroy(&before);
    num_destroy(&seven);
    num_destroy(&four);
    num_destroy(&three);
    sampler_free(samples);
    options.method = SAMPLER_ADAPTIVE;
    samples = sampler_expression(expr, x, NULL, NUM_ZERO, NUM_ONE, &options);
    number_t two = num_create_from_long(2), original = expr_get_val(x);
    ok = ok && samples && num_eq(sampler_point(samples, 0)->dy, NUM_ZERO) &&
         num_eq(sampler_point(samples, sampler_count(samples) - 1)->dy, two) &&
         num_eq(sampler_point(samples, 0)->ddy, two) && num_to_double(original) == 7;
    num_destroy(&original);
    num_destroy(&two);
    sampler_free(samples);
    expr_free(expr);
    expr_bindings_free(bindings);
    TEST_ASSERT_TRUE(ok, "expression samples use private variable bindings and preserve parameters");
}

static void test_sampler_precision(void)
{
    number_t low = num_create_from_string("1000000000000000000000000000000");
    number_t high = num_add(low, NUM_ONE);
    sampler_options_t options = sampler_options_default();
    options.method = SAMPLER_UNIFORM;
    options.intervals = 4;
    sampler_t *samples = sampler_new(square, NULL, low, high, &options);
    TEST_ASSERT_NOT_NULL(samples);
    bool ok = true;
    for (size_t i = 1; i < sampler_count(samples); ++i)
        ok = ok && num_gt(sampler_point(samples, i)->x, sampler_point(samples, i - 1)->x);
    sampler_free(samples);
    num_destroy(&high);
    num_destroy(&low);
    TEST_ASSERT_TRUE(ok, "large offsets do not collapse to double coordinates");
}

/* README example: sample a formula without changing its original variable. */
static void example_sampler_expression(void)
{
    expr_bindings_t *bindings = NULL;
    expr_t *expression = expr_from_string("x^2", &bindings);
    sampler_options_t options = sampler_options_default();
    options.method = SAMPLER_UNIFORM;
    options.intervals = 2;
    sampler_t *samples = sampler_expression(expression, expr_bindings_get(bindings, "x"), NULL,
                                             NUM_ZERO, NUM_ONE, &options);
    if (samples) {
        fmt_print("Points: {points}\n", FMT(points, sampler_count(samples)));
        fmt_print("Last point: ({x}, {y})\n",
            FMT(x, sampler_point(samples, 2)->x),
            FMT(y, sampler_point(samples, 2)->y));
    }
    bool ok = samples != NULL;
    sampler_free(samples);
    expr_free(expression);
    expr_bindings_free(bindings);
    TEST_ASSERT_TRUE(ok, "README expression samples");
}

static sampler_status_t parametric_curve(number_t t, number_t *x, number_t *y, void *argument)
{
    (void)argument;
    *x = num_mul(t, t);
    *y = num_mul(*x, t);
    return SAMPLER_VALUE;
}

/* README example: the sampler owns both callback outputs, including the parameter-independent x. */
static void example_sampler_callback(void)
{
    sampler_options_t options = sampler_options_default();
    options.method = SAMPLER_UNIFORM;
    options.intervals = 2;
    number_t lower = num_create_from_long(-1);
    sampler_t *samples = sampler_new(parametric_curve, NULL, lower, NUM_ONE, &options);
    if (samples) {
        const sampler_point_t *first = sampler_point(samples, 0);
        const sampler_point_t *last = sampler_point(samples, 2);
        fmt_print("Curve endpoints: ({first_x}, {first_y}) to ({last_x}, {last_y})\n",
            FMT(first_x, first->x),
            FMT(first_y, first->y),
            FMT(last_x, last->x),
            FMT(last_y, last->y));
    }
    bool ok = samples != NULL;
    sampler_free(samples);
    num_destroy(&lower);
    TEST_ASSERT_TRUE(ok, "README parametric callback");
}

static sampler_status_t square_derivatives(number_t t, number_t *x, number_t *y,
                                           number_t *dx, number_t *dy, number_t *ddx, number_t *ddy, void *argument)
{
    (void)argument;
    *x = num_clone(t);
    *y = num_mul(t, t);
    *dx = num_clone(NUM_ONE);
    *dy = num_mul(NUM_TWO, t);
    *ddx = num_clone(NUM_ZERO);
    *ddy = num_clone(NUM_TWO);
    return SAMPLER_VALUE;
}

/* README example: return first and repeated derivatives with the coordinates. */
static void example_sampler_derivatives(void)
{
    sampler_t *samples = sampler_new_with_derivatives(square_derivatives, NULL, NUM_ZERO, NUM_ONE, NULL);
    if (samples) {
        const sampler_point_t *last = sampler_point(samples, sampler_count(samples) - 1);
        fmt_print("Last slope: {last_slope}; curvature: {curvature}\n",
            FMT(last_slope, last->dy),
            FMT(curvature, last->ddy));
    }
    bool ok = samples != NULL;
    sampler_free(samples);
    TEST_ASSERT_TRUE(ok, "README derivative callback");
}

typedef struct {
    number_t left_weight, right_weight;
    number_t trace[16];
    size_t count;
    bool x_axis, retain_cache;
    number_t cache;
} priority_trace_t;

static sampler_status_t priority_values(number_t t, number_t *x, number_t *y, priority_trace_t *trace)
{
    if (trace->count >= sizeof(trace->trace) / sizeof(*trace->trace)) {
        errno = EOVERFLOW;
        return SAMPLER_ERROR;
    }
    trace->trace[trace->count++] = num_clone(t);
    if (trace->retain_cache && num_eq(t, NUM_QUARTER))
        trace->cache = num_create_from_string("123456789123456789123456789123456789/7");
    number_t offset = num_sub(t, NUM_HALF);
    number_t weight = num_gt(t, NUM_HALF) ? trace->right_weight : trace->left_weight;
    number_t squared = num_mul(t, t), local = num_mul(offset, offset), added = num_mul(weight, local);
    number_t value = num_add(squared, added);
    *x = trace->x_axis ? value : num_clone(t);
    *y = trace->x_axis ? num_clone(t) : value;
    num_destroy(&offset); num_destroy(&squared); num_destroy(&local); num_destroy(&added);
    return SAMPLER_VALUE;
}

static sampler_status_t priority_callback(number_t t, number_t *x, number_t *y, void *argument)
{
    return priority_values(t, x, y, argument);
}

static sampler_status_t priority_derivatives(number_t t, number_t *x, number_t *y,
                                              number_t *dx, number_t *dy, number_t *ddx, number_t *ddy,
                                              void *argument)
{
    priority_trace_t *trace = argument;
    sampler_status_t status = priority_values(t, x, y, trace);
    number_t weight = num_gt(t, NUM_HALF) ? trace->right_weight : trace->left_weight;
    number_t offset = num_sub(t, NUM_HALF), weighted = num_mul(weight, offset), sum = num_add(t, weighted);
    number_t first = num_mul(NUM_TWO, sum), weights = num_add(NUM_ONE, weight), second = num_mul(NUM_TWO, weights);
    *dx = trace->x_axis ? first : num_clone(NUM_ONE);
    *dy = trace->x_axis ? num_clone(NUM_ONE) : first;
    *ddx = trace->x_axis ? second : num_clone(NUM_ZERO);
    *ddy = trace->x_axis ? num_clone(NUM_ZERO) : second;
    num_destroy(&offset); num_destroy(&weighted); num_destroy(&sum); num_destroy(&weights);
    return status;
}

static number_t priority_number(const json_t *value)
{
    number_t result = num_new();
    if (!json_number_value(value, &result))
        abort();
    return result;
}

static void priority_trace_clear(priority_trace_t *trace)
{
    for (size_t i = 0; i < trace->count; ++i)
        num_destroy(&trace->trace[i]);
    num_destroy(&trace->left_weight);
    num_destroy(&trace->right_weight);
    num_destroy(&trace->cache);
}

static void priority_order_case(const void *data)
{
    const test_database_case_t *row = data;
    json_t *input = json_from_text(row->input), *expected = json_from_text(row->expected);
    priority_trace_t trace = {.left_weight = priority_number(json_array_get(input, 0)),
                             .right_weight = priority_number(json_array_get(input, 1)), .cache = NUM_NAN};
    const string_t *axis = json_string_value(json_array_get(input, 2));
    trace.x_axis = axis && !strcmp(string_c_str(axis), "x");
    number_t relative = priority_number(json_array_get(input, 3)), limit = priority_number(json_array_get(input, 4));
    unsigned long maximum = 0;
    bool derivatives = false;
    bool ok = num_to_ulong(limit, &maximum) && json_bool_value(json_array_get(input, 5), &derivatives);
    sampler_options_t options = sampler_options_default();
    options.intervals = 2;
    options.max_evaluations = maximum;
    options.relative_tolerance = num_to_double(relative);
    options.absolute_tolerance = options.relative_tolerance ? 0 : 1e-5;
    sampler_t *samples = !ok ? NULL : derivatives ?
        sampler_new_with_derivatives(priority_derivatives, &trace, NUM_ZERO, NUM_ONE, &options) :
        sampler_new(priority_callback, &trace, NUM_ZERO, NUM_ONE, &options);
    ok = ok && !samples && errno == E2BIG && trace.count == maximum && trace.count == json_array_size(expected);
    for (size_t i = 0; ok && i < trace.count; ++i) {
        number_t parameter = num_create_from_text(json_string_value(json_array_get(expected, i)));
        ok = num_eq(parameter, trace.trace[i]);
        num_destroy(&parameter);
    }
    sampler_free(samples);
    priority_trace_clear(&trace);
    num_destroy(&relative); num_destroy(&limit);
    json_free(input); json_free(expected);
    TEST_ASSERT_TRUE(ok, string_c_str(row->name));
}

static void test_sampler_priority_order(void)
{
    test_run_database_cases(__FILE__, __LINE__, "sampler.priority", "test_sampler_priority_order", priority_order_case);
}

static void test_sampler_callback_cache(void)
{
    priority_trace_t trace = {.left_weight = NUM_ONE, .right_weight = num_create_from_long(100),
                             .retain_cache = true, .cache = NUM_NAN};
    sampler_options_t options = sampler_options_default();
    options.intervals = 2;
    options.max_evaluations = 7;
    options.relative_tolerance = 0;
    options.absolute_tolerance = 1e-5;
    sampler_t *samples = sampler_new(priority_callback, &trace, NUM_ZERO, NUM_ONE, &options);
    int error = errno;
    number_t expected = num_create_from_string("123456789123456789123456789123456789/7");
    bool ok = !samples && error == E2BIG && trace.count == 7 && num_eq(trace.cache, expected);
    sampler_free(samples);
    priority_trace_clear(&trace);
    num_destroy(&expected);
    TEST_ASSERT_TRUE(ok, "callback-owned cached numbers outlive individual priority probes");
}

int tests_main(void)
{
    TEST_RUN_CASE(test_sampler_uniform, NULL);
    TEST_RUN_CASE(test_sampler_adaptive, NULL);
    TEST_RUN_CASE(test_sampler_derivatives, NULL);
    TEST_RUN_CASE(test_sampler_derivative_fallback, NULL);
    TEST_RUN_CASE(test_sampler_gaps, NULL);
    TEST_RUN_CASE(test_sampler_unsampled_poles, NULL);
    TEST_RUN_CASE(test_sampler_failures, NULL);
    TEST_RUN_CASE(test_sampler_control, NULL);
    TEST_RUN_CASE(test_sampler_expression, NULL);
    TEST_RUN_CASE(test_sampler_precision, NULL);
    TEST_RUN_CASE(test_sampler_priority_order, NULL);
    TEST_RUN_CASE(test_sampler_callback_cache, NULL);
    TEST_SECTION("README examples");
    TEST_RUN_OUTPUT(example_sampler_expression);
    TEST_RUN_OUTPUT(example_sampler_callback);
    TEST_RUN_OUTPUT(example_sampler_derivatives);
    return TEST_EXIT_CODE();
}
