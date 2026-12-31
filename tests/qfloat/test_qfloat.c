/**
 * @file test_qfloat.c
 * @brief Double-double real suite entry point.
 *
 * Registers arithmetic, function, parsing and formatting groups and checks difficult numeric cases. Documented
 * examples are included after ordinary assertions.
 * Independent elementary and arithmetic reference rows live in the module SQL table; their assertions remain in C.
 *
 * Used by the project test harness for regression verification. Select cases through tests/test_config.json and
 * run suites sequentially; this source is not part of the installed library.
 */

#include <math.h>
#include <stdio.h>

#include "format-t.h"
#include "string-t.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_random.h"
#include "test_qfloat.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static int qfloat_validity_equal(const void *got, const void *want, void *ctx);
static int qfloat_validity_format(const void *value, test_text_t *out, void *ctx);
static bool test_qfloat_suite_setup(void);

static const double qfloat_validity_rel_tol = 1e-28;
static const test_validity_contract_t qfloat_close_contract = TEST_VALIDITY_CONTRACT(
    "qfloat-close", qfloat_validity_equal, qfloat_validity_format, (void *)&qfloat_validity_rel_tol);

TEST_SUITE_SETUP(test_qfloat_suite_setup);

static void test_qf_exp_reference_case(const void *data)
{
    const test_database_case_t *row = data;
    qfloat_t input = qf_from_text(row->input);
    qfloat_t expected = qf_from_text(row->expected);
    qfloat_t got = qf_exp(input);
    qfloat_t tolerance = qf_pow10(-(int)row->precision);
    qfloat_t error = qf_abs(qf_sub(qf_div(got, expected), QF_ONE));
    bool ok = !qf_isnan(got) && !qf_isinf(got) && qf_gt(expected, QF_ZERO) && qf_le(error, tolerance);

    if (!ok)
        fmt_print("exp({:q}): got {:q}, expected {:q}, relative error {:q}, tolerance {:q}\n",
            FMT(input),
            FMT(got),
            FMT(expected),
            FMT(error),
            FMT(tolerance));
    TEST_ASSERT_TRUE(ok, "native exponential satisfies its independent high-precision reference");
}

static void test_qf_exp_references(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qfloat.exp_references", "tests.test_qf_exp_references",
                            test_qf_exp_reference_case);
}

static void test_qf_random_case(const void *data)
{
    const test_database_case_t *row = data;
    uint64_t words[2] = {0};
    qfloat_t expected = QF_NAN;
    bool parsed = fmt_scan(row->input, "{first:x} {second:x}", SCAN(first, words[0]), SCAN(second, words[1])) &&
                  sscanf(string_c_str(row->expected), "%la %la", &expected.hi, &expected.lo) == 2;
    test_random_begin(words, sizeof words);
    qfloat_t result = qf_rand();
    size_t used = test_random_end();
    TEST_ASSERT_TRUE(parsed && used == sizeof words && qf_eq(result, expected) &&
                     qf_ge(result, QF_ZERO) && qf_lt(result, QF_ONE),
                     "random real preserves all 106 bits, normalisation and the half-open endpoints");
}

static void test_qf_random(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qfloat.random", "tests.test_qf_random", test_qf_random_case);
    unsigned char unused = 0;
    test_random_begin(&unused, 0);
    test_random_fail_init(true);
    qfloat_t failed = qf_rand();
    TEST_ASSERT_TRUE(test_random_end() == 0 && qf_isnan(failed), "random source initialisation failure returns NaN");
    bool in_range = true;
    for (unsigned i = 0; i < 128; ++i) {
        qfloat_t value = qf_rand();
        in_range = in_range && !qf_isnan(value) && qf_ge(value, QF_ZERO) && qf_lt(value, QF_ONE);
    }
    TEST_ASSERT_TRUE(in_range, "live random real draws stay in the half-open unit interval");
}

static void test_qf_log_reference_case(const void *data)
{
    const test_database_case_t *row = data;
    qfloat_t input, expected = QF_NAN;
    bool parsed = sscanf(string_c_str(row->input), "%la %la", &input.hi, &input.lo) == 2 &&
                  sscanf(string_c_str(row->expected), "%la %la", &expected.hi, &expected.lo) == 2;
    qfloat_t got = parsed ? qf_log(input) : QF_NAN;
    qfloat_t error = qf_abs(qf_sub(got, expected));
    if (!qf_eq(expected, QF_ZERO))
        error = qf_abs(qf_div(error, expected));
    bool ok = parsed && !qf_isnan(got) && !qf_isinf(got) &&
              qf_le(error, qf_pow10(-(int)row->precision));
    if (!ok)
        fmt_print("log reference {name}: got {got:q}; expected {expected:q}; relative error {error:q}\n",
                  FMT(name, row->name), FMT(got), FMT(expected), FMT(error));
    TEST_ASSERT_TRUE(ok, "native logarithm retains both components and meets an independent MPFR reference");
}

static void test_qf_log_references(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qfloat.log_references", "tests.test_qf_log_references",
                            test_qf_log_reference_case);
    TEST_ASSERT_TRUE(qf_isneginf(qf_log(QF_ZERO)), "logarithm at positive zero is negative infinity");
    TEST_ASSERT_TRUE(qf_isneginf(qf_log(qf_neg(QF_ZERO))), "logarithm at negative zero is negative infinity");
    TEST_ASSERT_TRUE(qf_isposinf(qf_log(QF_INF)), "logarithm at positive infinity is positive infinity");
    TEST_ASSERT_TRUE(qf_isnan(qf_log(QF_NEG_ONE)), "real logarithm rejects negative arguments");
    TEST_ASSERT_TRUE(qf_isnan(qf_log(QF_NINF)), "real logarithm rejects negative infinity");
    TEST_ASSERT_TRUE(qf_isnan(qf_log(QF_NAN)), "logarithm preserves NaN");
}

static void test_qf_constant_reference_case(const void *data)
{
    static const qfloat_t *const constants[] = {&QF_PI_SQUARED, &QF_2PI_CUBED};
    const test_database_case_t *row = data;
    unsigned index = 0;
    qfloat_t expected = QF_NAN;
    bool parsed = sscanf(string_c_str(row->input), "%u", &index) == 1 &&
                  index < sizeof constants / sizeof *constants &&
                  sscanf(string_c_str(row->expected), "%la %la", &expected.hi, &expected.lo) == 2;
    TEST_ASSERT_TRUE(parsed && qf_eq(*constants[index], expected),
                     "reflection constants retain both independently generated high-precision components");
}

static void test_qf_constant_references(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qfloat.constant_references", "tests.test_qf_constant_references",
                            test_qf_constant_reference_case);
}

static qfloat_t reference_mul_double(qfloat_t left, qfloat_t right)
{
    return qf_mul_double(left, right.hi);
}

static qfloat_t reference_square(qfloat_t left, qfloat_t unused)
{
    (void)unused;
    return qf_sqr(left);
}

static qfloat_t reference_sqrt(qfloat_t left, qfloat_t unused)
{
    (void)unused;
    return qf_sqrt(left);
}

static qfloat_t reference_cube_root(qfloat_t left, qfloat_t unused)
{
    (void)unused;
    return qf_cubrt(left);
}

static qfloat_t reference_third_root(qfloat_t left, qfloat_t unused)
{
    (void)unused;
    return qf_root(left, 3);
}

static qfloat_t reference_integer_power(qfloat_t base, qfloat_t exponent)
{
    return qf_pow_int(base, (int)exponent.hi);
}

static qfloat_t reference_chebyshev_Tn(qfloat_t x, qfloat_t degree)
{
    return qf_chebyshev_Tn((unsigned long)degree.hi, x);
}

static qfloat_t reference_chebyshev_Un(qfloat_t x, qfloat_t degree)
{
    return qf_chebyshev_Un((unsigned long)degree.hi, x);
}

static qfloat_t reference_hermite_Hn(qfloat_t x, qfloat_t degree)
{
    return qf_hermite_Hn((unsigned long)degree.hi, x);
}

static void test_qf_arithmetic_reference_case(const void *data)
{
    enum {
        REFERENCE_MUL, REFERENCE_MUL_DOUBLE, REFERENCE_SQUARE, REFERENCE_SQRT,
        REFERENCE_GAMMA_P, REFERENCE_GAMMA_Q, REFERENCE_GAMMA_LOWER, REFERENCE_GAMMA_UPPER,
        REFERENCE_DIVIDE, REFERENCE_POWER, REFERENCE_ATAN2, REFERENCE_INTEGER_POWER,
        REFERENCE_CHEBYSHEV_T, REFERENCE_CHEBYSHEV_U, REFERENCE_HERMITE,
        REFERENCE_CUBE_ROOT, REFERENCE_THIRD_ROOT
    };
    static qfloat_t (*const operations[])(qfloat_t, qfloat_t) = {
        [REFERENCE_MUL]              = qf_mul,
        [REFERENCE_MUL_DOUBLE]       = reference_mul_double,
        [REFERENCE_SQUARE]           = reference_square,
        [REFERENCE_SQRT]             = reference_sqrt,
        [REFERENCE_GAMMA_P]          = qf_gammainc_P,
        [REFERENCE_GAMMA_Q]          = qf_gammainc_Q,
        [REFERENCE_GAMMA_LOWER]      = qf_gammainc_lower,
        [REFERENCE_GAMMA_UPPER]      = qf_gammainc_upper,
        [REFERENCE_DIVIDE]           = qf_div,
        [REFERENCE_POWER]            = qf_pow,
        [REFERENCE_ATAN2]            = qf_atan2,
        [REFERENCE_INTEGER_POWER]    = reference_integer_power,
        [REFERENCE_CHEBYSHEV_T]      = reference_chebyshev_Tn,
        [REFERENCE_CHEBYSHEV_U]      = reference_chebyshev_Un,
        [REFERENCE_HERMITE]          = reference_hermite_Hn,
        [REFERENCE_CUBE_ROOT]        = reference_cube_root,
        [REFERENCE_THIRD_ROOT]       = reference_third_root
    };
    const test_database_case_t *row = data;
    unsigned operation = 0;
    qfloat_t left, right, expected = QF_NAN;
    bool parsed = sscanf(string_c_str(row->input), "%u %la %la %la %la", &operation, &left.hi, &left.lo,
                         &right.hi, &right.lo) == 5 && operation < sizeof operations / sizeof *operations &&
                  sscanf(string_c_str(row->expected), "%la %la", &expected.hi, &expected.lo) == 2;
    qfloat_t got = parsed ? operations[operation](left, right) : QF_NAN;
    if (qf_isnan(expected) || qf_isinf(expected)) {
        bool matches = qf_isnan(expected) ? qf_isnan(got) :
                       qf_isinf(got) && !!qf_signbit(got) == !!qf_signbit(expected);
        TEST_ASSERT_TRUE(parsed && matches, "arithmetic reference retains the specified non-finite domain result");
        return;
    }
    int exponent = 0;
    frexp(expected.hi, &exponent);
    /* Compare in a common safe exponent frame; the checker must not overflow or underflow its own arithmetic. */
    qfloat_t scaled = {ldexp(got.hi, -exponent), ldexp(got.lo, -exponent)};
    qfloat_t wanted = {ldexp(expected.hi, -exponent), ldexp(expected.lo, -exponent)};
    qfloat_t error = qf_abs(qf_sub(scaled, wanted));
    /* A native quotient of the scaled error keeps the division oracle independent of qf_div itself. */
    double relative_error = qf_to_double(error);
    if (!qf_eq(wanted, QF_ZERO))
        relative_error /= fabs(qf_to_double(wanted));
    bool ok = parsed && !qf_isnan(got) && !qf_isinf(got) &&
              isfinite(relative_error) && relative_error <= pow(10.0, -(int)row->precision);
    if (!ok)
        fmt_print("arithmetic reference {name}: got {got:q}; expected {expected:q}; relative error {relative_error:.6e}\n",
                  FMT(name, row->name), FMT(got), FMT(expected), FMT(relative_error));
    TEST_ASSERT_TRUE(ok, "native arithmetic meets independent MPFR component references across its exponent range");
}

static void test_qf_arithmetic_references(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qfloat.arithmetic_references", "tests.test_qf_arithmetic_references",
                            test_qf_arithmetic_reference_case);
    TEST_ASSERT_TRUE(qf_isposinf(qf_sqrt(QF_INF)), "square root preserves positive infinity");
    TEST_ASSERT_TRUE(qf_isnan(qf_sqrt(QF_NINF)), "real square root rejects negative infinity");
    TEST_ASSERT_TRUE(qf_isnan(qf_sqrt(QF_NAN)), "square root preserves NaN");
    TEST_ASSERT_TRUE(qf_isnan(qf_sqrt(QF_NEG_ONE)), "real square root rejects negative inputs");
    TEST_ASSERT_TRUE(qf_eq(qf_sqrt(qf_neg(QF_ZERO)), QF_ZERO), "square root at zero remains zero");
}

static bool transcendental_reference_close(qfloat_t got, qfloat_t expected, qfloat_t tolerance)
{
    if (qf_isnan(expected))
        return qf_isnan(got);
    if (qf_isinf(expected))
        return qf_isinf(got) && !!qf_signbit(got) == !!qf_signbit(expected);
    if (qf_isnan(got) || qf_isinf(got))
        return false;
    if (qf_eq(expected, QF_ZERO) || fabs(expected.hi) < 0x1p-1022)
        return got.hi == expected.hi && got.lo == expected.lo;
    int exponent;
    frexp(expected.hi, &exponent);
    qfloat_t actual = {ldexp(got.hi, -exponent), ldexp(got.lo, -exponent)};
    qfloat_t wanted = {ldexp(expected.hi, -exponent), ldexp(expected.lo, -exponent)};
    return qf_le(qf_abs(qf_div(qf_sub(actual, wanted), wanted)), tolerance);
}

static void test_qf_transcendental_reference_case(const void *data)
{
    static qfloat_t (*const operations[])(qfloat_t) = {
        qf_exp, qf_sinh, qf_cosh, qf_tanh, qf_sech, qf_cosech, qf_coth, qf_atan, qf_asin, qf_acos,
        qf_asinh, qf_acosh, qf_atanh
    };
    const test_database_case_t *row = data;
    unsigned operation = 0;
    qfloat_t input, expected = QF_NAN;
    bool parsed = sscanf(string_c_str(row->input), "%u %la %la", &operation, &input.hi, &input.lo) == 3 &&
                  operation < sizeof operations / sizeof *operations &&
                  sscanf(string_c_str(row->expected), "%la %la", &expected.hi, &expected.lo) == 2;
    qfloat_t got = parsed ? operations[operation](input) : QF_NAN;
    bool ok = parsed && transcendental_reference_close(got, expected, qf_pow10(-(int)row->precision));
    if (!ok)
        fmt_print("transcendental reference {name}: got {got:q}; expected {expected:q}\n",
                  FMT(name, row->name), FMT(got), FMT(expected));
    TEST_ASSERT_TRUE(ok, "elementary real functions meet independent MPFR references");
}

static qfloat_t reference_normal_complement(qfloat_t x)
{
    return qf_sub(QF_ONE, qf_normal_cdf(x));
}

static qfloat_t reference_erf_complement(qfloat_t x)
{
    return qf_sub(QF_ONE, qf_erf(x));
}

static qfloat_t reference_negative_erf_complement(qfloat_t x)
{
    return qf_add(QF_ONE, qf_erf(qf_neg(x)));
}

static qfloat_t reference_negative_erfc_complement(qfloat_t x)
{
    return qf_sub(QF_TWO, qf_erfc(qf_neg(x)));
}

static void test_qf_error_reference_case(const void *data)
{
    static qfloat_t (*const operations[])(qfloat_t) = {
        qf_erf, qf_erfc, qf_normal_cdf, qf_normal_pdf, qf_normal_logpdf, reference_normal_complement,
        qf_erfinv, qf_erfcinv, reference_erf_complement, reference_negative_erf_complement,
        reference_negative_erfc_complement
    };
    const test_database_case_t *row = data;
    unsigned operation;
    qfloat_t input, expected = QF_NAN;
    bool parsed = sscanf(string_c_str(row->input), "%u %la %la", &operation, &input.hi, &input.lo) == 3 &&
                  operation < sizeof operations / sizeof *operations &&
                  sscanf(string_c_str(row->expected), "%la %la", &expected.hi, &expected.lo) == 2;
    qfloat_t result = parsed ? operations[operation](input) : QF_NAN;
    qfloat_t tolerance = qf_pow10(-(int)row->precision);
    bool ok;
    if (!qf_isnan(expected) && !qf_eq(expected, QF_ZERO) && fabs(expected.hi) < 0x1p-968) {
        /* The exponent floor permits one subnormal quantum beyond the relative native error budget. */
        qfloat_t budget = qf_add(qf_mul(qf_abs(expected), tolerance), (qfloat_t){0x1p-1074, 0});
        ok = parsed && !qf_isnan(result) && !qf_isinf(result) && qf_le(qf_abs(qf_sub(result, expected)), budget);
    } else {
        ok = parsed && transcendental_reference_close(result, expected, tolerance);
    }
    if (!ok)
        fmt_print("error reference {name}: actual {result:q}; expected {expected:q}\n",
                  FMT(name, row->name), FMT(result), FMT(expected));
    TEST_ASSERT_TRUE(ok, "native error functions and Gaussian probabilities meet independent MPFR references");
}

static void test_qf_error_references(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qfloat.error_references", "tests.test_qf_error_references",
                            test_qf_error_reference_case);
    TEST_ASSERT_TRUE(qf_signbit(qf_erf(qf_neg(QF_ZERO))), "erf preserves negative zero");
    TEST_ASSERT_TRUE(qf_signbit(qf_erfinv(qf_neg(QF_ZERO))), "inverse erf preserves negative zero");
}

static void test_qf_transcendental_references(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qfloat.transcendental_references",
                            "tests.test_qf_transcendental_references", test_qf_transcendental_reference_case);
    qfloat_t negative_zero = qf_neg(QF_ZERO);
    TEST_ASSERT_TRUE(qf_signbit(qf_sinh(negative_zero)), "hyperbolic sine preserves negative zero");
    TEST_ASSERT_TRUE(qf_signbit(qf_tanh(negative_zero)), "hyperbolic tangent preserves negative zero");
    TEST_ASSERT_TRUE(qf_isnan(qf_coth(QF_ZERO)), "hyperbolic cotangent retains its zero-pole convention");
    TEST_ASSERT_TRUE(qf_isnan(qf_cosech(QF_ZERO)), "hyperbolic cosecant retains its zero-pole convention");
    TEST_ASSERT_TRUE(qf_signbit(qf_atan(negative_zero)), "inverse tangent preserves negative zero");
    TEST_ASSERT_TRUE(qf_signbit(qf_asinh(negative_zero)), "inverse hyperbolic sine preserves negative zero");
}

/* Helper to print qfloat_t */
void print_q(const char *label, qfloat_t x)
{
    string_t *text = qf_to_string(x);
    printf("%s = %s\n", label, text ? string_c_str(text) : "<qfloat format failed>");
    string_free(text);
}

void test_qf_to_buffer(qfloat_t x, char *out, size_t out_size)
{
    string_t *text;

    if (!out || out_size == 0u)
        return;

    text = qf_to_string(x);
    if (!text) {
        out[0] = '\0';
        return;
    }

    snprintf(out, out_size, "%s", string_c_str(text));
    string_free(text);
}

/* Compare qfloat_t to double with tolerance */
int approx_equal(qfloat_t a, double b, double tol)
{
    double diff = fabs(qf_to_double(a) - b);
    return diff < tol;
}

int qf_close(qfloat_t a, qfloat_t b, double rel)
{
    return qf_abs(qf_sub(a, b)).hi <= rel;
}

int qf_close_rel(qfloat_t a, qfloat_t b, double rel)
{
    return qf_abs(qf_sub(qf_div(a, b), (qfloat_t){1, 0})).hi <= rel;
}

const test_validity_contract_t *qfloat_validity_contract_close(void)
{
    return &qfloat_close_contract;
}

bool test_assert_qfloat_close_tol(qfloat_t got, qfloat_t want, double rel_tol, const char *file, int line)
{
    const test_validity_contract_t contract =
        TEST_VALIDITY_CONTRACT("qfloat-close", qfloat_validity_equal, qfloat_validity_format, &rel_tol);

    return test_assert_validity(&contract, &got, &want, file, line);
}

static int qfloat_validity_equal(const void *got, const void *want, void *ctx)
{
    const qfloat_t *a = (const qfloat_t *)got;
    const qfloat_t *b = (const qfloat_t *)want;
    const double rel = ctx ? *(const double *)ctx : 1e-28;

    return qf_eq(*a, *b) || qf_close(*a, *b, rel) || qf_close_rel(*a, *b, rel);
}

static int qfloat_validity_format(const void *value, test_text_t *out, void *ctx)
{
    int needed;
    char *text;

    (void)ctx;
    if (!out)
        return -1;

    needed = qf_sprintf(NULL, 0u, "%q", *(const qfloat_t *)value);
    if (needed < 0)
        return test_text_append_cstr(out, "<qfloat format failed>");

    text = malloc((size_t)needed + 1u);
    if (!text)
        return -1;

    if (qf_sprintf(text, (size_t)needed + 1u, "%q", *(const qfloat_t *)value) < 0 ||
        test_text_append_cstr(out, text) != 0) {
        free(text);
        return -1;
    }

    free(text);
    return 0;
}

static bool test_qfloat_suite_setup(void)
{
    test_register_validity_checker("qfloat-close", qfloat_validity_contract_close());
    return TEST_REQUIRE_VALIDITY_CHECKER("qfloat-close");
}

static void check_bool(const char *label, int cond)
{
    if (!cond)
        test_mark_failure(__FILE__, __LINE__, label);
    printf(cond ? C_GREEN "  OK: %s\n" C_RESET : C_RED "  FAIL: %s\n" C_RESET, label);
}

void test_difficult_qfloat_cases(void)
{
    qfloat_t x = qf_from_string("2.3");
    qfloat_t lhs = qf_lgamma(qf_from_string("3.3"));
    qfloat_t rhs = qf_lgamma(x);
    qfloat_t tmp = qf_log(x);
    qfloat_t one = qf_from_double(1.0);
    qfloat_t y = qf_from_string("1e-20");
    qfloat_t s = qf_from_double(0.5);
    qfloat_t gx = qf_from_double(1.0);
    qfloat_t w = qf_productlog(qf_from_string("-0.35"));
    qfloat_t a = qf_from_string("2.5");
    qfloat_t b = qf_from_string("3.5");
    qfloat_t logb;
    qfloat_t beta;
    qfloat_t ident;

    printf(C_CYAN "TEST: difficult qfloat cases\n" C_RESET);

    lhs = qf_sub(qf_sub(lhs, rhs), tmp);
    print_q("    lgamma(3.3) - lgamma(2.3) - log(2.3)", lhs);
    check_bool("lgamma(3.3) - lgamma(2.3) - log(2.3) = 0", qf_abs(lhs).hi < 1e-28);

    y = qf_exp(qf_log(y));
    print_q("    exp(log(1e-20))", y);
    TEST_ASSERT_QFLOAT_CLOSE(y, qf_from_string("1e-20"));

    ident = qf_add(qf_gammainc_P(s, gx), qf_gammainc_Q(s, gx));
    print_q("    gammainc_P(0.5,1) + gammainc_Q(0.5,1)", ident);
    TEST_ASSERT_QFLOAT_CLOSE(ident, one);

    ident = qf_sub(qf_mul(w, qf_exp(w)), qf_from_string("-0.35"));
    print_q("    productlog(-0.35) * exp(productlog(-0.35)) - (-0.35)", ident);
    check_bool("productlog(-0.35) * exp(productlog(-0.35)) = -0.35", qf_abs(ident).hi < 1e-28);

    logb = qf_logbeta(a, b);
    beta = qf_beta(a, b);
    ident = qf_sub(qf_exp(logb), beta);
    print_q("    exp(logbeta(2.5,3.5)) - beta(2.5,3.5)", ident);
    TEST_ASSERT_QFLOAT_CLOSE(ident, qf_from_double(0.0));
}

static void test_qf_sgn(void)
{
    qfloat_t positive[] = {QF_ONE, QF_HALF, QF_TWO, qf_from_string("1e-300"), QF_INF};

    for (size_t i = 0u; i < sizeof(positive) / sizeof(positive[0]); ++i) {
        TEST_ASSERT_TRUE(qf_eq(qf_sgn(positive[i]), QF_ONE), "positive real signum");
        TEST_ASSERT_TRUE(qf_eq(qf_sgn(qf_neg(positive[i])), QF_NEG_ONE), "negative real signum");
    }
    TEST_ASSERT_TRUE(qf_eq(qf_sgn(QF_ZERO), QF_ZERO), "signum at positive zero");
    TEST_ASSERT_TRUE(qf_eq(qf_sgn(qf_from_double(-0.0)), QF_ZERO), "signum at negative zero");
    TEST_ASSERT_TRUE(qf_isnan(qf_sgn(QF_NAN)), "signum preserves NaN");
}

int tests_main()
{
    // qfloat_t x = qf_from_string("1.7724538509055160272981674833411451827975494561223871282138");
    // char* s = "QF_SQRT_PI";
    // printf("const qfloat_t %s = {\n    %.17g,\n    %.17g\n};\n", s, x.hi, x.lo);
    // printf("extern const qfloat_t %s;\n", s);
    // exit(0);

    printf(C_YELLOW "Running qfloat_t tests...\n\n" C_RESET);

    TEST_SECTION("Core and Elementary");

    TEST_RUN_IN_GROUP(test_arithmetic, tests, NULL);
    TEST_RUN_IN_GROUP(test_qf_random, tests, "qfloat,random,precision");
    TEST_RUN_IN_GROUP(test_qf_exp_references, tests, "qfloat,exp,reference,precision");
    TEST_RUN_IN_GROUP(test_qf_log_references, tests, "qfloat,log,reference,precision");
    TEST_RUN_IN_GROUP(test_qf_constant_references, tests, "qfloat,constants,reference,precision");
    TEST_RUN_IN_GROUP(test_qf_arithmetic_references, tests, "qfloat,arithmetic,reference,precision");
    TEST_RUN_IN_GROUP(test_qf_transcendental_references, tests, "qfloat,transcendental,reference,precision");
    TEST_RUN_IN_GROUP(test_qf_error_references, tests, "qfloat,error,normal,reference,precision");
    TEST_RUN_IN_GROUP(test_arithmetic_extensions, tests, NULL);
    TEST_RUN_IN_GROUP(test_strings, tests, NULL);
    TEST_RUN_IN_GROUP(test_printf, tests, NULL);
    TEST_RUN_IN_GROUP(test_vsprintf, tests, NULL);
    TEST_RUN_IN_GROUP(test_power, tests, NULL);
    TEST_RUN_IN_GROUP(test_trigonometric, tests, NULL);
    TEST_RUN_IN_GROUP(test_hyperbolic, tests, NULL);
    TEST_RUN_IN_GROUP(test_hypotenus, tests, NULL);

    TEST_SECTION("Special Functions");
    TEST_RUN_IN_GROUP(test_qf_sgn, tests, "qfloat,signal,sgn");
    TEST_RUN_IN_GROUP(test_gamma_erf_erfc_erfinv_erfcinv_digamma, tests, NULL);
    TEST_RUN_IN_GROUP(test_lambert_w, tests, NULL);
    TEST_RUN_IN_GROUP(test_beta_logbeta_binomial_beta_pdf_logbeta_pdf_normal_pdf_cdf_logpdf, tests, NULL);
    TEST_RUN_IN_GROUP(test_gammainc_Ei_E1, tests, NULL);
    TEST_RUN_IN_GROUP(test_bessel_functions, tests, NULL);
    TEST_RUN_IN_GROUP(test_difficult_qfloat_cases, tests, NULL);

    printf(C_YELLOW "\nRunning README examples...\n" C_RESET);
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(test_readme_examples, readme_examples, "qfloat,readme,output");

    printf("\n" C_YELLOW "Done.\n" C_RESET);

    return TESTS_EXIT_CODE();
}
