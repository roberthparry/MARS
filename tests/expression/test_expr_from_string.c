/**
 * @file test_expr_from_string.c
 * @brief Expression parser and round-trip regressions.
 *
 * Checks supported input notation, bindings, invalid forms and infinity rendering across round trips. It guards
 * the native parser rather than any browser-side interpretation.
 *
 * Used by the project test harness for regression verification. Select cases through tests/test_config.json and
 * run suites sequentially; this source is not part of the installed library.
 */

#include "format-t.h"
#include "string-t.h"
#include "json-t.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expression/expr_internal.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expression/expr_binding_simplify.h"
#include "test_database.h"
#include "test_expr.h"

static void check_parse_num(const char *label, const char *s, const char *want_text, int line);
static void check_parse_expr(const char *label, const char *s, const char *want_expr, int line);
static void check_parse_TeX(const char *label, const char *s, const char *want_TeX, int line);
static void check_parse_simplified_expr(const char *label, const char *s, const char *want_expr, int line);

static void check_parse_num_database_row(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved_precision = num_get_default_prec_bits();

    /* Decimal reference text is authored at the row's declared precision, independently of earlier cases. */
    num_set_default_prec_digits(row->precision);
    check_parse_num(string_c_str(row->name), string_c_str(row->input), string_c_str(row->expected), __LINE__);
    num_set_default_prec_bits(saved_precision);
}

static void check_parse_expr_database_row(const void *data)
{
    const test_database_case_t *row = data;
    check_parse_expr(string_c_str(row->name), string_c_str(row->input), string_c_str(row->expected), __LINE__);
}

static void check_parse_TeX_database_row(const void *data)
{
    const test_database_case_t *row = data;
    check_parse_TeX(string_c_str(row->name), string_c_str(row->input), string_c_str(row->expected), __LINE__);
}

static void check_parse_simplified_expr_database_row(const void *data)
{
    const test_database_case_t *row = data;
    check_parse_simplified_expr(string_c_str(row->name), string_c_str(row->input), string_c_str(row->expected), __LINE__);
}

static void test_from_string_laplace_prime_shorthand_cases_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *shorthand = expr_from_string(string_c_str(row->input), NULL);
    expr_t *explicit = expr_from_string(string_c_str(row->expected), NULL);
    char *got = shorthand ? expr_to_string(shorthand, style_UNBOUND) : NULL;
    char *want = explicit ? expr_to_string(explicit, style_UNBOUND) : NULL;

    ASSERT_NOT_NULL(shorthand);
    ASSERT_NOT_NULL(explicit);
    TEST_ASSERT_STR_EQ(got, want);
    free(want);
    free(got);
    expr_free(explicit);
    expr_free(shorthand);
}

static void test_from_string_laplace_prime_shorthand(void)
{
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_laplace_prime_shorthand_cases", NULL,
        test_from_string_laplace_prime_shorthand_cases_row);
}

static void test_from_string_inverse_rational(void)
{
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_inverse_rational_check_parse_num_1", NULL, check_parse_num_database_row);
}

static void test_from_string_laplace(void)
{
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_laplace_check_parse_num_1", NULL, check_parse_num_database_row);
    expr_t *obsolete_guard = expr_from_string("where_real_gt(1/s,s,0)", NULL);
    ASSERT_NULL(obsolete_guard);
    expr_free(obsolete_guard);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_laplace_check_parse_num_2", NULL, check_parse_num_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_laplace_check_parse_expr_3", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_laplace_check_parse_num_4", NULL, check_parse_num_database_row);
    expr_t *guard = expr_from_string("1/s^2 where (Re(s) > 0)", NULL);
    expr_t *copy = expr_clone(guard);
    ASSERT_NOT_NULL(copy);
    expr_free(copy);
    expr_free(guard);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_laplace_check_parse_num_5", NULL, check_parse_num_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_laplace_check_parse_expr_6", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_laplace_check_parse_TeX_7", NULL, check_parse_TeX_database_row);
}

static void test_from_string_clausen(void)
{
    static const char *const unary_aliases[] = {
        "Cl2(x)", "cl2(x)", "Cl₂(x)", "cl₂(x)", "clausen(x)", "Clausen(x)",
        "clausen2(x)", "Clausen2(x)", "clausen_2(x)",
    };
    static const char *const general_aliases[] = {"Cl(n,x)", "cl(n,x)"};

    for (size_t i = 0u; i < sizeof(unary_aliases) / sizeof(unary_aliases[0]); ++i) {
        expr_t *expr = expr_from_string(unary_aliases[i], NULL);
        char *text = expr ? expr_to_string(expr, style_UNBOUND) : NULL;

        ASSERT_NOT_NULL(expr);
        ASSERT_NOT_NULL(text);
        TEST_ASSERT_STR_EQ(text, "Cl₂(x)");
        free(text);
        expr_free(expr);
    }
    for (size_t i = 0u; i < sizeof(general_aliases) / sizeof(general_aliases[0]); ++i) {
        expr_t *expr = expr_from_string(general_aliases[i], NULL);
        char *text = expr ? expr_to_string(expr, style_UNBOUND) : NULL;

        ASSERT_NOT_NULL(expr);
        ASSERT_NOT_NULL(text);
        TEST_ASSERT_STR_EQ(text, "Cl(n, x)");
        free(text);
        expr_free(expr);
    }
    check_parse_val("classic Clausen at pi/2 is Catalan's constant", "Cl2(pi/2)",
                    0.91596559417721901505, __LINE__);
    check_parse_val("general Clausen retains order before argument", "cl(1,pi)",
                    -0.69314718055994530942, __LINE__);
    check_parse_val("Cl remains algebra without call parentheses", "{ Cl | C=2; l=3 }", 6.0, __LINE__);
    {
        expr_t *expr = expr_from_function_body("cl(n, x) + clausen2(x)", NULL);

        ASSERT_NOT_NULL(expr);
        expr_free(expr);
    }
}

static void test_from_string_clausen_sums(void)
{
    static const struct {
        const char *source;
        const char *closed;
    } cases[] = {
        {"sum(k,1,inf,sin(k*abs(x))/k^2)", "Cl2(abs(x))"},
        {"sum(k,1,inf,sin(k*abs(x)/2)/k^2)", "Cl2(1/2*abs(x))"},
        {"sum(k,1,inf,sin(abs(x)*k)*k^(-4))", "cl(4,abs(x))"},
        {"sum(k,1,inf,cos(k*abs(x))/k^3)", "cl(3,abs(x))"},
        {"sum(k,1,inf,sin(k*abs(x))/k^2+cos(k*abs(x))/k^3)", "Cl2(abs(x))+cl(3,abs(x))"},
        {"sum(k,0,2,Cl2(abs(x)+2*pi*k/3))", "1/3*Cl2(3*abs(x))"},
        {"sum(k,0,3,cl(3,abs(x)+2*pi*k/4))", "1/16*cl(3,4*abs(x))"},
    };
    static const char *const formal[] = {
        "sum(k,1,inf,sin(k*x)/k^2)",
        "{ sum(k,1,inf,sin(k*x)/k^2) | x=1 }",
        "sum(k,1,inf,sin(k*i)/k^2)",
        "sum(k,1,inf,cos(k*abs(x))/k^2)",
        "sum(k,1,inf,sin(k*abs(x))/k^3)",
        "sum(k,1,inf,cos(k*abs(x))/k)",
        "sum(k,1,inf,sin(k*abs(x))/k^n)",
        "{ sum(k,1,inf,sin(k*abs(x))/k^n) | x=1, n=2 }",
        "sum(k,2,inf,sin(k*abs(x))/k^2)",
        "sum(k,0,2,Cl2(abs(x)+2*pi*k/4))",
        "sum(k,0,2,Cl2(abs(x)+2*pi*k^2/3))",
        "sum(k,0,2,cl(1,abs(x)+2*pi*k/3))",
    };

    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        expr_bindings_t *bindings = NULL;
        expr_bindings_t *expected_bindings = NULL;
        expr_t *expr = expr_from_string(cases[i].source, &bindings);
        expr_t *simplified = expr ? expr_simplify(expr) : NULL;
        expr_t *expected = expr_from_string(cases[i].closed, &expected_bindings);
        expr_t *expected_simplified = expected ? expr_simplify(expected) : NULL;
        char *text = simplified ? expr_to_string(simplified, style_UNBOUND) : NULL;
        char *expected_text = expected_simplified ? expr_to_string(expected_simplified, style_UNBOUND) : NULL;
        expr_t *x = bindings ? expr_bindings_get(bindings, "x") : NULL;
        expr_t *expected_x = expected_bindings ? expr_bindings_get(expected_bindings, "x") : NULL;

        ASSERT_NOT_NULL(text);
        ASSERT_NOT_NULL(expected_text);
        TEST_ASSERT_STR_EQ(text, expected_text);
        /* Retain the live angle after releasing the source sum, and observe subsequent binding edits. */
        ASSERT_NOT_NULL(x);
        ASSERT_NOT_NULL(expected_x);
        expr_free(expr);
        expr = NULL;
        for (long sample = 1L; sample <= 2L; ++sample) {
            number_t argument = num_create_from_long(sample);

            expr_set_val(x, argument);
            expr_set_val(expected_x, argument);
            number_t value = expr_eval(simplified);
            number_t expected_value = expr_eval(expected_simplified);

            ASSERT_TRUE(num_is_finite(value));
            ASSERT_EXPR_NUMBER_CLOSE(value, expected_value);
            num_destroy(&expected_value);
            num_destroy(&value);
            num_destroy(&argument);
        }
        free(expected_text);
        free(text);
        expr_free(expected_simplified);
        expr_free(expected);
        expr_free(simplified);
        expr_free(expr);
        expr_bindings_free(bindings);
        expr_bindings_free(expected_bindings);
    }
    for (size_t i = 0u; i < sizeof(formal) / sizeof(formal[0]); ++i) {
        expr_t *expr = expr_from_string(formal[i], NULL);
        expr_t *simplified = expr ? expr_simplify(expr) : NULL;
        char *text = simplified ? expr_to_string(simplified, style_UNBOUND) : NULL;

        ASSERT_NOT_NULL(text);
        ASSERT_NOT_NULL(strstr(text, "Σ"));
        free(text);
        expr_free(simplified);
        expr_free(expr);
    }
    check_parse_val("order-two Fourier sum gives Catalan's constant", "sum(k,1,inf,sin(k*pi/2)/k^2)",
                    0.91596559417721901505, __LINE__);
    check_parse_val("order-one Fourier sum at a regular angle", "sum(k,1,inf,cos(k*pi)/k)",
                    -0.69314718055994530942, __LINE__);
    {
        static const char *const poles[] = {
            "sum(k,1,inf,cos(k*0)/k)", "sum(k,1,inf,cos(k*2*pi)/k)",
            "sum(k,1,inf,cos(k*(-2*pi))/k)",
        };

        for (size_t i = 0u; i < sizeof(poles) / sizeof(poles[0]); ++i) {
            expr_t *expr = expr_from_string(poles[i], NULL);
            number_t value;

            ASSERT_NOT_NULL(expr);
            value = expr_eval(expr);
            ASSERT_TRUE(!num_is_finite(value));
            num_destroy(&value);
            expr_free(expr);
        }
    }
}

static void test_from_string_function_hash(void)
{
    static const char *const lowercase_alias_inputs[] = {
        "lerchphi(1/2,2,1)",
        "besselj(0,1)",
        "bessely(0,1)",
        "lommels(1,0,1)",
        "lauricellaf(3,1.25,0.5,1.5,2,1.25,0.1,0.2,0.15)",
        "hypergeometricpfq(0,0,1/5)",
        "harmonicpoly(4,1/2)",
        "legendrechi(2,1/2)",
        "normalpdf(0)",
        "normalcdf(0)",
        "normallogpdf(0)",
        "gammaincp(1,1)",
        "gammaincq(1,1)",
        "lambertw0(0)",
        "Li(2)",
        "li(2)",
        "li1(1/2)",
        "li2(1/2)",
        "nextprime(10)",
        "isprime(11)",
        "and(6,3)",
        "or(6,3)",
        "xor(6,3)",
        "not(0)",
        "shl(1,2)",
        "shr(4,1)",
        "appellf1(1,1,1,2,1/10,1/10)",
        "betapdf(1/2,2,2)",
        "logbetapdf(1/2,2,2)",
        "ei(1)",
        "e1(1)",
        "f1(1,1,1,2,1/10,1/10)",
        "gammainclower(1,1)",
        "gammaincupper(1,1)",
        "hn(4,1/2)",
        "lambertwm1(-1/exp(1))",
        "lambertwn(0,1)",
        "pfq(0,0,1/5)",
        "prevprime(10)",
        "w(0)",
        "w0(0)",
        "wm1(-1/exp(1))",
        "wn(0,1)",
    };
    expr_t *unset_zetap;
    number_t unset_value;

    ASSERT_TRUE(expr_stringin_function_hash_is_valid());
    {
        /* Capitalised transform inputs canonicalise to lowercase Function calls. */
        static const struct { const char *source; const char *body; } transforms[] = {
            {"Fourier(f(t), t, @omega)", "fourier(f(t), t, @omega)"},
            {"InverseFourier(F(@omega), @omega, t)", "inversefourier(F(@omega), @omega, t)"},
            {"Laplace(f(t), t, s)", "laplace(f(t), t, s)"},
            {"InverseLaplace(F(s), s, t)", "inverselaplace(F(s), s, t)"},
        };
        for (size_t i = 0u; i < sizeof(transforms) / sizeof(transforms[0]); ++i) {
            expr_t *original = expr_from_function_body(transforms[i].source, NULL);
            ASSERT_NOT_NULL(original);
            char *body = original ? expr_to_function_body(original) : NULL;
            TEST_ASSERT_STR_EQ(body, transforms[i].body);
            expr_t *copy = body ? expr_from_function_body(body, NULL) : NULL;
            ASSERT_NOT_NULL(copy);
            char *copied_body = copy ? expr_to_function_body(copy) : NULL;
            TEST_ASSERT_STR_EQ(copied_body, transforms[i].body);
            free(copied_body);
            expr_free(copy);
            free(body);
            expr_free(original);
        }
    }
    {
        /* Unknown names may share all sampled hash positions with a real keyword.
         * The final spelling check must still reject them, including invalid UTF-8. */
        static const char *const misses[] = {
            "arccXversin", "normXlcdf", "sin_unknown_function_name", "\xCE", "\x80sin", "Si", "Ci",
        };
        expr_t *argument = expr_from_string("x", NULL);
        ASSERT_NOT_NULL(argument);
        for (size_t i = 0u; i < sizeof(misses) / sizeof(misses[0]); ++i) {
            const char *canonical = NULL;
            expr_t *result = expr_apply_unary_function(misses[i], argument, &canonical);
            ASSERT_TRUE(result == NULL);
            ASSERT_TRUE(canonical == NULL);
            expr_free(result);
        }
        expr_free(argument);
    }
    for (size_t i = 0u; i < sizeof(lowercase_alias_inputs) / sizeof(lowercase_alias_inputs[0]); ++i) {
        expr_t *alias = expr_from_string(lowercase_alias_inputs[i], NULL);

        ASSERT_NOT_NULL(alias);
        expr_free(alias);
    }
    check_parse_val("bare Lambert aliases remain ordinary algebra without call parentheses",
                    "{ w + w0 + wm1 + wn | w = 1; w0 = 2; m1 = 3; n = 4 }", 10.0, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_function_hash_check_parse_expr_1", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_function_hash_check_parse_num_2", NULL, check_parse_num_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_function_hash_check_parse_expr_3", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_function_hash_check_parse_num_4", NULL, check_parse_num_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_function_hash_check_parse_expr_5", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_function_hash_check_parse_num_6", NULL, check_parse_num_database_row);
    check_parse_val("finite sum is registered in the perfect hash", "sum(k,1,10,k)", 55.0, __LINE__);
    check_parse_val("finite product is a built-in function", "product(k,1,4,k)", 24.0, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_function_hash_check_parse_expr_7", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_function_hash_check_parse_num_8", NULL, check_parse_num_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_function_hash_check_parse_expr_9", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_function_hash_check_parse_num_10", NULL, check_parse_num_database_row);
    check_parse_val("Li1 aliases polylogarithm of order one", "Li1(0.5)", 0.6931471805599453, __LINE__);
    check_parse_val("display Li subscript one aliases polylogarithm of order one", "Li₁(0.5)",
                    0.6931471805599453, __LINE__);
    check_parse_val("display Li subscript two aliases dilogarithm", "Li₂(0.5)", 0.5822405264650125, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_function_hash_check_parse_TeX_11", NULL, check_parse_TeX_database_row);
    {
        expr_t *lerch = expr_from_string("lerch_phi(1/2,2,1)", NULL);
        char *expression_text = lerch ? expr_to_string(lerch, style_EXPRESSION) : NULL;
        char *function_text = lerch ? expr_to_string(lerch, style_FUNCTION) : NULL;

        ASSERT_NOT_NULL(expression_text);
        ASSERT_NOT_NULL(function_text);
        ASSERT_NOT_NULL(strstr(expression_text, "Φ("));
        ASSERT_NOT_NULL(strstr(function_text, "lerchphi("));
        free(function_text);
        free(expression_text);
        expr_free(lerch);
    }
    unset_zetap = expr_from_string("zetap(NAN)", NULL);
    ASSERT_NOT_NULL(unset_zetap);
    unset_value = expr_eval(unset_zetap);
    TEST_ASSERT_TRUE(num_is_nan(unset_value), "zetap preserves an unset value");
    num_destroy(&unset_value);
    expr_free(unset_zetap);
}

static void test_differential_symbolic_call_syntax(void)
{
    string_t *source = string_new_with("{ f(x,t) + g(x) | x = ?, t = ?; }");
    expr_bindings_t *bindings = NULL;
    expr_t *expr = expr_from_differential_text_internal(source, &bindings);
    ASSERT_TRUE(expr && bindings);
    ASSERT_TRUE(expr_bindings_get(bindings, "x") && expr_bindings_get(bindings, "t"));
    ASSERT_TRUE(!expr_bindings_get(bindings, "f") && !expr_bindings_get(bindings, "g"));
    char *body = expr_to_function_body(expr);
    ASSERT_TRUE(body && strstr(body, "f(x, t)") && strstr(body, "g(x)"));
    free(body);
    expr_free(expr);
    expr_bindings_free(bindings);
    string_free(source);

    source = string_new_with("{ g(x) | x = 3; g = 2 }");
    expr = expr_from_differential_text_internal(source, NULL);
    ASSERT_TRUE(expr && !expr_is_arbitrary_function(expr));
    number_t value = expr_eval(expr), six = num_create_from_long(6L);
    ASSERT_TRUE(num_eq(value, six));
    num_destroy(&six);
    num_destroy(&value);
    expr_free(expr);
    string_free(source);

    /* Ordinary Expression mode keeps its existing implicit multiplication, unlike Function mode. */
    expr = expr_from_string("g(x)", NULL);
    ASSERT_TRUE(expr && !expr_is_arbitrary_function(expr));
    expr_free(expr);
}

static void test_from_function_body_formal_derivatives(void)
{
    static const char *sources[] = {
        "derivative(step(k).ln(abs(k)), k, 1)",
        "derivative(delta(k), k, 3)",
        "derivative(derivative(f(x, y), x, 2), y, 1)",
        "derivative(derivative(derivative(f(x, y), x, 1), y, 1), x, 1)",
        "derivative(delta(@omega), @omega, 2)",
        "derivative(f(frequency), frequency, 2)",
        "derivative(y, x, 1)",
    };
    for (size_t i = 0u; i < sizeof(sources) / sizeof(sources[0]); ++i) {
        expr_t *original = expr_from_function_body(sources[i], NULL);
        ASSERT_NOT_NULL(original);
        if (!expr_is_formal_derivative(original))
            fprintf(stderr, "Expected a formal derivative for %s\n", sources[i]);
        ASSERT_TRUE(expr_is_formal_derivative(original));
        char *body = original ? expr_to_function_body(original) : NULL;
        ASSERT_NOT_NULL(body);
        TEST_ASSERT_STR_EQ(body, sources[i]);
        expr_t *copy = body ? expr_from_function_body(body, NULL) : NULL;
        ASSERT_NOT_NULL(copy);
        ASSERT_TRUE(expr_is_formal_derivative(copy));
        ASSERT_TRUE(expr_formal_derivative_order(copy) == expr_formal_derivative_order(original));
        for (size_t j = 0u; j < expr_formal_derivative_order(original); ++j) {
            char *before = expr_to_string(expr_formal_derivative_wrt_at(original, j), style_UNBOUND);
            char *after = expr_to_string(expr_formal_derivative_wrt_at(copy, j), style_UNBOUND);
            TEST_ASSERT_STR_EQ(after, before);
            free(after);
            free(before);
        }
        expr_free(copy);
        free(body);
        expr_free(original);
    }
    /* Legacy input aliases still round-trip through the lowercase canonical form. */
    static const char *const aliases[] = {
        "Derivative(delta(k), k, 2)", "ordered_derivative(delta(k), k, 2)",
    };
    for (size_t i = 0u; i < sizeof(aliases) / sizeof(aliases[0]); ++i) {
        expr_t *legacy = expr_from_function_body(aliases[i], NULL);
        ASSERT_NOT_NULL(legacy);
        char *canonical = legacy ? expr_to_function_body(legacy) : NULL;
        TEST_ASSERT_STR_EQ(canonical, "derivative(delta(k), k, 2)");
        free(canonical);
        expr_free(legacy);
    }
    const char *invalid[] = {"derivative(delta(k), 2, 1)", "derivative(delta(k), k, -1)",
                             "derivative(delta(k), k, 1/2)", "derivative(delta(k), k, n)",
                             "derivative(delta(k), k, 1, 2)"};
    for (size_t i = 0u; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        expr_t *bad = expr_from_function_body(invalid[i], NULL);
        ASSERT_NULL(bad);
        expr_free(bad);
    }
    expr_t *zero = expr_from_function_body("derivative(delta(k), k, 0)", NULL);
    char *body = zero ? expr_to_function_body(zero) : NULL;
    TEST_ASSERT_STR_EQ(body, "delta(k)");
    free(body);
    expr_free(zero);
    expr_t *ordered = expr_from_function_body("derivative(delta(k), n)", NULL);
    body = ordered ? expr_to_function_body(ordered) : NULL;
    TEST_ASSERT_STR_EQ(body, "derivative(delta(k), n)");
    free(body);
    expr_free(ordered);
}

static void test_from_function_body_syntax(void)
{
    /* Function syntax distinguishes calls from explicit multiplication. */
    expr_bindings_t *expression_bindings = NULL;
    expr_bindings_t *call_bindings = NULL;
    expr_bindings_t *product_bindings = NULL;
    expr_bindings_t *arbitrary_bindings = NULL;
    expr_t *expression_product = expr_from_string("w (x)", &expression_bindings);
    expr_t *call = expr_from_function_body("w (x)", &call_bindings);
    expr_t *product = expr_from_function_body("w.(x)", &product_bindings);
    expr_t *arbitrary = expr_from_function_body("xyzw (x + 1)", &arbitrary_bindings);
    expr_t *missing_operator = expr_from_function_body("x y", NULL);
    expr_t *infinite_product = expr_from_function_body("product(k, 1, @inf, 1 - 1/k^2)", NULL);
    string_t *text_source = string_new_with("w0 (x)");
    expr_t *text_call = text_source ? expr_from_function_body_text(text_source, NULL) : NULL;
    char *expression_product_text = expression_product ? expr_to_function_body(expression_product) : NULL;
    char *call_text = call ? expr_to_function_body(call) : NULL;
    char *product_text = product ? expr_to_function_body(product) : NULL;
    char *arbitrary_text = arbitrary ? expr_to_function_body(arbitrary) : NULL;
    char *text_call_text = text_call ? expr_to_function_body(text_call) : NULL;

    ASSERT_NOT_NULL(expression_product);
    ASSERT_NOT_NULL(call);
    ASSERT_NOT_NULL(product);
    ASSERT_NOT_NULL(arbitrary);
    ASSERT_NOT_NULL(text_call);
    ASSERT_NULL(missing_operator);
    ASSERT_NOT_NULL(infinite_product);
    ASSERT_NOT_NULL(expression_product_text);
    ASSERT_NOT_NULL(call_text);
    ASSERT_NOT_NULL(product_text);
    ASSERT_NOT_NULL(arbitrary_text);
    ASSERT_NOT_NULL(text_call_text);
    TEST_ASSERT_STR_EQ(expression_product_text, "w.x");
    TEST_ASSERT_STR_EQ(call_text, "w(x)");
    TEST_ASSERT_STR_EQ(product_text, "w.x");
    TEST_ASSERT_STR_EQ(arbitrary_text, "xyzw(x + 1)");
    TEST_ASSERT_STR_EQ(text_call_text, "w0(x)");
    ASSERT_NOT_NULL(expr_bindings_get(expression_bindings, "w"));
    ASSERT_NOT_NULL(expr_bindings_get(expression_bindings, "x"));
    ASSERT_NOT_NULL(expr_bindings_get(call_bindings, "x"));
    ASSERT_NULL(expr_bindings_get(call_bindings, "w"));
    ASSERT_NOT_NULL(expr_bindings_get(product_bindings, "w"));
    ASSERT_NOT_NULL(expr_bindings_get(product_bindings, "x"));
    ASSERT_NOT_NULL(expr_bindings_get(arbitrary_bindings, "x"));
    ASSERT_NULL(expr_bindings_get(arbitrary_bindings, "xyzw"));

    free(text_call_text);
    free(arbitrary_text);
    free(product_text);
    free(call_text);
    free(expression_product_text);
    string_free(text_source);
    expr_free(text_call);
    expr_free(infinite_product);
    expr_free(arbitrary);
    expr_free(product);
    expr_free(call);
    expr_free(expression_product);
    expr_bindings_free(arbitrary_bindings);
    expr_bindings_free(product_bindings);
    expr_bindings_free(call_bindings);
    expr_bindings_free(expression_bindings);
}

static void test_from_string_conjugation(void)
{
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_conjugation_check_parse_expr_1", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_conjugation_check_parse_num_2", NULL, check_parse_num_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_conjugation_check_parse_expr_3", NULL, check_parse_expr_database_row);
    check_parse_val("complex modulus bars evaluate", "|1 + 2i|", sqrt(5.0), __LINE__);
    check_parse_val("implicit coefficient before modulus", "{2|x| | x=-3}", 6.0, __LINE__);
    check_parse_val("adjacent moduli multiply", "{|x||x+1| | x=-3}", 6.0, __LINE__);
    check_parse_val("nested modulus inside function argument", "{|hypot(2|x|,8)| | x=-3}", 10.0, __LINE__);
    check_parse_val("explicit product inside nested modulus", "{|2*|x|| | x=-3}", 6.0, __LINE__);
    check_parse_val("complex modulus agrees with sqrt(z z*)",
                    "{ |z| - sqrt(z * z^*) | z = 1 + 2i }", 0.0, __LINE__);
    check_parse_val("abs and modulus bars agree for complex scalars",
                    "{ abs(z) - |z| | z = 1 + 2i }", 0.0, __LINE__);
}

static void test_from_string_pure_const(void)
{
    /* Single Unicode letter name */
    check_parse_val("pure const π", "{ \xcf\x80 = 3.141592653589793 }", 3.141592653589793, __LINE__);
    /* Bracketed multi-character name */
    check_parse_val("pure const [e]", "{ [e] = 2.718281828459045 }", 2.718281828459045, __LINE__);
    /* Negative value */
    check_parse_val("pure const negative", "{ [neg] = -1.5 }", -1.5, __LINE__);
    /* Zero */
    check_parse_val("pure const zero", "{ z = 0 }", 0.0, __LINE__);
    /* Name with spaces (bracketed) */
    check_parse_val("pure const [my const]", "{ [my const] = 42 }", 42.0, __LINE__);
}

/* ---- Arithmetic operators ---- */

static void test_from_string_arithmetic(void)
{
    /* Addition */
    check_parse_val("x\xe2\x82\x80 + x\xe2\x82\x81 = 7",
                    "{ x\xe2\x82\x80 + x\xe2\x82\x81 | x\xe2\x82\x80 = 3, x\xe2\x82\x81 = 4 }", 7.0, __LINE__);
    /* Subtraction */
    check_parse_val("x\xe2\x82\x80 - x\xe2\x82\x81 = 7",
                    "{ x\xe2\x82\x80 - x\xe2\x82\x81 | x\xe2\x82\x80 = 10, x\xe2\x82\x81 = 3 }", 7.0, __LINE__);
    /* Unary negation */
    check_parse_val("-x = -3", "{ -x | x = 3 }", -3.0, __LINE__);
    /* Implicit multiplication (juxtaposition) */
    check_parse_val("x\xe2\x82\x80x\xe2\x82\x81 implicit = 12",
                    "{ x\xe2\x82\x80x\xe2\x82\x81 | x\xe2\x82\x80 = 3, x\xe2\x82\x81 = 4 }", 12.0, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_arithmetic_check_parse_num_1", NULL, check_parse_num_database_row);
    /* Explicit middle-dot multiplication */
    check_parse_val("x\xe2\x82\x80\xc2\xb7x\xe2\x82\x81 middle-dot = 12",
                    "{ x\xe2\x82\x80\xc2\xb7x\xe2\x82\x81 | x\xe2\x82\x80 = 3, x\xe2\x82\x81 = 4 }", 12.0, __LINE__);
    /* Ordinary full-stop multiplication */
    check_parse_val("x\xe2\x82\x80.x\xe2\x82\x81 full-stop = 12",
                    "{ x\xe2\x82\x80.x\xe2\x82\x81 | x\xe2\x82\x80 = 3, x\xe2\x82\x81 = 4 }", 12.0, __LINE__);
    /* Superscript ² */
    check_parse_val("x\xc2\xb2 = 9", "{ x\xc2\xb2 | x = 3 }", 9.0, __LINE__);
    /* Superscript ³ */
    check_parse_val("x\xc2\xb3 = 8", "{ x\xc2\xb3 | x = 2 }", 8.0, __LINE__);
    /* Caret exponent */
    check_parse_val("x^2.5 at 4 = 32", "{ x^2.5 | x = 4 }", 32.0, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_arithmetic_check_parse_expr_2", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_arithmetic_check_parse_num_3", NULL, check_parse_num_database_row);
    /* Parenthesised sub-expression with superscript */
    check_parse_val("(x\xe2\x82\x80 + x\xe2\x82\x81)\xc2\xb2 = 25",
                    "{ (x\xe2\x82\x80 + x\xe2\x82\x81)\xc2\xb2 | x\xe2\x82\x80 = 2, x\xe2\x82\x81 = 3 }", 25.0,
                    __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_arithmetic_check_parse_simplified_expr_4", NULL, check_parse_simplified_expr_database_row);
    /* Chained addition */
    check_parse_val(
        "x\xe2\x82\x80 + x\xe2\x82\x81 + x\xe2\x82\x82 = 6",
        "{ x\xe2\x82\x80 + x\xe2\x82\x81 + x\xe2\x82\x82 | x\xe2\x82\x80 = 1, x\xe2\x82\x81 = 2, x\xe2\x82\x82 = 3 }",
        6.0, __LINE__);
    /* Mixed add and implicit mul: 2x + 3y */
    check_parse_val("c\xe2\x82\x80x\xe2\x82\x80 + c\xe2\x82\x81x\xe2\x82\x81 = 13",
                    "{ c\xe2\x82\x80x\xe2\x82\x80 + c\xe2\x82\x81x\xe2\x82\x81 | x\xe2\x82\x80 = 2, x\xe2\x82\x81 = 3; "
                    "c\xe2\x82\x80 = 2, c\xe2\x82\x81 = 3 }",
                    13.0, __LINE__);
}

static size_t progression_additive_terms(const expr_t *expression)
{
    if (expr_is_addsub(expression))
        return progression_additive_terms(expression->a) + progression_additive_terms(expression->b);
    return expression ? 1u : 0u;
}

static void function_series_endpoint_row(const void *data)
{
    const test_database_case_t *row = data;
    json_t *expected = json_from_text(row->expected);
    string_t *derivation_TeX = NULL;
    expr_bindings_t *bindings = NULL;
    expr_t *expression = expr_from_string_with_derivation_TeX(string_c_str(row->input), &bindings, &derivation_TeX);
    if (expression && !derivation_TeX) {
        char *identity = expr_finite_progression_identity_TeX(expression);
        derivation_TeX = identity ? string_new_with(identity) : NULL;
        free(identity);
    }

    ASSERT_NOT_NULL(expected);
    if (json_type(expected) == JSON_NULL) {
        ASSERT_NULL(expression);
    } else {
        const string_t *sigma = json_string_value(json_array_get(expected, 0u));
        const string_t *value_text = json_string_value(json_array_get(expected, 1u));
        const string_t *closed_fragment = json_string_value(json_array_get(expected, 2u));
        char *plain = expression ? expr_to_string(expression, style_EXPRESSION) : NULL;
        char *function = expression ? expr_to_string(expression, style_FUNCTION) : NULL;
        char *TeX = expression ? expr_to_string(expression, style_LATEX) : NULL;
        expr_t *round_trip = plain ? expr_from_string(plain, NULL) : NULL;

        ASSERT_NOT_NULL(expression);
        ASSERT_NOT_NULL(derivation_TeX);
        ASSERT_NOT_NULL(sigma);
        if (!strstr(string_c_str(derivation_TeX), string_c_str(sigma)))
            fmt_print("Series {:s}: {:s}; wanted sigma {:s}\n", FMT(row->input), FMT(derivation_TeX), FMT(sigma));
        ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), string_c_str(sigma)));
        if (closed_fragment) {
            TEST_ASSERT_TRUE(strstr(string_c_str(derivation_TeX), string_c_str(closed_fragment)) != NULL,
                             "literal progression bounds simplify constant arithmetic in the native identity");
            bool multiline = false;
            json_bool_value(json_array_get(expected, 5u), &multiline);
            TEST_ASSERT_TRUE((strstr(string_c_str(derivation_TeX), "\\\\") != NULL) == multiline,
                             "long additive results wrap into signed rows while compact identities stay on one line");
            if (multiline) {
                expr_t *closed = expr_finite_progression_closed_form(expression);
                TEST_ASSERT_TRUE(closed && !(expr_is_neg(closed) && expr_is_addsub(closed->a)),
                                 "a common outer minus is distributed across the result's additive terms");
                expr_free(closed);
            }
        }
        ASSERT_NOT_NULL(plain);
        ASSERT_NOT_NULL(function);
        ASSERT_NOT_NULL(TeX);
        ASSERT_NOT_NULL(round_trip);
        const json_t *normalisation = json_array_get(expected, 6u);
        if (json_type(normalisation) == JSON_ARRAY) {
            expr_t *closed = expr_finite_progression_closed_form(expression);
            number_t terms = num_clone(NUM_ZERO);
            bool valid_terms = json_number_value(json_array_get(normalisation, 0u), &terms);
            TEST_ASSERT_TRUE(valid_terms && closed && progression_additive_terms(closed) == (size_t)num_to_double(terms),
                             "normalised pole orders remain separate additive terms without an enclosing fraction");
            for (size_t i = 1u; i < json_array_size(normalisation); ++i) {
                const string_t *fragment = json_string_value(json_array_get(normalisation, i));
                TEST_ASSERT_TRUE(fragment && !strstr(string_c_str(derivation_TeX), string_c_str(fragment)),
                                 "closed identities cancel coefficient powers and evaluate literal arithmetic");
            }
            num_destroy(&terms);
            expr_free(closed);
        }
        const string_t *closed_reference = json_string_value(json_array_get(expected, 4u));
        if (closed_reference) {
            expr_t *closed = expr_finite_progression_closed_form(expression);
            expr_t *reference = expr_from_text(closed_reference, NULL);
            expr_t *normal_reference = reference ? expr_simplify(reference) : NULL;
            const style_t styles[] = {style_EXPRESSION, style_FUNCTION, style_LATEX};
            ASSERT_NOT_NULL(closed);
            ASSERT_NOT_NULL(normal_reference);
            for (size_t i = 0; closed && normal_reference && i < sizeof styles / sizeof *styles; ++i) {
                char *got = expr_to_string(closed, styles[i]);
                char *want = expr_to_string(normal_reference, styles[i]);
                if (!got || !want || strcmp(got, want))
                    fmt_print("Closed progression {:s}, style {:d}: {:s}; expected {:s}\n",
                        FMT(row->input),
                        FMT(i),
                        FMT(got),
                        FMT(want));
                TEST_ASSERT_TRUE(got && want && !strcmp(got, want),
                                 "every native style uses the simplified closed-form algebra");
                free(want); free(got);
            }
            char *rhs = normal_reference ? expr_to_TeX_body(normal_reference) : NULL;
            TEST_ASSERT_TRUE(rhs && strstr(string_c_str(derivation_TeX), rhs),
                             "the native identity renders the same simplified right-hand side");
            free(rhs);
            expr_free(normal_reference); expr_free(reference); expr_free(closed);
        }
        if (value_text) {
            expr_t *reference = expr_from_text(value_text, NULL);
            number_t want = reference ? expr_eval(reference) : num_clone(NUM_NAN);
            number_t got = expr_eval(expression);
            number_t round_trip_value = expr_eval(round_trip);

            ASSERT_TRUE(num_is_finite(got));
            TEST_ASSERT_EXPR_NUMBER_CLOSE(got, want);
            TEST_ASSERT_EXPR_NUMBER_CLOSE(round_trip_value, want);
            bool regular_closed_value = false;
            if (json_bool_value(json_array_get(expected, 3u), &regular_closed_value) && regular_closed_value) {
                expr_t *closed = expr_finite_progression_closed_form(expression);
                number_t closed_value = closed ? expr_eval(closed) : num_clone(NUM_NAN);
                ASSERT_NOT_NULL(closed);
                ASSERT_TRUE(num_is_finite(closed_value));
                TEST_ASSERT_EXPR_NUMBER_CLOSE(closed_value, want);
                num_destroy(&closed_value);
                expr_free(closed);
            }
            num_destroy(&round_trip_value);
            num_destroy(&got);
            num_destroy(&want);
            expr_free(reference);
        }
        expr_free(round_trip);
        free(TeX);
        free(function);
        free(plain);
    }
    expr_free(expression);
    expr_bindings_free(bindings);
    string_free(derivation_TeX);
    json_free(expected);
}

static void test_from_string_function_series_endpoints(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.function_series_endpoints", NULL,
                            function_series_endpoint_row);
}

static void rational_progression_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *source = expr_from_text(row->input, NULL);
    expr_t *closed = source ? expr_finite_rational_progression_closed_form(source) : NULL;
    bool recognised = !strcmp(string_c_str(row->expected), "true");
    ASSERT_NOT_NULL(source);
    TEST_ASSERT_TRUE((closed != NULL) == recognised,
                     "rational reduction checks the complete quadratic power and proper polynomial numerator");
    if (closed) {
        number_t got = expr_eval(closed), want = expr_eval(source);
        ASSERT_TRUE(num_is_finite(got));
        TEST_ASSERT_EXPR_NUMBER_CLOSE(got, want);
        num_destroy(&want);
        num_destroy(&got);
    }
    expr_free(closed);
    expr_free(source);
}

static void test_from_string_rational_progressions(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.rational_progression", NULL, rational_progression_row);
}

static void atan_progression_row(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits((size_t)row->precision);
    json_t *expected = json_from_text(row->expected);
    const string_t *name = json_string_value(json_array_get(expected, 0u));
    const string_t *point_text = json_string_value(json_array_get(expected, 1u));
    const string_t *terms_text = json_string_value(json_array_get(expected, 2u));
    expr_bindings_t *bindings = NULL;
    expr_t *source = expr_from_text(row->input, &bindings);
    expr_t *axis = name ? expr_bindings_get(bindings, string_c_str(name)) : NULL;
    expr_t *closed = source ? expr_finite_progression_closed_form(source) : NULL;
    expr_t *point_expr = point_text ? expr_from_text(point_text, NULL) : NULL;
    number_t point = point_expr ? expr_eval(point_expr) : num_clone(NUM_NAN);
    number_t reference = num_clone(NUM_ZERO);
    unsigned long terms = terms_text ? strtoul(string_c_str(terms_text), NULL, 10) : 0u;
    bool ok = source && axis && closed && num_is_finite(point) && terms > 0u;
    char *plain = closed ? expr_to_string(closed, style_EXPRESSION) : NULL;
    char *function = closed ? expr_to_string(closed, style_FUNCTION) : NULL;
    char *TeX = closed ? expr_to_TeX_body(closed) : NULL;
    ok = ok && plain && strstr(plain, "Im(") && strstr(plain, "sgn(") && strstr(plain, "∈ ℝ") &&
         function && strstr(function, "imagpart(") && TeX && strstr(TeX, "Im}");
    if (axis)
        expr_set_val(axis, point);
    for (unsigned long k = 1u; ok && k <= terms; ++k) {
        number_t argument = num_mul_long(point, (long)k);
        number_t term = num_atan(argument);
        number_t next = num_add(reference, term);
        num_destroy(&argument);
        num_destroy(&term);
        num_destroy(&reference);
        reference = next;
    }
    number_t value = source ? expr_eval(source) : num_clone(NUM_NAN);
    number_t compact_value = closed ? expr_eval(closed) : num_clone(NUM_NAN);
    expr_t *fresh = source ? expr_finite_progression_closed_form(source) : NULL;
    if (ok) {
        TEST_ASSERT_EXPR_NUMBER_CLOSE(value, reference);
        if (num_is_real(point) && !num_is_zero(point)) {
            ok = fresh && num_is_finite(compact_value) && num_is_real(compact_value);
            TEST_ASSERT_EXPR_NUMBER_CLOSE(compact_value, reference);
        } else {
            ok = num_is_nan(compact_value) && (num_is_real(point) || !fresh);
        }
    }
    if (!ok)
        fmt_print("Arctangent progression {:s}: {:s}; {:s}; {:s}\n",
            FMT(row->name),
            FMT(plain),
            FMT(function),
            FMT(TeX));
    expr_free(fresh);
    num_destroy(&compact_value);
    num_destroy(&value);
    num_destroy(&reference);
    num_destroy(&point);
    expr_free(point_expr);
    free(TeX);
    free(function);
    free(plain);
    expr_free(closed);
    expr_free(source);
    expr_bindings_free(bindings);
    json_free(expected);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "real arctangent identities preserve the analytic log-gamma branch and live domain guards");
}

static void test_from_string_atan_progression(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.atan_progression", NULL, atan_progression_row);
}

static void quotient_derivative_row(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits((size_t)row->precision);
    json_t *expected = json_from_text(row->expected);
    const string_t *name = json_string_value(json_array_get(expected, 0u));
    const string_t *point_text = json_string_value(json_array_get(expected, 1u));
    expr_bindings_t *bindings = NULL;
    expr_t *source = expr_from_text(row->input, &bindings);
    expr_t *axis = name ? expr_bindings_get(bindings, string_c_str(name)) : NULL;
    expr_t *term_derivative = source && axis ? expr_create_deriv(source->a, axis) : NULL;
    expr_t *reference = term_derivative ? expr_new_summation(term_derivative, source->b) : NULL;
    expr_free(term_derivative);
    expr_t *closed = source && axis ? expr_finite_qdigamma_progression_derivative_form(source, axis) : NULL;
    expr_t *point_expr = point_text ? expr_from_text(point_text, NULL) : NULL;
    number_t point = point_expr ? expr_eval(point_expr) : num_clone(NUM_NAN);
    if (axis)
        expr_set_val(axis, point);
    number_t want = reference ? expr_eval(reference) : num_clone(NUM_NAN);
    number_t got = closed ? expr_eval(closed) : num_clone(NUM_NAN);
    char *plain = closed ? expr_to_string(closed, style_EXPRESSION) : NULL;
    char *function = closed ? expr_to_string(closed, style_FUNCTION) : NULL;
    char *TeX = closed ? expr_to_TeX_body(closed) : NULL;
    bool ok = closed && num_is_finite(want) && num_is_finite(got) && plain && function && TeX &&
              strstr(plain, "lambert_S(") && strstr(function, "lambert_S(") &&
              !strstr(plain, "derivative(") && !strstr(function, "derivative(") &&
              strstr(TeX, "\\Lambda") && strstr(TeX, ":=") && strstr(TeX, "\\operatorname{Li}");
    if (!ok)
        fmt_print("Quotient derivative {:s}: got {:.17g}, expected {:.17g}\n{:s}\n",
            FMT(row->name),
            FMT(num_to_double(got)),
            FMT(num_to_double(want)),
            FMT(plain));
    TEST_ASSERT_TRUE(ok, "Lambert forms evaluate the quotient derivative and always define Lambda in TeX");
    if (ok) {
        TEST_ASSERT_EXPR_NUMBER_CLOSE(got, want);
        expr_t *parsed = expr_from_string(plain, NULL);
        number_t parsed_value = parsed ? expr_eval(parsed) : num_clone(NUM_NAN);
        if (!parsed || !num_is_finite(parsed_value)) {
            char *readback = parsed ? expr_to_string(parsed, style_UNBOUND) : NULL;
            fmt_print("Readback {:s}: {:s}\nsource: {:s}\n", FMT(row->name), FMT(readback), FMT(plain));
            free(readback);
        }
        TEST_ASSERT_TRUE(parsed && num_is_finite(parsed_value), "Lambert forms and bindings survive round trips");
        TEST_ASSERT_EXPR_NUMBER_CLOSE(parsed_value, want);
        num_destroy(&parsed_value);
        expr_free(parsed);
    }
    free(TeX);
    free(function);
    free(plain);
    num_destroy(&got);
    num_destroy(&want);
    num_destroy(&point);
    expr_free(point_expr);
    expr_free(closed);
    expr_free(reference);
    expr_free(source);
    expr_bindings_free(bindings);
    json_free(expected);
    num_set_default_prec_bits(saved);
}

static void test_from_string_quotient_progression_derivatives(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.quotient_derivative", NULL, quotient_derivative_row);
}

static void test_weighted_progression_linked_derivatives(void)
{
    expr_bindings_t *bindings = NULL;
    expr_t *source = expr_from_string("{@Z_(k=1)^n sin(kx)|x=pi/2; n=4}", &bindings);
    expr_t *x = bindings ? expr_bindings_get(bindings, "x") : NULL;
    expr_t *n = bindings ? expr_bindings_get(bindings, "n") : NULL;
    expr_t *first = x ? expr_create_deriv(source, x) : NULL;
    expr_t *second = first ? expr_create_deriv(first, x) : NULL;
    expr_t *closed = second ? expr_finite_progression_closed_form(second) : NULL;
    ASSERT_NOT_NULL(closed);
    number_t initial = closed ? expr_eval(closed) : num_clone(NUM_NAN);
    number_t eight = num_create_from_long(8);
    TEST_ASSERT_EXPR_NUMBER_CLOSE(initial, eight);
    if (n)
        expr_set_val(n, NUM_TWO);
    number_t changed = closed ? expr_eval(closed) : num_clone(NUM_NAN);
    TEST_ASSERT_EXPR_NUMBER_CLOSE(changed, NUM_NEG_ONE);
    if (x)
        expr_set_val(x, NUM_PI);
    number_t direct = second ? expr_eval(second) : num_clone(NUM_NAN);
    number_t reduced = closed ? expr_eval(closed) : num_clone(NUM_NAN);
    TEST_ASSERT_EXPR_NUMBER_CLOSE(reduced, direct);
    num_destroy(&reduced); num_destroy(&direct); num_destroy(&changed); num_destroy(&initial); num_destroy(&eight);
    expr_free(closed); expr_free(second); expr_free(first); expr_free(source);
    expr_bindings_free(bindings);
}

static void progression_sample_row(const void *data, bool growth)
{
    NUM_SCOPE(numbers);
    const test_database_case_t *row = data;
    json_t *expected = json_from_text(row->expected);
    expr_bindings_t *bindings = NULL;
    expr_t *expression = expr_from_text(row->input, &bindings);
    const string_t *name = json_string_value(json_array_get(expected, 0u));
    expr_t *axis = name && bindings ? expr_bindings_get(bindings, string_c_str(name)) : NULL;
    number_t before = axis ? expr_get_val(axis) : NUM_NAN;
    number_t lower = NUM_NAN, upper = NUM_NAN;
    bool bounded = growth ? expr_finite_growth_progression_sample_bounds(expression, axis, &lower, &upper) :
                            expr_finite_circular_progression_sample_bounds(expression, axis, &lower, &upper);
    bool wanted = json_type(json_array_get(expected, 1u)) == JSON_STRING;
    ASSERT_TRUE(bounded == wanted);
    for (size_t i = 1u; bounded && i <= 2u; ++i) {
        expr_t *reference = expr_from_text(json_string_value(json_array_get(expected, i)), NULL);
        number_t value = reference ? expr_eval(reference) : NUM_NAN;
        TEST_ASSERT_EXPR_NUMBER_CLOSE(i == 1u ? lower : upper, value);
        expr_free(reference);
    }
    if (!bounded) {
        ASSERT_TRUE(num_is_nan(lower));
        ASSERT_TRUE(num_is_nan(upper));
    }
    expr_t *lo = expr_from_text(json_string_value(json_array_get(expected, 3u)), NULL);
    expr_t *hi = expr_from_text(json_string_value(json_array_get(expected, 4u)), NULL);
    bool regular = lo && hi && expr_finite_circular_progression_sample_regular(expression, axis,
                                                                               expr_eval(lo), expr_eval(hi));
    bool expected_regular = false;
    ASSERT_TRUE(json_bool_value(json_array_get(expected, 5u), &expected_regular));
    ASSERT_TRUE(regular == expected_regular);
    number_t after = axis ? expr_get_val(axis) : NUM_NAN;
    ASSERT_TRUE((num_is_nan(before) && num_is_nan(after)) || num_eq(before, after));
    expr_free(hi); expr_free(lo);
    num_destroy(&upper); num_destroy(&lower);
    expr_free(expression); expr_bindings_free(bindings); json_free(expected);
}

static void circular_progression_sample_row(const void *data)
{
    progression_sample_row(data, false);
}

static void growth_progression_sample_row(const void *data)
{
    progression_sample_row(data, true);
}

static void test_circular_progression_sampling(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.circular_progression_sampling", NULL,
                              circular_progression_sample_row);
}

static void test_growth_progression_sampling(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.growth_progression_sampling", NULL,
                              growth_progression_sample_row);
}

static void rational_sampling_window_row(const void *data)
{
    NUM_SCOPE(numbers);
    const test_database_case_t *row = data;
    json_t *expected = json_from_text(row->expected);
    expr_bindings_t *bindings = NULL;
    expr_t *expression = expr_from_text(row->input, &bindings);
    const string_t *name = json_string_value(json_array_get(expected, 0u));
    expr_t *axis = name && bindings ? expr_bindings_get(bindings, string_c_str(name)) : NULL;
    number_t before = axis ? expr_get_val(axis) : NUM_NAN, lower = NUM_NAN, upper = NUM_NAN;
    bool bounded = expr_finite_atan_derivative_sample_bounds(expression, axis, &lower, &upper);
    ASSERT_TRUE(bounded == (json_type(json_array_get(expected, 1u)) == JSON_STRING));
    for (size_t i = 1u; bounded && i <= 2u; ++i) {
        expr_t *reference = expr_from_text(json_string_value(json_array_get(expected, i)), NULL);
        number_t value = reference ? expr_eval(reference) : NUM_NAN;
        TEST_ASSERT_EXPR_NUMBER_CLOSE(i == 1u ? lower : upper, value);
        expr_free(reference);
    }
    ASSERT_TRUE(bounded || (num_is_nan(lower) && num_is_nan(upper)));
    number_t after = axis ? expr_get_val(axis) : NUM_NAN;
    ASSERT_TRUE((num_is_nan(before) && num_is_nan(after)) || num_eq(before, after));
    num_destroy(&upper); num_destroy(&lower);
    expr_free(expression); expr_bindings_free(bindings); json_free(expected);
}

static void test_rational_progression_sampling(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.rational_progression_sampling", NULL,
                            rational_sampling_window_row);
}

static void test_from_string_series_ellipsis(void)
{
    const char *source = "1 + 1/2^2 + 1/3^2 + 1/4^2 + ... + 1/2000^2";
    string_t *derivation_TeX = NULL;
    expr_t *expression = expr_from_string_with_derivation_TeX(source, NULL, &derivation_TeX);
    number_t want = num_clone(NUM_ZERO);
    number_t got;
    char *expression_text;
    char *function_text;
    expr_bindings_t *bindings = NULL;

    /* Open symbolic powers must validate consecutive indices, including starts other than one. */
    check_parse_val("open inverse symbolic powers", "{1/2^s+1/3^s+1/4^s+... | s=2}",
                    0.6449340668482264, __LINE__);
    check_parse_val("open inverse powers including one", "{1+1/2^s+1/3^s+... | s=2}",
                    1.6449340668482264, __LINE__);
    check_parse_val("open shifted inverse powers", "{1/3^s+1/4^s+1/5^s+... | s=2}",
                    0.3949340668482264, __LINE__);
    check_parse_val("open negative symbolic powers", "{2^-s+3^-s+4^-s+... | s=2}",
                    0.6449340668482264, __LINE__);
    check_parse_val("open direct symbolic powers", "{1^s+2^s+3^s+... | s=-2}",
                    1.6449340668482264, __LINE__);
    check_parse_val("scaled direct infinite powers", "{sum(n,1,inf,3*n^s) | s=-2}",
                    4.934802200544679, __LINE__);
    check_parse_val("right-scaled direct infinite powers", "{sum(n,1,inf,n^s*3) | s=-2}",
                    4.934802200544679, __LINE__);
    {
        expr_bindings_t *domain_bindings = NULL;
        expr_t *series = expr_from_string("{1+1/2^s+1/3^s+... | s=2}", &domain_bindings);
        static const char *const outside_domain[] = {"-2", "0", "1", "0.5+14i", "1+14i"};

        ASSERT_NOT_NULL(series);
        ASSERT_NOT_NULL(domain_bindings);
        for (size_t i = 0u; i < sizeof(outside_domain) / sizeof(outside_domain[0]); ++i) {
            number_t exponent = num_create_from_string(outside_domain[i]);
            number_t value;

            expr_set_val(expr_bindings_get(domain_bindings, "s"), exponent);
            value = expr_eval(series);
            ASSERT_TRUE(num_is_nan(value));
            num_destroy(&value);
            num_destroy(&exponent);
        }
        expr_free(series);
        expr_bindings_free(domain_bindings);
    }

    {
        const char *weighted_source =
            "{ sinh(x)+sinh(2x)/2+sinh(3x)/3+sinh(4x)/4+...+sinh(nx)/n+C | x=pi/12; n=100, C=? }";
        expr_bindings_t *weighted_bindings = NULL;
        expr_t *weighted = expr_from_string(weighted_source, &weighted_bindings);
        char *weighted_text;
        char *weighted_function;

        ASSERT_NOT_NULL(weighted);
        ASSERT_NOT_NULL(weighted_bindings);
        weighted_text = expr_to_string(weighted, style_EXPRESSION);
        weighted_function = expr_to_string(weighted, style_FUNCTION);
        ASSERT_NOT_NULL(weighted_text);
        ASSERT_NOT_NULL(weighted_function);
        TEST_ASSERT_STR_EQ(weighted_text, "{ Σ_(k=1)^n sinh(kx)/k + C | x = π/12; n = 100, C = ? }");
        ASSERT_NOT_NULL(strstr(weighted_function, "return sum(k, 1, n, sinh(k.x)/k) + C."));
        ASSERT_NULL(expr_bindings_get(weighted_bindings, "k"));
        {
            expr_bindings_t *round_trip_bindings = NULL;
            expr_t *round_trip = expr_from_string(weighted_text, &round_trip_bindings);
            char *round_trip_text = round_trip ? expr_to_string(round_trip, style_EXPRESSION) : NULL;

            ASSERT_NOT_NULL(round_trip);
            ASSERT_NOT_NULL(round_trip_bindings);
            TEST_ASSERT_STR_EQ(round_trip_text, weighted_text);
            ASSERT_NULL(expr_bindings_get(round_trip_bindings, "k"));
            free(round_trip_text);
            expr_free(round_trip);
            expr_bindings_free(round_trip_bindings);
        }
        free(weighted_function);
        free(weighted_text);
        expr_free(weighted);
        expr_bindings_free(weighted_bindings);
    }

    {
        expr_bindings_t *sum_bindings = NULL;
        expr_bindings_t *sine_bindings = NULL;
        expr_bindings_t *product_bindings = NULL;
        expr_bindings_t *parenthesised_sum_bindings = NULL;
        expr_bindings_t *parenthesised_product_bindings = NULL;
        expr_t *sum = expr_from_string("{ @Z_k=1^n sinh(kx)/k | x=0.2; n=4 }", &sum_bindings);
        expr_t *sine_sum = expr_from_string("{ @Z_k=1^n sin(kx) | x=pi/6; n=100000 }", &sine_bindings);
        expr_t *product = expr_from_string("{ @P_k=1^n (1-1/k^s) | n=4; s=2 }", &product_bindings);
        expr_t *parenthesised_sum =
            expr_from_string("{ @Z_(k=1)^n sin(kx) | x=pi/6; n=100000 }", &parenthesised_sum_bindings);
        expr_t *parenthesised_product =
            expr_from_string("{ @P_(k=1)^n (1-1/k^s) | n=4; s=2 }", &parenthesised_product_bindings);
        expr_t *infinite_sum = expr_from_string("{ @Z_n=1 1/n^2 }", NULL);
        expr_t *infinite_product = expr_from_string("{ @P_k=1 (1-1/k^s) }", NULL);
        expr_t *parenthesised_infinite_sum = expr_from_string("{ @Z_(n=1) 1/n^2 }", NULL);
        expr_t *parenthesised_infinite_product = expr_from_string("{ @P_(k=1) (1-1/k^s) }", NULL);
        number_t sum_value;
        number_t sine_value;
        number_t product_value;
        char *sum_text;
        char *product_text;
        char *parenthesised_sum_text;
        char *parenthesised_product_text;
        char *infinite_sum_text;
        char *infinite_product_text;
        char *parenthesised_infinite_sum_text;
        char *parenthesised_infinite_product_text;
        const expr_t *x_binding;
        expr_t *sum_derivative;
        char *sum_derivative_text;
        char *sum_derivative_function;

        ASSERT_NOT_NULL(sum);
        ASSERT_NOT_NULL(sine_sum);
        ASSERT_NOT_NULL(product);
        ASSERT_NOT_NULL(parenthesised_sum);
        ASSERT_NOT_NULL(parenthesised_product);
        ASSERT_NOT_NULL(infinite_sum);
        ASSERT_NOT_NULL(infinite_product);
        ASSERT_NOT_NULL(parenthesised_infinite_sum);
        ASSERT_NOT_NULL(parenthesised_infinite_product);
        ASSERT_NOT_NULL(sum_bindings);
        ASSERT_NOT_NULL(sine_bindings);
        ASSERT_NOT_NULL(product_bindings);
        ASSERT_NOT_NULL(parenthesised_sum_bindings);
        ASSERT_NOT_NULL(parenthesised_product_bindings);
        ASSERT_TRUE(expr_is_differentiable(sum));
        ASSERT_TRUE(expr_is_differentiable(product));
        ASSERT_NULL(expr_bindings_get(sum_bindings, "k"));
        ASSERT_NULL(expr_bindings_get(sine_bindings, "k"));
        ASSERT_NULL(expr_bindings_get(product_bindings, "k"));
        ASSERT_NULL(expr_bindings_get(parenthesised_sum_bindings, "k"));
        ASSERT_NULL(expr_bindings_get(parenthesised_product_bindings, "k"));
        sum_value = expr_eval(sum);
        sine_value = expr_eval(sine_sum);
        product_value = expr_eval(product);
        ASSERT_EQ_DOUBLE(num_to_double(sum_value), 0.8409565217054879, 1e-15);
        ASSERT_EQ_DOUBLE(num_to_double(sine_value), 3.2320508075688773, 1e-15);
        ASSERT_TRUE(num_is_zero(product_value));
        {
            expr_t *sine_closed = expr_finite_progression_closed_form(sine_sum);
            char *sine_closed_text = sine_closed ? expr_to_string(sine_closed, style_UNBOUND) : NULL;
            char *sine_identity_TeX = expr_finite_progression_identity_TeX(sine_sum);

            ASSERT_NOT_NULL(sine_closed);
            ASSERT_NOT_NULL(sine_closed_text);
            ASSERT_NOT_NULL(sine_identity_TeX);
            TEST_ASSERT_STR_EQ(sine_closed_text, "sin(½nx)·sin(½·(n + 1)·x)/sin(x/2)");
            TEST_ASSERT_STR_EQ(sine_identity_TeX,
                               "\\sum_{k=1}^{n}\\sin(k\\mkern-2mu x) = "
                               "\\frac{\\sin(\\frac{n\\mkern-2mu x}{2})\\mkern-2mu "
                               "\\sin(\\frac{x}{2}\\mkern-2mu \\left(n + 1\\right))}{\\sin(\\frac{x}{2})}");
            free(sine_identity_TeX);
            free(sine_closed_text);
            expr_free(sine_closed);
        }
        {
            expr_bindings_t *scaled_bindings = NULL;
            expr_t *scaled_sum =
                expr_from_string("{ @Z_(k=1)^n sin(kx)cos(kx) | n=1000000000; x=1 }", &scaled_bindings);
            expr_t *scaled_closed = scaled_sum ? expr_finite_progression_closed_form(scaled_sum) : NULL;
            char *scaled_closed_text = scaled_closed ? expr_to_string(scaled_closed, style_UNBOUND) : NULL;
            char *scaled_identity_TeX = scaled_sum ? expr_finite_progression_identity_TeX(scaled_sum) : NULL;
            number_t scaled_value = scaled_sum ? expr_eval(scaled_sum) : num_clone(NUM_NAN);

            ASSERT_NOT_NULL(scaled_sum);
            ASSERT_NOT_NULL(scaled_bindings);
            ASSERT_NOT_NULL(scaled_closed);
            ASSERT_NOT_NULL(scaled_identity_TeX);
            TEST_ASSERT_STR_EQ(scaled_closed_text, "½·sin(nx)·sin(x·(n + 1))/sin(x)");
            ASSERT_NOT_NULL(strstr(scaled_identity_TeX,
                                   "\\sum_{k=1}^{n}\\sin(k\\mkern-2mu x)\\mkern-2mu \\cos(k\\mkern-2mu x) ="));
            ASSERT_EQ_DOUBLE(num_to_double(scaled_value), 0.3243317797820831, 1e-15);
            num_destroy(&scaled_value);
            free(scaled_identity_TeX);
            free(scaled_closed_text);
            expr_free(scaled_closed);
            expr_free(scaled_sum);
            expr_bindings_free(scaled_bindings);
        }
        {
            expr_t *scaled_product = expr_from_string("x@P_(k=1)^100 (1-(x/(k@pi))^2)", NULL);
            char *scaled_product_TeX = scaled_product ? expr_to_TeX_body(scaled_product) : NULL;
            char *scaled_product_text = scaled_product ? expr_to_string(scaled_product, style_UNBOUND) : NULL;
            char *scaled_product_function = scaled_product ? expr_to_string(scaled_product, style_FUNCTION) : NULL;
            expr_t *scaled_product_round_trip = scaled_product_text ? expr_from_string(scaled_product_text, NULL) : NULL;

            ASSERT_NOT_NULL(scaled_product);
            ASSERT_NOT_NULL(scaled_product_text);
            ASSERT_NOT_NULL(scaled_product_function);
            ASSERT_NOT_NULL(scaled_product_round_trip);
            TEST_ASSERT_STR_EQ(scaled_product_text, "x·(Π_(k=1)^100 (1 - (x/(πk))²))");
            ASSERT_NOT_NULL(strstr(scaled_product_function, "return x.product(k, 1, 100, 1 - (x/(@pi.k))^2)."));
            TEST_ASSERT_STR_EQ(scaled_product_TeX,
                               "x\\mkern-2mu \\left(\\prod_{k=1}^{100}\\left(1 - \\left(\\frac{x}{\\pi\\mkern-2mu "
                               "k}\\right)^{2}\\right)\\right)");
            expr_free(scaled_product_round_trip);
            free(scaled_product_function);
            free(scaled_product_text);
            free(scaled_product_TeX);
            expr_free(scaled_product);
        }
        sum_text = expr_to_string(sum, style_UNBOUND);
        product_text = expr_to_string(product, style_UNBOUND);
        parenthesised_sum_text = expr_to_string(parenthesised_sum, style_UNBOUND);
        parenthesised_product_text = expr_to_string(parenthesised_product, style_UNBOUND);
        infinite_sum_text = expr_to_string(infinite_sum, style_UNBOUND);
        infinite_product_text = expr_to_string(infinite_product, style_UNBOUND);
        parenthesised_infinite_sum_text = expr_to_string(parenthesised_infinite_sum, style_UNBOUND);
        parenthesised_infinite_product_text = expr_to_string(parenthesised_infinite_product, style_UNBOUND);
        TEST_ASSERT_STR_EQ(sum_text, "Σ_(k=1)^n sinh(kx)/k");
        TEST_ASSERT_STR_EQ(product_text, "Π_(k=1)^n (1 - 1/k^s)");
        TEST_ASSERT_STR_EQ(parenthesised_sum_text, "Σ_(k=1)^n sin(kx)");
        TEST_ASSERT_STR_EQ(parenthesised_product_text, product_text);
        TEST_ASSERT_STR_EQ(infinite_sum_text, "Σ_(n=1)^∞ 1/n²");
        TEST_ASSERT_STR_EQ(infinite_product_text, "Π_(k=1)^∞ (1 - 1/k^s)");
        TEST_ASSERT_STR_EQ(parenthesised_infinite_sum_text, infinite_sum_text);
        TEST_ASSERT_STR_EQ(parenthesised_infinite_product_text, infinite_product_text);
        x_binding = expr_bindings_get(sum_bindings, "x");
        ASSERT_NOT_NULL(x_binding);
        sum_derivative = expr_create_deriv(sum, x_binding);
        ASSERT_NOT_NULL(sum_derivative);
        sum_derivative_text = expr_to_string(sum_derivative, style_UNBOUND);
        sum_derivative_function = expr_to_string(sum_derivative, style_FUNCTION);
        TEST_ASSERT_STR_EQ(sum_derivative_text, "Σ_(k=1)^n cosh(kx)");
        ASSERT_NOT_NULL(strstr(sum_derivative_function, "return sum(k, 1, n, cosh(k.x))."));
        free(sum_derivative_function);
        free(sum_derivative_text);
        expr_free(sum_derivative);
        {
            const char *lerch_source =
                "{ ½·Li1(exp(x)) - ½·Li1(exp(-x)) + "
                "(½·exp(-x)^(n + 1)·Φ(exp(-x), 1, n + 1) - ½·exp(x)^(n + 1)·Φ(exp(x), 1, n + 1)) | "
                "x=pi/6; n=10 }";
            expr_bindings_t *lerch_bindings = NULL;
            expr_t *lerch_form = expr_from_string(lerch_source, &lerch_bindings);
            const expr_t *lerch_x = lerch_bindings ? expr_bindings_get(lerch_bindings, "x") : NULL;
            expr_t *lerch_derivative = lerch_form && lerch_x ? expr_create_deriv(lerch_form, lerch_x) : NULL;
            char *lerch_derivative_text = lerch_derivative ? expr_to_string(lerch_derivative, style_UNBOUND) : NULL;

            ASSERT_NOT_NULL(lerch_form);
            ASSERT_NOT_NULL(lerch_x);
            ASSERT_NOT_NULL(lerch_derivative);
            TEST_ASSERT_STR_EQ(lerch_derivative_text, "sinh(½nx)·cosh(½·(n + 1)·x)/sinh(x/2)");
            free(lerch_derivative_text);
            expr_free(lerch_derivative);
            expr_free(lerch_form);
            expr_bindings_free(lerch_bindings);
        }
        {
            expr_t *weighted_cosh = expr_from_string("{ @Z_k=1^n cosh(kx)/k | x=0.2; n=4 }", NULL);
            expr_t *cosh_lerch_form = weighted_cosh ? expr_finite_weighted_cosh_lerch_form(weighted_cosh) : NULL;
            expr_t *recovered_cosh = cosh_lerch_form ? expr_finite_weighted_cosh_from_lerch_form(cosh_lerch_form) : NULL;
            char *cosh_lerch_text = cosh_lerch_form ? expr_to_string(cosh_lerch_form, style_UNBOUND) : NULL;
            number_t direct_value = weighted_cosh ? expr_eval(weighted_cosh) : num_clone(NUM_NAN);
            number_t lerch_value = NUM_NAN;

            ASSERT_NOT_NULL(weighted_cosh);
            ASSERT_NOT_NULL(cosh_lerch_form);
            ASSERT_NOT_NULL(recovered_cosh);
            TEST_ASSERT_STR_EQ(cosh_lerch_text,
                               "½·Li1(exp(x)) + ½·Li1(exp(-x)) - ½·exp(-x)^(n + 1)·Φ(exp(-x), 1, n + 1) - "
                               "½·exp(x)^(n + 1)·Φ(exp(x), 1, n + 1)");
            ASSERT_TRUE(expr_finite_weighted_cosh_lerch_value(cosh_lerch_form, &lerch_value));
            ASSERT_EQ_DOUBLE(num_to_double(lerch_value), num_to_double(direct_value), 1e-15);
            free(cosh_lerch_text);
            num_destroy(&lerch_value);
            num_destroy(&direct_value);
            expr_free(recovered_cosh);
            expr_free(cosh_lerch_form);
            expr_free(weighted_cosh);
        }
        free(infinite_product_text);
        free(infinite_sum_text);
        free(parenthesised_infinite_product_text);
        free(parenthesised_infinite_sum_text);
        free(product_text);
        free(sum_text);
        free(parenthesised_product_text);
        free(parenthesised_sum_text);
        num_destroy(&product_value);
        num_destroy(&sine_value);
        num_destroy(&sum_value);
        expr_free(infinite_product);
        expr_free(infinite_sum);
        expr_free(parenthesised_infinite_product);
        expr_free(parenthesised_infinite_sum);
        expr_free(product);
        expr_free(parenthesised_product);
        expr_bindings_free(parenthesised_product_bindings);
        expr_free(sine_sum);
        expr_bindings_free(sine_bindings);
        expr_free(parenthesised_sum);
        expr_bindings_free(parenthesised_sum_bindings);
        expr_free(sum);
        expr_bindings_free(product_bindings);
        expr_bindings_free(sum_bindings);
    }

    {
        const char *product_source = "(1+1/2)(1+1/3)(1+1/4)...(1+1/10)";
        string_t *product_derivation_TeX = NULL;
        expr_t *product = expr_from_string_with_derivation_TeX(product_source, NULL, &product_derivation_TeX);
        char *product_text;
        number_t product_value;
        number_t product_want = num_create_from_string("11/2");

        ASSERT_NOT_NULL(product);
        ASSERT_NOT_NULL(product_derivation_TeX);
        product_text = expr_to_string(product, style_UNBOUND);
        ASSERT_NOT_NULL(product_text);
        TEST_ASSERT_STR_EQ(product_text, "¹¹⁄₂");
        ASSERT_NOT_NULL(strstr(string_c_str(product_derivation_TeX),
                               "\\prod_{k=2}^{10}\\left(1 + \\frac{1}{k}\\right)"));
        ASSERT_NOT_NULL(strstr(string_c_str(product_derivation_TeX), "\\frac{10 + 1}{2}"));
        product_value = expr_eval(product);
        ASSERT_TRUE(num_is_exact(product_value));
        ASSERT_TRUE(num_eq(product_value, product_want));
        num_destroy(&product_want);
        num_destroy(&product_value);
        free(product_text);
        expr_free(product);
        string_free(product_derivation_TeX);
    }

    {
        const char *prime_product_source = "(1+1/2)(1+1/3)(1+1/5)(1+1/7)(1+1/11)(1+1/13)(1+1/17)...";
        string_t *prime_product_derivation_TeX = NULL;
        expr_t *prime_product =
            expr_from_string_with_derivation_TeX(prime_product_source, NULL, &prime_product_derivation_TeX);
        number_t prime_product_value;

        ASSERT_NOT_NULL(prime_product);
        ASSERT_NOT_NULL(prime_product_derivation_TeX);
        ASSERT_NOT_NULL(strstr(string_c_str(prime_product_derivation_TeX),
                               "\\prod_{p\\in \\mathbb{P}}\\left(1 + \\frac{1}{p}\\right) = \\infty"));
        prime_product_value = expr_eval(prime_product);
        ASSERT_TRUE(num_is_inf(prime_product_value));
        ASSERT_TRUE(num_get_sign(prime_product_value) > 0);
        num_destroy(&prime_product_value);
        expr_free(prime_product);
        string_free(prime_product_derivation_TeX);
    }

    {
        const char *reciprocal_prime_product_source =
            "(1-1/2)(1-1/3)(1-1/5)(1-1/7)(1-1/11)(1-1/13)(1-1/17)...";
        string_t *reciprocal_prime_product_derivation_TeX = NULL;
        expr_t *reciprocal_prime_product = expr_from_string_with_derivation_TeX(
            reciprocal_prime_product_source, NULL, &reciprocal_prime_product_derivation_TeX);
        char *reciprocal_prime_product_text;
        number_t reciprocal_prime_product_value;

        ASSERT_NOT_NULL(reciprocal_prime_product);
        ASSERT_NOT_NULL(reciprocal_prime_product_derivation_TeX);
        reciprocal_prime_product_text = expr_to_string(reciprocal_prime_product, style_UNBOUND);
        ASSERT_NOT_NULL(reciprocal_prime_product_text);
        TEST_ASSERT_STR_EQ(reciprocal_prime_product_text, "0");
        ASSERT_NOT_NULL(strstr(string_c_str(reciprocal_prime_product_derivation_TeX),
                               "\\prod_{p\\in \\mathbb{P}}\\left(1 - \\frac{1}{p}\\right) = 0"));
        reciprocal_prime_product_value = expr_eval(reciprocal_prime_product);
        ASSERT_TRUE(num_is_zero(reciprocal_prime_product_value));
        num_destroy(&reciprocal_prime_product_value);
        free(reciprocal_prime_product_text);
        expr_free(reciprocal_prime_product);
        string_free(reciprocal_prime_product_derivation_TeX);
    }

    {
        const char *open_inverse_square_source = "1+1/2^2+1/3^2+1/4^2+...";
        string_t *open_inverse_square_derivation_TeX = NULL;
        expr_t *open_inverse_square = expr_from_string_with_derivation_TeX(
            open_inverse_square_source, NULL, &open_inverse_square_derivation_TeX);
        char *open_inverse_square_text;
        number_t open_inverse_square_value;

        ASSERT_NOT_NULL(open_inverse_square);
        ASSERT_NOT_NULL(open_inverse_square_derivation_TeX);
        open_inverse_square_text = expr_to_string(open_inverse_square, style_UNBOUND);
        ASSERT_NOT_NULL(open_inverse_square_text);
        TEST_ASSERT_STR_EQ(open_inverse_square_text, "π²/6");
        ASSERT_NOT_NULL(strstr(string_c_str(open_inverse_square_derivation_TeX),
                               "\\sum_{n=1}^{\\infty}\\frac{1}{n^{2}}"));
        ASSERT_NOT_NULL(strstr(string_c_str(open_inverse_square_derivation_TeX), "\\frac{\\pi^{2}}{6}"));
        open_inverse_square_value = expr_eval(open_inverse_square);
        ASSERT_TRUE(num_is_finite(open_inverse_square_value));
        ASSERT_EQ_DOUBLE(num_to_double(open_inverse_square_value), M_PI * M_PI / 6.0, 1e-15);
        num_destroy(&open_inverse_square_value);
        free(open_inverse_square_text);
        expr_free(open_inverse_square);
        string_free(open_inverse_square_derivation_TeX);
    }

    {
        const char *sine_progression_source = "sin(1)+sin(2)+sin(3)+sin(4)+...+sin(n)";
        string_t *sine_progression_derivation_TeX = NULL;
        expr_t *sine_progression = expr_from_string_with_derivation_TeX(
            sine_progression_source, NULL, &sine_progression_derivation_TeX);
        char *sine_progression_text;
        expr_t *bound_sine_progression;
        number_t sine_progression_value;
        double want_value = 0.0;

        ASSERT_NOT_NULL(sine_progression);
        ASSERT_NOT_NULL(sine_progression_derivation_TeX);
        sine_progression_text = expr_to_string(sine_progression, style_UNBOUND);
        ASSERT_NOT_NULL(sine_progression_text);
        ASSERT_NOT_NULL(strstr(sine_progression_text, "sin(n/2)"));
        ASSERT_NOT_NULL(strstr(sine_progression_text, "sin((n + 1)/2)"));
        ASSERT_NOT_NULL(strstr(sine_progression_text, "sin(½)"));
        ASSERT_NOT_NULL(strstr(string_c_str(sine_progression_derivation_TeX),
                               "\\sum_{k=1}^{n}\\sin(k)"));
        ASSERT_NOT_NULL(strstr(string_c_str(sine_progression_derivation_TeX),
                               "\\frac{\\sin(\\frac{n}{2})"));
        free(sine_progression_text);
        expr_free(sine_progression);
        string_free(sine_progression_derivation_TeX);

        bound_sine_progression = expr_from_string(
            "{ sin(1)+sin(2)+sin(3)+sin(4)+...+sin(n) | n=4 }", NULL);
        ASSERT_NOT_NULL(bound_sine_progression);
        sine_progression_value = expr_eval(bound_sine_progression);
        for (long k = 1L; k <= 4L; ++k)
            want_value += sin((double)k);
        ASSERT_TRUE(num_is_finite(sine_progression_value));
        ASSERT_EQ_DOUBLE(num_to_double(sine_progression_value), want_value, 1e-15);
        num_destroy(&sine_progression_value);
        expr_free(bound_sine_progression);
    }

    {
        static const struct {
            const char *source;
            const char *expression_fragment;
            const char *TeX_fragment;
        } cases[] = {
            {"Li(x)+Li(2x)+Li(3x)+Li(4x)+...+Li(nx)", "Σ_(k=1)^n Li(kx)",
             "\\sum_{k=1}^{n}\\operatorname{Li}(k\\mkern-2mu x)"},
            {"Ei(x)+Ei(2x)+Ei(3x)+...+Ei(nx)", "Σ_(k=1)^n Ei(kx)",
             "\\sum_{k=1}^{n}\\operatorname{Ei}(k\\mkern-2mu x)"},
            {"erf(x)+erf(2x)+erf(3x)+...+erf(nx)", "Σ_(k=1)^n erf(kx)",
             "\\sum_{k=1}^{n}\\operatorname{erf}(k\\mkern-2mu x)"},
        };

        for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
            string_t *progression_TeX = NULL;
            expr_t *progression = expr_from_string_with_derivation_TeX(cases[i].source, NULL, &progression_TeX);
            char *progression_text = progression ? expr_to_string(progression, style_UNBOUND) : NULL;

            ASSERT_NOT_NULL(progression);
            ASSERT_NOT_NULL(progression_TeX);
            ASSERT_NOT_NULL(progression_text);
            ASSERT_NOT_NULL(strstr(progression_text, cases[i].expression_fragment));
            ASSERT_NOT_NULL(strstr(string_c_str(progression_TeX), cases[i].TeX_fragment));
            free(progression_text);
            expr_free(progression);
            string_free(progression_TeX);
        }
    }

    {
        const char *cosine_progression_source = "cos(x)+cos(2x)+cos(3x)+cos(4x)+...+cos(nx)";
        string_t *cosine_progression_derivation_TeX = NULL;
        expr_t *cosine_progression = expr_from_string_with_derivation_TeX(
            cosine_progression_source, NULL, &cosine_progression_derivation_TeX);
        char *cosine_progression_text;
        expr_t *bound_cosine_progression;
        number_t cosine_progression_value;
        double want_value = 0.0;

        ASSERT_NOT_NULL(cosine_progression);
        ASSERT_NOT_NULL(cosine_progression_derivation_TeX);
        cosine_progression_text = expr_to_string(cosine_progression, style_UNBOUND);
        ASSERT_NOT_NULL(cosine_progression_text);
        ASSERT_NOT_NULL(strstr(cosine_progression_text, "sin(nx/2)"));
        ASSERT_NOT_NULL(strstr(cosine_progression_text, "cos((n + 1)·x/2)"));
        ASSERT_NOT_NULL(strstr(cosine_progression_text, "sin(x/2)"));
        ASSERT_NOT_NULL(strstr(string_c_str(cosine_progression_derivation_TeX),
                               "\\sum_{k=1}^{n}\\cos(k\\mkern-2mu x)"));
        free(cosine_progression_text);
        expr_free(cosine_progression);
        string_free(cosine_progression_derivation_TeX);

        bound_cosine_progression = expr_from_string(
            "{ cos(x)+cos(2x)+cos(3x)+cos(4x)+...+cos(nx) | x=0.5; n=4 }", NULL);
        ASSERT_NOT_NULL(bound_cosine_progression);
        cosine_progression_value = expr_eval(bound_cosine_progression);
        for (long k = 1L; k <= 4L; ++k)
            want_value += cos(0.5 * (double)k);
        ASSERT_TRUE(num_is_finite(cosine_progression_value));
        ASSERT_EQ_DOUBLE(num_to_double(cosine_progression_value), want_value, 1e-15);
        num_destroy(&cosine_progression_value);
        expr_free(bound_cosine_progression);

        bound_cosine_progression = expr_from_string(
            "{ cos(x)+cos(2x)+cos(3x)+cos(4x)+...+cos(nx) | x=0; n=4 }", NULL);
        ASSERT_NOT_NULL(bound_cosine_progression);
        cosine_progression_value = expr_eval(bound_cosine_progression);
        ASSERT_TRUE(num_is_finite(cosine_progression_value));
        ASSERT_EQ_DOUBLE(num_to_double(cosine_progression_value), 4.0, 0.0);
        num_destroy(&cosine_progression_value);
        expr_free(bound_cosine_progression);
    }

    {
        const char *hyperbolic_sources[] = {
            "sinh(x)+sinh(2x)+sinh(3x)+sinh(4x)+...+sinh(nx)",
            "cosh(x)+cosh(2x)+cosh(3x)+cosh(4x)+...+cosh(nx)",
        };
        const char *bound_hyperbolic_sources[] = {
            "{ sinh(x)+sinh(2x)+sinh(3x)+sinh(4x)+...+sinh(nx) | x=0.25; n=4 }",
            "{ cosh(x)+cosh(2x)+cosh(3x)+cosh(4x)+...+cosh(nx) | x=0.25; n=4 }",
        };
        const char *zero_hyperbolic_sources[] = {
            "{ sinh(x)+sinh(2x)+sinh(3x)+sinh(4x)+...+sinh(nx) | x=0; n=4 }",
            "{ cosh(x)+cosh(2x)+cosh(3x)+cosh(4x)+...+cosh(nx) | x=0; n=4 }",
        };
        const char *series_TeX[] = {"\\sum_{k=1}^{n}\\sinh(k\\mkern-2mu x)",
                                    "\\sum_{k=1}^{n}\\cosh(k\\mkern-2mu x)"};

        for (size_t hyperbolic_kind = 0u; hyperbolic_kind < 2u; ++hyperbolic_kind) {
            string_t *hyperbolic_derivation_TeX = NULL;
            expr_t *hyperbolic_progression = expr_from_string_with_derivation_TeX(
                hyperbolic_sources[hyperbolic_kind], NULL, &hyperbolic_derivation_TeX);
            char *hyperbolic_text;
            expr_t *bound_hyperbolic_progression;
            number_t hyperbolic_value;
            double want_hyperbolic_value = 0.0;

            ASSERT_NOT_NULL(hyperbolic_progression);
            ASSERT_NOT_NULL(hyperbolic_derivation_TeX);
            hyperbolic_text = expr_to_string(hyperbolic_progression, style_UNBOUND);
            ASSERT_NOT_NULL(hyperbolic_text);
            ASSERT_NOT_NULL(strstr(hyperbolic_text, "sinh(nx/2)"));
            ASSERT_NOT_NULL(strstr(hyperbolic_text, hyperbolic_kind == 0u ? "sinh((n + 1)·x/2)"
                                                                         : "cosh((n + 1)·x/2)"));
            ASSERT_NOT_NULL(strstr(hyperbolic_text, "sinh(x/2)"));
            ASSERT_NOT_NULL(strstr(string_c_str(hyperbolic_derivation_TeX), series_TeX[hyperbolic_kind]));
            free(hyperbolic_text);
            expr_free(hyperbolic_progression);
            string_free(hyperbolic_derivation_TeX);

            bound_hyperbolic_progression = expr_from_string(bound_hyperbolic_sources[hyperbolic_kind], NULL);
            ASSERT_NOT_NULL(bound_hyperbolic_progression);
            hyperbolic_value = expr_eval(bound_hyperbolic_progression);
            for (long k = 1L; k <= 4L; ++k)
                want_hyperbolic_value += hyperbolic_kind == 0u ? sinh(0.25 * (double)k)
                                                                   : cosh(0.25 * (double)k);
            ASSERT_TRUE(num_is_finite(hyperbolic_value));
            ASSERT_EQ_DOUBLE(num_to_double(hyperbolic_value), want_hyperbolic_value, 1e-15);
            num_destroy(&hyperbolic_value);
            expr_free(bound_hyperbolic_progression);

            bound_hyperbolic_progression = expr_from_string(zero_hyperbolic_sources[hyperbolic_kind], NULL);
            ASSERT_NOT_NULL(bound_hyperbolic_progression);
            hyperbolic_value = expr_eval(bound_hyperbolic_progression);
            ASSERT_TRUE(num_is_finite(hyperbolic_value));
            ASSERT_EQ_DOUBLE(num_to_double(hyperbolic_value), hyperbolic_kind == 0u ? 0.0 : 4.0, 0.0);
            num_destroy(&hyperbolic_value);
            expr_free(bound_hyperbolic_progression);
        }
    }

    {
        const char *nested_source =
            "1/2(1-1/(3*2^2)+1/(5*2^4)-....)+1/3(1-1/(3*3^2)+1/(5*3^4)-....)";
        expr_t *nested = expr_from_string(nested_source, NULL);
        char *nested_text;
        number_t nested_value;

        ASSERT_NOT_NULL(nested);
        nested_text = expr_to_string(nested, style_UNBOUND);
        ASSERT_NOT_NULL(nested_text);
        TEST_ASSERT_STR_EQ(nested_text, "atan(½) + atan(⅓)");
        nested_value = expr_eval(nested);
        ASSERT_TRUE(num_is_finite(nested_value));
        ASSERT_EQ_DOUBLE(num_to_double(nested_value), M_PI / 4.0, 1e-15);
        num_destroy(&nested_value);
        free(nested_text);
        expr_free(nested);
    }

    {
        const char *finite_nested_source =
            "{ 2*(1-1/(3*2^2)+1/(5*2^4)-....+(-1)^n/((2n+1)*2^(2*n)))"
            "+4/3*(1-1/(3*3^2)+1/(5*3^4)-....+(-1)^n/((2n+1)*3^(2*n))) | n = 2 }";
        expr_t *finite_nested = expr_from_string(finite_nested_source, NULL);
        char *finite_nested_function;
        number_t finite_nested_value;

        ASSERT_NOT_NULL(finite_nested);
        finite_nested_function = expr_to_string(finite_nested, style_FUNCTION);
        ASSERT_NOT_NULL(finite_nested_function);
        ASSERT_NOT_NULL(strstr(finite_nested_function, "hypergeometricpfq"));
        finite_nested_value = expr_eval(finite_nested);
        ASSERT_TRUE(num_is_finite(finite_nested_value));
        ASSERT_EQ_DOUBLE(num_to_double(finite_nested_value), 3.1455761316872428, 1e-15);
        num_destroy(&finite_nested_value);
        free(finite_nested_function);
        expr_free(finite_nested);
    }

    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(derivation_TeX);
    expression_text = expr_to_string(expression, style_EXPRESSION);
    function_text = expr_to_string(expression, style_FUNCTION);
    ASSERT_NOT_NULL(expression_text);
    ASSERT_NOT_NULL(function_text);
    TEST_ASSERT_STR_EQ(expression_text, "π²/6 - ψ⁽¹⁾(2001)");
    ASSERT_NOT_NULL(strstr(function_text, "return @pi^2/6 - trigamma(2001)."));
    free(function_text);
    free(expression_text);
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{n=1}^{2000}\\frac{1}{n^{2}}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\frac{\\pi^{2}}{6} - \\psi^{(1)}(2001)"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), " = "));
    TEST_ASSERT_TRUE(strstr(string_c_str(derivation_TeX), "\\\\") == NULL,
                     "the inverse-square series and its exact result share one TeX line");
    for (long index = 1L; index <= 2000L; ++index) {
        number_t index_value = num_create_from_long(index);
        number_t denominator = num_pow_int(index_value, 2);
        number_t term = num_div(NUM_ONE, denominator);
        number_t updated = num_add(want, term);

        num_destroy(&want);
        want = updated;
        num_destroy(&term);
        num_destroy(&denominator);
        num_destroy(&index_value);
    }

    got = expr_eval(expression);
    ASSERT_TRUE(num_is_finite(got));
    ASSERT_EQ_DOUBLE(num_to_double(got), num_to_double(want), 1e-15);

    num_destroy(&got);
    num_destroy(&want);
    expr_free(expression);
    string_free(derivation_TeX);

    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX("1 - 1/3 + 1/5 - 1/7 + ... + 1/21", NULL,
                                                       &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(derivation_TeX);
    want = num_create_from_string("11757173/14549535");
    got = expr_eval(expression);
    ASSERT_TRUE(num_is_exact(got));
    ASSERT_TRUE(num_eq(got, want));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{n=0}^{10}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\left(-1\\right)^{n}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "2\\mkern-2mu n + 1"));
    num_destroy(&got);
    num_destroy(&want);
    expr_free(expression);
    string_free(derivation_TeX);

    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX(
        "4 - 4/3 + 4/5 - 4/7 + ... + 4(-1)^n/(2n+1)", &bindings, &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(bindings);
    ASSERT_NOT_NULL(derivation_TeX);
    expression_text = expr_to_string(expression, style_EXPRESSION);
    ASSERT_NOT_NULL(expression_text);
    ASSERT_NOT_NULL(strstr(expression_text, "π +"));
    ASSERT_NOT_NULL(strstr(expression_text, "ψ⁽⁰⁾(n/2 + ⁵⁄₄)"));
    ASSERT_NOT_NULL(strstr(expression_text, "ψ⁽⁰⁾(n/2 + ¾)"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{k=0}^{n}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "4 \\times \\left(-1\\right)^{k}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\psi^{(0)}(\\frac{n}{2} + \\frac{5}{4})"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\psi^{(0)}(\\frac{n}{2} + \\frac{3}{4})"));
    free(expression_text);
    expr_bindings_free(bindings);
    bindings = NULL;
    expr_free(expression);
    string_free(derivation_TeX);

    expression = expr_from_string(
        "{ 4 - 4/3 + 4/5 - 4/7 + ... + 4(-1)^n/(2n+1) | n = 10 }", NULL);
    ASSERT_NOT_NULL(expression);
    got = expr_eval(expression);
    ASSERT_TRUE(num_is_finite(got));
    ASSERT_EQ_DOUBLE(num_to_double(got), 3.2323158094055927, 1e-15);
    num_destroy(&got);
    expr_free(expression);

    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX(
        "4 - 4/3 + 4/5 - 4/7 + ... + 4/10000001", NULL, &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(derivation_TeX);
    got = expr_eval(expression);
    ASSERT_TRUE(num_is_finite(got));
    ASSERT_EQ_DOUBLE(num_to_double(got), 3.14159285358975323846864338288, 1e-15);
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{n=0}^{5000000}"));
    num_destroy(&got);
    expr_free(expression);
    string_free(derivation_TeX);

    {
        string_t *source = string_new_with("4 - 4/3 + 4/5 - 4/7 + ... + 4/1");
        string_t *upper = string_new_with("\\sum_{n=0}^{5");

        ASSERT_NOT_NULL(source);
        ASSERT_NOT_NULL(upper);
        for (size_t digit = 0u; digit < 300u; ++digit) {
            ASSERT_EQ_INT(string_append_char(source, '0'), 0);
            ASSERT_EQ_INT(string_append_char(upper, '0'), 0);
        }
        ASSERT_EQ_INT(string_append_char(source, '1'), 0);
        ASSERT_EQ_INT(string_append_char(upper, '}'), 0);

        derivation_TeX = NULL;
        expression = expr_from_string_with_derivation_TeX(string_c_str(source), NULL, &derivation_TeX);
        ASSERT_NOT_NULL(expression);
        ASSERT_NOT_NULL(derivation_TeX);
        got = expr_eval(expression);
        ASSERT_TRUE(num_is_finite(got));
        ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), string_c_str(upper)));
        num_destroy(&got);
        expr_free(expression);
        string_free(derivation_TeX);
        string_free(upper);
        string_free(source);
    }

    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX(
        "4 - 4/3 + 4/5 - 4/7 + ... + 4/100000000000000000000000000000000000001", NULL,
        &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(derivation_TeX);
    got = expr_eval(expression);
    ASSERT_TRUE(num_is_finite(got));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX),
                           "\\sum_{n=0}^{50000000000000000000000000000000000000}"));
    num_destroy(&got);
    expr_free(expression);
    string_free(derivation_TeX);

    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX("a + ar + ar^2 + ar^3 + ... + ar^n", &bindings,
                                                       &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(bindings);
    ASSERT_NOT_NULL(derivation_TeX);
    expression_text = expr_to_string(expression, style_EXPRESSION);
    function_text = expr_to_string(expression, style_FUNCTION);
    ASSERT_NOT_NULL(expression_text);
    ASSERT_NOT_NULL(function_text);
    TEST_ASSERT_STR_EQ(expression_text,
                       "{ a·(r^(n + 1) - 1)/(r - 1) | r = ?; a = ?, n = ? }");
    ASSERT_NOT_NULL(strstr(function_text, "return a.(r^(n + 1) - 1)/(r - 1)."));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{k=0}^{n}a\\mkern-2mu r^{k}"));
    printf("Geometric series derivation: %s\n", string_c_str(derivation_TeX));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX),
                           "\\frac{a\\mkern-2mu \\left(r^{n + 1} - 1\\right)}{r - 1}"));
    free(function_text);
    free(expression_text);
    expr_bindings_free(bindings);
    bindings = NULL;
    expr_free(expression);
    string_free(derivation_TeX);

    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX(
        "1 + 1/2^2 + 1/3^2 + ... + 1/100000000^2", NULL, &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(derivation_TeX);
    expression_text = expr_to_string(expression, style_EXPRESSION);
    function_text = expr_to_string(expression, style_FUNCTION);
    ASSERT_NOT_NULL(expression_text);
    ASSERT_NOT_NULL(function_text);
    TEST_ASSERT_STR_EQ(expression_text, "π²/6 - ψ⁽¹⁾(100000001)");
    ASSERT_NOT_NULL(strstr(function_text, "return @pi^2/6 - trigamma(100000001)."));
    free(function_text);
    free(expression_text);
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{n=1}^{100000000}\\frac{1}{n^{2}}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\frac{\\pi^{2}}{6} - \\psi^{(1)}(100000001)"));
    got = expr_eval(expression);
    ASSERT_TRUE(num_is_finite(got));
    ASSERT_EQ_DOUBLE(num_to_double(got), 1.6449340568482264, 1e-15);

    num_destroy(&got);
    expr_free(expression);
    string_free(derivation_TeX);

    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX("1 + 1/2 + 1/3 + ... + 1/N", NULL, &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(derivation_TeX);
    expression_text = expr_to_string(expression, style_EXPRESSION);
    function_text = expr_to_string(expression, style_FUNCTION);
    ASSERT_NOT_NULL(expression_text);
    ASSERT_NOT_NULL(function_text);
    TEST_ASSERT_STR_EQ(expression_text, "{ ψ⁽⁰⁾(N + 1) + γ | N = ? }");
    ASSERT_NOT_NULL(strstr(function_text, "return digamma(N + 1) + @eulermascheroni."));
    free(function_text);
    free(expression_text);
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{n=1}^{N}\\frac{1}{n}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\psi^{(0)}(N + 1) + \\gamma"));

    expr_free(expression);
    string_free(derivation_TeX);

    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX("1 + 1/2^3 + 1/3^3 + ... + 1/N^3", NULL, &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(derivation_TeX);
    expression_text = expr_to_string(expression, style_EXPRESSION);
    function_text = expr_to_string(expression, style_FUNCTION);
    ASSERT_NOT_NULL(expression_text);
    ASSERT_NOT_NULL(function_text);
    TEST_ASSERT_STR_EQ(expression_text, "{ ζ(3) + ψ⁽²⁾(N + 1)/2 | N = ? }");
    ASSERT_NOT_NULL(strstr(function_text, "return zeta(3) + polygamma(2, N + 1)/2."));
    free(function_text);
    free(expression_text);
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{n=1}^{N}\\frac{1}{n^{3}}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX),
                           "\\zeta(3) + \\frac{\\psi^{(2)}(N + 1)}{2}"));

    expr_free(expression);
    string_free(derivation_TeX);

    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX("1 + 1/2^3 + 1/3^3 + ... + 1/n^3", NULL,
                                                       &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(derivation_TeX);
    expression_text = expr_to_string(expression, style_EXPRESSION);
    function_text = expr_to_string(expression, style_FUNCTION);
    ASSERT_NOT_NULL(expression_text);
    ASSERT_NOT_NULL(function_text);
    TEST_ASSERT_STR_EQ(expression_text, "{ ζ(3) + ψ⁽²⁾(n + 1)/2 | ; n = ? }");
    ASSERT_NOT_NULL(strstr(function_text, "return zeta(3) + polygamma(2, n + 1)/2."));
    free(function_text);
    free(expression_text);
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{k=1}^{n}\\frac{1}{k^{3}}"));
    ASSERT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{n=1}^{n}"));

    expr_free(expression);
    string_free(derivation_TeX);

    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX(
        "(n + k) + (n + k)/2^3 + (n + k)/3^3 + ... + (n + k)/N^3", NULL, &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(derivation_TeX);
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{j=1}^{N}\\frac{k + n}{j^{3}}"));

    expr_free(expression);
    string_free(derivation_TeX);

    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX("1 + 1/2^p + 1/3^p + ... + 1/n^p", &bindings,
                                                       &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(bindings);
    ASSERT_NOT_NULL(derivation_TeX);
    TEST_ASSERT_TRUE(expr_bindings_count(bindings) == 2u, "a finite sum omits its bound dummy index");
    ASSERT_NOT_NULL(expr_bindings_get(bindings, "p"));
    ASSERT_NOT_NULL(expr_bindings_get(bindings, "n"));
    ASSERT_NULL(expr_bindings_get(bindings, "k"));
    expression_text = expr_to_string(expression, style_EXPRESSION);
    function_text = expr_to_string(expression, style_FUNCTION);
    ASSERT_NOT_NULL(expression_text);
    ASSERT_NOT_NULL(function_text);
    TEST_ASSERT_STR_EQ(expression_text, "{ ζ(p) - ζ(p, n + 1) | p = ?; n = ? }");
    ASSERT_NOT_NULL(strstr(function_text, "return zeta(p) - zetah(p, n + 1)."));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{k=1}^{n}\\frac{1}{k^{p}}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\begin{cases}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\psi^{(0)}(n + 1) + \\gamma, & p = 1"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\zeta(p) - \\zeta(p, n + 1)"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "& p \\ne 1"));
    ASSERT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{n=1}^{n}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "&="));
    free(function_text);
    free(expression_text);
    expr_bindings_free(bindings);
    bindings = NULL;
    expr_free(expression);
    string_free(derivation_TeX);

    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX("1 + 2^p + 3^p + 4^p + ... + n^p", &bindings,
                                                       &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(bindings);
    ASSERT_NOT_NULL(derivation_TeX);
    expression_text = expr_to_string(expression, style_EXPRESSION);
    function_text = expr_to_string(expression, style_FUNCTION);
    ASSERT_NOT_NULL(expression_text);
    ASSERT_NOT_NULL(function_text);
    TEST_ASSERT_STR_EQ(expression_text, "{ ζ(-p) - ζ(-p, n + 1) | p = ?; n = ? }");
    ASSERT_NOT_NULL(strstr(function_text, "zeta(-p) - zetah(-p, n + 1)"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{k=1}^{n}k^{p}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\zeta(-p) - \\zeta(-p, n + 1)"));
    free(function_text);
    free(expression_text);
    expr_bindings_free(bindings);
    bindings = NULL;
    expr_free(expression);
    string_free(derivation_TeX);

    /* README example: a symbolic geometric endpoint shows its sigma form and exact closed form. */
    derivation_TeX = NULL;
    expression = expr_from_string_with_derivation_TeX("1 + 3 + 9 + 27 + ... + 3^(n - 1)", &bindings,
                                                       &derivation_TeX);
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(bindings);
    ASSERT_NOT_NULL(derivation_TeX);
    expression_text = expr_to_string(expression, style_EXPRESSION);
    function_text = expr_to_string(expression, style_FUNCTION);
    ASSERT_NOT_NULL(expression_text);
    ASSERT_NOT_NULL(function_text);
    TEST_ASSERT_STR_EQ(expression_text, "{ (3^n - 1)/2 | ; n = ? }");
    ASSERT_NOT_NULL(strstr(function_text, "return (3^n - 1)/2."));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\sum_{k=0}^{n - 1}3^{k}"));
    ASSERT_NOT_NULL(strstr(string_c_str(derivation_TeX), "\\frac{3^{n} - 1}{2}"));
    free(function_text);
    free(expression_text);
    expr_bindings_free(bindings);
    bindings = NULL;
    expr_free(expression);
    string_free(derivation_TeX);

    check_parse_val("symbolic inverse-power sum evaluates after bindings are supplied",
                    "{ 1 + 1/2^p + 1/3^p + ... + 1/n^p | p = 2; n = 10 }", 1.5497677311665408,
                    __LINE__);
    check_parse_val("a negative symbolic exponent uses the same inverse-power sum",
                    "{ 1 + 2^-p + 3^-p + 4^-p + ... + n^-p | p = 2; n = 10 }", 1.5497677311665408,
                    __LINE__);
    check_parse_val("symbolic harmonic sum formula includes p = 1",
                    "{ 1 + 1/2^p + 1/3^p + ... + 1/n^p | p = 1; n = 10 }", 2.928968253968254,
                    __LINE__);
    check_parse_val("symbolic inverse-power sum reaches zeta at an infinite endpoint",
                    "{ 1 + 1/2^p + 1/3^p + ... + 1/n^p | p = 3; n = inf }", 1.2020569031595942,
                    __LINE__);
    check_parse_val("symbolic inverse-power sum supports a non-integer exponent",
                    "{ 1 + 1/2^p + 1/3^p + ... + 1/n^p | p = 2.5; n = 100 }", 1.340825569751464,
                    __LINE__);
    check_parse_val("symbolic inverse-power sum uses a polynomial formula outside the polygamma order domain",
                    "{ 1 + 1/2^p + 1/3^p + ... + 1/n^p | p = -1; n = 100 }", 5050.0,
                    __LINE__);
    check_parse_val("symbolic direct-power sum evaluates through its Faulhaber specialisation",
                    "{ 1 + 2^p + 3^p + 4^p + ... + n^p | p = 2; n = 100 }", 338350.0, __LINE__);
    check_parse_val("explicit first power and literal endpoint use the direct-power identity",
                    "{ 1^s + 2^s + 3^s + ... + 100^s | s = 2 }", 338350.0, __LINE__);
    check_parse_val("literal reciprocal-power endpoint uses the inverse-power identity",
                    "{ 1/1^s + 1/2^s + 1/3^s + ... + 1/10^s | s = 2 }", 1.5497677311665408,
                    __LINE__);
    check_parse_val("explicit first power also supports a symbolic endpoint",
                    "{ 1^s + 2^s + 3^s + ... + n^s | s = 2; n = 100 }", 338350.0, __LINE__);
    check_parse_val("prime reciprocal-power ellipsis includes its terminal prime",
                    "{ 1/2^s + 1/3^s + 1/5^s + 1/7^s + 1/11^s + 1/13^s + 1/17^s + ... + 1/101^s | s = 2 }",
                    0.45052681786869314233, __LINE__);
    check_parse_val("prime power ellipsis supports direct powers",
                    "{ 2^s + 3^s + 5^s + ... + 11^s | s = 2 }", 208.0, __LINE__);
    check_parse_val("prime reciprocal-power ellipsis retains a named endpoint",
                    "{ 1/2^s + 1/3^s + 1/5^s + ... + 1/p^s | s = 2; p = 101 }",
                    0.45052681786869314233, __LINE__);
    check_parse_val("prime direct-power ellipsis avoids a named endpoint index collision",
                    "{ 2^s + 3^s + 5^s + ... + n^s | s = 2; n = 11 }", 208.0, __LINE__);
    check_parse_val("prime power ellipsis supports negative exponents and avoids index capture",
                    "{ 2^-n + 3^-n + 5^-n + ... + 7^-n | n = 1 }", 247.0/210.0, __LINE__);
    check_parse_val("symbolic direct-power sum reaches the harmonic specialisation",
                    "{ 1 + 2^p + 3^p + 4^p + ... + n^p | p = -1; n = 100 }", 5.1873775176396203,
                    __LINE__);
    check_parse_val("symbolic geometric sum evaluates after its endpoint is supplied",
                    "{ 1 + 3 + 9 + 27 + ... + 3^(n - 1) | n = 10 }", 29524.0, __LINE__);
    check_parse_val("symbolic geometric first term and ratio evaluate after bindings are supplied",
                    "{ a + ar + ar^2 + ar^3 + ... + ar^n | r = 2, n = 4; a = 3 }", 93.0, __LINE__);
}

/* ---- Elementary functions ---- */

static void test_from_string_functions(void)
{
    /* All 16 unary functions at values where the result is exact or 0/1 */
    check_parse_val("sin(x) at 0", "{ sin(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("cos(x) at 0", "{ cos(x) | x = 0 }", 1.0, __LINE__);
    check_parse_val("tan(x) at 0", "{ tan(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("sinh(x) at 0", "{ sinh(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("cosh(x) at 0", "{ cosh(x) | x = 0 }", 1.0, __LINE__);
    check_parse_val("tanh(x) at 0", "{ tanh(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("sec(x) at 0", "{ sec(x) | x = 0 }", 1.0, __LINE__);
    check_parse_val("cosec(x) at π/2", "{ cosec(x) | x = pi/2 }", 1.0, __LINE__);
    check_parse_val("csc(x) at π/2", "{ csc(x) | x = pi/2 }", 1.0, __LINE__);
    check_parse_val("cot(x) at π/4", "{ cot(x) | x = pi/4 }", 1.0, __LINE__);
    check_parse_val("sech(x) at 0", "{ sech(x) | x = 0 }", 1.0, __LINE__);
    check_parse_val("cosech(asinh(1))", "{ cosech(asinh(x)) | x = 1 }", 1.0, __LINE__);
    check_parse_val("csch(asinh(1))", "{ csch(asinh(x)) | x = 1 }", 1.0, __LINE__);
    check_parse_val("coth(atanh(0.5))", "{ coth(atanh(x)) | x = 0.5 }", 2.0, __LINE__);
    check_parse_val("asin(x) at 0", "{ asin(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("acos(x) at 1", "{ acos(x) | x = 1 }", 0.0, __LINE__);
    check_parse_val("atan(x) at 0", "{ atan(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("asinh(x) at 0", "{ asinh(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("acosh(x) at 1", "{ acosh(x) | x = 1 }", 0.0, __LINE__);
    check_parse_val("atanh(x) at 0", "{ atanh(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("asec(x) at 1", "{ asec(x) | x = 1 }", 0.0, __LINE__);
    check_parse_val("arcsec(x) at 1", "{ arcsec(x) | x = 1 }", 0.0, __LINE__);
    check_parse_val("acosec(x) at 1", "{ acosec(x) | x = 1 }", M_PI / 2.0, __LINE__);
    check_parse_val("arccosec(x) at 1", "{ arccosec(x) | x = 1 }", M_PI / 2.0, __LINE__);
    check_parse_val("acsc(x) at 1", "{ acsc(x) | x = 1 }", M_PI / 2.0, __LINE__);
    check_parse_val("arccsc(x) at 1", "{ arccsc(x) | x = 1 }", M_PI / 2.0, __LINE__);
    check_parse_val("acot(x) at 1", "{ acot(x) | x = 1 }", M_PI / 4.0, __LINE__);
    check_parse_val("arccot(x) at 1", "{ arccot(x) | x = 1 }", M_PI / 4.0, __LINE__);
    check_parse_val("asech(x) at 1", "{ asech(x) | x = 1 }", 0.0, __LINE__);
    check_parse_val("arsech(x) at 1", "{ arsech(x) | x = 1 }", 0.0, __LINE__);
    check_parse_val("acosech(x) at 1", "{ acosech(x) | x = 1 }", asinh(1.0), __LINE__);
    check_parse_val("arcosech(x) at 1", "{ arcosech(x) | x = 1 }", asinh(1.0), __LINE__);
    check_parse_val("acsch(x) at 1", "{ acsch(x) | x = 1 }", asinh(1.0), __LINE__);
    check_parse_val("arcsch(x) at 1", "{ arcsch(x) | x = 1 }", asinh(1.0), __LINE__);
    check_parse_val("acoth(x) at 2", "{ acoth(x) | x = 2 }", atanh(0.5), __LINE__);
    check_parse_val("arcoth(x) at 2", "{ arcoth(x) | x = 2 }", atanh(0.5), __LINE__);
    check_parse_val("exp(x) at 0", "{ exp(x) | x = 0 }", 1.0, __LINE__);
    check_parse_val("ln(x) at 1", "{ ln(x) | x = 1 }", 0.0, __LINE__);
    check_parse_val("log(x) at 1000", "{ log(x) | x = 1000 }", 3.0, __LINE__);
    check_parse_val("log10(x) at 1000", "{ log10(x) | x = 1000 }", 3.0, __LINE__);
    check_parse_val("lg(x) at 1000", "{ lg(x) | x = 1000 }", 3.0, __LINE__);
    check_parse_val("sqrt(x) at 4", "{ sqrt(x) | x = 4 }", 2.0, __LINE__);
    check_parse_val("cubrt(x) at 27", "{ cubrt(x) | x = 27 }", 3.0, __LINE__);
    check_parse_val("root(x,n) at 81,4", "{ root(x,n) | x = 81, n = 4 }", 3.0, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_functions_check_parse_TeX_1", NULL, check_parse_TeX_database_row);
    check_parse_val("floor(x) at 1.75", "{ floor(x) | x = 1.75 }", 1.0, __LINE__);
    check_parse_val("ceil(x) at 1.25", "{ ceil(x) | x = 1.25 }", 2.0, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_functions_check_parse_num_2", NULL, check_parse_num_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_functions_check_parse_expr_3", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_functions_check_parse_simplified_expr_4", NULL, check_parse_simplified_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_functions_check_parse_expr_5", NULL, check_parse_expr_database_row);
    check_parse_val("√(x) at 4", "{ √(x) | x = 4 }", 2.0, __LINE__);
    /* Binary functions */
    check_parse_val("atan2(1, 1) = π/4",
                    "{ atan2(x\xe2\x82\x80, x\xe2\x82\x81) | x\xe2\x82\x80 = 1, x\xe2\x82\x81 = 1 }", M_PI / 4.0,
                    __LINE__);
    check_parse_val("pow(2, 3) = 8", "{ pow(x\xe2\x82\x80, x\xe2\x82\x81) | x\xe2\x82\x80 = 2, x\xe2\x82\x81 = 3 }",
                    8.0, __LINE__);
    /* Superscript on function name: sin²(x) */
    check_parse_val("sin\xc2\xb2(x) at 0", "{ sin\xc2\xb2(x) | x = 0 }", 0.0, __LINE__);
    {
        expr_t *expr = expr_from_string("{ x^2 | x = ? }", NULL);
        if (expr && expr_is_differentiable(expr)) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " constant-exponent power keeps expression differentiable\n\n");
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " constant-exponent power keeps expression differentiable %s:%d:1\n\n",
                   __FILE__, __LINE__);
            TEST_FAIL();
        }
        expr_free(expr);
    }
    /* Nested function calls */
    check_parse_val("exp(sin(x)) at 0 = 1", "{ exp(sin(x)) | x = 0 }", 1.0, __LINE__);
    check_parse_val("Greek aliases in ordinary expressions parse", "{ sin(@alpha) + @beta | @alpha = 0, @beta = 1 }",
                    1.0, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_functions_check_parse_expr_6", NULL, check_parse_expr_database_row);
    check_parse_val("sqrt(exp(x)) at 0 = 1", "{ sqrt(exp(x)) | x = 0 }", 1.0, __LINE__);
    /* Function applied to parenthesised expression */
    check_parse_val("sin(x\xe2\x82\x80 + x\xe2\x82\x81) = sin(π/2) = 1",
                    "{ sin(x\xe2\x82\x80 + x\xe2\x82\x81) | x\xe2\x82\x80 = 0, x\xe2\x82\x81 = 0 }", 0.0, __LINE__);
}

static void test_from_text_api(void)
{
    string_t *text = string_new_with("{ cdf(x) - cdf(-x) | x = 1 }");
    expr_bindings_t *bindings = NULL;
    expr_t *expr;
    number_t value;

    ASSERT_NOT_NULL(text);
    expr = expr_from_text(text, &bindings);
    ASSERT_NOT_NULL(expr);
    ASSERT_NOT_NULL(bindings);

    value = expr_eval(expr);
    ASSERT_FALSE(num_is_nan(value));

    num_destroy(&value);
    expr_bindings_free(bindings);
    expr_free(expr);
    string_free(text);
}

/* ---- string_t-based parser entry point ---- */

/* ---- Special functions (the 18 new ops) ---- */

static void test_from_string_special_functions(void)
{
    /* Unary — clean exact values */
    check_parse_val("abs(-3) = 3", "{ abs(x) | x = -3 }", 3.0, __LINE__);
    check_parse_val("|-3| = 3", "{ |x| | x = -3 }", 3.0, __LINE__);
    check_parse_val("erf(0) = 0", "{ erf(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("erfc(0) = 1", "{ erfc(x) | x = 0 }", 1.0, __LINE__);
    check_parse_val("erfinv(0) = 0", "{ erfinv(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("erfcinv(1) = 0", "{ erfcinv(x) | x = 1 }", 0.0, __LINE__);
    check_parse_val("gamma(3) = 2", "{ gamma(x) | x = 3 }", 2.0, __LINE__);
    check_parse_val("Γ(3) = 2", "{ Γ(x) | x = 3 }", 2.0, __LINE__);
    check_parse_val("gammainv(gamma(2.5)) = 2.5", "{ gammainv(x) | x = 1.329340388179137 }", 2.5, __LINE__);
    check_parse_val("lgamma(1) = 0", "{ lgamma(x) | x = 1 }", 0.0, __LINE__);
    check_parse_val("lnΓ(1) = 0", "{ lnΓ(x) | x = 1 }", 0.0, __LINE__);
    check_parse_val("digamma(1) = -gamma_E", "{ digamma(x) | x = 1 }", -0.5772156649015329, __LINE__);
    check_parse_val("ψ⁽⁰⁾(1) = -gamma_E", "{ ψ⁽⁰⁾(x) | x = 1 }", -0.5772156649015329, __LINE__);
    check_parse_val("ψ⁽¹⁾(1) = pi²/6", "{ ψ⁽¹⁾(x) | x = 1 }", M_PI * M_PI / 6.0, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_special_functions_check_parse_simplified_expr_1", NULL, check_parse_simplified_expr_database_row);
    check_parse_val("polygamma(3, 2) = pi^4/15 - 6", "{ polygamma(3, x) | x = 2 }", pow(M_PI, 4.0) / 15.0 - 6.0,
                    __LINE__);
    check_parse_val("ψ⁽³⁾(2) = pi^4/15 - 6", "{ ψ⁽³⁾(x) | x = 2 }", pow(M_PI, 4.0) / 15.0 - 6.0, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_special_functions_check_parse_expr_2", NULL, check_parse_expr_database_row);
    check_parse_val("dilog(1/2) = pi^2/12 - log(2)^2/2", "{ dilog(x) | x = 0.5 }", 0.5822405264650125, __LINE__);
    check_parse_val("Li2(1/2) aliases dilog", "{ Li2(x) | x = 0.5 }", 0.5822405264650125, __LINE__);
    check_parse_val("polylog(2, 1/2) = dilog(1/2)", "{ polylog(2, x) | x = 0.5 }", 0.5822405264650125, __LINE__);
    check_parse_val("pFq general 0F0 identity", "{ pFq(0, 0, x) | x = 0.2 }", exp(0.2), __LINE__);
    check_parse_val("HypergeometricpFq general 1F0 identity", "{ HypergeometricpFq(1, 0, 2, x) | x = 0.2 }",
                    1.0 / (0.8 * 0.8), __LINE__);
    check_parse_val("Lauricella FD general product identity",
                    "{ lauricella_F(3, 1.25, 0.5, 1.5, 2, 1.25, 0.1, 0.2, 0.15) }",
                    pow(0.9, -0.5) * pow(0.8, -1.5) * pow(0.85, -2.0), __LINE__);
    {
        expr_t *expr = expr_from_string("{ Γ(x + 1)·(ψ⁽¹⁾(x + 1) + ψ⁽⁰⁾²(x + 1)) | x = ? }", NULL);
        if (expr && expr_is_differentiable(expr)) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " polygamma order parameter keeps expression differentiable\n\n");
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " polygamma order parameter keeps expression differentiable %s:%d:1\n\n",
                   __FILE__, __LINE__);
            TEST_FAIL();
        }
        expr_free(expr);
    }
    check_parse_val("W₀(0) = 0 via lambert_W0", "{ lambert_W0(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("W₀(0) = 0 via productlog", "{ productlog(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("W₀(0) = 0", "{ W₀(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("W₀(0) = 0 via W", "{ W(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("W₀(0) = 0 via W0", "{ W0(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("W₀(0) = 0 via W_0", "{ W_0(x) | x = 0 }", 0.0, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_special_functions_check_parse_expr_3", NULL, check_parse_expr_database_row);
    check_parse_val("W₋₁(-0.2) via lambert_Wm1", "{ lambert_Wm1(x) | x = -0.2 }", -2.5426413577735265, __LINE__);
    check_parse_val("W₋₁(-0.2)", "{ W₋₁(x) | x = -0.2 }", -2.5426413577735265, __LINE__);
    check_parse_val("W₋₁(-0.2) via W-1", "{ W-1(x) | x = -0.2 }", -2.5426413577735265, __LINE__);
    check_parse_val("W₋₁(-0.2) via W_-1", "{ W_-1(x) | x = -0.2 }", -2.5426413577735265, __LINE__);
    check_parse_val("W₋₁ identity evaluates bound e", "{ W-1(x)*exp(W-1(x)) | x = e }", M_E, __LINE__);
    check_parse_val("normal_pdf(0)", "{ normal_pdf(x) | x = 0 }", 1.0 / sqrt(2.0 * M_PI), __LINE__);
    check_parse_val("normal_cdf(0) = 0.5", "{ normal_cdf(x) | x = 0 }", 0.5, __LINE__);
    check_parse_val("normal_logpdf(0)", "{ normal_logpdf(x) | x = 0 }", -0.5 * log(2.0 * M_PI), __LINE__);
    check_parse_val("pdf(0) aliases normal_pdf", "{ pdf(x) | x = 0 }", 1.0 / sqrt(2.0 * M_PI), __LINE__);
    check_parse_val("cdf(0) aliases normal_cdf", "{ cdf(x) | x = 0 }", 0.5, __LINE__);
    check_parse_val("logpdf(0) aliases normal_logpdf", "{ logpdf(x) | x = 0 }", -0.5 * log(2.0 * M_PI), __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_special_functions_check_parse_expr_4", NULL, check_parse_expr_database_row);
    {
        expr_bindings_t *bindings = NULL;
        expr_t *expr = expr_from_string("{ cdf(x) | x = ? }", &bindings);
        expr_t *x = bindings ? expr_bindings_get(bindings, "x") : NULL;
        expr_t *deriv = (expr && x) ? expr_create_deriv(expr, x) : NULL;
        char *text = deriv ? expr_to_string(deriv, style_EXPRESSION) : NULL;

        if (text && strstr(text, "pdf(x)") && !strstr(text, "normal_pdf")) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " cdf alias derivative keeps short pdf spelling\n");
            printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " cdf alias derivative keeps short pdf spelling %s:%d:1\n", __FILE__,
                   __LINE__);
            printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
            TEST_FAIL();
        }

        free(text);
        expr_free(deriv);
        expr_free(expr);
        expr_bindings_free(bindings);
    }
    check_parse_val("Ei(1)", "{ Ei(x) | x = 1 }", 1.8951178163559367, __LINE__);
    check_parse_val("E1(1)", "{ E1(x) | x = 1 }", 0.21938393439552029, __LINE__);
    /* Binary functions */
    check_parse_val("beta(1,1) = 1", "{ beta(x, y) | x = 1, y = 1 }", 1.0, __LINE__);
    check_parse_val("logbeta(1,1) = 0", "{ logbeta(x, y) | x = 1, y = 1 }", 0.0, __LINE__);
    check_parse_val("lnB(1,1) = 0", "{ lnB(x, y) | x = 1, y = 1 }", 0.0, __LINE__);
    check_parse_val("gammainc_lower(1,1) = 1-exp(-1)", "{ gammainc_lower(s, x) | s = 1, x = 1 }", 1.0 - exp(-1.0),
                    __LINE__);
    check_parse_val("gammainc_upper(1,1) = exp(-1)", "{ gammainc_upper(s, x) | s = 1, x = 1 }", exp(-1.0), __LINE__);
    check_parse_val("gammainc_P(1,1) = 1-exp(-1)", "{ gammainc_P(s, x) | s = 1, x = 1 }", 1.0 - exp(-1.0), __LINE__);
    check_parse_val("gammainc_Q(1,1) = exp(-1)", "{ gammainc_Q(s, x) | s = 1, x = 1 }", exp(-1.0), __LINE__);
    check_parse_val("beta_pdf(0.5,2,3) = 1.5", "{ beta_pdf(x, a, b) | x = 0.5, a = 2, b = 3 }", 1.5, __LINE__);
    check_parse_val("logbeta_pdf(0.5,1,1) = 0", "{ logbeta_pdf(x, a, b) | x = 0.5, a = 1, b = 1 }", 0.0, __LINE__);
    check_parse_val("binomial(5,2) = 10", "{ binomial(n, k) | n = 5, k = 2 }", 10.0, __LINE__);
    check_parse_val("hypot(3,4) = 5", "{ hypot(x, y) | x = 3, y = 4 }", 5.0, __LINE__);
}

static void exact_decimal_literal_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *expression = expr_from_text(row->input, NULL);
    number_t value = expression ? expr_eval(expression) : NUM_NAN;
    number_t expected = num_create_from_text(row->expected);
    bool same = num_is_inf(expected) ? num_is_inf(value) && num_get_sign(value) == num_get_sign(expected) :
                                     num_eq(value, expected) && num_is_exact(value);
    bool ok = expression && same;
    if (!ok) {
        string_t *actual = num_to_string(value);
        fmt_print("Exact decimal {:s}: {:s}; wanted {:s}\n", FMT(row->input), FMT(actual), FMT(row->expected));
        string_free(actual);
    }
    num_destroy(&expected);
    num_destroy(&value);
    expr_free(expression);
    TEST_ASSERT_TRUE(ok, "finite decimal coefficients retain exact arithmetic and extreme exponents stay bounded");
}

static void test_from_string_exact_decimal_literals(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.exact_decimal_literals", NULL, exact_decimal_literal_row);
}

static void test_from_string_exact_value_functions(void)
{
    expr_bindings_t *bindings = NULL;
    expr_t *expr = NULL;
    expr_t *deriv = NULL;
    number_t deriv_value;

    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_exact_value_functions_check_parse_num_1", NULL, check_parse_num_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_prime_factor_products", NULL, check_parse_expr_database_row);

    expr = expr_from_string("{ gcd(x, y) | x = 84, y = 30 }", &bindings);
    if (!expr || expr_is_differentiable(expr)) {
        printf(C_BOLD C_RED "FAIL" C_RESET " gcd expression is marked non-differentiable %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
    } else {
        printf(C_BOLD C_GREEN "PASS" C_RESET " gcd expression is marked non-differentiable\n\n");
    }

    if (expr && bindings) {
        expr_t *x = expr_bindings_get(bindings, "x");

        deriv = x ? expr_create_deriv(expr, x) : NULL;
        deriv_value = deriv ? expr_eval(deriv) : NUM_ZERO;
        if (deriv && num_is_nan(deriv_value)) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " non-differentiable derivative evaluates to NaN\n\n");
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " non-differentiable derivative evaluates to NaN %s:%d:1\n\n", __FILE__,
                   __LINE__);
            TEST_FAIL();
        }
        num_destroy(&deriv_value);
    }

    expr_free(deriv);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ 1/2*(ln(x^2 + 3*x + 5) "
                            "- 2*atan((2*x + 3)/sqrt(11))/sqrt(11)) + C_0 "
                            "| x = NAN; C_0 = NAN }",
                            &bindings);
    TEST_ASSERT_TRUE(expr != NULL, "ln/atan antiderivative binding parse succeeds");
    TEST_ASSERT_TRUE(expr_bindings_count(bindings) == 2u, "function names add no implicit bindings");
    TEST_ASSERT_TRUE(expr_bindings_get(bindings, "x") != NULL, "antiderivative retains x binding");
    TEST_ASSERT_TRUE(expr_bindings_get(bindings, "C_0") != NULL, "antiderivative retains C_0 binding");
    TEST_ASSERT_TRUE(expr_bindings_get(bindings, "l") == NULL && expr_bindings_get(bindings, "n") == NULL &&
                         expr_bindings_get(bindings, "a") == NULL,
                     "ln and atan letters are not bindings");
    expr_bindings_free(bindings);
    expr_free(expr);
}

/* ---- Named constants (binding section) ---- */

static void test_from_string_named_consts(void)
{
    /* No ';' means all bindings are variables */
    check_parse_val("x + y (implicit all vars) = 5", "{ x + y | x = 2, y = 3 }", 5.0, __LINE__);
    /* Named constant after ';' combined with a variable */
    check_parse_val("c\xe2\x82\x80x\xe2\x82\x80\xc2\xb2 = 12",
                    "{ c\xe2\x82\x80x\xe2\x82\x80\xc2\xb2 | x\xe2\x82\x80 = 2; c\xe2\x82\x80 = 3 }", 12.0, __LINE__);
    /* Leading ';' means all bindings are named constants */
    check_parse_val("c\xe2\x82\x80 + c\xe2\x82\x81 (implicit all consts) = 3",
                    "{ c\xe2\x82\x80 + c\xe2\x82\x81 | ; c\xe2\x82\x80 = 1, c\xe2\x82\x81 = 2 }", 3.0, __LINE__);
    /* Named constant and variable */
    check_parse_val("c\xe2\x82\x80 + x (const + var) = 15", "{ c\xe2\x82\x80 + x | x = 5; c\xe2\x82\x80 = 10 }", 15.0,
                    __LINE__);
    /* Two named constants in the const section */
    check_parse_val("c\xe2\x82\x80x\xe2\x82\x80 + c\xe2\x82\x81 = 2π+e",
                    "{ c\xe2\x82\x80x\xe2\x82\x80 + c\xe2\x82\x81 | x\xe2\x82\x80 = 2; c\xe2\x82\x80 = "
                    "3.141592653589793, c\xe2\x82\x81 = 2.718281828459045 }",
                    2 * 3.141592653589793 + 2.718281828459045, __LINE__);
    /* Bracketed name in const section */
    check_parse_val("[scale]·x = 6", "{ [scale]x | x = 3; [scale] = 2 }", 6.0, __LINE__);
}

static void test_from_string_array_bindings(void)
{
    static const struct {
        const char *label;
        const char *input;
        const char *expression;
        const char *function;
    } cases[] = {
        {"array variable as expression body",
         "{ x | x = [1, 2, 3] }",
         "{ x | x = [1, 2, 3] }",
         "expression expr(array x) {\n"
         "    return x.\n"
         "}\n\n"
         "x = [1, 2, 3].\n"
         "output(expr(x))."},
        {"specified array variable binding",
         "{ x^2 + c | x = [1, 2, 3]; c = 4 }",
         "{ x² + c | x = [1, 2, 3]; c = 4 }",
         "expression expr(array x, const c) {\n"
         "    return x^2 + c.\n"
         "}\n\n"
         "x = [1, 2, 3].\n"
         "const c = 4.\n"
         "output(expr(x, c))."},
        {"specified array constant binding",
         "{ x^2 + c | x = ?; c = [1, 2, 3] }",
         "{ x² + c | x = ?; c = [1, 2, 3] }",
         "expression expr(x, array const c) {\n"
         "    return x^2 + c.\n"
         "}\n\n"
         "x = ?.\n"
         "array const c = [1, 2, 3].\n"
         "output(expr(x, c))."},
        {"unspecified array bindings",
         "{ x + c | x = []; c = [?] }",
         "{ x + c | x = [?]; c = [?] }",
         "expression expr(array x, array const c) {\n"
         "    return x + c.\n"
         "}\n\n"
         "x = [?].\n"
         "array const c = [?].\n"
         "output(expr(x, c))."},
    };

    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        expr_bindings_t *bindings = NULL;
        expr_t *expr = expr_from_string(cases[i].input, &bindings);
        char *expression = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
        char *function = expr ? expr_to_string(expr, style_FUNCTION) : NULL;

        TEST_ASSERT_TRUE(expr != NULL, cases[i].label);
        TEST_ASSERT_STR_EQ(expression, cases[i].expression);
        TEST_ASSERT_STR_EQ(function, cases[i].function);
        free(function);
        free(expression);
        expr_bindings_free(bindings);
        expr_free(expr);
    }
}

/* ---- Bracketed (multi-character) names ---- */

static void test_from_string_bracketed_names(void)
{
    check_parse_val("[radius]\xc2\xb2 = 25", "{ [radius]\xc2\xb2 | [radius] = 5 }", 25.0, __LINE__);
    check_parse_val("[base]\xc2\xb7[height] = 12", "{ [base]\xc2\xb7[height] | [base] = 3, [height] = 4 }", 12.0,
                    __LINE__);
    check_parse_val("[my var] alone = 7", "{ [my var] | [my var] = 7 }", 7.0, __LINE__);
    check_parse_val("[x']\xc2\xb2 = 36", "{ [x']\xc2\xb2 | [x'] = 6 }", 36.0, __LINE__);
    check_parse_val("[2pi]\xc2\xb7x = 2π", "{ [2pi]x | x = 1; [2pi] = 6.283185307179586 }", 6.283185307179586,
                    __LINE__);
    /* Bracketed name as named const in pure-const format */
    check_parse_val("[my const] pure const = 99", "{ [my const] = 99 }", 99.0, __LINE__);
    check_parse_val("$[name] input alias", "{ $[sqrt(2)] + 1 | $[sqrt(2)] = 2 }", 3.0, __LINE__);
    check_parse_val("$[long name] input alias", "{ $[long descriptive variable] | $[long descriptive variable] = 7 }",
                    7.0, __LINE__);
}

static void test_from_string_name_normalisation(void)
{
    expr_t *a1 = test_expr_new_named_var_d(1.0, "a1");
    expr_t *a12 = test_expr_new_named_var_d(1.0, "a12");
    expr_t *a123 = test_expr_new_named_var_d(1.0, "a123");
    expr_t *pi1 = test_expr_new_named_var_d(1.0, "@pi1");
    expr_t *pi2 = test_expr_new_named_var_d(1.0, "@pi_2");
    expr_t *parsed_pi1 = expr_from_string("{ @pi1 }", NULL);
    char *a1s = a1 ? expr_to_string(a1, style_EXPRESSION) : NULL;
    char *a12s = a12 ? expr_to_string(a12, style_EXPRESSION) : NULL;
    char *a123s = a123 ? expr_to_string(a123, style_EXPRESSION) : NULL;
    char *pi1s = pi1 ? expr_to_string(pi1, style_EXPRESSION) : NULL;
    char *pi2s = pi2 ? expr_to_string(pi2, style_EXPRESSION) : NULL;
    char *parsed_pi1s = parsed_pi1 ? expr_to_string(parsed_pi1, style_EXPRESSION) : NULL;

    if (a1s && str_eq(a1s, "{ a₁ | a₁ = 1 }")) {
        to_string_pass("normalise a1", a1s, "{ a₁ | a₁ = 1 }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "normalise a1", a1s ? a1s : "(null)", "{ a₁ | a₁ = 1 }");
    }

    if (a12s && str_eq(a12s, "{ a₁₂ | a₁₂ = 1 }")) {
        to_string_pass("normalise a12", a12s, "{ a₁₂ | a₁₂ = 1 }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "normalise a12", a12s ? a12s : "(null)", "{ a₁₂ | a₁₂ = 1 }");
    }

    if (a123s && str_eq(a123s, "{ a₁₂₃ | a₁₂₃ = 1 }")) {
        to_string_pass("normalise a123", a123s, "{ a₁₂₃ | a₁₂₃ = 1 }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "normalise a123", a123s ? a123s : "(null)", "{ a₁₂₃ | a₁₂₃ = 1 }");
    }

    if (pi1s && str_eq(pi1s, "{ π₁ | π₁ = 1 }")) {
        to_string_pass("normalise @pi1", pi1s, "{ π₁ | π₁ = 1 }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "normalise @pi1", pi1s ? pi1s : "(null)", "{ π₁ | π₁ = 1 }");
    }

    if (pi2s && str_eq(pi2s, "{ π₂ | π₂ = 1 }")) {
        to_string_pass("normalise @pi_2", pi2s, "{ π₂ | π₂ = 1 }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "normalise @pi_2", pi2s ? pi2s : "(null)", "{ π₂ | π₂ = 1 }");
    }

    if (parsed_pi1s && str_eq(parsed_pi1s, "{ π₁ | π₁ = ? }")) {
        to_string_pass("implicit @pi1 stays variable", parsed_pi1s, "{ π₁ | π₁ = ? }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit @pi1 stays variable", parsed_pi1s ? parsed_pi1s : "(null)",
                       "{ π₁ | π₁ = ? }");
    }

    if (parsed_pi1 && qf_isnan(expr_eval_qf(parsed_pi1))) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " implicit @pi1 evaluates to NaN\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit @pi1 evaluates to NaN %s:%d:1\n\n", __FILE__, __LINE__);
        TEST_FAIL();
    }

    free(parsed_pi1s);
    free(pi2s);
    free(pi1s);
    free(a123s);
    free(a12s);
    free(a1s);
    expr_free(parsed_pi1);
    expr_free(pi2);
    expr_free(pi1);
    expr_free(a123);
    expr_free(a12);
    expr_free(a1);
}

static void test_from_string_implicit_symbolic_bindings(void)
{
    expr_t *x = expr_from_string("{ x }", NULL);
    expr_t *x_pow_n = expr_from_string("{ x^n }", NULL);
    expr_t *e = expr_from_string("{ e }", NULL);
    expr_t *i_unit = expr_from_string("{ i }", NULL);
    expr_t *pi_ascii = expr_from_string("{ pi }", NULL);
    expr_t *phi_ascii = expr_from_string("{ phi }", NULL);
    expr_t *gamma_ascii = expr_from_string("{ gamma }", NULL);
    expr_t *pi_alias = expr_from_string("{ @pi }", NULL);
    expr_t *tau = expr_from_string("{ τ }", NULL);
    expr_t *phi_alias = expr_from_string("{ @phi }", NULL);
    expr_t *gamma_alias = expr_from_string("{ @gamma }", NULL);
    expr_t *tau_alias = expr_from_string("{ @tau }", NULL);
    expr_t *f = expr_from_string("{ [radius]^2 + c_1 + π + e }", NULL);
    expr_t *plain_integral_constant = expr_from_string("{ x + C }", NULL);
    expr_t *integral_family = expr_from_string("{ C₁ + C_0*x + cos(x)*exp(sin(x)) }", NULL);
    char *xs = x ? expr_to_string(x, style_EXPRESSION) : NULL;
    char *x_pow_ns = x_pow_n ? expr_to_string(x_pow_n, style_EXPRESSION) : NULL;
    char *es = e ? expr_to_string(e, style_EXPRESSION) : NULL;
    char *is = i_unit ? expr_to_string(i_unit, style_EXPRESSION) : NULL;
    char *pi_as = pi_ascii ? expr_to_string(pi_ascii, style_EXPRESSION) : NULL;
    char *phi_plain = phi_ascii ? expr_to_string(phi_ascii, style_EXPRESSION) : NULL;
    char *gamma_plain = gamma_ascii ? expr_to_string(gamma_ascii, style_EXPRESSION) : NULL;
    char *pi_ats = pi_alias ? expr_to_string(pi_alias, style_EXPRESSION) : NULL;
    char *taus = tau ? expr_to_string(tau, style_EXPRESSION) : NULL;
    char *phi_as = phi_alias ? expr_to_string(phi_alias, style_EXPRESSION) : NULL;
    char *gamma_as = gamma_alias ? expr_to_string(gamma_alias, style_EXPRESSION) : NULL;
    char *tau_as = tau_alias ? expr_to_string(tau_alias, style_EXPRESSION) : NULL;
    char *fs = f ? expr_to_string(f, style_EXPRESSION) : NULL;
    char *plain_integral_constant_s =
        plain_integral_constant ? expr_to_string(plain_integral_constant, style_EXPRESSION) : NULL;
    char *integral_family_s = integral_family ? expr_to_string(integral_family, style_EXPRESSION) : NULL;

    if (x && xs && str_eq(xs, "{ x | x = ? }")) {
        to_string_pass("implicit symbolic var inference", xs, "{ x | x = ? }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit symbolic var inference", xs ? xs : "(null)", "{ x | x = ? }");
    }

    if (x_pow_n && x_pow_ns && str_eq(x_pow_ns, "{ x^n | x = ?; n = ? }")) {
        to_string_pass("implicit symbolic constant inference", x_pow_ns, "{ x^n | x = ?; n = ? }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit symbolic constant inference", x_pow_ns ? x_pow_ns : "(null)",
                       "{ x^n | x = ?; n = ? }");
    }

    if (e && es && str_eq(es, "e")) {
        to_string_pass("implicit e constant inference", es, "e");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit e constant inference", es ? es : "(null)", "e");
    }

    if (i_unit && is && str_eq(is, "i")) {
        to_string_pass("implicit i constant inference", is, "i");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit i constant inference", is ? is : "(null)", "i");
    }

    if (pi_ascii && pi_as && str_eq(pi_as, "π")) {
        to_string_pass("implicit pi constant inference", pi_as, "π");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit pi constant inference", pi_as ? pi_as : "(null)", "π");
    }

    if (pi_alias && pi_ats && str_eq(pi_ats, "π")) {
        to_string_pass("implicit @pi constant inference", pi_ats, "π");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit @pi constant inference", pi_ats ? pi_ats : "(null)", "π");
    }

    if (phi_ascii && phi_plain && str_eq(phi_plain, "φ")) {
        to_string_pass("implicit phi constant inference", phi_plain, "φ");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit phi constant inference", phi_plain ? phi_plain : "(null)", "φ");
    }

    if (gamma_ascii && gamma_plain && str_eq(gamma_plain, "γ")) {
        to_string_pass("implicit gamma constant inference", gamma_plain, "γ");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit gamma constant inference", gamma_plain ? gamma_plain : "(null)",
                       "γ");
    }

    if (tau && taus && str_eq(taus, "{ τ | τ = ? }")) {
        to_string_pass("implicit tau variable inference", taus, "{ τ | τ = ? }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit tau variable inference", taus ? taus : "(null)",
                       "{ τ | τ = ? }");
    }

    if (phi_alias && phi_as && str_eq(phi_as, "φ")) {
        to_string_pass("implicit @phi constant inference", phi_as, "φ");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit @phi constant inference", phi_as ? phi_as : "(null)", "φ");
    }

    if (gamma_alias && gamma_as && str_eq(gamma_as, "γ")) {
        to_string_pass("implicit @gamma constant inference", gamma_as, "γ");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit @gamma constant inference", gamma_as ? gamma_as : "(null)",
                       "γ");
    }

    if (tau_alias && tau_as && str_eq(tau_as, "{ τ | τ = ? }")) {
        to_string_pass("implicit @tau variable inference", tau_as, "{ τ | τ = ? }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit @tau variable inference", tau_as ? tau_as : "(null)",
                       "{ τ | τ = ? }");
    }

    if (f && fs && str_eq(fs, "{ [radius]² + c₁ + π + e | [radius] = ?; c₁ = ? }")) {
        to_string_pass("implicit mixed symbolic inference", fs,
                       "{ [radius]² + c₁ + π + e | [radius] = ?; c₁ = ? }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit mixed symbolic inference", fs ? fs : "(null)",
                       "{ [radius]² + c₁ + π + e | [radius] = ?; c₁ = ? }");
    }

    if (integral_family && integral_family_s &&
        str_eq(integral_family_s, "{ C₁ + C₀x + cos(x)·exp(sin(x)) | x = ?; C₁ = ?, C₀ = ? }")) {
        to_string_pass("implicit integration constants stay constant", integral_family_s,
                       "{ C₁ + C₀x + cos(x)·exp(sin(x)) | x = ?; C₁ = ?, C₀ = ? }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit integration constants stay constant",
                       integral_family_s ? integral_family_s : "(null)",
                       "{ C₁ + C₀x + cos(x)·exp(sin(x)) | x = ?; C₁ = ?, C₀ = ? }");
    }

    if (plain_integral_constant && plain_integral_constant_s &&
        str_eq(plain_integral_constant_s, "{ x + C | x = ?; C = ? }")) {
        to_string_pass("implicit plain integration constant stays constant", plain_integral_constant_s,
                       "{ x + C | x = ?; C = ? }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "implicit plain integration constant stays constant",
                       plain_integral_constant_s ? plain_integral_constant_s : "(null)",
                       "{ x + C | x = ?; C = ? }");
    }

    if (x && qf_isnan(expr_eval_qf(x))) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " implicit x evaluates to NaN\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit x evaluates to NaN %s:%d:1\n\n", __FILE__, __LINE__);
        TEST_FAIL();
    }

    if (tau && qf_isnan(expr_eval_qf(tau))) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " implicit tau evaluates to NaN\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit tau evaluates to NaN %s:%d:1\n\n", __FILE__, __LINE__);
        TEST_FAIL();
    }

    if (e && qf_eq(expr_eval_qf(e), QF_E)) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " implicit e evaluates to built-in constant\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit e evaluates to built-in constant %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
    }

    if (i_unit) {
        number_t i_value = expr_eval(i_unit);
        bool ok = num_eq(i_value, NUM_I);

        num_destroy(&i_value);
        if (ok) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " implicit i evaluates to built-in constant\n\n");
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " implicit i evaluates to built-in constant %s:%d:1\n\n", __FILE__,
                   __LINE__);
            TEST_FAIL();
        }
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit i evaluates to built-in constant %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
    }

    if (pi_ascii && qf_eq(expr_eval_qf(pi_ascii), QF_PI) && pi_alias && qf_eq(expr_eval_qf(pi_alias), QF_PI)) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " implicit pi aliases evaluate to built-in constant\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit pi aliases evaluate to built-in constant %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
    }

    if (phi_alias) {
        number_t phi_value = expr_eval(phi_alias);
        bool ok = num_eq(phi_value, NUM_PHI) && num_get_prec_bits(phi_value) == num_get_default_prec_bits();

        num_destroy(&phi_value);
        if (ok) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " implicit @phi evaluates to built-in constant\n\n");
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " implicit @phi evaluates to built-in constant %s:%d:1\n\n", __FILE__,
                   __LINE__);
            TEST_FAIL();
        }
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit @phi evaluates to built-in constant %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
    }

    if (phi_ascii) {
        number_t phi_value = expr_eval(phi_ascii);
        bool ok = num_eq(phi_value, NUM_PHI) && num_get_prec_bits(phi_value) == num_get_default_prec_bits();

        num_destroy(&phi_value);
        if (ok) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " implicit phi evaluates to built-in constant\n\n");
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " implicit phi evaluates to built-in constant %s:%d:1\n\n", __FILE__,
                   __LINE__);
            TEST_FAIL();
        }
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit phi evaluates to built-in constant %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
    }

    if (gamma_alias && qf_eq(expr_eval_qf(gamma_alias), QF_EULER_MASCHERONI)) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " implicit @gamma evaluates to built-in constant\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit @gamma evaluates to built-in constant %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
    }

    if (gamma_ascii && qf_eq(expr_eval_qf(gamma_ascii), QF_EULER_MASCHERONI)) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " implicit gamma evaluates to built-in constant\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit gamma evaluates to built-in constant %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
    }

    if (tau_alias && qf_isnan(expr_eval_qf(tau_alias))) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " implicit @tau evaluates to NaN\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit @tau evaluates to NaN %s:%d:1\n\n", __FILE__, __LINE__);
        TEST_FAIL();
    }

    if (f && qf_isnan(expr_eval_qf(f))) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " implicit mixed expression evaluates to NaN\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit mixed expression evaluates to NaN %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
    }

    free(fs);
    free(plain_integral_constant_s);
    free(integral_family_s);
    free(tau_as);
    free(gamma_as);
    free(gamma_plain);
    free(phi_as);
    free(phi_plain);
    free(taus);
    free(pi_ats);
    free(pi_as);
    free(is);
    free(es);
    free(x_pow_ns);
    free(xs);
    expr_free(integral_family);
    expr_free(plain_integral_constant);
    expr_free(f);
    expr_free(tau_alias);
    expr_free(gamma_alias);
    expr_free(gamma_ascii);
    expr_free(phi_alias);
    expr_free(phi_ascii);
    expr_free(tau);
    expr_free(pi_alias);
    expr_free(pi_ascii);
    expr_free(i_unit);
    expr_free(e);
    expr_free(x_pow_n);
    expr_free(x);
}

/* ---- ASCII alternative syntax — subscripts (_N) ---- */

static void test_from_string_subscripts(void)
{
    /* Basic _N in both binding and expression */
    check_parse_val("x_0^2 = 9", "{ x_0^2 | x_0 = 3 }", 9.0, __LINE__);
    check_parse_val("x_0 + x_1 + x_2 = 6", "{ x_0 + x_1 + x_2 | x_0 = 1, x_1 = 2, x_2 = 3 }", 6.0, __LINE__);
    check_parse_val("c_0*x_0^2 + c_1 = 7", "{ c_0*x_0^2 + c_1 | x_0 = 2; c_0 = 1.5, c_1 = 1 }", 7.0, __LINE__);
    check_parse_val("sin(x_0)*cos(x_0) at pi/4 = 0.5", "{ sin(x_0)*cos(x_0) | x_0 = 0.7853981633974483 }", 0.5,
                    __LINE__);
    /* _N and Unicode ₀-₉ must be interchangeable within one string */
    check_parse_val("Unicode expr, ASCII binding", "{ x\xe2\x82\x80^2 | x_0 = 3 }", 9.0, __LINE__);
    check_parse_val("ASCII expr, Unicode binding", "{ x_0^2 | x\xe2\x82\x80 = 3 }", 9.0, __LINE__);
    check_parse_val("Unicode expr + const, ASCII binding", "{ c\xe2\x82\x80*x\xe2\x82\x80^2 | x_0 = 2; c_0 = 3 }", 12.0,
                    __LINE__);
    check_parse_val("c_0*sin(x_0) + c_1*cos(x_1): Unicode consts, ASCII vars",
                    "{ c\xe2\x82\x80*sin(x_0) + c\xe2\x82\x81*cos(x_1)"
                    " | x_0 = 1.5707963267948966, x_1 = 0; c_0 = 2, c_1 = 5 }",
                    7.0, __LINE__); /* 2*sin(pi/2) + 5*cos(0) = 2*1 + 5*1 = 7 */
}

/* ---- ASCII alternative syntax — star (*) multiplication ---- */

static void test_from_string_star_mul(void)
{
    /* No spaces */
    check_parse_val("a*b = 12 (no spaces)", "{ x_0*x_1 | x_0 = 3, x_1 = 4 }", 12.0, __LINE__);
    /* Spaces around '*' */
    check_parse_val("a * b = 12 (spaces)", "{ x_0 * x_1 | x_0 = 3, x_1 = 4 }", 12.0, __LINE__);
    /* Scalar constant times function */
    check_parse_val("c * sin(pi/2) = 5", "{ c * sin(x) | x = 1.5707963267948966; c = 5 }", 5.0, __LINE__);
    check_parse_val("c * exp(0) = 3", "{ c * exp(x) | x = 0; c = 3 }", 3.0, __LINE__);
    check_parse_val("c * ln(e) = 7", "{ c * ln(x) | x = 2.718281828459045; c = 7 }", 7.0, __LINE__);
    /* Chained '*' */
    check_parse_val("a * b * c = 24", "{ x_0 * x_1 * x_2 | x_0 = 2, x_1 = 3, x_2 = 4 }", 24.0, __LINE__);
    /* '*' combined with negation */
    check_parse_val("a * -b = -12", "{ x_0 * -x_1 | x_0 = 3, x_1 = 4 }", -12.0, __LINE__);
    /* '*' with parenthesised sub-expressions: (a+b)(a-b) = a²-b² */
    check_parse_val("(a+b)*(a-b) = a^2-b^2 = 16", "{ (x_0 + x_1) * (x_0 - x_1) | x_0 = 5, x_1 = 3 }", 16.0, __LINE__);
    /* Sine addition formula: sin(a)cos(b) + sin(b)cos(a) = sin(a+b) */
    check_parse_val("sin(a)*cos(b) + sin(b)*cos(a) = sin(pi/2) = 1",
                    "{ sin(x_0)*cos(x_1) + sin(x_1)*cos(x_0)"
                    " | x_0 = 1.0471975511965976, x_1 = 0.5235987755982988 }",
                    1.0, __LINE__);
    /* Gaussian envelope: c*exp(-x^2) */
    check_parse_val("c * exp(-x^2) at x=0 = c", "{ c * exp(-x_0^2) | x_0 = 0; c = 7 }", 7.0, __LINE__);
    /* exp product identity: exp(f)*exp(-f) = 1 */
    check_parse_val("exp(sin(x)) * exp(-sin(x)) = 1", "{ exp(sin(x)) * exp(-sin(x)) | x = 0.7 }", 1.0, __LINE__);
}

/* ---- ASCII alternative syntax — ^N exponent on function names ---- */

static void test_from_string_func_power(void)
{
    /* All 15 unary functions with ^2: exact-value cases */
    check_parse_val("sin^2(0) = 0", "{ sin^2(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("cos^2(0) = 1", "{ cos^2(x) | x = 0 }", 1.0, __LINE__);
    check_parse_val("tan^2(0) = 0", "{ tan^2(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("sinh^2(0) = 0", "{ sinh^2(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("cosh^2(0) = 1", "{ cosh^2(x) | x = 0 }", 1.0, __LINE__);
    check_parse_val("tanh^2(0) = 0", "{ tanh^2(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("asin^2(0) = 0", "{ asin^2(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("acos^2(1) = 0", "{ acos^2(x) | x = 1 }", 0.0, __LINE__);
    check_parse_val("atan^2(0) = 0", "{ atan^2(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("asinh^2(0) = 0", "{ asinh^2(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("acosh^2(1) = 0", "{ acosh^2(x) | x = 1 }", 0.0, __LINE__);
    check_parse_val("atanh^2(0) = 0", "{ atanh^2(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("exp^2(0) = 1", "{ exp^2(x) | x = 0 }", 1.0, __LINE__);
    check_parse_val("ln^2(e) = 1", "{ ln^2(x) | x = 2.718281828459045 }", 1.0, __LINE__);
    check_parse_val("sqrt^2(9) = 9", "{ sqrt^2(x) | x = 9 }", 9.0, __LINE__);
    /* Non-trivial exponent values */
    check_parse_val("tan^2(pi/4) = 1", "{ tan^2(x) | x = 0.7853981633974483 }", 1.0, __LINE__);
    check_parse_val("sqrt^3(4) = 8", "{ sqrt^3(x) | x = 4 }", 8.0, __LINE__);
    check_parse_val("exp^3(0) = 1", "{ exp^3(x) | x = 0 }", 1.0, __LINE__);
    /* Multi-digit exponent */
    check_parse_val("sin^10(0) = 0", "{ sin^10(x) | x = 0 }", 0.0, __LINE__);
    check_parse_val("cos^10(0) = 1", "{ cos^10(x) | x = 0 }", 1.0, __LINE__);
    /* Pythagorean identities expressed with ^N */
    check_parse_val("sin^2(x) + cos^2(x) = 1", "{ sin^2(x) + cos^2(x) | x = 1.234 }", 1.0, __LINE__);
    check_parse_val("cosh^2(x) - sinh^2(x) = 1", "{ cosh^2(x) - sinh^2(x) | x = 2.5 }", 1.0, __LINE__);
    check_parse_val("sqrt(sin^2(x) + cos^2(x)) = 1", "{ sqrt(sin^2(x) + cos^2(x)) | x = 0.9 }", 1.0, __LINE__);
    /* ^N combined with subscripted variable names */
    check_parse_val("sin^2(x_0) + cos^2(x_0) = 1 (subscript + ^N)", "{ sin^2(x_0) + cos^2(x_0) | x_0 = 0.7 }", 1.0,
                    __LINE__);
    check_parse_val("exp^2(x_0) * exp(-2*x_0^2) at x_0=1", "{ exp^2(x_0) * exp(-2*x_0^2) | x_0 = 1 }", 1.0, __LINE__);
}

/* ---- Complex composed expressions using all ASCII alternatives ---- */

static void test_from_string_composed(void)
{
    /* Euclidean distance in 2D: sqrt(x^2 + y^2) */
    check_parse_val("sqrt(x_0^2 + x_1^2) = 5 (3-4-5 triangle)", "{ sqrt(x_0^2 + x_1^2) | x_0 = 3, x_1 = 4 }", 5.0,
                    __LINE__);

    /* exp / log mutual inverses */
    check_parse_val("exp(ln(x_0)) = x_0 = 3", "{ exp(ln(x_0)) | x_0 = 3 }", 3.0, __LINE__);
    check_parse_val("ln(exp(x_0)) = x_0 = 2.5", "{ ln(exp(x_0)) | x_0 = 2.5 }", 2.5, __LINE__);

    /* Trig inverse pairs */
    check_parse_val("asin(sin(x_0)) = 0.5", "{ asin(sin(x_0)) | x_0 = 0.5 }", 0.5, __LINE__);
    check_parse_val("acos(cos(x_0)) = 0.6", "{ acos(cos(x_0)) | x_0 = 0.6 }", 0.6, __LINE__);
    check_parse_val("atan(tan(x_0)) = pi/6", "{ atan(tan(x_0)) | x_0 = 0.5235987755982988 }", 0.5235987755982988,
                    __LINE__);

    /* Hyperbolic inverse pairs */
    check_parse_val("asinh(sinh(x_0)) = 1.5", "{ asinh(sinh(x_0)) | x_0 = 1.5 }", 1.5, __LINE__);
    check_parse_val("acosh(cosh(x_0)) = 1.2", "{ acosh(cosh(x_0)) | x_0 = 1.2 }", 1.2, __LINE__);
    check_parse_val("atanh(tanh(x_0)) = 0.8", "{ atanh(tanh(x_0)) | x_0 = 0.8 }", 0.8, __LINE__);

    /* atan2 recovers angle from unit-circle coordinates */
    check_parse_val("atan2(sin(x_0), cos(x_0)) = x_0", "{ atan2(sin(x_0), cos(x_0)) | x_0 = 0.5 }", 0.5, __LINE__);

    /* tan(x)*cos(x) = sin(x): at x=pi/6, result = 0.5 */
    check_parse_val("tan(x_0) * cos(x_0) = sin(x_0) = 0.5", "{ tan(x_0) * cos(x_0) | x_0 = 0.5235987755982988 }", 0.5,
                    __LINE__);

    /* exp product identity: exp(f(x)) * exp(-f(x)) = 1 */
    check_parse_val("exp(sin(x)) * exp(-sin(x)) = 1", "{ exp(sin(x)) * exp(-sin(x)) | x = 0.7 }", 1.0, __LINE__);
    check_parse_val("exp(cos(x)) * exp(-cos(x)) = 1", "{ exp(cos(x)) * exp(-cos(x)) | x = 1.2 }", 1.0, __LINE__);
    check_parse_val("exp(ln(x_0)) * exp(-ln(x_0)) = 1", "{ exp(ln(x_0)) * exp(-ln(x_0)) | x_0 = 4 }", 1.0, __LINE__);

    /* c_0*sin^2(x_0) + c_1*cos^2(x_1): three ASCII features together */
    check_parse_val("c_0*sin^2(pi/2) + c_1*cos^2(0) = 3+5 = 8",
                    "{ c_0*sin^2(x_0) + c_1*cos^2(x_1)"
                    " | x_0 = 1.5707963267948966, x_1 = 0; c_0 = 3, c_1 = 5 }",
                    8.0, __LINE__);

    /* Gaussian bell: c*exp(-x^2) at peak */
    check_parse_val("c_0 * exp(-x_0^2) at x_0=0 = c_0", "{ c_0 * exp(-x_0^2) | x_0 = 0; c_0 = 4 }", 4.0, __LINE__);

    /* Chain: exp(c_0*x_0^2) * sin^2(x_1) + ln(x_2) = 1 */
    check_parse_val("exp(c*x^2)*sin^2(y) + ln(z) = 1",
                    "{ exp(c_0*x_0^2)*sin^2(x_1) + ln(x_2)"
                    " | x_0 = 0, x_1 = 1.5707963267948966, x_2 = 1; c_0 = 1 }",
                    1.0, __LINE__);

    /* sqrt(exp(2*ln(3))) = sqrt(9) = 3 */
    check_parse_val("sqrt(exp(c_0 * x_0)) = 3", "{ sqrt(exp(c_0 * x_0)) | x_0 = 1.0986122886681098; c_0 = 2 }", 3.0,
                    __LINE__);

    /* ln(x_0^3) = 3*ln(x_0): at x_0=e this is 3 */
    check_parse_val("ln(x_0^3) = 3*ln(e) = 3", "{ ln(x_0^3) | x_0 = 2.718281828459045 }", 3.0, __LINE__);

    /* cosh^2(x_0) - sinh^2(x_0) = 1 with subscripted name */
    check_parse_val("cosh^2(x_0) - sinh^2(x_0) = 1", "{ cosh^2(x_0) - sinh^2(x_0) | x_0 = 3.1 }", 1.0, __LINE__);

    /* Four-variable expression: a*sin(x) + b*cos(y) + c*exp(-z) + d */
    check_parse_val("a*sin(x)+b*cos(y)+c*exp(-z)+d at zeros",
                    "{ c_0*sin(x_0) + c_1*cos(x_1) + c_2*exp(-x_2) + c_3"
                    " | x_0 = 0, x_1 = 0, x_2 = 0; c_0 = 1, c_1 = 2, c_2 = 3, c_3 = 4 }",
                    0.0 + 2.0 + 3.0 + 4.0, __LINE__);
}

static void test_from_string_simplified_identity_text(void)
{
    expr_t *expr = expr_from_string("{ sin^2(x) + cos^2(x) | x = 1.234 }", NULL);
    expr_t *simp = expr ? expr_simplify(expr) : NULL;
    char *text = simp ? expr_to_string(simp, style_EXPRESSION) : NULL;

    if (!(text && strcmp(text, "1") == 0)) {
        printf(C_BOLD C_RED "FAIL" C_RESET " parsed sin^2(x) + cos^2(x) simplifies explicitly to 1 %s:%d:1\n", __FILE__,
               __LINE__);
        printf("  got:      %s\n", text ? text : "<null>");
        printf("  want: 1\n\n");
        TEST_FAIL();
    } else {
        printf(C_BOLD C_GREEN "PASS" C_RESET " parsed sin^2(x) + cos^2(x) simplifies explicitly to 1\n\n");
    }

    free(text);
    expr_free(simp);
    expr_free(expr);
}

/* ---- Group runner for all ASCII-alternative tests ---- */

static void test_from_string_ascii_alternatives(void)
{
    TEST_RUN_SUBTEST(test_from_string_subscripts, NULL);
    TEST_RUN_SUBTEST(test_from_string_star_mul, NULL);
    TEST_RUN_SUBTEST(test_from_string_composed, NULL);
    TEST_RUN_SUBTEST(test_from_string_func_power, NULL);
    TEST_RUN_SUBTEST(test_from_string_simplified_identity_text, NULL);
}

/* ---- f, f', f'' of exp(sin(x)) + 3*x^2 - 7: parse, evaluate, differentiate ----
 *
 * The three explicit strings are the value, first derivative, and second
 * derivative of f(x) = exp(sin(x)) + 3*x² - 7 at x = 1.25.
 *
 * f'  = cos(x)·exp(sin(x)) + 6x
 * f'' = exp(sin(x))·(cos²(x) − sin(x)) + 6
 *
 * Tests cover: explicit star (*), implicit mul (6x), function power (cos^2),
 * parenthesised grouping ((cos^2(x) − sin(x))·exp(sin(x)) + 6),
 * and programmatic differentiation of a parsed expr_t.
 */

/* Inline comparison helper for the derivative checks below. */
static void check_expr_d(const char *label, const expr_t *node, double want, int line)
{
    qfloat_t qval = expr_eval_qf(node);
    double got = qf_to_double(qval);
    double err = fabs(got - want);
    double rel = (fabs(want) > 0.0) ? err / fabs(want) : err;
    const double TOL = 2e-14;
    char *expr = expr_to_string(node, style_EXPRESSION);
    if (err < TOL || rel < TOL) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " %s\n", label);
        printf(C_BOLD "  expr   " C_RESET "%s\n", expr ? expr : "(null)");
        fmt_print(C_BOLD "  value  " C_RESET "{qval:.34q}\n\n", FMT(qval));
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  expr   " C_RESET "%s\n", expr ? expr : "(null)");
        fmt_print(C_BOLD "  got    " C_RESET "{qval:.34q}\n", FMT(qval));
        printf(C_BOLD "  want " C_RESET "%.17g\n\n", want);
        TEST_FAIL();
    }
    free(expr);
}

static void check_parse_num(const char *label, const char *s, const char *want_text, int line)
{
    expr_t *expr = expr_from_string(s, NULL);
    number_t got;
    number_t want;
    char *expr_text;

    if (!expr) {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  input  " C_RESET "%s\n", s);
        printf(C_BOLD "  error  " C_RESET "parser returned NULL\n\n");
        TEST_FAIL();
        return;
    }

    got = expr_eval(expr);
    want = num_create_from_string(want_text);
    expr_text = expr_to_string(expr, style_EXPRESSION);

    if (num_eq(got, want)) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " %s\n", label);
        printf(C_BOLD "  input  " C_RESET "%s\n", s);
        printf(C_BOLD "  expr   " C_RESET "%s\n", expr_text ? expr_text : "(null)");
        printf(C_BOLD "  value  " C_RESET "%s\n\n", want_text);
    } else {
        string_t *got_text = num_to_string(got);

        printf(C_BOLD C_RED "FAIL" C_RESET " %s %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  input  " C_RESET "%s\n", s);
        printf(C_BOLD "  expr   " C_RESET "%s\n", expr_text ? expr_text : "(null)");
        printf(C_BOLD "  got    " C_RESET "%s\n", got_text ? string_c_str(got_text) : "(null)");
        printf(C_BOLD "  want " C_RESET "%s\n\n", want_text);
        string_free(got_text);
        TEST_FAIL();
    }

    free(expr_text);
    num_destroy(&want);
    num_destroy(&got);
    expr_free(expr);
}

static void check_parse_expr(const char *label, const char *s, const char *want_expr, int line)
{
    expr_t *expr = expr_from_string(s, NULL);
    char *expr_text;

    if (!expr) {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  input  " C_RESET "%s\n", s);
        printf(C_BOLD "  error  " C_RESET "parser returned NULL\n\n");
        TEST_FAIL();
        return;
    }

    expr_text = expr_to_string(expr, style_EXPRESSION);
    if (expr_text && strcmp(expr_text, want_expr) == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " %s\n", label);
        printf(C_BOLD "  input  " C_RESET "%s\n", s);
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", expr_text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  input  " C_RESET "%s\n", s);
        printf(C_BOLD "  got    " C_RESET "%s\n", expr_text ? expr_text : "(null)");
        printf(C_BOLD "  want " C_RESET "%s\n\n", want_expr);
        TEST_FAIL();
    }

    free(expr_text);
    expr_free(expr);
}

static void check_parse_TeX(const char *label, const char *s, const char *want_TeX, int line)
{
    expr_t *expr = expr_from_string(s, NULL);
    char *TeX_text;

    if (!expr) {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  input  " C_RESET "%s\n", s);
        printf(C_BOLD "  error  " C_RESET "parser returned NULL\n\n");
        TEST_FAIL();
        return;
    }

    TeX_text = expr_to_string(expr, style_LATEX);
    if (TeX_text && strcmp(TeX_text, want_TeX) == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " %s\n", label);
        printf(C_BOLD "  input  " C_RESET "%s\n", s);
        printf(C_BOLD "  tex    " C_RESET "%s\n\n", TeX_text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  input  " C_RESET "%s\n", s);
        printf(C_BOLD "  got    " C_RESET "%s\n", TeX_text ? TeX_text : "(null)");
        printf(C_BOLD "  want " C_RESET "%s\n\n", want_TeX);
        TEST_FAIL();
    }

    free(TeX_text);
    expr_free(expr);
}

static void check_parse_simplified_expr(const char *label, const char *s, const char *want_expr, int line)
{
    expr_t *expr = expr_from_string(s, NULL);
    expr_t *simp = expr ? expr_simplify(expr) : NULL;
    char *expr_text;

    if (!expr || !simp) {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  input  " C_RESET "%s\n", s);
        printf(C_BOLD "  error  " C_RESET "parser or simplifier returned NULL\n\n");
        TEST_FAIL();
        expr_free(simp);
        expr_free(expr);
        return;
    }

    expr_text = expr_to_string(simp, style_EXPRESSION);
    if (expr_text && strcmp(expr_text, want_expr) == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " %s\n", label);
        printf(C_BOLD "  input  " C_RESET "%s\n", s);
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", expr_text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  input  " C_RESET "%s\n", s);
        printf(C_BOLD "  got    " C_RESET "%s\n", expr_text ? expr_text : "(null)");
        printf(C_BOLD "  want " C_RESET "%s\n\n", want_expr);
        TEST_FAIL();
    }

    free(expr_text);
    expr_free(simp);
    expr_free(expr);
}

static void test_from_string_number_literals(void)
{
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_number_literals_check_parse_num_1", NULL, check_parse_num_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_number_literals_check_parse_expr_2", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_number_literals_check_parse_TeX_3", NULL, check_parse_TeX_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_number_literals_check_parse_expr_4", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_number_literals_check_parse_num_5", NULL, check_parse_num_database_row);
}

static void test_from_string_deriv(void)
{
    const double xv = 1.25;
    const double sx = sin(xv);
    const double cx = cos(xv);
    const double esx = exp(sx);

    /* ---- Explicit parse-and-evaluate: f, f', f'' as strings ---- */

    /* f(x) = exp(sin(x)) + 3*x^2 - 7 */
    check_parse_val("f = exp(sin(x)) + 3*x^2 - 7 at x=1.25", "{ exp(sin(x)) + 3*x^2 - 7 | x = 1.25 }",
                    esx + 3 * xv * xv - 7, __LINE__);

    /* f'(x) = cos(x)*exp(sin(x)) + 6*x  (explicit star) */
    check_parse_val("f' = cos(x)*exp(sin(x)) + 6*x at x=1.25", "{ cos(x)*exp(sin(x)) + 6*x | x = 1.25 }",
                    cx * esx + 6 * xv, __LINE__);

    /* f'(x) same expression with implicit mul for 6x */
    check_parse_val("f' = cos(x)*exp(sin(x)) + 6x (implicit 6x) at x=1.25", "{ cos(x)*exp(sin(x)) + 6x | x = 1.25 }",
                    cx * esx + 6 * xv, __LINE__);

    /* f''(x) = cos^2(x)*exp(sin(x)) - sin(x)*exp(sin(x)) + 6  (expanded) */
    check_parse_val("f'' expanded: cos^2(x)*exp(sin(x)) - sin(x)*exp(sin(x)) + 6",
                    "{ cos^2(x)*exp(sin(x)) - sin(x)*exp(sin(x)) + 6 | x = 1.25 }", cx * cx * esx - sx * esx + 6,
                    __LINE__);

    /* f''(x) same value, factored with brackets: (cos^2(x) - sin(x))*exp(sin(x)) + 6 */
    check_parse_val("f'' factored: (cos^2(x) - sin(x))*exp(sin(x)) + 6",
                    "{ (cos^2(x) - sin(x))*exp(sin(x)) + 6 | x = 1.25 }", (cx * cx - sx) * esx + 6, __LINE__);

    /* Additional bracket-heavy forms */
    check_parse_val("f'' double-bracket: (cos^2(x) - sin(x)) * (exp(sin(x))) + 6",
                    "{ (cos^2(x) - sin(x)) * (exp(sin(x))) + 6 | x = 1.25 }", (cx * cx - sx) * esx + 6, __LINE__);
    check_parse_val("(sin(x) + cos(x))^2 at x=0 = 1", "{ (sin(x) + cos(x))^2 | x = 0 }", 1.0, __LINE__);
    check_parse_val("exp((x_0 + x_1)^2) at (0,0) = 1", "{ exp((x_0 + x_1)^2) | x_0 = 0, x_1 = 0 }", 1.0, __LINE__);
    check_parse_val("(x^2 + 1)^2 at x=2 = 25", "{ (x^2 + 1)^2 | x = 2 }", 25.0, __LINE__);

    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_deriv_check_parse_simplified_expr_1", NULL, check_parse_simplified_expr_database_row);
    check_parse_val("ordinary division of d is not a derivative", "{ d/d | ; d = 2 }", 1.0, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_deriv_check_parse_simplified_expr_2", NULL, check_parse_simplified_expr_database_row);
    {
        expr_bindings_t *bindings = NULL;
        expr_t *parsed = expr_from_string("{ Dxxxxx((x + 1)/(x^2 + 3*x + 5)) | x = ? }", &bindings);

        TEST_ASSERT_TRUE(parsed != NULL, "high-order derivative metadata input parses");
        TEST_ASSERT_TRUE(expr_bindings_has_symbolic_derivative(bindings), "bindings retain explicit derivative syntax");
        expr_free(parsed);
        expr_bindings_free(bindings);
    }
    {
        expr_bindings_t *bindings = NULL;
        expr_t *parsed = expr_from_string("{ (x + 1)/(x^2 + 3*x + 5) | x = ? }", &bindings);

        TEST_ASSERT_TRUE(parsed != NULL, "ordinary rational metadata input parses");
        TEST_ASSERT_TRUE(!expr_bindings_has_symbolic_derivative(bindings),
                         "ordinary expression has no derivative metadata");
        expr_free(parsed);
        expr_bindings_free(bindings);
    }
    check_parse_val("Dx(...) derivative evaluates numerically", "{ Dx(exp(x^2)) | x = 1.25 }", 2.0 * xv * exp(xv * xv),
                    __LINE__);

    /* ---- Programmatic differentiation ---- */
    /* Build f(x) = exp(sin(x)) + 3*x^2 - 7 explicitly so we hold the wrt pointer. */
    {
        expr_t *xvar = test_expr_new_named_var_d(xv, "x");
        expr_t *sinx = expr_sin(xvar);
        expr_t *esinx = expr_exp(sinx);
        expr_t *x2 = expr_pow_d(xvar, 2.0);
        expr_t *t = expr_mul_d(x2, 3.0);
        expr_t *t2 = expr_sub_d(t, 7.0);
        expr_t *f = expr_add(esinx, t2);

        check_expr_d("f(1.25) via expr_eval_d", f, esx + 3 * xv * xv - 7, __LINE__);

        expr_t *df = expr_create_deriv(f, xvar);
        check_expr_d("f'(1.25) via expr_create_deriv", df, cx * esx + 6 * xv, __LINE__);

        expr_t *d2f = expr_create_deriv(df, xvar);
        check_expr_d("f''(1.25) via expr_create_deriv", d2f, cx * cx * esx - sx * esx + 6, __LINE__);

        expr_free(d2f);
        expr_free(df);
        expr_free(f);
        expr_free(t2);
        expr_free(t);
        expr_free(x2);
        expr_free(esinx);
        expr_free(sinx);
        expr_free(xvar);
    }

    /* Long decimal coefficients can exceed the exact-rational work budget.
     * Their precision-bounded conversion must remain alive while the parsed
     * antiderivative is simplified and differentiated. */
    {
        const char *input =
            "{ 1/2*ln(x^2+3*x+5)"
            "-0.30151134457776362264681206697006242581155350414448669064169837691968042205536762242807"
            "*atan(0.60302268915552724529362413394012485162310700828897338128339675383936084411073524485615"
            "*x+0.90453403373329086794043620091018727743466051243346007192509513075904126616610286728422)"
            "+C₀ | x=1 }";
        expr_bindings_t *bindings = NULL;
        expr_t *parsed = expr_from_string(input, &bindings);
        expr_t *xvar = bindings ? expr_bindings_get(bindings, "x") : NULL;
        expr_t *deriv = (parsed && xvar) ? expr_create_deriv(parsed, xvar) : NULL;

        ASSERT_NOT_NULL(parsed);
        ASSERT_NOT_NULL(xvar);
        ASSERT_NOT_NULL(deriv);
        check_expr_d("long-decimal integral differentiates at x=1", deriv, 2.0 / 9.0, __LINE__);

        expr_free(deriv);
        expr_free(parsed);
        expr_bindings_free(bindings);
    }
}

/* ---- Error paths — all must return NULL ----
 * Note: expr_from_string writes diagnostics to stderr for these cases. */

static void test_from_string_errors(void)
{
    /* NULL input (silent — no stderr output) */
    check_parse_null("NULL input", NULL, __LINE__);
    /* Missing closing '}' */
    check_parse_null_stderr_contains("no closing brace", "{ x | x = 1", "}", __LINE__);
    /* Unexpected token in expression */
    check_parse_null_stderr_contains("unexpected token", "{ ? | x = 1 }", "expected expression", __LINE__);
    /* Duplicate variable name */
    check_parse_null("duplicate var name", "{ x | x = 1, x = 2 }", __LINE__);
    /* Same name used as both variable and named constant */
    check_parse_null("var-const name clash", "{ x | x = 1; x = 2 }", __LINE__);
    /* Without a binding assignment, the bar starts an unterminated modulus factor. */
    check_parse_null_stderr_contains("unmatched bar without binding assignment", "{ x | x 1 }", "expected '|'", __LINE__);
    /* Missing numeric value after '=' in binding */
    check_parse_null_stderr_contains("missing value in binding", "{ x | x = }", "incorrect syntax for x:", __LINE__);
    /* Malformed binding value should identify the binding that failed. */
    check_parse_null_stderr_contains("malformed variable binding identifies name", "{ x | x = 1+ }",
                                     "incorrect syntax for x: 1+", __LINE__);
    check_parse_null_stderr_contains("malformed constant binding identifies name", "{ x + c | x = 1; c = sin() }",
                                     "incorrect syntax for c: sin()", __LINE__);
    check_parse_null_stderr_contains("unclosed paren binding identifies name", "{ a^(3x) | x = 8*pi; a = 2^(3*pi }",
                                     "incorrect syntax for a: 2^(3*pi", __LINE__);
    /* Missing exponent after '^' */
    check_parse_null("missing exponent after '^'", "{ x^ | x = 2 }", __LINE__);
    /* Empty exponent after function-name '^' */
    check_parse_null("missing function exponent digits", "{ sin^() | x = 0 }", __LINE__);
    /* Malformed numeric exponent */
    check_parse_null("malformed decimal exponent", "{ x^2e+ | x = 2 }", __LINE__);
    /* Binary function with too few arguments */
    check_parse_null("binary function missing arg", "{ atan2(x) | x = 1 }", __LINE__);
    /* Unary function with too many arguments */
    check_parse_null("unary function extra arg", "{ sin(x, y) | x = 1, y = 2 }", __LINE__);
    /* Missing closing ')' in grouped expression */
    check_parse_null("missing closing paren", "{ (x + 1 | x = 2 }", __LINE__);
    /* Missing closing ']' in bracketed name */
    check_parse_null("missing closing bracket", "{ [radius | [radius] = 5 }", __LINE__);
    /* Trailing expression input */
    check_parse_val("whitespace-separated symbolic factors", "{ x y z | x = 1, y = 2, z = 3 }", 6.0, __LINE__);
    /* Extra comma in binary function */
    check_parse_null("binary function extra comma", "{ atan2(x, y, z) | x = 1, y = 2, z = 3 }", __LINE__);
}

static void test_from_expression_string_api(void)
{
    expr_t *x = test_expr_new_named_var_d(3.0, "x");
    expr_t *y = test_expr_new_named_var_d(4.0, "y");
    expr_t *c = test_expr_new_named_const_d(2.0, "c");

    const char *names[] = {"x", "y", "c"};
    expr_t *symbols[] = {x, y, c};

    /* Bound indices are local declarations even when only free symbols are supplied. */
    {
        const char *scoped_sources[] = {
            "sum(k, 1, x, k)", "Σ_(k=1)^x k", "@Z_(k=1)^x k",
            "product(k, 1, x, k)", "Π_(k=1)^x k", "@P_(k=1)^x k",
            "sum(x, 1, x, x) + x", "Σ_(x=1)^x x + x",
            "sum(k, 1, x, sum(k, 1, k, k))",
            "sum(k, 1, x, sum(j, 1, k, j))",
            "sum(k, 1, x, product(k, 1, k, k))",
        };
        const double want[] = {6, 6, 6, 6, 6, 6, 9, 9, 10, 10, 9};

        for (size_t i = 0u; i < sizeof(scoped_sources)/sizeof(scoped_sources[0]); ++i) {
            expr_t *scoped = expr_from_expression_string(scoped_sources[i], names, symbols, 3);

            ASSERT_NOT_NULL(scoped);
            printf("Scoped parse: %s = %.17g (want %.17g)\n", scoped_sources[i], expr_eval_d(scoped), want[i]);
            ASSERT_TRUE(fabs(expr_eval_d(scoped) - want[i]) < 1e-12);
            expr_free(scoped);
        }
    }

    expr_t *ok = expr_from_expression_string("c*(x + y)", names, symbols, 3);
    if (!ok) {
        printf(C_BOLD C_RED "FAIL" C_RESET " bare expression parse returned NULL %s:%d:1\n\n", __FILE__, __LINE__);
        TEST_FAIL();
    } else {
        double got = expr_eval_d(ok);
        double want = 14.0;
        double err = fabs(got - want);
        if (err < 2e-14) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " bare expression parse API\n\n");
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " bare expression parse API %s:%d:1\n", __FILE__, __LINE__);
            printf(C_BOLD "  got     " C_RESET "%.17g\n", got);
            printf(C_BOLD "  want  " C_RESET "%.17g\n\n", want);
            TEST_FAIL();
        }
        expr_free(ok);
    }

    {
        expr_bindings_t *bare_bindings = NULL;
        expr_t *bare = expr_from_string("x + y", &bare_bindings);
        string_t *bare_text = string_new_with("x + y");
        expr_bindings_t *text_bindings = NULL;
        expr_t *from_text = expr_from_text(bare_text, &text_bindings);

        TEST_ASSERT_NOT_NULL(bare);
        TEST_ASSERT_NOT_NULL(bare_bindings);
        TEST_ASSERT_TRUE(expr_bindings_count(bare_bindings) == 2u, "bare shorthand returns both inferred bindings");
        TEST_ASSERT_NOT_NULL(expr_bindings_get(bare_bindings, "x"));
        TEST_ASSERT_NOT_NULL(expr_bindings_get(bare_bindings, "y"));
        TEST_ASSERT_NOT_NULL(from_text);
        TEST_ASSERT_TRUE(expr_bindings_count(text_bindings) == 2u, "expr_from_text infers bare shorthand bindings");

        expr_free(from_text);
        expr_bindings_free(text_bindings);
        string_free(bare_text);
        expr_free(bare);
        expr_bindings_free(bare_bindings);
    }

    if (expr_from_expression_string("x + y", names, NULL, 2) != NULL) {
        printf(C_BOLD C_RED "FAIL" C_RESET " incomplete symbol table should fail %s:%d:1\n\n", __FILE__, __LINE__);
        TEST_FAIL();
    } else {
        printf(C_BOLD C_GREEN "PASS" C_RESET " incomplete symbol table rejected\n\n");
    }

    {
        const char *dup_names[] = {"x", "x"};
        expr_t *dup_symbols[] = {x, y};
        if (expr_from_expression_string("x + 1", dup_names, dup_symbols, 2) != NULL) {
            printf(C_BOLD C_RED "FAIL" C_RESET " duplicate external symbols should fail %s:%d:1\n\n", __FILE__,
                   __LINE__);
            TEST_FAIL();
        } else {
            printf(C_BOLD C_GREEN "PASS" C_RESET " duplicate external symbols rejected\n\n");
        }
    }

    if (expr_from_expression_string("x + z", names, symbols, 3) != NULL) {
        printf(C_BOLD C_RED "FAIL" C_RESET " unknown external symbol should fail %s:%d:1\n\n", __FILE__, __LINE__);
        TEST_FAIL();
    } else {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unknown external symbol rejected\n\n");
    }

    expr_free(c);
    expr_free(y);
    expr_free(x);
}

static void test_from_string_bindings_api(void)
{
    expr_bindings_t *bindings = NULL;
    expr_t *expr = expr_from_string("{ x^2 + c_1 }", &bindings);
    expr_t *x_binding;
    expr_t *c_binding;
    expr_t *deriv;

    if (!expr) {
        printf(C_BOLD C_RED "FAIL" C_RESET " parse with bindings returned NULL %s:%d:1\n\n", __FILE__, __LINE__);
        TEST_FAIL();
        return;
    }

    x_binding = expr_bindings_get(bindings, "x");
    c_binding = expr_bindings_get(bindings, "c₁");

    if (!x_binding) {
        printf(C_BOLD C_RED "FAIL" C_RESET " inferred x binding missing %s:%d:1\n\n", __FILE__, __LINE__);
        TEST_FAIL();
    } else {
        printf(C_BOLD C_GREEN "PASS" C_RESET " inferred x binding returned for differentiation\n\n");
    }

    if (!c_binding) {
        printf(C_BOLD C_RED "FAIL" C_RESET " inferred c₁ binding missing %s:%d:1\n\n", __FILE__, __LINE__);
        TEST_FAIL();
    } else {
        printf(C_BOLD C_GREEN "PASS" C_RESET " inferred c₁ constant binding returned\n\n");
    }

    {
        number_t xval = num_create_from_double(3.0);
        number_t cval = num_create_from_double(5.0);

        if (!x_binding || !c_binding) {
            num_destroy(&cval);
            num_destroy(&xval);
            printf(C_BOLD C_RED "FAIL" C_RESET " binding lookup failed before assignment %s:%d:1\n\n", __FILE__,
                   __LINE__);
            TEST_FAIL();
            expr_bindings_free(bindings);
            expr_free(expr);
            return;
        }

        expr_set_val(x_binding, xval);
        expr_set_val(c_binding, cval);

        num_destroy(&cval);
        num_destroy(&xval);
    }

    check_expr_d("parsed expr after binding update", expr, 14.0, __LINE__);

    deriv = expr_create_deriv(expr, x_binding);
    if (!deriv) {
        printf(C_BOLD C_RED "FAIL" C_RESET " derivative from inferred binding returned NULL %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
    } else {
        check_expr_d("derivative from inferred x binding", deriv, 6.0, __LINE__);
        expr_free(deriv);
    }

    expr_bindings_free(bindings);
    expr_free(expr);
}

static void test_from_string_greek_binding_lookup(void)
{
    expr_bindings_t *bindings = NULL;
    expr_t *expr = expr_from_string("cos(theta) + i*sin(theta)", &bindings);
    expr_t *unicode_binding;
    string_t *plain_name;

    TEST_ASSERT_NOT_NULL(expr);
    TEST_ASSERT_NOT_NULL(bindings);

    unicode_binding = expr_bindings_get(bindings, "θ");
    TEST_ASSERT_NOT_NULL(unicode_binding);
    TEST_ASSERT_TRUE(expr_bindings_get(bindings, "theta") == unicode_binding,
                     "plain Greek alias resolves to the canonical binding");
    TEST_ASSERT_TRUE(expr_bindings_get(bindings, "@theta") == unicode_binding,
                     "at-prefixed Greek alias resolves to the canonical binding");

    plain_name = string_new_with("theta");
    TEST_ASSERT_NOT_NULL(plain_name);
    TEST_ASSERT_TRUE(expr_bindings_get_text(bindings, plain_name) == unicode_binding,
                     "string Greek alias resolves to the canonical binding");

    string_free(plain_name);
    expr_bindings_free(bindings);
    expr_free(expr);
}

static void test_greek_symbol_reverse_perfect_hash(void)
{
    static const struct {
        const char *symbol;
        const char *alias;
    } cases[] = {
        {"α", "@alpha"},     {"Α", "@ALPHA"},     {"β", "@beta"},       {"Β", "@BETA"},
        {"γ", "@gamma"},     {"Γ", "@GAMMA"},     {"δ", "@delta"},      {"Δ", "@DELTA"},
        {"ε", "@epsilon"},   {"Ε", "@EPSILON"},   {"ζ", "@zeta"},       {"Ζ", "@ZETA"},
        {"η", "@eta"},       {"Η", "@ETA"},       {"θ", "@theta"},      {"Θ", "@THETA"},
        {"ι", "@iota"},      {"Ι", "@IOTA"},      {"κ", "@kappa"},      {"Κ", "@KAPPA"},
        {"λ", "@lambda"},    {"Λ", "@LAMBDA"},    {"μ", "@mu"},         {"Μ", "@MU"},
        {"ν", "@nu"},        {"Ν", "@NU"},        {"ξ", "@xi"},         {"Ξ", "@XI"},
        {"ο", "@omicron"},   {"Ο", "@OMICRON"},   {"π", "@pi"},         {"Π", "@PI"},
        {"ρ", "@rho"},       {"Ρ", "@RHO"},       {"ς", "@sigma"},      {"σ", "@sigma"},
        {"Σ", "@SIGMA"},
        {"τ", "@tau"},       {"Τ", "@TAU"},       {"υ", "@upsilon"},    {"Υ", "@UPSILON"},
        {"φ", "@phi"},       {"Φ", "@PHI"},       {"χ", "@chi"},        {"Χ", "@CHI"},
        {"ψ", "@psi"},       {"Ψ", "@PSI"},       {"ω", "@omega"},      {"Ω", "@OMEGA"},
    };

    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        string_t *symbol = string_new_with(cases[i].symbol);
        string_cursor_t *cursor = symbol ? string_cursor_new(symbol) : NULL;

        TEST_ASSERT_NOT_NULL(symbol);
        TEST_ASSERT_NOT_NULL(cursor);
        TEST_ASSERT_STR_EQ(expr_greek_symbol_alias(string_cursor_peek(cursor)), cases[i].alias);
        string_cursor_free(cursor);
        string_free(symbol);
    }

    TEST_ASSERT_NULL(expr_greek_symbol_alias(rune_from_value((uint32_t)'x')));
}

static void test_from_string_bindings_with_implicit_builtin_constant(void)
{
    expr_bindings_t *bindings = NULL;
    expr_t *expr = expr_from_string("{ exp(pi*sqrt(x)) | x = 163 }", &bindings);
    char *got = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    const char *want = "{ exp(π·√x) | x = 163 }";

    if (expr && got && str_eq(got, want) && expr_bindings_count(bindings) == 1u &&
        expr_bindings_get(bindings, "x") != NULL && expr_bindings_get(bindings, "@pi") == NULL)
        to_string_pass("bindings keep implicit pi constant inference", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "bindings keep implicit pi constant inference", got ? got : "(null)",
                       want);

    free(got);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ exp(pi*sqrt(x)) | x = 163/1 }", &bindings);
    got = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (expr && got && str_eq(got, want))
        to_string_pass("bindings suppress denominator-one fractions", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "bindings suppress denominator-one fractions", got ? got : "(null)",
                       want);

    free(got);
    expr_bindings_free(bindings);
    expr_free(expr);
}

static void check_binding_square_domain_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_binding_expr_t *base = expr_binding_expr_new_number_text(string_c_str(row->input));
    expr_binding_expr_t *power = expr_binding_expr_new_powi(base, 2L);
    expr_binding_expr_t *root = expr_binding_expr_new_unary_op(&ops_sqrt, power);
    expr_binding_expr_t *result = root ? binding_expr_try_simplify_sqrt_numeric_square(root) : NULL;
    bool unchanged = string_view_equals_literal(string_view_all(row->expected), "unchanged");
    char *text = result && !unchanged ? expr_binding_expr_to_string(result) : NULL;
    bool ok = result && (unchanged ? result == root : text && !strcmp(text, string_c_str(row->expected)));
    free(text);
    expr_binding_expr_free(result);
    TEST_ASSERT_TRUE(ok, "Square-root binding folding preserves complex branches and real magnitudes");
}

static void test_binding_square_domain_ownership(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.binding_square_domain", NULL,
                            check_binding_square_domain_row);
}

static void test_from_string_bindings_with_constant_expression_value(void)
{
    expr_bindings_t *bindings = NULL;
    expr_t *expr;
    expr_t *x;
    expr_t *deriv;
    number_t expr_value;
    char *deriv_text;
    size_t old_precision_bits;
    size_t low_bits;
    size_t high_bits;
    number_t x_value;
    number_t two;

    check_parse_val("binding value may be builtin constant expression", "{ e^(sin(x)) | x = pi/2 }", M_E, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_bindings_with_constant_expression_value_check_parse_expr_1", NULL, check_parse_expr_database_row);
    check_parse_val("binding value accepts Unicode integer powers", "{ x | x = 2³ }", 8.0, __LINE__);
    check_parse_val("constant binding accepts Unicode integer powers", "{ c | ; c = 2³ }", 8.0, __LINE__);
    check_parse_val("binding value accepts multi-digit superscripts", "{ x | x = 2¹² }", 4096.0, __LINE__);
    check_parse_val("binding power chains retain left association", "{ x | x = 2²^3 }", 64.0, __LINE__);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_bindings_with_constant_expression_value_check_parse_expr_2", NULL, check_parse_expr_database_row);
    {
        expr_t *oversized = expr_from_string("{ x | x = 2²¹⁴⁷⁴⁸³⁶⁴⁸ }", NULL);
        bool rejected = oversized == NULL;
        expr_free(oversized);
        ASSERT_TRUE(rejected);
    }
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_bindings_with_constant_expression_value_check_parse_expr_3", NULL, check_parse_expr_database_row);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_bindings_with_constant_expression_value_check_parse_simplified_expr_4", NULL, check_parse_simplified_expr_database_row);
    bindings = NULL;
    expr = expr_from_string(
        "{ 720*(x^7 + 7*x^6 - 42*x^5 - 385*x^4 - 805*x^3 - 294*x^2 + 511*x + 289)/(x^2 + 3*x + 5)^7 | x = ? }",
        &bindings);
    x = bindings ? expr_bindings_get(bindings, "x") : NULL;
    deriv = (expr && x) ? expr_create_deriv(expr, x) : NULL;
    deriv_text = deriv ? expr_to_string(deriv, style_EXPRESSION) : NULL;
    if (deriv_text && strcmp(deriv_text, "{ (-5040x⁸ - 40320x⁷ + 282240x⁶ + 3104640x⁵ + "
                                         "8114400x⁴ + 3951360x³ - 10301760x² - 11652480x - 2530080)"
                                         "/(x² + 3x + 5)⁸ | x = ? }") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " rational quadratic-power derivative uses polynomial fast path\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", deriv_text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " rational quadratic-power derivative uses polynomial fast path %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", deriv_text ? deriv_text : "(null)");
        TEST_FAIL();
    }
    free(deriv_text);
    expr_free(deriv);
    expr_bindings_free(bindings);
    expr_free(expr);
    bindings = NULL;
    expr = NULL;
    x = NULL;
    deriv = NULL;

    bindings = NULL;
    expr = expr_from_string("{ 5040*(56*x^6 - 2312*x - x^8 - 8*x^7 + 616*x^5 + 1610*x^4 + 784*x^3 - 2044*x^2 - "
                            "502)/(x^2 + 3*x + 5)^8 | x = ? }",
                            &bindings);
    x = bindings ? expr_bindings_get(bindings, "x") : NULL;
    deriv = (expr && x) ? expr_create_deriv(expr, x) : NULL;
    deriv_text = deriv ? expr_to_string(deriv, style_EXPRESSION) : NULL;
    if (deriv_text &&
        strcmp(deriv_text, "{ (40320x⁹ + 362880x⁸ - 2903040x⁷ - 37255680x⁶ - 116847360x⁵ - "
                           "71124480x⁴ + 247242240x³ + 419489280x² + 182165760x + 2459520)"
                           "/(x² + 3x + 5)⁹ | x = ? }") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " rational derivative polynomial storage follows degree\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", deriv_text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " rational derivative polynomial storage follows degree %s:%d:1\n", __FILE__,
               __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", deriv_text ? deriv_text : "(null)");
        TEST_FAIL();
    }
    free(deriv_text);
    expr_free(deriv);
    expr_bindings_free(bindings);
    expr_free(expr);
    bindings = NULL;
    expr = NULL;
    x = NULL;
    deriv = NULL;

    old_precision_bits = num_get_default_prec_bits();
    ASSERT_EQ_INT(num_set_default_prec_bits(80u), 0);
    expr = expr_from_string("{ x - phi | x = 1/2(1+sqrt(5)) }", &bindings);
    x = bindings ? expr_bindings_get(bindings, "x") : NULL;
    ASSERT_NOT_NULL(expr);
    ASSERT_NOT_NULL(x);
    x_value = expr_eval(x);
    low_bits = num_get_effective_prec_bits(x_value);
    num_destroy(&x_value);
    ASSERT_EQ_INT(num_set_default_prec_bits(256u), 0);
    x_value = expr_eval(x);
    high_bits = num_get_effective_prec_bits(x_value);
    ASSERT_TRUE(high_bits > low_bits);
    ASSERT_TRUE(high_bits >= 256u);
    num_destroy(&x_value);
    ASSERT_EQ_INT(num_set_default_prec_bits(old_precision_bits), 0);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ x | x = 1/2(1+sqrt(5)) }", &bindings);
    x = bindings ? expr_bindings_get(bindings, "x") : NULL;
    ASSERT_NOT_NULL(expr);
    ASSERT_NOT_NULL(x);
    two = num_create_from_long(2L);
    expr_set_val(x, two);
    num_destroy(&two);
    old_precision_bits = num_get_default_prec_bits();
    ASSERT_EQ_INT(num_set_default_prec_bits(old_precision_bits + 64u), 0);
    x_value = expr_eval(x);
    two = num_create_from_long(2L);
    ASSERT_TRUE(num_eq(x_value, two));
    num_destroy(&two);
    num_destroy(&x_value);
    ASSERT_EQ_INT(num_set_default_prec_bits(old_precision_bits), 0);
    expr_bindings_free(bindings);
    expr_free(expr);
    bindings = NULL;

    expr = expr_from_string("{ e^(sin(x)) | x = pi/2 }", &bindings);
    x = bindings ? expr_bindings_get(bindings, "x") : NULL;
    deriv = (expr && x) ? expr_create_deriv(expr, x) : NULL;
    deriv_text = deriv ? expr_to_string(deriv, style_EXPRESSION) : NULL;

    if (deriv_text && strcmp(deriv_text, "{ cos(x)·exp(sin(x)) | x = π/2 }") == 0) {
        to_string_pass("e^sin(x) derivative uses exp simplification", deriv_text, "{ cos(x)·exp(sin(x)) | x = π/2 }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "e^sin(x) derivative uses exp simplification",
                       deriv_text ? deriv_text : "(null)", "{ cos(x)·exp(sin(x)) | x = π/2 }");
    }

    if (deriv) {
        expr_value = expr_eval(deriv);
        if (num_eq(expr_value, NUM_ZERO)) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " derivative at symbolic pi/2 evaluates exactly to zero\n\n");
        } else {
            string_t *got = num_to_string(expr_value);

            printf(C_BOLD C_RED "FAIL" C_RESET " derivative at symbolic pi/2 evaluates exactly to zero %s:%d:1\n",
                   __FILE__, __LINE__);
            printf(C_BOLD "  got    " C_RESET "%s\n", got ? string_c_str(got) : "(null)");
            printf(C_BOLD "  want " C_RESET "0\n\n");
            string_free(got);
            TEST_FAIL();
        }
        num_destroy(&expr_value);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " derivative at symbolic pi/2 evaluates exactly to zero %s:%d:1\n", __FILE__,
               __LINE__);
        printf(C_BOLD "  error  " C_RESET "parser or derivative returned NULL\n\n");
        TEST_FAIL();
    }

    free(deriv_text);
    if (deriv)
        expr_free(deriv);
    expr_bindings_free(bindings);
    if (expr)
        expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ x/pi }", &bindings);
    x = bindings ? expr_bindings_get(bindings, "x") : NULL;
    deriv = (expr && x) ? expr_create_deriv(expr, x) : NULL;
    deriv_text = deriv ? expr_to_string(deriv, style_EXPRESSION) : NULL;

    if (deriv_text && strcmp(deriv_text, "1/π") == 0) {
        to_string_pass("x/pi derivative simplifies symbolic quotient", deriv_text, "1/π");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "x/pi derivative simplifies symbolic quotient",
                       deriv_text ? deriv_text : "(null)", "1/π");
    }

    free(deriv_text);
    if (deriv)
        expr_free(deriv);
    expr_bindings_free(bindings);
    if (expr)
        expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ pi*exp(pi*sqrt(x))/(2*sqrt(x)) | x = 163 }", &bindings);
    x = bindings ? expr_bindings_get(bindings, "x") : NULL;
    deriv = (expr && x) ? expr_create_deriv(expr, x) : NULL;
    deriv_text = deriv ? expr_to_string(deriv, style_EXPRESSION) : NULL;

    if (deriv_text && strcmp(deriv_text, "{ ¼π·exp(π·√x)·(π·√x - 1)/x^³⁄₂ | x = 163 }") == 0) {
        to_string_pass("symbolic pi derivative keeps exact coefficient", deriv_text,
                       "{ ¼π·exp(π·√x)·(π·√x - 1)/x^³⁄₂ | x = 163 }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "symbolic pi derivative keeps exact coefficient",
                       deriv_text ? deriv_text : "(null)", "{ ¼π·exp(π·√x)·(π·√x - 1)/x^³⁄₂ | x = 163 }");
    }

    free(deriv_text);
    if (deriv)
        expr_free(deriv);
    expr_bindings_free(bindings);
    if (expr)
        expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ ¼π*exp(π*sqrt(x))*(π*sqrt(x)-1)/x^(3/2) | x = 30π/180 }", &bindings);
    x = bindings ? expr_bindings_get(bindings, "x") : NULL;
    deriv = (expr && x) ? expr_create_deriv(expr, x) : NULL;
    deriv_text = deriv ? expr_to_string(deriv, style_EXPRESSION) : NULL;

    if (deriv_text && strcmp(deriv_text, "{ ⅛π·exp(π·√x)·(3 - 3π·√x + π²·x)/x^⁵⁄₂ | x = ⅙π }") == 0) {
        to_string_pass("symbolic coefficient folding happens in derivative DAG", deriv_text,
                       "{ ⅛π·exp(π·√x)·(3 - 3π·√x + π²·x)/x^⁵⁄₂ | x = ⅙π }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "symbolic coefficient folding happens in derivative DAG",
                       deriv_text ? deriv_text : "(null)", "{ ⅛π·exp(π·√x)·(3 - 3π·√x + π²·x)/x^⁵⁄₂ | x = ⅙π }");
    }

    free(deriv_text);
    if (deriv)
        expr_free(deriv);
    expr_bindings_free(bindings);
    if (expr)
        expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ π·exp(π·√x)·(π·√x - 1)/(4x^³⁄₂) | x = 163 }", &bindings);
    x = bindings ? expr_bindings_get(bindings, "x") : NULL;
    deriv = (expr && x) ? expr_create_deriv(expr, x) : NULL;
    deriv_text = deriv ? expr_to_string(deriv, style_EXPRESSION) : NULL;

    if (deriv_text && strcmp(deriv_text, "{ ⅛π·exp(π·√x)·(3 - 3π·√x + π²·x)/x^⁵⁄₂ | x = 163 }") == 0) {
        to_string_pass("nested symbolic pi derivative factors common terms", deriv_text,
                       "{ ⅛π·exp(π·√x)·(3 - 3π·√x + π²·x)/x^⁵⁄₂ | x = 163 }");
    } else {
        to_string_fail(__FILE__, __LINE__, 1, "nested symbolic pi derivative factors common terms",
                       deriv_text ? deriv_text : "(null)", "{ ⅛π·exp(π·√x)·(3 - 3π·√x + π²·x)/x^⁵⁄₂ | x = 163 }");
    }

    free(deriv_text);
    if (deriv)
        expr_free(deriv);
    expr_bindings_free(bindings);
    if (expr)
        expr_free(expr);
}

static void test_from_string_bindings_skip_function_name_letters(void)
{
    expr_bindings_t *bindings = NULL;
    expr_t *expr = expr_from_string("{ exp(@pi*i) }", &bindings);
    expr_t *x_binding;
    expr_t *i_binding;
    qcomplex_t value;
    qfloat_t err;

    if (!expr) {
        printf(C_BOLD C_RED "FAIL" C_RESET " function-name binding parse returned NULL %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
        return;
    }

    x_binding = expr_bindings_get(bindings, "x");
    i_binding = expr_bindings_get(bindings, "i");

    if (!x_binding) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " function names do not create bogus x binding\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " function names do not create bogus x binding %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
    }

    if (!i_binding) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " implicit i is not returned as an editable binding\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " implicit i is not returned as an editable binding %s:%d:1\n\n", __FILE__,
               __LINE__);
        TEST_FAIL();
    }

    value = test_expr_eval_qc(expr);
    err = qc_abs(qc_sub(value, qc_make(qf_from_double(-1.0), QF_ZERO)));
    if (qf_lt(err, qf_from_double(1e-30))) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " exp(@pi*i) close to -1\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " exp(@pi*i) close to -1 %s:%d:1\n\n", __FILE__, __LINE__);
        TEST_FAIL();
    }

    expr_bindings_free(bindings);
    expr_free(expr);
}

static void test_binding_edit_is_owned_by_expression_library(void)
{
    expr_bindings_t *bindings = NULL;
    expr_bindings_t *edited_bindings = NULL;
    expr_t *expr = expr_from_string("{ a*x + C_0 + C_1 | x = NAN; a = 2, C_0 = NAN, C_1 = NAN }", &bindings);
    expr_t *edited = expr_edit_binding(expr, bindings, "C_0", "", &edited_bindings);

    TEST_ASSERT_TRUE(edited != NULL, "binding edit returns a canonical expression");
    TEST_ASSERT_TRUE(expr_bindings_get(edited_bindings, "x") != NULL, "binding edit retains x");
    TEST_ASSERT_TRUE(expr_bindings_get(edited_bindings, "a") != NULL, "binding edit retains ordinary constants");
    TEST_ASSERT_TRUE(expr_bindings_get(edited_bindings, "C_0") == NULL,
                     "binding edit removes only the selected constant");
    TEST_ASSERT_TRUE(expr_bindings_get(edited_bindings, "C_1") != NULL,
                     "binding edit retains other integration constants");

    expr_bindings_free(edited_bindings);
    expr_free(edited);
    expr_bindings_free(bindings);
    expr_free(expr);
}

static void test_binding_edit_preserves_symbolic_value(void)
{
    expr_bindings_t *bindings = NULL;
    expr_bindings_t *edited_bindings = NULL;
    expr_bindings_t *fraction_bindings = NULL;
    expr_bindings_t *tenth_bindings = NULL;
    expr_t *expr = expr_from_string("{ x^2 | x = NAN }", &bindings);
    expr_t *edited = expr_edit_binding(expr, bindings, "x", "pi", &edited_bindings);
    expr_t *fraction = expr_edit_binding(expr, bindings, "x", "½", &fraction_bindings);
    expr_t *tenth = expr_edit_binding(expr, bindings, "x", "⅒", &tenth_bindings);
    char *expr_text = edited ? expr_to_string(edited, style_EXPRESSION) : NULL;
    char *func_text = edited ? expr_to_string(edited, style_FUNCTION) : NULL;
    char *fraction_func_text = fraction ? expr_to_string(fraction, style_FUNCTION) : NULL;
    char *tenth_func_text = tenth ? expr_to_string(tenth, style_FUNCTION) : NULL;
    bool expression_preserved = expr_text && strstr(expr_text, "x = π");
    bool function_preserved = func_text && strstr(func_text, "x = @pi.\noutput(expr(x)).");
    bool fraction_preserved = fraction_func_text && strstr(fraction_func_text, "x = 1/2.\noutput(expr(x)).");
    bool tenth_preserved = tenth_func_text && strstr(tenth_func_text, "x = 1/10.\noutput(expr(x)).");

    free(tenth_func_text);
    free(fraction_func_text);
    free(func_text);
    free(expr_text);
    expr_bindings_free(fraction_bindings);
    expr_free(fraction);
    expr_bindings_free(tenth_bindings);
    expr_free(tenth);
    expr_bindings_free(edited_bindings);
    expr_free(edited);
    expr_bindings_free(bindings);
    expr_free(expr);

    TEST_ASSERT_TRUE(expression_preserved, "binding edit preserves pi in expression output");
    TEST_ASSERT_TRUE(function_preserved, "binding edit preserves pi in function output");
    TEST_ASSERT_TRUE(fraction_preserved, "function output uses a typeable ASCII fraction binding");
    TEST_ASSERT_TRUE(tenth_preserved, "function output safely expands a vulgar fraction to ASCII");
}

static void test_binding_edit_preserves_array_value(void)
{
    expr_bindings_t *bindings = NULL;
    expr_bindings_t *edited_bindings = NULL;
    expr_t *expr = expr_from_string("{ x^2 + c | x = NAN; c = 4 }", &bindings);
    expr_t *edited = expr_edit_binding(expr, bindings, "x", "[1, 2, 3]", &edited_bindings);
    char *expression = edited ? expr_to_string(edited, style_EXPRESSION) : NULL;
    char *function = edited ? expr_to_string(edited, style_FUNCTION) : NULL;

    TEST_ASSERT_STR_EQ(expression, "{ x² + c | x = [1, 2, 3]; c = 4 }");
    TEST_ASSERT_STR_EQ(function,
                       "expression expr(array x, const c) {\n"
                       "    return x^2 + c.\n"
                       "}\n\n"
                       "x = [1, 2, 3].\n"
                       "const c = 4.\n"
                       "output(expr(x, c)).");

    free(function);
    free(expression);
    expr_bindings_free(edited_bindings);
    expr_free(edited);
    expr_bindings_free(bindings);
    expr_free(expr);
}

static void test_from_string_unevaluated_integral(void)
{
    check_parse_val("indefinite integral retains supplied coordinate and constant",
                    "{ @S sin(x) dx | x=pi; C=0 }", 1.0, __LINE__);
    check_parse_val("indefinite integral retains multiple supplied constants",
                    "{ @S (a.x + sin(x)) dx | x=0; a=2,C=7 }", 6.0, __LINE__);
    check_parse_val("definite integral keeps dummy independent of outer binding",
                    "{ @S_0^2 x dx | x=99 }", 2.0, __LINE__);
    expr_bindings_t *bindings = NULL;
    expr_t *expr = expr_from_string("{ ∫^x exp(cosh(t)) dt }", &bindings);
    expr_t *x = bindings ? expr_bindings_get(bindings, "x") : NULL;
    expr_t *t = bindings ? expr_bindings_get(bindings, "t") : NULL;
    expr_t *deriv = (expr && x) ? expr_create_deriv(expr, x) : NULL;
    char *text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    char *func_text = expr ? expr_to_string(expr, style_FUNCTION) : NULL;
    char *deriv_text = deriv ? expr_to_string(deriv, style_EXPRESSION) : NULL;

    if (text && strcmp(text, "{ ∫^x exp(cosh(t))·dt | x = ? }") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral pretty form parses\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral pretty form parses %s:%d:1\n", __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }

    if (expr && expr_is_differentiable(expr)) {
        printf(C_BOLD C_GREEN "PASS" C_RESET
                              " unevaluated integral stays differentiable for symbolic derivative controls\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET
                            " unevaluated integral stays differentiable for symbolic derivative controls %s:%d:1\n\n",
               __FILE__, __LINE__);
        TEST_FAIL();
    }

    if (expr_contains_integral_operation(expr)) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral is reported as an evaluation operation\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral is reported as an evaluation operation %s:%d:1\n\n",
               __FILE__, __LINE__);
        TEST_FAIL();
    }

    if (!t) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral dummy does not leak into bindings\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral dummy does not leak into bindings %s:%d:1\n\n",
               __FILE__, __LINE__);
        TEST_FAIL();
    }

    if (deriv_text && strcmp(deriv_text, "{ exp(cosh(x)) | x = ? }") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral derivative restores upper variable\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", deriv_text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral derivative restores upper variable %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", deriv_text ? deriv_text : "(null)");
        TEST_FAIL();
    }

    if (func_text && strstr(func_text, "integral(exp(cosh(t)), t, x)") != NULL) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral function form uses integral() notation\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", func_text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral function form uses integral() notation %s:%d:1\n", __FILE__,
               __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", func_text ? func_text : "(null)");
        TEST_FAIL();
    }

    free(func_text);
    free(deriv_text);
    free(text);
    expr_free(deriv);
    expr_bindings_free(bindings);
    expr_free(expr);

    expr = expr_from_string("{ integral(exp(cosh(t)), t, x) }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "{ ∫^x exp(cosh(t))·dt | x = ? }") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral ASCII function form parses\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral ASCII function form parses %s:%d:1\n", __FILE__,
               __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);
    bindings = NULL;
    expr = NULL;

    expr = expr_from_string("{ @S^x exp(cosh(t)) dt }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "{ ∫^x exp(cosh(t))·dt | x = ? }") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral @S form parses\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral @S form parses %s:%d:1\n", __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);
    bindings = NULL;
    expr = NULL;

    expr = expr_from_string("{ @S^3 sin(t) dt }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    func_text = expr ? expr_to_string(expr, style_FUNCTION) : NULL;
    if (text && strcmp(text, "-cos(3)") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " @S literal upper bound returns a completed antiderivative\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " @S literal upper bound returns a completed antiderivative %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    if (func_text && strstr(func_text, "return -cos(3).") != NULL) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " @S literal upper bound function is completed by MARS\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", func_text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " @S literal upper bound function is completed by MARS %s:%d:1\n", __FILE__,
               __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", func_text ? func_text : "(null)");
        TEST_FAIL();
    }
    free(func_text);
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);
    bindings = NULL;
    expr = NULL;

    expr = expr_from_string("{ @S^3_1 1/t dt }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    func_text = expr ? expr_to_string(expr, style_FUNCTION) : NULL;
    if (text && strcmp(text, "ln(3)") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " @S with explicit bounds returns a completed value expression\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " @S with explicit bounds returns a completed value expression %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    if (func_text && strstr(func_text, "return ln(3).") != NULL) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " @S bounded function is completed by MARS\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", func_text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " @S bounded function is completed by MARS %s:%d:1\n", __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", func_text ? func_text : "(null)");
        TEST_FAIL();
    }
    free(func_text);
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);
    bindings = NULL;
    expr = NULL;

    expr = expr_from_string("{ ∫_1^3 1/t·dt }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "∫^3_1 1/t·dt") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral standard lower-then-upper form parses\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral standard lower-then-upper form parses %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);
    bindings = NULL;
    expr = NULL;

    expr = expr_from_string("{ @S_1^3 1/t.dt }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "ln(3)") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " lower-then-upper @S form completes with full-stop differential\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " lower-then-upper @S form completes with full-stop differential %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);
    bindings = NULL;
    expr = NULL;

    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_from_string_unevaluated_integral_check_parse_simplified_expr_1", NULL, check_parse_simplified_expr_database_row);

    check_parse_val("unevaluated integral explicit bounds evaluate numerically", "{ @S^3_1 1/t dt }", log(3.0),
                    __LINE__);

    check_parse_val("Li integral removable primitive limit at one", "integral(Li(t),t,1,2)",
                    -0.18411035424411999890, __LINE__);
    check_parse_val("Li integral continuous primitive limit at zero", "integral(Li(t),t,0,1)", -log(2.0), __LINE__);
    check_parse_val("Li integral reversed endpoints", "integral(Li(t),t,1,0)", log(2.0), __LINE__);
    check_parse_val("Li integral scaled argument", "integral(Li(2t),t,1/2,1)",
                    -0.09205517712205999945, __LINE__);
    check_parse_val("Li integral shifted argument", "integral(Li(t+1),t,0,1)",
                    -0.18411035424411999890, __LINE__);
    check_parse_val("Li integral negative slope", "integral(Li(2-t),t,0,1)",
                    -0.18411035424411999890, __LINE__);
    check_parse_val("Li integral crosses singularity", "integral(Li(t),t,0,2)",
                    -0.18411035424411999890 - log(2.0), __LINE__);
    check_parse_val("Ei log integral equivalent endpoint limit", "integral(Ei(ln(t)),t,1,2)",
                    -0.18411035424411999890, __LINE__);
    check_parse_val("Li integral inside bound finite sum",
                    "{ sum(k,1,n,integral(Li(k.t),t,1,x))+C | x=2; n=1,C=0 }",
                    -0.18411035424411999890, __LINE__);

    expr = expr_from_string("{ integral(1/t, t, 1, 3) }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "∫^3_1 1/t·dt") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral four-argument ASCII function form parses\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral four-argument ASCII function form parses %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);
    bindings = NULL;
    expr = NULL;

    expr = expr_from_string("{ @S^x exp(cosh(t))dt }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "{ ∫^x exp(cosh(t))·dt | x = ? }") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral @S form parses without space before dt\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral @S form parses without space before dt %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);
    bindings = NULL;
    expr = NULL;

    expr = expr_from_string("{ (½c·(ax + b)²/a + ∫^x a·exp(cosh(b + at)) dt)/a + dx"
                            " | x = NAN, a = NAN, b = NAN; c = NAN, d = NAN }",
                            NULL);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strstr(text, "∫^x a·exp(cosh(at + b))·dt")) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " partial antiderivative with unevaluated integral parses\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " partial antiderivative with unevaluated integral parses %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_free(expr);

    expr = expr_from_string("{ (½c·(ax + b)²/a + @S^x a·exp(cosh(b + at))dt)/a + dx"
                            " | x = NAN, a = NAN, b = NAN; c = NAN, d = NAN }",
                            NULL);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strstr(text, "∫^x a·exp(cosh(at + b))·dt")) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " partial antiderivative with compact differential parses\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " partial antiderivative with compact differential parses %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_free(expr);

    expr = expr_from_string("{ @S^x exp(cosh(t))·dt }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "{ ∫^x exp(cosh(t))·dt | x = ? }") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral @S form parses with dotted differential\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral @S form parses with dotted differential %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^x exp(u)du + x }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "{ exp(x) + x | x = ? }") == 0 && bindings && expr_bindings_count(bindings) == 1u &&
        expr_bindings_get(bindings, "x") && !expr_bindings_get(bindings, "d") && !expr_bindings_get(bindings, "u")) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " completed @S does not expose its local dummy\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " completed @S does not expose its local dummy %s:%d:1\n", __FILE__,
               __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^x u du + @S^x c dc }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strstr(text, "½x² + ½x²") && bindings && expr_bindings_count(bindings) == 1u &&
        expr_bindings_get(bindings, "x") && !expr_bindings_get(bindings, "d") && !expr_bindings_get(bindings, "u") &&
        !expr_bindings_get(bindings, "c")) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " completed @S operations keep their dummy variables local\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " completed @S operations keep their dummy variables local %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^z exp(sin(x))*(cos(x)^2 - sin(x)) + C_0 dx }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strstr(text, "z = ?") && strstr(text, "C₀ = ?") && !expr_bindings_get(bindings, "x")) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " completed @S hides a dummy used only in its integrand\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " completed @S hides a dummy used only in its integrand %s:%d:1\n", __FILE__,
               __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ exp(x)*@S^z exp(sin(x))*(cos(x)^2 - sin(x)) + C_0 dx }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strstr(text, "x = ?") && expr_bindings_get(bindings, "x")) {
        printf(C_BOLD C_GREEN "PASS" C_RESET
                              " completed @S retains a free dummy-name occurrence outside the integral\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET
                            " completed @S retains a free dummy-name occurrence outside the integral %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^x exp(c)dc + c }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "{ exp(x) + c | x = ?; c = ? }") == 0 && bindings &&
        expr_bindings_count(bindings) == 2u && expr_bindings_get(bindings, "x") && expr_bindings_get(bindings, "c") &&
        expr_bindings_is_constant_at(bindings, 1u) && !expr_bindings_get(bindings, "d")) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " integral dummy scope ends at dc before a free c\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " integral dummy scope ends at dc before a free c %s:%d:1\n", __FILE__,
               __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^x exp(i)di }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (!expr && !text && !bindings) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " di remains d times imaginary i, not an @S differential\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " di remains d times imaginary i, not an @S differential %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^x exp(i)Di }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (!expr && !text && !bindings) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " Di remains D times imaginary i, not an @S differential\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " Di remains D times imaginary i, not an @S differential %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^x exp(i)di + i }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (!expr && !text && !bindings) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " di cannot terminate @S before a trailing imaginary i\n\n");
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " di cannot terminate @S before a trailing imaginary i %s:%d:1\n", __FILE__,
               __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S x dx }", &bindings);
    {
        char *display_text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;

        if (display_text && strstr(display_text, "x²") && strstr(display_text, "+ C") && !strstr(display_text, "C₀") &&
            strstr(display_text, "x = ?") && strstr(display_text, "C = ?") && expr_bindings_get(bindings, "C") &&
            expr_bindings_has_symbolic_integral(bindings)) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " @S without an upper substitution returns an indefinite family\n");
            printf(C_BOLD "  expr   " C_RESET "%s\n\n", display_text);
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET
                                " @S without an upper substitution returns an indefinite family %s:%d:1\n",
                   __FILE__, __LINE__);
            printf(C_BOLD "  got    " C_RESET "%s\n\n", display_text ? display_text : "(null)");
            TEST_FAIL();
        }
        free(display_text);
    }
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S(x^2)dx }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strstr(text, "⅓x³") && strstr(text, "+ C") && !strstr(text, "C₀") && strstr(text, "x = ?") &&
        strstr(text, "C = ?") && expr_bindings_get(bindings, "C") && expr_bindings_has_symbolic_integral(bindings)) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " parenthesized @S without whitespace returns an indefinite family\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET
                            " parenthesized @S without whitespace returns an indefinite family %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S x^2 dx }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && expr_bindings_get(bindings, "x") && strstr(text, "x = ?")) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " indefinite @S exposes its result variable as a binding\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " indefinite @S exposes its result variable as a binding %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S_0^1 x^2 dx }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && (!bindings || !expr_bindings_get(bindings, "x")) && !strstr(text, "x = ?")) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " definite @S does not expose its bound variable\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " definite @S does not expose its bound variable %s:%d:1\n", __FILE__,
               __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^x x dx }", &bindings);
    {
        char *display_text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;

        if (display_text && strstr(display_text, "½x²") && !strstr(display_text, "C₀") &&
            expr_bindings_has_symbolic_integral(bindings)) {
            printf(C_BOLD C_GREEN "PASS" C_RESET
                                  " explicit @S^x returns one antiderivative without a family constant\n");
            printf(C_BOLD "  expr   " C_RESET "%s\n\n", display_text);
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET
                                " explicit @S^x returns one antiderivative without a family constant %s:%d:1\n",
                   __FILE__, __LINE__);
            printf(C_BOLD "  got    " C_RESET "%s\n\n", display_text ? display_text : "(null)");
            TEST_FAIL();
        }
        free(display_text);
    }
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^u x dx }", &bindings);
    {
        char *display_text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;

        if (display_text && strstr(display_text, "½u²") && !strstr(display_text, "C₀") &&
            expr_bindings_has_symbolic_integral(bindings)) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " @S^u returns an antiderivative substituted with u\n");
            printf(C_BOLD "  expr   " C_RESET "%s\n\n", display_text);
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " @S^u returns an antiderivative substituted with u %s:%d:1\n", __FILE__,
                   __LINE__);
            printf(C_BOLD "  got    " C_RESET "%s\n\n", display_text ? display_text : "(null)");
            TEST_FAIL();
        }
        free(display_text);
    }
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S (x + C_0) dx }", &bindings);
    {
        char *display_text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;

        if (display_text && strstr(display_text, "C₀x") && strstr(display_text, "C₁") &&
            strstr(display_text, "C₁ = ?") && expr_bindings_get(bindings, "C_0") &&
            expr_bindings_get(bindings, "C_1")) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " indefinite integral chooses the next unused family constant\n");
            printf(C_BOLD "  expr   " C_RESET "%s\n\n", display_text);
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " indefinite integral chooses the next unused family constant %s:%d:1\n",
                   __FILE__, __LINE__);
            printf(C_BOLD "  got    " C_RESET "%s\n\n", display_text ? display_text : "(null)");
            TEST_FAIL();
        }
        free(display_text);
    }
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^z exp(-x^2)dx }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    func_text = expr ? expr_to_string(expr, style_FUNCTION) : NULL;
    if (text && strstr(text, "√π·erf(z)") && strstr(text, "z = ?")) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " @S substitutes its explicit upper variable in the antiderivative\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET
                            " @S substitutes its explicit upper variable in the antiderivative %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    if (func_text && strstr(func_text, "erf(z)") != NULL && strstr(func_text, "integral(") == NULL) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " completed @S function contains no integral node\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", func_text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " completed @S function contains no integral node %s:%d:1\n", __FILE__,
               __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", func_text ? func_text : "(null)");
        TEST_FAIL();
    }
    free(func_text);
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S_0^1 exp(-x^2)dx }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strstr(text, "√π") && strstr(text, "erf(1) - erf(0)") && strstr(text, "∫") == NULL) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " bounded @S returns a completed expression\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " bounded @S returns a completed expression %s:%d:1\n", __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^xexp(cosh(t))*dt }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "{ ∫^x exp(cosh(t))·dt | x = ? }") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral @S form parses with starred differential\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral @S form parses with starred differential %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^xexp(cosh(t)).dt }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "{ ∫^x exp(cosh(t))·dt | x = ? }") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral @S form parses with full-stop differential\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " unevaluated integral @S form parses with full-stop differential %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ ∫^xexp(cosh(t))*dt }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "{ ∫^x exp(cosh(t))·dt | x = ? }") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " unevaluated integral Unicode form parses with starred differential\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET
                            " unevaluated integral Unicode form parses with starred differential %s:%d:1\n",
               __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);

    bindings = NULL;
    expr = expr_from_string("{ @S^@lambdasin(@alpha)d@alpha }", &bindings);
    text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    if (text && strcmp(text, "{ -cos(λ) | λ = ? }") == 0) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " @S completes with Greek aliases\n");
        printf(C_BOLD "  expr   " C_RESET "%s\n\n", text);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " @S completes with Greek aliases %s:%d:1\n", __FILE__, __LINE__);
        printf(C_BOLD "  got    " C_RESET "%s\n\n", text ? text : "(null)");
        TEST_FAIL();
    }
    free(text);
    expr_bindings_free(bindings);
    expr_free(expr);
}

/* ---- Round-trips: build → string → parse → compare value ---- */

static void test_from_string_round_trips(void)
{
    /* Unnamed-variable expressions (auto-subscripted names x₀, x₁, …) */
    check_roundtrip("u01: x0^2", make_expr_u01(), __LINE__);
    check_roundtrip("u02: x0^3", make_expr_u02(), __LINE__);
    check_roundtrip("u03: x0^2 * y0^3 * x0", make_expr_u03(), __LINE__);
    check_roundtrip("u04: x0^2 + x0^2", make_expr_u04(), __LINE__);
    check_roundtrip("u05: sin(x0) * cos(x0)", make_expr_u05(), __LINE__);
    check_roundtrip("u06: exp(sin(x0)) * exp(cos(x0))", make_expr_u06(), __LINE__);
    /* Named-constant expressions */
    check_roundtrip("c01: c0 * x0^2", make_expr_c01(), __LINE__);
    check_roundtrip("c02: c0 * sin(x0)", make_expr_c02(), __LINE__);
    check_roundtrip("c03: x0 + x1 + c0", make_expr_c03(), __LINE__);
    check_roundtrip("c04: c0*x0 + c1", make_expr_c04(), __LINE__);
    /* Bracketed (multi-character) name expressions */
    check_roundtrip("l01: [radius]^2", make_expr_l01(), __LINE__);
    check_roundtrip("l02: [base] * [height]", make_expr_l02(), __LINE__);
    check_roundtrip("l03: [pi] * [radius]^2", make_expr_l03(), __LINE__);
    check_roundtrip("l04: pi * [radius]^2", make_expr_l04(), __LINE__);
    check_roundtrip("l05: sin([theta]) * cos([theta])", make_expr_l05(), __LINE__);
    check_roundtrip("l06: [pi] * [tau] * x", make_expr_l06(), __LINE__);
    check_roundtrip("l07: [my var]^2", make_expr_l07(), __LINE__);
    check_roundtrip("l08: [2pi] * x", make_expr_l08(), __LINE__);
    check_roundtrip("l09: [x']^2", make_expr_l09(), __LINE__);
}

static void test_from_string_infinity_TeX(void)
{
    static const struct {
        const char *input;
        const char *want;
    } cases[] = {
        {"inf", "\\infty"},
        {"infinity", "\\infty"},
        {"@inf", "\\infty"},
        {"@infinity", "\\infty"},
        {"∞", "\\infty"},
        {"-inf", "-\\infty"},
        {"-@inf", "-\\infty"},
        {"-∞", "-\\infty"},
        {"sum(n,1,inf,1/n^s)", "\\sum_{n=1}^{\\infty}"},
        {"product(n,1,inf,1-1/n^s)", "\\prod_{n=1}^{\\infty}"},
        {"integral(exp(-x),x,0,inf)", "\\infty"}
    };

    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        expr_t *expr = expr_from_string(cases[i].input, NULL);
        char *text;

        printf("Infinity TeX input: %s\n", cases[i].input);
        ASSERT_NOT_NULL(expr);
        text = expr_to_TeX_body(expr);
        ASSERT_NOT_NULL(text);
        ASSERT_NOT_NULL(strstr(text, cases[i].want));
        free(text);
        expr_free(expr);
    }
}

void test_expr_t_from_string(void)
{
    TEST_RUN_SUBTEST(test_from_string_infinity_TeX, NULL);
    TEST_RUN_SUBTEST(test_from_string_function_hash, NULL);
    TEST_RUN_SUBTEST(test_from_string_clausen, NULL);
    TEST_RUN_SUBTEST(test_from_string_laplace, NULL);
    TEST_RUN_SUBTEST(test_from_string_inverse_rational, NULL);
    TEST_RUN_SUBTEST(test_from_string_laplace_prime_shorthand, NULL);
    TEST_RUN_SUBTEST(test_from_string_clausen_sums, NULL);
    TEST_RUN_SUBTEST(test_from_string_conjugation, NULL);
    TEST_RUN_SUBTEST(test_from_string_pure_const, NULL);
    TEST_RUN_SUBTEST(test_from_string_arithmetic, NULL);
    TEST_RUN_SUBTEST(test_from_string_series_ellipsis, NULL);
    TEST_RUN_SUBTEST(test_from_string_function_series_endpoints, NULL);
    TEST_RUN_SUBTEST(test_from_string_rational_progressions, NULL);
    TEST_RUN_SUBTEST(test_from_string_atan_progression, NULL);
    TEST_RUN_SUBTEST(test_from_string_quotient_progression_derivatives, NULL);
    TEST_RUN_SUBTEST(test_weighted_progression_linked_derivatives, NULL);
    TEST_RUN_SUBTEST(test_circular_progression_sampling, NULL);
    TEST_RUN_SUBTEST(test_growth_progression_sampling, NULL);
    TEST_RUN_SUBTEST(test_rational_progression_sampling, NULL);
    TEST_RUN_SUBTEST(test_from_string_functions, NULL);
    TEST_RUN_SUBTEST(test_from_text_api, NULL);
    TEST_RUN_SUBTEST(test_from_string_special_functions, NULL);
    TEST_RUN_SUBTEST(test_from_string_exact_value_functions, NULL);
    TEST_RUN_SUBTEST(test_from_string_exact_decimal_literals, NULL);
    TEST_RUN_SUBTEST(test_from_string_named_consts, NULL);
    TEST_RUN_SUBTEST(test_from_string_array_bindings, NULL);
    TEST_RUN_SUBTEST(test_from_string_bracketed_names, NULL);
    TEST_RUN_SUBTEST(test_from_string_number_literals, NULL);
    TEST_RUN_SUBTEST(test_from_string_name_normalisation, NULL);
    TEST_RUN_SUBTEST(test_from_string_implicit_symbolic_bindings, NULL);
    TEST_RUN_SUBTEST(test_from_string_ascii_alternatives, NULL);
    TEST_RUN_SUBTEST(test_from_string_errors, NULL);
    TEST_RUN_SUBTEST(test_from_expression_string_api, NULL);
    TEST_RUN_SUBTEST(test_from_string_bindings_api, NULL);
    TEST_RUN_SUBTEST(test_from_string_greek_binding_lookup, NULL);
    TEST_RUN_SUBTEST(test_greek_symbol_reverse_perfect_hash, NULL);
    TEST_RUN_SUBTEST(test_from_string_bindings_with_implicit_builtin_constant, NULL);
    TEST_RUN_SUBTEST(test_from_string_bindings_with_constant_expression_value, NULL);
    TEST_RUN_SUBTEST(test_binding_square_domain_ownership, NULL);
    TEST_RUN_SUBTEST(test_from_string_bindings_skip_function_name_letters, NULL);
    TEST_RUN_SUBTEST(test_binding_edit_is_owned_by_expression_library, NULL);
    TEST_RUN_SUBTEST(test_binding_edit_preserves_symbolic_value, NULL);
    TEST_RUN_SUBTEST(test_binding_edit_preserves_array_value, NULL);
    TEST_RUN_SUBTEST(test_from_string_unevaluated_integral, NULL);
    TEST_RUN_SUBTEST(test_from_string_round_trips, NULL);
    TEST_RUN_SUBTEST(test_from_string_deriv, NULL);
    TEST_RUN_SUBTEST(test_from_function_body_syntax, NULL);
    TEST_RUN_SUBTEST(test_from_function_body_formal_derivatives, NULL);
    TEST_RUN_SUBTEST(test_differential_symbolic_call_syntax, NULL);
}
