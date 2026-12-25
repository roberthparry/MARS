/**
 * @file test_expression.c
 * @brief Expression suite entry point and README examples.
 *
 * Assembles the expression test groups and runs complete documented usage examples after ordinary tests. Shared
 * helper files provide individual arithmetic, calculus and formatting cases.
 *
 * Used by the project test harness for regression verification. Select cases through tests/test_config.json and
 * run suites sequentially; this source is not part of the installed library.
 */

#include <math.h>
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "computation-t.h"
#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "internal/expr_internal.h"
#include "test_database.h"
#include "test_expr.h"
#define MARS_TEST_EXPR_SERIES_INTERNAL_ACCESS
#include "test_expr_series_readme.h"

static bool test_expr_suite_setup(void);
static int expr_number_exact_equal(const void *got, const void *want, void *ctx);
static int expr_number_close_equal(const void *got_input, const void *want_input, void *ctx);
static int expr_number_format(const void *value, test_text_t *out, void *ctx);
static number_t expr_error_magnitude(number_t got, number_t want);

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);
TEST_SUITE_SETUP(test_expr_suite_setup);

#pragma GCC diagnostic ignored "-Wunused-function"

static bool test_expr_suite_setup(void)
{
    test_register_validity_checker("expr-number-exact", expr_validity_contract_number_exact());
    test_register_validity_checker("expr-number-close", expr_validity_contract_number_close());
    return TEST_REQUIRE_VALIDITY_CHECKER("expr-number-exact") && TEST_REQUIRE_VALIDITY_CHECKER("expr-number-close");
}

static int expr_number_exact_equal(const void *got, const void *want, void *ctx)
{
    (void)ctx;
    return num_eq(*(const number_t *)got, *(const number_t *)want);
}

static number_t expr_error_magnitude(number_t got, number_t want)
{
    number_t promoted_got = num_clone(got);
    number_t diff;
    number_t error;

    if (num_get_prec_bits(want) > 0u && num_set_prec_bits(&promoted_got, num_get_prec_bits(want)) != 0) {
        num_destroy(&promoted_got);
        return num_create_from_double(NAN);
    }
    diff = num_sub(promoted_got, want);
    num_destroy(&promoted_got);
    if (num_is_real(diff)) {
        error = num_abs(diff);
        num_destroy(&diff);
        return error;
    }
    {
        number_t real = num_real_part(diff);
        number_t imag = num_imag_part(diff);
        number_t mag = num_hypot(real, imag);

        num_destroy(&imag);
        num_destroy(&real);
        num_destroy(&diff);
        return mag;
    }
}

static int expr_number_close_equal(const void *got_input, const void *want_input, void *ctx)
{
    number_t got = *(const number_t *)got_input;
    number_t want = *(const number_t *)want_input;
    number_t error;
    number_t one;
    number_t tolerance;
    int ok;

    (void)ctx;
    if (num_eq(got, want))
        return 1;

    error = expr_error_magnitude(got, want);
    one = num_create_from_double(1.0);
    if (num_set_prec_bits(&one, 106u) != 0) {
        num_destroy(&one);
        num_destroy(&error);
        return 0;
    }
    tolerance = num_ldexp(one, 4 - 106);
    ok = num_le(error, tolerance);
    num_destroy(&tolerance);
    num_destroy(&one);
    num_destroy(&error);
    return ok;
}

static int expr_number_format(const void *value, test_text_t *out, void *ctx)
{
    string_t *text;

    (void)ctx;
    if (!out)
        return -1;
    text = num_to_string(*(const number_t *)value);
    if (!text)
        return test_text_append_cstr(out, "<num_to_string failed>");
    if (test_text_append_cstr(out, string_c_str(text)) != 0) {
        string_free(text);
        return -1;
    }
    string_free(text);
    return 0;
}

const test_validity_contract_t *expr_validity_contract_number_exact(void)
{
    static const test_validity_contract_t contract =
        TEST_VALIDITY_CONTRACT("expr-number-exact", expr_number_exact_equal, expr_number_format, NULL);

    return &contract;
}

const test_validity_contract_t *expr_validity_contract_number_close(void)
{
    static const test_validity_contract_t contract =
        TEST_VALIDITY_CONTRACT("expr-number-close", expr_number_close_equal, expr_number_format, NULL);

    return &contract;
}

/* ------------------------------------------------------------------------- */
/* Compact qfloat_t comparison (kept exactly as-is, but using harness colours) */
/* ------------------------------------------------------------------------- */

void check_q_at(const char *file, int line, int col, const char *label, qfloat_t got, qfloat_t want)
{
    qfloat_t diff = qf_sub(got, want);
    double abs_err = fabs(qf_to_double(diff));
    double exp_d = fabs(qf_to_double(want));

    double rel_err = (exp_d > 0) ? abs_err / exp_d : abs_err;

    const double ABS_TOL = 1e-15;
    const double REL_TOL = 1e-15;

    if (abs_err < ABS_TOL || rel_err < REL_TOL) {
        printf("%s%sPASS%s %-32s  got=", C_BOLD, C_GREEN, C_RESET, label);
        fmt_print("{:.34q}", FMT(got));
        printf("\n");
        return;
    }

    printf("%s%sFAIL%s %s: %s:%d:%d: got=", C_BOLD, C_RED, C_RESET, label, file, line, col);
    TEST_FAIL();

    fmt_print("{:.34q}", FMT(got));

    printf(" want=");
    fmt_print("{:.34q}", FMT(want));

    printf(" diff=");
    fmt_print("{:.34q}", FMT(diff));

    printf("\n");
}

void print_expr_of(const expr_t *f)
{
    char *s = expr_to_string(f, style_EXPRESSION);
    printf(C_YELLOW "     = %s\n" C_RESET, s);
    free(s);
}

static string_t *format_num_at_own_precision(const number_t value)
{
    char fmt[32];
    char *out;
    string_t *text;
    size_t significant_digits = num_get_prec_digits(value);
    int needed;
    size_t precision;

    if (num_is_exact(value) || significant_digits == 0u)
        return num_to_string(value);

    precision = significant_digits > 0u ? significant_digits - 1u : 0u;
    snprintf(fmt, sizeof(fmt), "%%.%zuN", precision);
    needed = num_sprintf(NULL, 0u, fmt, value);
    if (needed < 0)
        return NULL;
    out = malloc((size_t)needed + 1u);
    if (!out)
        return NULL;
    if (num_sprintf(out, (size_t)needed + 1u, fmt, value) < 0) {
        free(out);
        return NULL;
    }
    text = string_new_with(out);
    free(out);
    return text;
}

static void print_num_line(const char *label, const number_t value)
{
    string_t *text = format_num_at_own_precision(value);

    if (!text)
        text = num_to_string(value);
    if (text)
        fmt_print("{label:<8s} = {text}\n", FMT(label), FMT(text));
    else
        fmt_print("{label:<8s} = (unavailable)\n", FMT(label));
    string_free(text);
}

static expr_t *make_readme_f(expr_t *x)
{
    number_t two = num_create_from_long(2);
    number_t three = num_create_from_long(3);
    number_t seven = num_create_from_long(7);
    expr_t *sinx = expr_sin(x);
    expr_t *exp_sx = expr_exp(sinx);
    expr_t *x2 = expr_pow(x, &two);
    expr_t *term2 = expr_mul_num(x2, &three);
    expr_t *f0 = expr_add(exp_sx, term2);
    expr_t *f = expr_sub_num(f0, &seven);

    expr_free(sinx);
    expr_free(exp_sx);
    expr_free(x2);
    expr_free(term2);
    expr_free(f0);
    num_destroy(&two);
    num_destroy(&seven);
    num_destroy(&three);

    return f;
}

static int run_readme_example(void)
{
    const size_t old_prec_bits = num_get_default_prec_bits();
    number_t x0;
    expr_t *x;
    expr_t *f;
    expr_t *df_dx;
    const expr_t *d2f_dx;
    number_t f_val;
    number_t d1_val;
    number_t d2_val;

    if (num_set_default_prec_bits(384u) != 0)
        return 1;
    x0 = num_create_from_string("1.25");
    x = expr_new_named_var(x0, "x");
    num_destroy(&x0);
    if (!x) {
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }

    f = make_readme_f(x);
    if (!f) {
        expr_free(x);
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }

    df_dx = expr_create_deriv(f, x);
    if (!df_dx) {
        expr_free(f);
        expr_free(x);
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }

    d2f_dx = expr_get_deriv(df_dx, x);
    if (!d2f_dx) {
        expr_free(df_dx);
        expr_free(f);
        expr_free(x);
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }

    f_val = expr_eval(f);
    d1_val = expr_eval(df_dx);
    d2_val = expr_eval(d2f_dx);

    fmt_print("f(x)    = {f}\n", FMT(f));
    fmt_print("f'(x)   = {df_dx}\n", FMT(df_dx));
    fmt_print("f''(x)  = {d2f_dx}\n", FMT(d2f_dx));

    fmt_print("\nAt x = 1.25 (384 bits, {digits} significant digits):\n", FMT(digits, num_get_prec_digits(f_val)));
    print_num_line("f(x)", f_val);
    print_num_line("f'(x)", d1_val);
    print_num_line("f''(x)", d2_val);

    num_destroy(&d2_val);
    num_destroy(&d1_val);
    num_destroy(&f_val);
    expr_free(df_dx);
    expr_free(f);
    expr_free(x);
    num_set_default_prec_bits(old_prec_bits);
    return 0;
}

static int run_readme_from_string_example(void)
{
    const size_t old_prec_bits = num_get_default_prec_bits();
    expr_bindings_t *bindings = NULL;
    expr_t *x;
    expr_t *f;
    expr_t *df_dx;
    const expr_t *d2f_dx;
    number_t f_val;
    number_t d1_val;
    number_t d2_val;

    if (num_set_default_prec_bits(384u) != 0)
        return 1;
    f = expr_from_string("{ exp(sin(x)) + 3*x^2 - 7 | x = 1.25 }", &bindings);
    if (!f) {
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }
    x = expr_bindings_get(bindings, "x");
    if (!x) {
        expr_free(f);
        expr_bindings_free(bindings);
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }

    df_dx = expr_create_deriv(f, x);
    if (!df_dx) {
        expr_free(f);
        expr_bindings_free(bindings);
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }

    d2f_dx = expr_get_deriv(df_dx, x);
    if (!d2f_dx) {
        expr_free(df_dx);
        expr_free(f);
        expr_bindings_free(bindings);
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }

    f_val = expr_eval(f);
    d1_val = expr_eval(df_dx);
    d2_val = expr_eval(d2f_dx);

    fmt_print("f(x)    = {f}\n", FMT(f));
    fmt_print("f'(x)   = {df_dx}\n", FMT(df_dx));
    fmt_print("f''(x)  = {d2f_dx}\n", FMT(d2f_dx));

    fmt_print("\nAt x = 1.25 (384 bits, {digits} significant digits):\n", FMT(digits, num_get_prec_digits(f_val)));
    print_num_line("f(x)", f_val);
    print_num_line("f'(x)", d1_val);
    print_num_line("f''(x)", d2_val);

    num_destroy(&d2_val);
    num_destroy(&d1_val);
    num_destroy(&f_val);
    expr_free(df_dx);
    expr_free(f);
    expr_bindings_free(bindings);
    num_set_default_prec_bits(old_prec_bits);
    return 0;
}

static int run_readme_partial_example(void)
{
    const size_t old_prec_bits = num_get_default_prec_bits();
    number_t x0;
    number_t y0;
    expr_t *x;
    expr_t *y;
    expr_t *x2;
    expr_t *xy;
    expr_t *y2;
    expr_t *t0;
    expr_t *f;
    expr_t *df_dx;
    expr_t *df_dy;
    expr_t *d2f_dxdy;
    const expr_t *p;
    number_t value;

    if (num_set_default_prec_bits(384u) != 0)
        return 1;
    x0 = num_create_from_string("1");
    y0 = num_create_from_string("2");
    x = expr_new_named_var(x0, "x");
    y = expr_new_named_var(y0, "y");
    num_destroy(&y0);
    num_destroy(&x0);
    x2 = expr_pow_d(x, 2.0);
    xy = expr_mul(x, y);
    y2 = expr_pow_d(y, 2.0);
    t0 = expr_add(x2, xy);
    f = expr_add(t0, y2);

    if (!x || !y || !x2 || !xy || !y2 || !t0 || !f) {
        expr_free(f);
        expr_free(t0);
        expr_free(y2);
        expr_free(xy);
        expr_free(x2);
        expr_free(y);
        expr_free(x);
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }

    df_dx = expr_create_deriv(f, x);
    df_dy = expr_create_deriv(f, y);
    d2f_dxdy = expr_create_2nd_deriv(f, x, y);
    if (!df_dx || !df_dy || !d2f_dxdy) {
        expr_free(d2f_dxdy);
        expr_free(df_dy);
        expr_free(df_dx);
        expr_free(f);
        expr_free(t0);
        expr_free(y2);
        expr_free(xy);
        expr_free(x2);
        expr_free(y);
        expr_free(x);
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }

    value = expr_eval(f);
    fmt_print("At x=1, y=2 (384 bits, {digits} significant digits):\n", FMT(digits, num_get_prec_digits(value)));
    print_num_line("f", value);
    num_destroy(&value);
    value = expr_eval(df_dx);
    print_num_line("∂f/∂x", value);
    num_destroy(&value);
    value = expr_eval(df_dy);
    print_num_line("∂f/∂y", value);
    num_destroy(&value);
    value = expr_eval(d2f_dxdy);
    print_num_line("∂²f/∂x∂y", value);
    num_destroy(&value);

    p = expr_get_deriv(f, x);
    if (!p) {
        expr_free(d2f_dxdy);
        expr_free(df_dy);
        expr_free(df_dx);
        expr_free(f);
        expr_free(t0);
        expr_free(y2);
        expr_free(xy);
        expr_free(x2);
        expr_free(y);
        expr_free(x);
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }

    x0 = num_create_from_string("3");
    expr_set_val(x, x0);
    num_destroy(&x0);
    fmt_print("\nAfter x=3:\n");
    value = expr_eval(df_dx);
    print_num_line("∂f/∂x", value);
    num_destroy(&value);
    value = expr_eval(df_dy);
    print_num_line("∂f/∂y", value);
    num_destroy(&value);

    expr_free(d2f_dxdy);
    expr_free(df_dy);
    expr_free(df_dx);
    expr_free(f);
    expr_free(t0);
    expr_free(y2);
    expr_free(xy);
    expr_free(x2);
    expr_free(y);
    expr_free(x);
    num_set_default_prec_bits(old_prec_bits);
    return 0;
}

static int run_readme_eval_derivatives_example(void)
{
    const size_t old_prec_bits = num_get_default_prec_bits();
    number_t x0;
    number_t y0;
    expr_t *x;
    expr_t *y;
    expr_t *xy;
    expr_t *sin_xy;
    expr_t *exp_xy;
    expr_t *log_y;
    expr_t *x_log_y;
    expr_t *f;
    const expr_t *vars[2];
    number_t value;
    number_t grads[2];

    if (num_set_default_prec_bits(384u) != 0)
        return 1;

    x0 = num_create_from_string("1");
    y0 = num_create_from_string("2");
    x = expr_new_named_var(x0, "x");
    y = expr_new_named_var(y0, "y");
    num_destroy(&y0);
    num_destroy(&x0);
    xy = expr_mul(x, y);
    sin_xy = expr_sin(xy);
    exp_xy = expr_exp(sin_xy);
    log_y = expr_log(y);
    x_log_y = expr_mul(x, log_y);
    f = expr_add(exp_xy, x_log_y);

    if (!x || !y || !xy || !sin_xy || !exp_xy || !log_y || !x_log_y || !f) {
        expr_free(f);
        expr_free(x_log_y);
        expr_free(log_y);
        expr_free(exp_xy);
        expr_free(sin_xy);
        expr_free(xy);
        expr_free(y);
        expr_free(x);
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }

    vars[0] = x;
    vars[1] = y;
    if (expr_eval_derivatives(f, 2u, vars, &value, grads) != 0) {
        expr_free(f);
        expr_free(x_log_y);
        expr_free(log_y);
        expr_free(exp_xy);
        expr_free(sin_xy);
        expr_free(xy);
        expr_free(y);
        expr_free(x);
        num_set_default_prec_bits(old_prec_bits);
        return 1;
    }

    fmt_print("Evaluating derivatives at x=1, y=2 (384 bits, {digits} significant digits):\n",
        FMT(digits, num_get_prec_digits(value)));
    print_num_line("f", value);
    print_num_line("∂f/∂x", grads[0]);
    print_num_line("∂f/∂y", grads[1]);

    num_destroy(&grads[1]);
    num_destroy(&grads[0]);
    num_destroy(&value);
    expr_free(f);
    expr_free(x_log_y);
    expr_free(log_y);
    expr_free(exp_xy);
    expr_free(sin_xy);
    expr_free(xy);
    expr_free(y);
    expr_free(x);
    num_set_default_prec_bits(old_prec_bits);
    return 0;
}

static int run_README_md_example(void)
{
    if (run_readme_example() != 0)
        return 1;
    putchar('\n');
    if (run_readme_from_string_example() != 0)
        return 1;
    putchar('\n');
    if (run_readme_partial_example() != 0)
        return 1;
    putchar('\n');
    if (run_readme_eval_derivatives_example() != 0)
        return 1;
    return 0;
}

static void example_readme_examples(void)
{
    TEST_ASSERT_TRUE(run_README_md_example() == 0, "README examples run");
}

/* README example: preserve the prime-factor product of an integer wider than 1,024 bits. */
static void example_exact_factorisation(void)
{
    expr_t *expression = expr_from_string("factors(2^512*3^256*5^128)", NULL);
    string_t *text = expression ? expr_to_text(expression, style_EXPRESSION) : NULL;
    TEST_ASSERT_TRUE(text != NULL, "README exact factorisation succeeds");
    if (text) {
        TEST_ASSERT_STR_EQ(string_c_str(text), "{ a₀⁵¹²·a₁²⁵⁶·a₂¹²⁸ | ; a₀ = 2, a₁ = 3, a₂ = 5 }");
        TEST_ASSERT_TRUE(fmt_print("{text}\n", FMT(text)) != EOF, "README exact factorisation output");
    }
    string_free(text);
    expr_free(expression);
}

static void example_round(void)
{
    /* README example: nearest-integer rounding in docs/expression.md. */
    const char *inputs[] = {"round(2.49)", "round(2.5)", "round(-2.5)", "roundn(1234.567,2)",
                            "roundn(1234,-2)", "rounds(1234.567,2)", "rounds(0.001234,2)"};
    const double expected[] = {2.0, 3.0, -3.0, 1234.57, 1200.0, 1200.0, 0.0012};
    for (size_t i = 0u; i < sizeof(inputs) / sizeof(*inputs); ++i) {
        expr_t *expression = expr_from_string(inputs[i], NULL);
        ASSERT_NOT_NULL(expression);
        double value = qf_to_double(expr_eval_qf(expression));
        fmt_print("{value:.10g}\n", FMT(value));
        TEST_ASSERT_TRUE(value == expected[i], "README round output");
        expr_free(expression);
    }
}

/* README example: principal indexed radicals and exact rational powers in docs/expression.md. */
static void example_indexed_roots(void)
{
    const char *sources[] = {"cubrt(x)", "root(x,4)", "root(x,12)", "4^(3/2)", "9^(3/2)", "(9/4)^(3/2)"};
    const char *expected[] = {"³√x", "⁴√x", "¹²√x", "8", "27", "²⁷⁄₈"};
    for (size_t i = 0; i < sizeof(sources) / sizeof(*sources); ++i) {
        expr_t *expr = expr_from_string(sources[i], NULL);
        expr_t *simplified = expr_simplify(expr);
        char *text = simplified ? expr_to_string(simplified, style_UNBOUND) : NULL;
        expr_free(simplified);
        bool ok = text && strcmp(text, expected[i]) == 0;
        if (text)
            fmt_print("{text}\n", FMT(text));
        free(text);
        expr_free(expr);
        TEST_ASSERT_TRUE(ok, "README indexed root output");
    }
}

/* README example: MARS's explicitly defined Lambert sum in docs/expression.md. */
static void example_lambert_sum(void)
{
    expr_t *expression = expr_from_string("lambert_S(-1,1,1,1,-1,4)", NULL);
    number_t value = expr_eval(expression);
    fmt_print("{value:.1f}\n", FMT(value, num_to_double(value)));
    TEST_ASSERT_TRUE(num_to_double(value) == -2.5, "README Lambert sum output");
    num_destroy(&value);
    expr_free(expression);
}

/* ------------------------------------------------------------------------- */
/* Arithmetic tests                                                          */
/* ------------------------------------------------------------------------- */

typedef struct {
    expr_real_sample_t *sample;
    double point;
} real_sample_control_t;

static bool real_sample_controlled(void *argument)
{
    real_sample_control_t *context = argument;
    double result;
    return expr_real_sample_eval(context->sample, &context->point, &result);
}

static void real_sample_database_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_bindings_t *bindings = NULL;
    expr_t *expression = expr_from_string(string_c_str(row->input), &bindings);
    const char *names[] = {"x", "y", "z"};
    expr_t *axes[3];
    bool detached[3];
    double coordinates[3];
    for (unsigned i = 0; i < 3; ++i) {
        axes[i] = expr_bindings_get(bindings, names[i]);
        detached[i] = !axes[i];
        if (detached[i])
            axes[i] = expr_new_named_var(NUM_ZERO, names[i]);
        number_t value = expr_get_val(axes[i]);
        coordinates[i] = num_to_double(value);
        num_destroy(&value);
    }
    bool derivative = !strcmp(string_c_str(row->operation), "real_sum_derivative");
    expr_t *reference = derivative ? expr_create_deriv(expression, axes[0]) : NULL;
    if (derivative) {
        expr_t *next = expr_finite_sum_sample_derivative(expression, axes[0]);
        expr_free(expression);
        expression = next;
    }
    const expr_t *inputs[] = {axes[0], axes[1], axes[2]};
    expr_real_sample_t *sample = expr_real_sample_new(expression, inputs, 3);
    number_t expected = expression ? expr_eval(reference ? reference : expression) : NUM_NAN;
    double result = 12345, error = 0;
    bool estimate = !strcmp(string_c_str(row->expected), "estimate");
    bool accepted = estimate ? expr_real_sample_estimate(sample, coordinates, &result, &error) :
                              expr_real_sample_eval(sample, coordinates, &result);
    bool wanted = estimate || !strcmp(string_c_str(row->expected), "accept");
    bool ok = expression && (!derivative || reference) && accepted == wanted;
    if (wanted)
        ok = ok && num_is_real(expected) && num_is_finite(expected) &&
             fabs(result - num_to_double(expected)) <= (estimate ? error : 1e-12 * fmax(1, fabs(result)));
    else
        ok = ok && result == 12345;
    if (estimate)
        ok = ok && error >= 0 && error <= 1e-7 * fmax(1, fabs(result)) &&
             fabs(result - num_to_double(expected)) <= error;
    number_t unchanged = expression ? expr_eval(reference ? reference : expression) : NUM_NAN;
    ok = ok && ((num_is_nan(expected) && num_is_nan(unchanged)) || num_eq(expected, unchanged));
    if (!ok)
        fprintf(stderr, "sample %s: plan=%s accepted=%d value=%.17g expected=%.17g\n",
                string_c_str(row->name), sample ? "yes" : "no", accepted, result, num_to_double(expected));
    num_destroy(&unchanged);
    num_destroy(&expected);
    expr_real_sample_free(sample);
    expr_free(reference);
    expr_free(expression);
    expr_bindings_free(bindings);
    for (unsigned i = 0; i < 3; ++i)
        if (detached[i])
            expr_free(axes[i]);
    TEST_ASSERT_TRUE(ok, "guarded arithmetic and finite sums agree with native evaluation or request safe fallback");
}

static void atan_derivative_sample_row(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(numbers);
    expr_bindings_t *bindings = NULL;
    expr_t *expression = expr_from_string(string_c_str(row->input), &bindings);
    expr_t *axis = expr_bindings_get(bindings, "x");
    if (!axis)
        axis = expr_bindings_get(bindings, "t");
    const expr_t *axes[] = {axis};
    number_t coordinate = axis ? expr_get_val(axis) : NUM_NAN;
    expr_t *reduced = expr_finite_progression_sample_form(expression, axes, 1);
    bool reject = !strcmp(string_c_str(row->expected), "reject");
    bool ok = expression && axis && (reject ? !reduced : reduced != NULL);
    if (reduced) {
        expr_t *reference = expr_from_string(string_c_str(row->expected), NULL);
        number_t got = expr_eval(reduced), wanted = reference ? expr_eval(reference) : NUM_NAN;
        number_t difference = num_abs(num_sub(got, wanted));
        number_t tolerance = num_mul(num_create_from_double(1e-12), num_add(NUM_ONE, num_abs(wanted)));
        ok = ok && reference && num_is_real(got) && num_is_finite(got) && num_le(difference, tolerance);
        double point = num_to_double(coordinate), value = 0;
        expr_real_sample_t *fast = expr_real_sample_new(reduced, axes, 1);
        ok = ok && fast && expr_real_sample_eval(fast, &point, &value) &&
             fabs(value - num_to_double(wanted)) <= 1e-10 * fmax(1, fabs(value));
        expr_real_sample_free(fast);
        expr_free(reference);
    }
    number_t lower = NUM_NAN, upper = NUM_NAN;
    bool ranged = expr_finite_atan_derivative_sample_bounds(expression, axis, &lower, &upper);
    ok = ok && ranged == !reject && (!ranged || (num_is_real(lower) && num_lt(lower, upper))) &&
         num_eq(coordinate, expr_get_val(axis));
    if (!ok)
        fprintf(stderr, "arctangent derivative sample %s: recognised=%d ranged=%d\n",
                string_c_str(row->name), reduced != NULL, ranged);
    expr_free(reduced);
    expr_free(expression);
    expr_bindings_free(bindings);
    TEST_ASSERT_TRUE(ok, "complete digamma identities sample as real rational sums through their removable point");
}

static void test_expr_atan_derivative_sample(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.atan_derivative_sample", NULL, atan_derivative_sample_row);
}

static void test_expr_real_sample(void)
{
    const char *sources[] = {"cos(z)-sin(pi-x*y)", "x^2+y^2+z^2-1", "x/(y+2)-z", "abs(x)-y",
                             "exp(-x^2/2)", "log(x+2)", "acos(sin(x*y))"};
    const double coordinates[] = {0.37, -0.29, 0.61};
    for (size_t i = 0; i < sizeof(sources) / sizeof(*sources); ++i) {
        expr_bindings_t *bindings = NULL;
        expr_t *expression = expr_from_string(sources[i], &bindings);
        const char *names[] = {"x", "y", "z"};
        expr_t *axes[3];
        bool detached[3];
        for (unsigned j = 0; j < 3; ++j) {
            axes[j] = expr_bindings_get(bindings, names[j]);
            detached[j] = !axes[j];
            if (!axes[j])
                axes[j] = expr_new_named_var(NUM_NAN, names[j]);
            number_t coordinate = num_create_from_double(coordinates[j]);
            expr_set_val(axes[j], coordinate);
            num_destroy(&coordinate);
        }
        const expr_t *inputs[] = {axes[0], axes[1], axes[2]};
        expr_real_sample_t *sample = expr_real_sample_new(expression, inputs, 3);
        number_t expected = expr_eval(expression);
        double result = NAN;
        bool agrees = sample && expr_real_sample_eval(sample, coordinates, &result) &&
                      fabs(result - num_to_double(expected)) < 1e-12;
        if (!agrees)
            fprintf(stderr, "sample %s: plan=%s result=%.17g expected=%.17g\n", sources[i], sample ? "yes" : "no",
                    result, num_to_double(expected));
        TEST_ASSERT_TRUE(agrees, "guarded sampling agrees with native value");
        number_t unchanged = expr_eval(expression);
        TEST_ASSERT_TRUE(num_eq(expected, unchanged), "sampling leaves the original bindings and value untouched");
        num_destroy(&unchanged);
        num_destroy(&expected);
        expr_real_sample_free(sample);
        expr_free(expression);
        expr_bindings_free(bindings);
        for (unsigned j = 0; j < 3; ++j)
            if (detached[j])
                expr_free(axes[j]);
    }
    const char *fallbacks[] = {"sin(x)", "1/x", "(10000000000000000+x)-10000000000000000", "zeta(x)"};
    const double points[] = {1e20, 0, 0.25, 1};
    for (size_t i = 0; i < sizeof(points) / sizeof(*points); ++i) {
        expr_bindings_t *bindings = NULL;
        expr_t *expression = expr_from_string(fallbacks[i], &bindings);
        const expr_t *axis[] = {expr_bindings_get(bindings, "x")};
        expr_real_sample_t *sample = expr_real_sample_new(expression, axis, 1);
        double result = NAN;
        TEST_ASSERT_TRUE(!expr_real_sample_eval(sample, &points[i], &result),
                         "large arguments, poles, cancellation and unsupported operations request native fallback");
        expr_real_sample_free(sample);
        expr_free(expression);
        expr_bindings_free(bindings);
    }
    expr_bindings_t *bindings = NULL;
    expr_t *expression = expr_from_string("sin(x)+cos(x)", &bindings);
    const expr_t *axis[] = {expr_bindings_get(bindings, "x")};
    real_sample_control_t context = {.sample = expr_real_sample_new(expression, axis, 1), .point = 0.5};
    computation_options_t options = {.work_limit = 1};
    computation_t *control = computation_new(&options);
    TEST_ASSERT_TRUE(context.sample && control && !computation_run(control, real_sample_controlled, &context) &&
                     computation_status(control) == COMPUTATION_BUDGET_EXHAUSTED,
                     "fast sampling preserves native computation work limits");
    computation_free(control);
    control = computation_new(NULL);
    computation_cancel(control);
    TEST_ASSERT_TRUE(control && !computation_run(control, real_sample_controlled, &context) &&
                     computation_status(control) == COMPUTATION_CANCELLED, "cancelled sampling cannot publish a value");
    computation_free(control);
    expr_real_sample_free(context.sample);
    expr_free(expression);
    expr_bindings_free(bindings);
    bindings = NULL;
    expression = expr_from_string("sum(k,1,1000,tan(k*x))", &bindings);
    axis[0] = expr_bindings_get(bindings, "x");
    context.sample = expr_real_sample_new(expression, axis, 1);
    options.work_limit = 16;
    control = computation_new(&options);
    TEST_ASSERT_TRUE(context.sample && control && !computation_run(control, real_sample_controlled, &context) &&
                     computation_status(control) == COMPUTATION_BUDGET_EXHAUSTED,
                     "compiled finite sums check computation controls between terms");
    computation_free(control);
    expr_real_sample_free(context.sample);
    expr_free(expression);
    expr_bindings_free(bindings);
    test_run_database_cases(__FILE__, __LINE__, "expression.real_sample", "tests.test_expr_real_sample",
                            real_sample_database_row);
    test_run_database_cases(__FILE__, __LINE__, "expression.real_sum_derivative", "tests.test_expr_real_sample",
                            real_sample_database_row);
}

static void test_expression_database_row(const void *data)
{
    const test_database_case_t *row = data;
    TEST_ASSERT_TRUE(!strcmp(string_c_str(row->operation), "evaluate"), "known expression case operation");
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    expr_t *input = expr_from_text(row->input, NULL), *expected = expr_from_text(row->expected, NULL);
    number_t got = input ? expr_eval(input) : NUM_NAN, want = expected ? expr_eval(expected) : NUM_NAN;
    bool ok = input && expected && num_eq(got, want);
    num_destroy(&got);
    num_destroy(&want);
    expr_free(input);
    expr_free(expected);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "expression table input evaluates to its expected exact value");
}

static void test_expression_database_cases(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression", "tests.test_expression_database_cases",
                              test_expression_database_row);
}

static void test_expression_display_row(const void *data)
{
    const test_database_case_t *row = data;
    const char *category = string_c_str(row->operation);
    num_display_t wanted = !strcmp(category, "exact") ? NUM_DISPLAY_EXACT :
                           !strcmp(category, "mixed") ? NUM_DISPLAY_MIXED : NUM_DISPLAY_FLOATING;
    expr_t *expression = expr_from_text(row->input, NULL);
    expr_t *simplified = expression ? expr_simplify(expression) : NULL;
    number_t expected = num_create_from_text(row->expected);
    number_t direct = expression ? expr_eval(expression) : NUM_NAN;
    number_t reduced = simplified ? expr_eval(simplified) : NUM_NAN;
    bool ok = expression && simplified && num_eq(direct, expected) && num_eq(reduced, expected) &&
              num_display_kind(direct) == wanted && num_display_kind(reduced) == wanted;
    test_detail_output("native display=%u; simplified display=%u; expected=%s", (unsigned)num_display_kind(direct),
                        (unsigned)num_display_kind(reduced), category);
    num_destroy(&reduced);
    num_destroy(&direct);
    num_destroy(&expected);
    expr_free(simplified);
    expr_free(expression);
    TEST_ASSERT_TRUE(ok, "native operator display policy survives evaluation and constant simplification");
}

static void test_expression_result_display(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.display", "tests.test_expression_result_display",
                            test_expression_display_row);
}

typedef struct {
    const expr_t *source;
    expr_t *result;
} undefined_rewrite_t;

static bool simplify_undefined_rewrite(void *argument)
{
    undefined_rewrite_t *request = argument;
    request->result = expr_simplify(request->source);
    return request->result != NULL;
}

/* Anonymous undefined leaves need rewrite stability without acquiring numerical equality. */
static void test_expression_undefined_rewrite_state(void)
{
    expr_t *left = expr_new_const(NUM_NAN), *right = expr_new_const(NUM_NAN);
    expr_t *variable = expr_new_named_var(NUM_TWO, "x");
    expr_t *product = expr_mul(left, variable);
    expr_t *difference = expr_sub(left, right);
    expr_t *nested = expr_clone(product);
    for (unsigned depth = 0; depth < 4; ++depth) {
        expr_t *next = expr_sin(nested);
        expr_free(nested);
        nested = next;
    }
    expr_t *sources[] = {product, difference, nested};
    bool ok = !num_eq(NUM_NAN, NUM_NAN);
    for (size_t i = 0; i < sizeof sources / sizeof *sources; ++i) {
        undefined_rewrite_t request = {.source = sources[i]};
        computation_options_t options = {.timeout_ms = 1000, .work_limit = 20000};
        computation_t *control = computation_new(&options);
        bool completed = control && computation_run(control, simplify_undefined_rewrite, &request) &&
                         computation_complete(control) && computation_status(control) == COMPUTATION_COMPLETED;
        number_t value = request.result ? expr_eval(request.result) : NUM_ZERO;
        bool undefined = num_is_nan(value);
        test_detail_output("undefined rewrite case=%zu completed=%d undefined=%d", i, completed, undefined);
        ok = completed && undefined && ok;
        num_destroy(&value);
        computation_free(control);
        expr_free(request.result);
        expr_free(sources[i]);
    }
    expr_free(variable);
    expr_free(left);
    expr_free(right);
    TEST_ASSERT_TRUE(ok, "undefined rewrites terminate within their budget and never cancel NaN to zero");
}

int tests_main(void)
{
    /* ---------------- Arithmetic ---------------- */
    TEST_SECTION("Arithmetic");
    TEST_RUN_IN_GROUP(test_expression_database_cases, tests, "expression,database-cases");
    TEST_RUN_IN_GROUP(test_expression_result_display, tests, "expression,display,metadata");
    TEST_RUN_IN_GROUP(test_expression_undefined_rewrite_state, tests, "expression,simplify,undefined");
    TEST_RUN_IN_GROUP(test_expr_numeric_callables, tests, "expression,numeric-callables");
    TEST_RUN_IN_GROUP(test_expr_inverse, tests, "expression,inverse,calculus");
    TEST_RUN_IN_GROUP(test_expr_random, tests, "expression,random,precision");
    TEST_RUN_IN_GROUP(test_arithmetic, tests, NULL);

    /* ---------------- _d variants ---------------- */
    TEST_SECTION("_d variants");
    TEST_RUN_IN_GROUP(test_d_variants, tests, NULL);

    /* ---------------- Mathematical functions ----- */
    TEST_SECTION("Mathematical functions");
    TEST_RUN_IN_GROUP(test_maths_functions, tests, NULL);

    /* ---------------- First derivatives ---------- */
    TEST_SECTION("First derivatives");
    TEST_RUN_IN_GROUP(test_first_derivatives, tests, NULL);

    /* ---------------- Second derivatives --------- */
    TEST_SECTION("Second derivatives");
    TEST_RUN_IN_GROUP(test_second_derivatives, tests, NULL);

    TEST_SECTION("expr_t to_string Tests");
    TEST_RUN_IN_GROUP(test_expr_t_to_string, tests, NULL);

    TEST_SECTION("expr_t from_string Tests");
    TEST_RUN_IN_GROUP(test_expr_t_from_string, tests, NULL);
    TEST_RUN_IN_GROUP(test_expr_lambert, tests, "expression,lambert,calculus");

    TEST_SECTION("Goal seek");
    TEST_RUN_IN_GROUP(test_expr_t_goal_seek, tests, NULL);

    TEST_SECTION("Partial derivatives");
    TEST_RUN_IN_GROUP(test_partial_derivatives, tests, NULL);

    TEST_SECTION("expr_tree_match helpers");
    TEST_RUN_IN_GROUP(test_expr_tree_match_helpers, tests, NULL);

    TEST_SECTION("Symbolic integration");
    TEST_RUN_IN_GROUP(test_symbolic_integration, tests, NULL);

    TEST_SECTION("Runtime regressions");
    TEST_RUN_IN_GROUP(test_runtime_regressions, tests, NULL);
    TEST_RUN_IN_GROUP(test_expr_real_sample, tests, NULL);
    TEST_RUN_IN_GROUP(test_expr_atan_derivative_sample, tests, NULL);

    TEST_SECTION("Imaginary-axis presentation");
    TEST_RUN_IN_GROUP(test_expr_t_imaginary_axis, tests, NULL);

    TEST_SECTION("Reverse mode");
    TEST_RUN_IN_GROUP(test_reverse_mode, tests, NULL);

    TEST_SECTION("Fourier transforms and signal functions");
    TEST_RUN_IN_GROUP(test_fourier_and_signal_functions, tests, NULL);
    TEST_RUN_IN_GROUP(test_orthogonal_polynomials, tests, NULL);
    TEST_RUN_IN_GROUP(test_expr_appell, tests, "expression,appell");

    TEST_SECTION("README Output Examples");
    TEST_RUN_IN_GROUP(example_expression_integer_callables, readme_examples, "readme,expression,integer");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_readme_examples, readme_examples, "expression,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_signal_readme_examples, readme_examples, "signal,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_orthopoly_readme_examples, readme_examples, "orthopoly,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_indexed_roots, readme_examples, "expression,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_round, readme_examples, "expression,readme,round");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_exact_factorisation, readme_examples, "expression,readme,factors");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_lambert_sum, readme_examples, "expression,readme,lambert");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_expression_taylor_coefficients, readme_examples, "expression,readme,taylor");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_expression_laurent_approximation, readme_examples, "expression,readme,laurent");

    return TESTS_EXIT_CODE();
}
