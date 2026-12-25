/**
 * @file test_qcomplex.c
 * @brief Double-double complex regression suite.
 *
 * Checks value construction, arithmetic, mathematical functions, parsing and output against expected complex
 * behaviour. It exercises the native fixed-precision layer rather than the generic number dispatcher.
 * Database-backed coefficient cases check exact component signs; independent MPC square-root and elementary
 * references cover branch cuts, extreme magnitudes, unequal components and shared real factors.
 *
 * Used by the project test harness for regression verification. Select cases through tests/test_config.json and
 * run suites sequentially; this source is not part of the installed library.
 */

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "qfloat-t.h"
#include "qcomplex-t.h"
#define MARS_QCOMPLEX_INTERNAL_ACCESS
#include "qcomplex/qcomplex_internal.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_random.h"
#define MARS_TEST_QCOMPLEX_README_INTERNAL_ACCESS
#include "test_qcomplex_readme.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);
static int qcomplex_validity_equal(const void *got_input, const void *want_input, void *ctx);
static int qfloat_validity_equal(const void *got_input, const void *want_input, void *ctx);
static int qcomplex_validity_format(const void *value, test_text_t *out, void *ctx);
static int qfloat_validity_format(const void *value, test_text_t *out, void *ctx);
static bool test_qcomplex_suite_setup(void);
static bool test_assert_qcomplex_close_tol(const char *label, qcomplex_t got, qcomplex_t want, double tol,
                                           int relative_mode, const char *file, int line);
static bool test_assert_qfloat_close_tol(const char *label, qfloat_t got, qfloat_t want, double tol,
                                         const char *file, int line);

static const double qcomplex_default_tol = 1e-28;
static const double qfloat_default_tol = 1e-28;
static const test_validity_contract_t qcomplex_default_contract = TEST_VALIDITY_CONTRACT(
    "qcomplex-close", qcomplex_validity_equal, qcomplex_validity_format, (void *)&qcomplex_default_tol);
static const test_validity_contract_t qfloat_default_contract = TEST_VALIDITY_CONTRACT(
    "qcomplex-qfloat-close", qfloat_validity_equal, qfloat_validity_format, (void *)&qfloat_default_tol);

TEST_SUITE_SETUP(test_qcomplex_suite_setup);

/* ------------------------------------------------------------------ helpers */

static void print_qc(const char *label, qcomplex_t z)
{
    string_t *text = qc_to_string(z);
    printf("    %s = %s\n", label, text ? string_c_str(text) : "<qcomplex format failed>");
    string_free(text);
    fflush(stdout);
}

static int qcomplex_validity_equal(const void *got_input, const void *want_input, void *ctx)
{
    const qcomplex_t *got = (const qcomplex_t *)got_input;
    const qcomplex_t *want = (const qcomplex_t *)want_input;
    const double *ctx_values = (const double *)ctx;
    const double tol = ctx_values ? ctx_values[0] : 1e-28;
    const int relative_mode = ctx_values ? ((int)ctx_values[1] != 0) : 0;

    if (qc_eq(*got, *want))
        return 1;

    if (relative_mode) {
        qcomplex_t one = qc_make(qf_from_double(1.0), qf_from_double(0.0));
        return qf_to_double(qc_abs(qc_sub(qc_div(*got, *want), one))) < tol;
    }

    return qf_to_double(qc_abs(qc_sub(*got, *want))) < tol;
}

static int qfloat_validity_equal(const void *got_input, const void *want_input, void *ctx)
{
    const qfloat_t *got = (const qfloat_t *)got_input;
    const qfloat_t *want = (const qfloat_t *)want_input;
    const double tol = ctx ? *(const double *)ctx : 1e-28;

    return qf_eq(*got, *want) || qf_to_double(qf_abs(qf_sub(*got, *want))) < tol;
}

static int qcomplex_validity_format(const void *value, test_text_t *out, void *ctx)
{
    int needed;
    char *text;

    (void)ctx;
    if (!out)
        return -1;

    needed = qc_sprintf(NULL, 0u, "%z", *(const qcomplex_t *)value);
    if (needed < 0)
        return test_text_append_cstr(out, "<qcomplex format failed>");

    text = malloc((size_t)needed + 1u);
    if (!text)
        return -1;

    if (qc_sprintf(text, (size_t)needed + 1u, "%z", *(const qcomplex_t *)value) < 0 ||
        test_text_append_cstr(out, text) != 0) {
        free(text);
        return -1;
    }

    free(text);
    return 0;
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

static bool test_qcomplex_suite_setup(void)
{
    test_register_validity_checker("qcomplex-close", &qcomplex_default_contract);
    test_register_validity_checker("qcomplex-qfloat-close", &qfloat_default_contract);
    return TEST_REQUIRE_VALIDITY_CHECKER("qcomplex-close") && TEST_REQUIRE_VALIDITY_CHECKER("qcomplex-qfloat-close");
}

static bool test_assert_qcomplex_close_tol(const char *label, qcomplex_t got, qcomplex_t want, double tol,
                                           int relative_mode, const char *file, int line)
{
    const double ctx_values[2] = {tol, (double)relative_mode};
    const test_validity_contract_t contract =
        TEST_VALIDITY_CONTRACT(relative_mode ? "qcomplex-rel-close" : "qcomplex-close", qcomplex_validity_equal,
                               qcomplex_validity_format, (void *)ctx_values);

    if (test_assert_validity(&contract, &got, &want, file, line))
        return true;

    if (label)
        fmt_print("    check    = {label}\n", FMT(label));
    return false;
}

static bool test_assert_qfloat_close_tol(const char *label, qfloat_t got, qfloat_t want, double tol,
                                         const char *file, int line)
{
    const test_validity_contract_t contract =
        TEST_VALIDITY_CONTRACT("qcomplex-qfloat-close", qfloat_validity_equal, qfloat_validity_format, &tol);

    if (test_assert_validity(&contract, &got, &want, file, line))
        return true;

    if (label)
        printf("    check    = %s\n", label);
    return false;
}

static void check_bool(const char *label, int cond)
{
    if (!cond)
        test_mark_failure(__FILE__, __LINE__, label);
    printf(cond ? C_GREEN "  OK: %s\n" C_RESET : C_RED "  FAIL: %s\n" C_RESET, label);
}

#define check_qc(label, got_value, want_value, tol_value)                                                          \
    do {                                                                                                               \
        qcomplex_t test_qc_got__ = (got_value);                                                                        \
        qcomplex_t test_qc_want__ = (want_value);                                                              \
        if (!test_assert_qcomplex_close_tol((label), test_qc_got__, test_qc_want__, (tol_value), 0, __FILE__,      \
                                            __LINE__))                                                                 \
            return;                                                                                                    \
    } while (0)

#define check_qc_rel(label, got_value, want_value, tol_value)                                                      \
    do {                                                                                                               \
        qcomplex_t test_qc_got__ = (got_value);                                                                        \
        qcomplex_t test_qc_want__ = (want_value);                                                              \
        if (!test_assert_qcomplex_close_tol((label), test_qc_got__, test_qc_want__, (tol_value), 1, __FILE__,      \
                                            __LINE__))                                                                 \
            return;                                                                                                    \
    } while (0)

#define check_qf(label, got_value, want_value, tol_value)                                                          \
    do {                                                                                                               \
        qfloat_t test_qf_got__ = (got_value);                                                                          \
        qfloat_t test_qf_want__ = (want_value);                                                                \
        if (!test_assert_qfloat_close_tol((label), test_qf_got__, test_qf_want__, (tol_value), __FILE__,           \
                                          __LINE__))                                                                   \
            return;                                                                                                    \
    } while (0)

static qcomplex_t qcr(double x)
{
    return qc_make(qf_from_double(x), qf_from_double(0.0));
}
static qcomplex_t qci(double y)
{
    return qc_make(qf_from_double(0.0), qf_from_double(y));
}
static qcomplex_t qcz(double x, double y)
{
    return qc_make(qf_from_double(x), qf_from_double(y));
}
static qcomplex_t qcrf(qfloat_t x)
{
    return qc_make(x, qf_from_double(0.0));
}
static qcomplex_t qcrs(const char *x)
{
    return qc_make(qf_from_string(x), qf_from_double(0.0));
}
static qcomplex_t qcis(const char *y)
{
    return qc_make(qf_from_double(0.0), qf_from_string(y));
}
static qcomplex_t qczs(const char *x, const char *y)
{
    return qc_make(qf_from_string(x), qf_from_string(y));
}

/* ====================================================================
   Arithmetic
   ==================================================================== */

static void test_add_sub(void)
{
    printf(C_CYAN "TEST: add/sub\n" C_RESET);

    qcomplex_t a = qcz(3.0, 4.0);
    qcomplex_t b = qcz(1.0, -2.0);

    check_qc("(3+4i)+(1-2i) = 4+2i", qc_add(a, b), qcz(4.0, 2.0), 1e-30);
    check_qc("(3+4i)-(1-2i) = 2+6i", qc_sub(a, b), qcz(2.0, 6.0), 1e-30);
    check_qc("z + (-z) = 0", qc_add(a, qc_neg(a)), qcr(0.0), 1e-30);
}

static void test_mul_div(void)
{
    printf(C_CYAN "TEST: mul/div\n" C_RESET);

    qcomplex_t a = qcz(3.0, 4.0);
    qcomplex_t b = qcz(1.0, -2.0);

    check_qc("(3+4i)*(1-2i) = 11-2i", qc_mul(a, b), qcz(11.0, -2.0), 1e-30);

    qcomplex_t c = qcz(1.0, 2.0);
    check_qc_rel("(3+4i)/(1+2i) = (11-2i)/5", qc_div(a, c), qc_div(qcz(11.0, -2.0), qcr(5.0)), 1e-30);

    qcomplex_t z = qcz(3.0, 4.0);
    check_qc("z * conj(z) = 25 (purely real)", qc_mul(z, qc_conj(z)), qcr(25.0), 1e-30);

    check_qc("z * (1/z) = 1", qc_mul(z, qc_div(qcr(1.0), z)), qcr(1.0), 1e-29);

    check_qc("i² = -1", qc_mul(qci(1.0), qci(1.0)), qcr(-1.0), 1e-30);
}

static void test_conj(void)
{
    printf(C_CYAN "TEST: conj\n" C_RESET);

    qcomplex_t z = qcz(3.0, 4.0);
    check_qc("conj(3+4i) = 3-4i", qc_conj(z), qcz(3.0, -4.0), 1e-30);
    check_qc("conjugate(3+4i) = 3-4i", qc_conjugate(z), qcz(3.0, -4.0), 1e-30);

    qcomplex_t a = qcz(1.5, -2.5);
    qcomplex_t b = qcz(-0.5, 3.0);
    check_qc("conj(a+b) = conj(a)+conj(b)", qc_conj(qc_add(a, b)), qc_add(qc_conj(a), qc_conj(b)), 1e-30);
}

/* ====================================================================
   Magnitude and argument
   ==================================================================== */

static void test_abs_arg(void)
{
    printf(C_CYAN "TEST: abs/arg\n" C_RESET);

    check_qf("|3+4i| = 5", qc_abs(qcz(3.0, 4.0)), qf_from_double(5.0), 1e-30);
    check_qf("|1+i| = sqrt(2)", qc_abs(qcz(1.0, 1.0)), qf_sqrt(qf_from_double(2.0)), 1e-30);
    check_qf("arg(i) = π/2", qc_arg(qci(1.0)), QF_PI_2, 1e-30);
    check_qf("arg(-1) = π", qc_arg(qcr(-1.0)), QF_PI, 1e-30);
    check_qf("arg(-i) = -π/2", qc_arg(qci(-1.0)), qf_neg(QF_PI_2), 1e-30);

    qcomplex_t z = qcz(3.0, 4.0);
    check_qf("|conj(z)| = |z|", qc_abs(qc_conj(z)), qc_abs(z), 1e-30);

    qcomplex_t w = qcz(1.0, 2.0);
    check_qf("|z*w| = |z|*|w|", qc_abs(qc_mul(z, w)), qf_mul(qc_abs(z), qc_abs(w)), 1e-29);
}

/* ====================================================================
   exp and log
   ==================================================================== */

static void test_exp(void)
{
    printf(C_CYAN "TEST: exp\n" C_RESET);

    check_qc("exp(iπ) = -1", qc_exp(qcis("3.14159265358979323846264338327950288419716939937510")), qcr(-1.0), 1e-30);

    check_qc("exp(iπ/2) = i", qc_exp(qcis("1.57079632679489661923132169163975144209858469968755")), qci(1.0), 1e-30);

    check_qc_rel("exp(1) = e", qc_exp(qcr(1.0)), qcrs("2.71828182845904523536028747135266249775724709369996"), 1e-28);

    {
        qcomplex_t z = qczs("1.0", "0.78539816339744830961566084581988");
        qfloat_t e_over_sqrt2 = qf_div(qf_from_string("2.71828182845904523536028747135266"),
                                       qf_from_string("1.41421356237309504880168872420969"));
        qcomplex_t want = qc_make(e_over_sqrt2, e_over_sqrt2);
        check_qc_rel("exp(1+iπ/4) = e/√2 * (1+i)", qc_exp(z), want, 1e-26);
    }

    {
        qcomplex_t a = qcz(0.5, 1.0);
        qcomplex_t b = qcz(0.3, -0.7);
        check_qc_rel("exp(a+b) = exp(a)*exp(b)", qc_exp(qc_add(a, b)), qc_mul(qc_exp(a), qc_exp(b)), 1e-27);
    }
}

static void example_euler_identity(void)
{
    fmt_print(C_CYAN "TEST: README example — Euler's identity\n" C_RESET);

    qcomplex_t z = qc_make(qf_from_double(0.0), QF_PI);
    qcomplex_t r = qc_add(qc_exp(z), qc_make(qf_from_double(1.0), qf_from_double(0.0)));

    fmt_print("    exp(iπ) + 1 = {r:.34q}\n", FMT(r));

    check_qc("exp(iπ)+1 ≈ 0 (QF_PI residual < 2e-19)", r, qcr(0.0), 2e-19);
}

static void test_log(void)
{
    printf(C_CYAN "TEST: log\n" C_RESET);

    check_qc("log(-1) = iπ", qc_log(qcr(-1.0)), qcis("3.14159265358979323846264338327950288419716939937510"), 1e-30);

    check_qc("log(i) = iπ/2", qc_log(qci(1.0)), qcis("1.57079632679489661923132169163975144209858469968755"), 1e-30);

    check_qc("log(e) = 1", qc_log(qcrs("2.71828182845904523536028747135266249775724709369996")), qcr(1.0), 1e-30);

    check_qc("log10(100) = 2", qc_log10(qcr(100.0)), qcr(2.0), 1e-30);
    check_qc("ln(z) aliases log(z)", qc_ln(qcz(0.75, 1.25)), qc_log(qcz(0.75, 1.25)), 1e-30);
    check_qc("lg(z) aliases log10(z)", qc_lg(qcz(0.75, 1.25)), qc_log10(qcz(0.75, 1.25)), 1e-30);

    {
        qcomplex_t z = qcz(0.7, 1.2);
        check_qc("log(exp(z)) = z", qc_log(qc_exp(z)), z, 1e-27);
    }

    {
        qcomplex_t a = qcz(1.5, 0.5);
        qcomplex_t b = qcz(0.8, 1.3);
        check_qc("log(a*b) = log(a)+log(b)", qc_log(qc_mul(a, b)), qc_add(qc_log(a), qc_log(b)), 1e-27);
    }
}

static void test_pow_sqrt(void)
{
    printf(C_CYAN "TEST: pow/sqrt\n" C_RESET);

    check_qc("integer powers accept the minimum int exponent", qc_pow(QC_NEG_ONE, qcr((double)INT_MIN)),
             INT_MIN % 2 == 0 ? QC_ONE : QC_NEG_ONE, 1e-30);

    check_qc("sqrt(-1) = i", qc_sqrt(qcr(-1.0)), qci(1.0), 1e-30);
    check_qc("sqrt(2i) = 1+i", qc_sqrt(qci(2.0)), qcz(1.0, 1.0), 1e-30);

    {
        qcomplex_t z = qcz(3.0, -5.0);
        qcomplex_t sq = qc_sqrt(z);
        check_qc("sqrt(z)² = z", qc_mul(sq, sq), z, 1e-28);
        check_qc("pow(z,2) = z*z", qc_pow(z, qcr(2.0)), qc_mul(z, z), 1e-27);
    }

    check_qc("pow(-1, 0.5) = i", qc_pow(qcr(-1.0), qcr(0.5)), qci(1.0), 1e-30);
    check_qc("cubrt(-8) is the principal complex root", qc_cubrt(qcr(-8.0)),
             qc_make(QF_ONE, qf_sqrt(qf_from_double(3.0))), 1e-28);
    check_qc("root(-4, 2) = 2i", qc_root(qcr(-4.0), 2u), qci(2.0), 1e-28);
    check_qc("root(81, 4) = 3", qc_root(qcr(81.0), 4u), qcr(3.0), 1e-28);
    check_bool("root order one is invalid", qc_isnan(qc_root(qcr(3.0), 1u)));

    {
        qcomplex_t a = qcz(1.5, 0.5);
        qcomplex_t ea = qcz(0.3, 0.1);
        qcomplex_t eb = qcz(0.4, -0.2);
        check_qc_rel("z^a * z^b = z^(a+b)", qc_mul(qc_pow(a, ea), qc_pow(a, eb)), qc_pow(a, qc_add(ea, eb)), 1e-26);
    }
}

/* ====================================================================
   Trigonometric
   ==================================================================== */

static void test_trig(void)
{
    printf(C_CYAN "TEST: trig (sin/cos/tan)\n" C_RESET);

    check_qc("sin(i) = i*sinh(1)", qc_sin(qci(1.0)), qcis("1.17520119364380145688238185059560081515977451151758"),
             1e-29);

    check_qc("cos(i) = cosh(1)", qc_cos(qci(1.0)), qcrs("1.54308063481524377847790562075546200166693062024094"), 1e-29);

    {
        qcomplex_t z = qcz(1.0, 1.0);
        qcomplex_t s = qc_sin(z);
        qcomplex_t c = qc_cos(z);
        check_qc("sin²(1+i)+cos²(1+i) = 1", qc_add(qc_mul(s, s), qc_mul(c, c)), qcr(1.0), 1e-28);
    }

    {
        qcomplex_t z2 = qcz(0.8, 0.6);
        check_qc("sin(-z) = -sin(z)", qc_sin(qc_neg(z2)), qc_neg(qc_sin(z2)), 1e-29);
    }

    {
        qcomplex_t z3 = qcz(0.5, 0.5);
        check_qc("tan(z) = sin(z)/cos(z)", qc_tan(z3), qc_div(qc_sin(z3), qc_cos(z3)), 1e-29);
        check_qc("sec(z) = 1/cos(z)", qc_sec(z3), qc_div(QC_ONE, qc_cos(z3)), 1e-29);
        check_qc("cosec(z) = 1/sin(z)", qc_cosec(z3), qc_div(QC_ONE, qc_sin(z3)), 1e-29);
        check_qc("cot(z) = cos(z)/sin(z)", qc_cot(z3), qc_div(qc_cos(z3), qc_sin(z3)), 1e-29);
    }

    check_qc("atan(i/2) = i*atanh(1/2)", qc_atan(qcz(0.0, 0.5)),
             qcis("0.54930614433405484569762261846126285232374527891137"), 1e-29);

    check_qc("acot(0) = pi/2", qc_acot(qcr(0.0)), qcrs("1.57079632679489661923132169163975144209858469968755"), 1e-29);
    check_bool("asec(0) is NaN", qc_isnan(qc_asec(QC_ZERO)));
    check_bool("acosec(0) is NaN", qc_isnan(qc_acosec(QC_ZERO)));
    check_qc("asec(inf) = pi/2", qc_asec(QC_INF), QC_PI_2, 1e-29);
    check_qc("acosec(inf) = 0", qc_acosec(QC_INF), QC_ZERO, 1e-29);
    check_qc("acot(inf) = 0", qc_acot(QC_INF), QC_ZERO, 1e-29);
    check_qc("acot(-inf) = pi", qc_acot(QC_NINF), QC_PI, 1e-29);

    {
        qcomplex_t z4 = qcz(0.6, 0.4);
        check_qc("asin(sin(z)) = z", qc_asin(qc_sin(z4)), z4, 1e-27);
    }

    check_qc("asin(2) follows upper side of real cut", qc_asin(qcr(2.0)),
             qczs("1.57079632679489661923132169163975144209858469968755",
                  "1.31695789692481670862504634730796844402698197146752"),
             1e-29);
    check_qc("asin(-2) follows upper side of real cut", qc_asin(qcr(-2.0)),
             qczs("-1.57079632679489661923132169163975144209858469968755",
                  "1.31695789692481670862504634730796844402698197146752"),
             1e-29);
    check_qc("acos(2) follows upper side of real cut", qc_acos(qcr(2.0)),
             qczs("0", "-1.31695789692481670862504634730796844402698197146752"), 1e-29);

    {
        qcomplex_t z5 = qcz(0.4, 0.3);
        check_qc("acos(cos(z)) = z", qc_acos(qc_cos(z5)), z5, 1e-27);
    }

    {
        qcomplex_t z6 = qcz(1.4, 0.3);
        check_qc("sec(asec(z)) = z", qc_sec(qc_asec(z6)), z6, 1e-27);
        check_qc("cosec(acosec(z)) = z", qc_cosec(qc_acosec(z6)), z6, 1e-27);
        check_qc("cot(acot(z)) = z", qc_cot(qc_acot(z6)), z6, 1e-27);
    }

    {
        qcomplex_t z7 = qcz(0.5, 0.5);
        qcomplex_t s = qc_sin(z7);
        qcomplex_t c = qc_cos(z7);
        check_qc("versin(z) = 1 - cos(z)", qc_versin(z7), qc_sub(QC_ONE, c), 1e-29);
        check_qc("vercos(z) = 1 + cos(z)", qc_vercos(z7), qc_add(QC_ONE, c), 1e-29);
        check_qc("coversin(z) = 1 - sin(z)", qc_coversin(z7), qc_sub(QC_ONE, s), 1e-29);
        check_qc("covercos(z) = 1 + sin(z)", qc_covercos(z7), qc_add(QC_ONE, s), 1e-29);
        check_qc("haversin(z) = versin(z)/2", qc_haversin(z7), qc_ldexp(qc_versin(z7), -1), 1e-29);
        check_qc("havercos(z) = vercos(z)/2", qc_havercos(z7), qc_ldexp(qc_vercos(z7), -1), 1e-29);
        check_qc("hacoversin(z) = coversin(z)/2", qc_hacoversin(z7), qc_ldexp(qc_coversin(z7), -1), 1e-29);
        check_qc("hacovercos(z) = covercos(z)/2", qc_hacovercos(z7), qc_ldexp(qc_covercos(z7), -1), 1e-29);
    }

    {
        qcomplex_t y = qcz(0.3, 0.2);
        check_qc("versin(arcversin(y)) = y", qc_versin(qc_arcversin(y)), y, 1e-27);
        check_qc("vercos(arcvercos(y)) = y", qc_vercos(qc_arcvercos(y)), y, 1e-27);
        check_qc("coversin(arccoversin(y)) = y", qc_coversin(qc_arccoversin(y)), y, 1e-27);
        check_qc("covercos(arccovercos(y)) = y", qc_covercos(qc_arccovercos(y)), y, 1e-27);
        check_qc("haversin(archaversin(y)) = y", qc_haversin(qc_archaversin(y)), y, 1e-27);
        check_qc("havercos(archavercos(y)) = y", qc_havercos(qc_archavercos(y)), y, 1e-27);
        check_qc("hacoversin(archacoversin(y)) = y", qc_hacoversin(qc_archacoversin(y)), y, 1e-27);
        check_qc("hacovercos(archacovercos(y)) = y", qc_hacovercos(qc_archacovercos(y)), y, 1e-27);
    }

    check_qc("atan2(0,1) = 0", qc_atan2(qcr(0.0), qcr(1.0)), qcr(0.0), 1e-30);
    check_qc("atan2(1,0) = π/2", qc_atan2(qcr(1.0), qcr(0.0)),
             qcrs("1.57079632679489661923132169163975144209858469968755"), 1e-30);
    check_qc("atan2(0,-1) = π", qc_atan2(qcr(0.0), qcr(-1.0)),
             qcrs("3.14159265358979323846264338327950288419716939937510"), 1e-30);
    check_qc("atan2(-1,0) = -π/2", qc_atan2(qcr(-1.0), qcr(0.0)),
             qcrs("-1.57079632679489661923132169163975144209858469968755"), 1e-30);

    {
        qcomplex_t y6 = qcz(0.7, 0.0);
        qcomplex_t x6 = qcz(0.5, 0.0);
        check_qc_rel("atan2(y,x) = atan(y/x) for Re(x)>0", qc_atan2(y6, x6), qc_atan(qc_div(y6, x6)), 1e-29);
    }
}

/* ====================================================================
   Hyperbolic
   ==================================================================== */

static void test_hyperbolic(void)
{
    printf(C_CYAN "TEST: hyperbolic (sinh/cosh/tanh)\n" C_RESET);

    check_qc("sinh(iπ/2) = i", qc_sinh(qcis("1.57079632679489661923132169163975144209858469968755")), qci(1.0), 1e-30);

    check_qc("cosh(iπ) = -1", qc_cosh(qcis("3.14159265358979323846264338327950288419716939937510")), qcr(-1.0), 1e-30);

    check_qc("tanh(iπ/4) = i", qc_tanh(qcis("0.78539816339744830961566084581988")), qci(1.0), 1e-30);

    {
        qcomplex_t z = qcz(0.8, 0.6);
        qcomplex_t ch = qc_cosh(z);
        qcomplex_t sh = qc_sinh(z);
        check_qc("cosh²(z)-sinh²(z) = 1", qc_sub(qc_mul(ch, ch), qc_mul(sh, sh)), qcr(1.0), 1e-28);
        check_qc("tanh(z) = sinh(z)/cosh(z)", qc_tanh(z), qc_div(sh, ch), 1e-29);
        check_qc("sech(z) = 1/cosh(z)", qc_sech(z), qc_div(QC_ONE, ch), 1e-29);
        check_qc("cosech(z) = 1/sinh(z)", qc_cosech(z), qc_div(QC_ONE, sh), 1e-29);
        check_qc("coth(z) = cosh(z)/sinh(z)", qc_coth(z), qc_div(ch, sh), 1e-29);
    }

    {
        qcomplex_t z2 = qcz(0.5, 0.7);
        check_qc("asinh(sinh(z)) = z", qc_asinh(qc_sinh(z2)), z2, 1e-27);
    }

    {
        qcomplex_t z3 = qcz(1.2, 0.3);
        check_qc("acosh(cosh(z)) = z  (Re z > 0)", qc_acosh(qc_cosh(z3)), z3, 1e-27);
    }

    {
        qcomplex_t z4 = qcz(0.3, 0.4);
        check_qc("atanh(tanh(z)) = z", qc_atanh(qc_tanh(z4)), z4, 1e-27);
    }

    {
        qcomplex_t z5 = qcz(1.5, 0.2);
        check_qc("sech(asech(z)) = z", qc_sech(qc_asech(z5)), z5, 1e-27);
        check_qc("cosech(acosech(z)) = z", qc_cosech(qc_acosech(z5)), z5, 1e-27);
        check_qc("coth(acoth(z)) = z", qc_coth(qc_acoth(z5)), z5, 1e-27);
    }

    check_qc("atanh(1/2) = (1/2)ln(3)", qc_atanh(qcr(0.5)),
             qcrs("0.54930614433405484569762261846126285232374527891137"), 1e-30);
}

/* ====================================================================
   erf family
   ==================================================================== */

static void test_erf(void)
{
    printf(C_CYAN "TEST: erf/erfc\n" C_RESET);

    check_qc("erf(0) = 0", qc_erf(qcr(0.0)), qcr(0.0), 1e-30);

    check_qc_rel("erf(1) = 0.84270...", qc_erf(qcr(1.0)), qcrs("0.84270079294971486934122063508260925929606699796630"),
                 1e-27);

    {
        qcomplex_t z = qcr(0.7);
        check_qc("erf(-z) = -erf(z)", qc_erf(qc_neg(z)), qc_neg(qc_erf(z)), 1e-28);
        check_qc("erf(z)+erfc(z) = 1", qc_add(qc_erf(z), qc_erfc(z)), qcr(1.0), 1e-28);
    }

    check_qc("erfc(0) = 1", qc_erfc(qcr(0.0)), qcr(1.0), 1e-30);

    {
        /* complex path */
        qcomplex_t zc = qcz(0.5, 0.3);
        check_qc("erf(-z) = -erf(z) for complex z", qc_erf(qc_neg(zc)), qc_neg(qc_erf(zc)), 1e-24);
        check_qc("erf(z)+erfc(z) = 1 for complex z", qc_add(qc_erf(zc), qc_erfc(zc)), qcr(1.0), 1e-24);
    }
}

static void test_erfinv(void)
{
    printf(C_CYAN "TEST: erfinv/erfcinv\n" C_RESET);

    double xs[] = {0.1, 0.5, 0.9, -0.3, -0.7};
    for (int i = 0; i < 5; i++) {
        qcomplex_t z = qcr(xs[i]);
        qcomplex_t rt = qc_erfinv(qc_erf(z));
        char label[64];
        snprintf(label, sizeof(label), "erfinv(erf(%.1f)) = %.1f", xs[i], xs[i]);
        check_qc(label, rt, z, 1e-26);
    }

    double ys[] = {0.1, 0.5, 0.8};
    for (int i = 0; i < 3; i++) {
        qcomplex_t z = qcr(ys[i]);
        qcomplex_t rt = qc_erfcinv(qc_erfc(z));
        char label[64];
        snprintf(label, sizeof(label), "erfcinv(erfc(%.1f)) = %.1f", ys[i], ys[i]);
        check_qc(label, rt, z, 1e-26);
    }

    {
        qcomplex_t x = qcr(0.6);
        check_qc("erfinv(-x) = -erfinv(x)", qc_erfinv(qc_neg(x)), qc_neg(qc_erfinv(x)), 1e-28);
    }
}

/* ====================================================================
   Gamma family
   ==================================================================== */

static void test_gamma(void)
{
    printf(C_CYAN "TEST: gamma/lgamma\n" C_RESET);

    check_qc("Γ(1) = 1", qc_gamma(qcr(1.0)), qcr(1.0), 1e-30);
    check_qc("Γ(2) = 1", qc_gamma(qcr(2.0)), qcr(1.0), 1e-30);
    check_qc("Γ(3) = 2", qc_gamma(qcr(3.0)), qcr(2.0), 1e-30);

    check_qc_rel("Γ(1/2) = √π", qc_gamma(qcr(0.5)), qcrs("1.77245385090551602729816748334114518279754945612238"),
                 1e-28);

    {
        qcomplex_t z = qcz(1.5, 0.7);
        check_qc_rel("Γ(z+1) = z*Γ(z) at complex z", qc_gamma(qc_add(z, qcr(1.0))), qc_mul(z, qc_gamma(z)), 1e-28);
    }

    {
        qcomplex_t g1i = qc_gamma(qcz(1.0, 1.0));
        qfloat_t abs2 = qf_sqr(qc_abs(g1i));
        qfloat_t pi_over_sinh_pi = qf_div(QF_PI, qf_sinh(QF_PI));
        check_qf("|Γ(1+i)|² = π/sinh(π)", abs2, pi_over_sinh_pi, 1e-28);
    }

    {
        qcomplex_t z3 = qcr(1.0 / 3.0);
        qfloat_t sin_pi_3 = qf_sin(qf_div(QF_PI, qf_from_double(3.0)));
        qcomplex_t rhs3 = qcrf(qf_div(QF_PI, sin_pi_3));
        check_qc_rel("Γ(z)*Γ(1-z) = π/sin(πz) at z=1/3", qc_mul(qc_gamma(z3), qc_gamma(qc_sub(qcr(1.0), z3))), rhs3,
                     1e-16);
    }

    {
        qcomplex_t z4 = qcz(2.5, 0.8);
        check_qc_rel("exp(lgamma(z)) = gamma(z)", qc_exp(qc_lgamma(z4)), qc_gamma(z4), 1e-25);
    }
}

static void test_digamma(void)
{
    printf(C_CYAN "TEST: digamma/trigamma/tetragamma\n" C_RESET);

    check_qc("ψ(1) = -γ", qc_digamma(qcr(1.0)), qcrs("-0.57721566490153286060651209008240243104215933593992"), 1e-29);

    {
        qcomplex_t z = qcz(2.0, 1.0);
        check_qc("ψ(z+1) = ψ(z) + 1/z", qc_digamma(qc_add(z, qcr(1.0))), qc_add(qc_digamma(z), qc_div(qcr(1.0), z)),
                 1e-26);
    }

    {
        qcomplex_t z2 = qcz(1.5, 0.5);
        check_qc("ψ₁(z+1) = ψ₁(z) - 1/z²", qc_trigamma(qc_add(z2, qcr(1.0))),
                 qc_sub(qc_trigamma(z2), qc_div(qcr(1.0), qc_mul(z2, z2))), 1e-25);
    }

    {
        /* The ordinary tetragamma derivative satisfies ψ''(z+1) = ψ''(z) + 2/z³. */
        qcomplex_t z3 = qcz(2.0, 0.5);
        check_qc("ψ''(z+1) = ψ''(z) + 2/z³", qc_tetragamma(qc_add(z3, qcr(1.0))),
                 qc_add(qc_tetragamma(z3), qc_div(qcr(2.0), qc_mul(z3, qc_mul(z3, z3)))), 1e-24);
    }

    {
        qcomplex_t z = qcz(2.0, 0.25);
        qcomplex_t z4 = qc_mul(qc_mul(z, z), qc_mul(z, z));
        check_qc("ψ₃(z) - ψ₃(z+1) = 6/z⁴", qc_sub(qc_polygamma(3, z), qc_polygamma(3, qc_add(z, qcr(1.0)))),
                 qc_div(qcr(6.0), z4), 1e-22);
    }

    {
        qfloat_t want = qf_sub(qf_div(qf_pow_int(QF_PI, 4), qf_from_double(15.0)), qf_from_double(6.0));
        check_qc("ψ₃(2) real bridge", qc_polygamma(3, qcr(2.0)), qc_make(want, QF_ZERO), 1e-23);
    }

    {
        qfloat_t want = qf_add(qf_pow_int(QF_PI, 4), qf_from_double(96.0));
        check_qc("ψ₃(-1/2) real bridge", qc_polygamma(3, qcr(-0.5)), qc_make(want, QF_ZERO), 1e-22);
    }


    {
        qcomplex_t z = qcz(2.0, 3.0);
        qcomplex_t want = qc_make(qf_from_string("0.798021985146275720622294500724813"),
                                      qf_from_string("-0.113744308052938500215913365857315"));

        check_qc("ζ(2+3i)", qc_zeta(z), want, 1e-29);
        check_qc("ζ(3) real bridge", qc_zeta(qcr(3.0)),
                 qcrs("1.2020569031595942853997381615114499907649862923405"), 1e-30);
    }

    {
        qcomplex_t s = qcz(2.0, 0.5);
        qcomplex_t a = qcz(1.25, 0.25);
        qcomplex_t recurrence = qc_add(qc_pow(a, qc_neg(s)), qc_zetah(s, qc_add(a, QC_ONE)));

        check_qc("ζ(s,a) = a^-s + ζ(s,a+1)", qc_zetah(s, a), recurrence, 1e-27);
        check_qc("Hurwitz real bridge", qc_zetah(qcr(2.5), qcr(101.0)),
                 qcrs("0.000661687499453171542062211501479711744239330816315948606222019329"), 1e-30);
    }

    /* Exercise zero rising-product factors and the complex endpoint recurrence. */
    for (int order = -2; order <= 2; ++order) {
        qcomplex_t s = qcr((double)order);
        qcomplex_t a = qcz(1.25, 0.25);
        qcomplex_t next = qc_add(a, QC_ONE);
        qcomplex_t power = qc_pow(a, qc_neg(s));

        if (order == 1)
            continue;
        check_qc("Hurwitz integer recurrence", qc_zetah(s, a), qc_add(power, qc_zetah(s, next)), 1e-25);
        check_qc("Hurwitz derivative integer recurrence", qc_zatahp(s, a),
                 qc_sub(qc_zatahp(s, next), qc_mul(qc_log(a), power)), 1e-25);
    }
}

static void test_polylog(void)
{
    printf(C_CYAN "TEST: dilog/polylog/harmonic polynomial\n" C_RESET);

    {
        const qcomplex_t arguments[] = {qcz(1.0, 1.0), qcz(1.0, 4.0),
                                        qc_make(QF_PI, qf_from_double(0.25))};

        for (size_t j = 0u; j < sizeof(arguments) / sizeof(arguments[0]); ++j) {
            qcomplex_t z = arguments[j];
            qcomplex_t iz = qc_make(qf_neg(qc_imag(z)), qc_real(z));
            qcomplex_t difference = qc_sub(qc_dilog(qc_exp(iz)), qc_dilog(qc_exp(qc_neg(iz))));
            qcomplex_t reference = qc_make(qf_mul_double(qc_imag(difference), 0.5),
                                            qf_mul_double(qc_real(difference), -0.5));

            check_qc("Cl2 holomorphic dilogarithm identity", qc_clausen2(z), reference, 1e-27);
            for (unsigned long order = 1ul; order <= 6ul; ++order) {
                qcomplex_t value = qc_clausen(order, z);
                qcomplex_t expected = (order & 1ul) ? value : qc_neg(value);

                check_qc("Clausen complex parity", qc_clausen(order, qc_neg(z)), expected, 1e-26);
                check_qc("Clausen conjugation", qc_clausen(order, qc_conj(z)), qc_conj(value), 1e-26);
                check_qc("Clausen complex periodicity", qc_clausen(order, qc_add(z, qc_make(QF_2PI, QF_ZERO))),
                         value, 1e-26);
                {
                    qcomplex_t h = qcr(1e-8);
                    qcomplex_t derivative = qc_div(qc_sub(qc_clausen(order, qc_add(z, h)),
                                                         qc_clausen(order, qc_sub(z, h))), qcr(2e-8));
                    qcomplex_t want = order == 1ul ? qc_mul(qcr(0.5), qc_cot(qc_mul(qcr(0.5), z)))
                                                   : qc_clausen(order - 1ul, z);

                    check_qc("Clausen holomorphic derivative", derivative, (order & 1ul) ? qc_neg(want) : want, 1e-14);
                }
            }
        }
        check_qc("Cl1 central branch", qc_clausen(1ul, qcz(1.0, 1.0)),
                 qc_neg(qc_log(qc_mul(qcr(2.0), qc_sin(qcz(0.5, 0.5))))), 1e-29);
        check_qc("Cl2 real bridge", qc_clausen2(qcr(-1.0)), qc_make(qf_clausen2(qf_neg(QF_ONE)), QF_ZERO), 1e-30);
        TEST_ASSERT_TRUE(qc_isnan(qc_clausen(0ul, QC_ONE)), "Clausen order zero is undefined");
        TEST_ASSERT_TRUE(qc_isnan(qc_clausen2(qcz(0.0, 1.0))), "Clausen excludes the nonreal branch cut");
        TEST_ASSERT_TRUE(qc_isnan(qc_clausen2(qc_make(QF_2PI, QF_ONE))), "Clausen excludes translated cuts");
        TEST_ASSERT_TRUE(qc_isnan(qc_clausen2(QC_NAN)), "Clausen NaN propagates");
    }

    {
        qcomplex_t want = qc_make(qf_neg(qf_div(qf_sqr(QF_PI), qf_from_double(12.0))), QF_ZERO);

        check_qc("Li₂(-1) = -pi²/12", qc_dilog(qcr(-1.0)), want, 1e-28);
        check_qc("polylog(2, -1) = -pi²/12", qc_polylog(qcr(2.0), qcr(-1.0)), want, 1e-28);
    }

    {
        qfloat_t log2 = qf_log(qf_from_double(2.0));
        qfloat_t want =
            qf_sub(qf_div(qf_sqr(QF_PI), qf_from_double(12.0)), qf_div(qf_sqr(log2), qf_from_double(2.0)));

        check_qc("Li₂(1/2) = pi²/12 - log(2)²/2", qc_dilog(qcr(0.5)), qc_make(want, QF_ZERO), 1e-27);
        check_qc("polylog(2, 1/2) = Li₂(1/2)", qc_polylog(qcr(2.0), qcr(0.5)), qc_make(want, QF_ZERO), 1e-27);
        check_qc("LerchPhi(1/2,2,1) = 2 Li₂(1/2)", qc_lerch_phi(qcr(0.5), qcr(2.0), QC_ONE),
                 qc_make(qf_mul_double(want, 2.0), QF_ZERO), 1e-27);
        check_qc("q-digamma recurrence", qc_sub(qc_qdigamma(qcr(0.5), qcr(2.0)),
                                                  qc_qdigamma(qcr(0.5), QC_ONE)),
                 qcrs("0.69314718055994530941723212145817656807550013436026"), 1e-29);
    }

    {
        qcomplex_t z = qcz(0.2, 0.1);
        qcomplex_t one_minus_z = qc_sub(QC_ONE, z);

        check_qc("Li₁(z) = -log(1-z)", qc_polylog1(z), qc_neg(qc_log(one_minus_z)), 1e-27);
        check_qc("polylog(1, z) = -log(1-z)", qc_polylog(QC_ONE, z), qc_neg(qc_log(one_minus_z)), 1e-27);
        check_qc("polylog(0, z) = z/(1-z)", qc_polylog(QC_ZERO, z), qc_div(z, one_minus_z), 1e-27);
    }

    check_qc("H_2(i) = -1/2 + i", qc_harmonic_poly(2ul, QC_I), qcz(-0.5, 1.0), 1e-30);

    {
        qcomplex_t got = qc_appell_F1(QC_ONE, QC_ONE, QC_ONE, qcr(2.0), qc_make(qf_from_string("0.1"), QF_ZERO),
                                      qc_make(qf_from_string("0.2"), QF_ZERO));
        qcomplex_t want =
            qc_make(qf_from_string("1.1778303565638345453879410947052170506848071256473314110734863879480772052813379"),
                    QF_ZERO);

        check_qc("appell_F1(1,1,1,2,0.1,0.2)", got, want, 1e-27);
    }

    {
        qcomplex_t z = qcz(0.2, 0.1);
        qcomplex_t upper = qcz(1.25, -0.2);
        qcomplex_t b[] = {qcz(0.5, 0.1), qcr(1.5)};
        qcomplex_t variables[] = {qcz(0.1, 0.05), qcr(0.2)};
        qcomplex_t want = QC_ONE;

        check_qc("0F0(z) = exp(z)", qc_hypergeometric_pFq(NULL, 0u, NULL, 0u, z), qc_exp(z), 1e-27);
        for (size_t i = 0u; i < 2u; ++i) {
            want = qc_mul(want, qc_pow(qc_sub(QC_ONE, variables[i]), qc_neg(b[i])));
        }
        check_qc("Lauricella FD(a;b;a;x) product identity", qc_lauricella_F(upper, b, upper, variables, 2u), want,
                 1e-26);
        check_qc("Appell F1 is Lauricella FD in two variables",
                 qc_appell_F1(upper, b[0], b[1], upper, variables[0], variables[1]),
                 qc_lauricella_F(upper, b, upper, variables, 2u), 1e-29);
    }

    {
        qcomplex_t a = qcr(1.25);
        qcomplex_t b = qcr(0.5);
        qcomplex_t variable = qcr(0.96);
        qcomplex_t want = qc_pow(qc_sub(QC_ONE, variable), qc_neg(b));

        check_qc("Lauricella dynamically converges near |x| = 1", qc_lauricella_F(a, &b, a, &variable, 1u), want,
                 1e-26);
    }
}

static void test_gammainv(void)
{
    printf(C_CYAN "TEST: gammainv\n" C_RESET);

    double xs[] = {1.0, 3.0, 4.0, 2.5};
    const double expected[] = {2.0, 3.0, 4.0, 2.5};
    for (int i = 0; i < 4; i++) {
        qcomplex_t z = qcr(xs[i]);
        qcomplex_t got = qc_gammainv(qc_gamma(z));
        char label[64];
        snprintf(label, sizeof(label), "gammainv(Γ(%.1f)) = %.1f", xs[i], expected[i]);
        check_qc(label, got, qcr(expected[i]), 1e-26);
    }

    {
        qcomplex_t z = qcz(2.5, 0.3);
        check_qc("gammainv(Γ(2.5+0.3i)) = 2.5+0.3i", qc_gammainv(qc_gamma(z)), z, 1e-25);
    }
}

/* ====================================================================
   Beta and related
   ==================================================================== */

static void test_beta(void)
{
    printf(C_CYAN "TEST: beta/logbeta/binomial\n" C_RESET);

    check_qc("B(1,1) = 1", qc_beta(qcr(1.0), qcr(1.0)), qcr(1.0), 1e-30);

    check_qc_rel("B(2,3) = 1/12", qc_beta(qcr(2.0), qcr(3.0)), qcrs("0.083333333333333333333333333333333"), 1e-28);

    {
        qcomplex_t a = qcz(1.5, 0.5);
        qcomplex_t b = qcz(2.0, -0.3);
        check_qc_rel("B(a,b) = B(b,a)", qc_beta(a, b), qc_beta(b, a), 1e-27);
    }

    {
        qcomplex_t a2 = qcz(1.2, 0.4);
        qcomplex_t b2 = qcz(0.8, 0.2);
        check_qc_rel("exp(logbeta(a,b)) = beta(a,b)", qc_beta(a2, b2), qc_exp(qc_logbeta(a2, b2)), 1e-26);
    }

    check_qc("C(5,2) = 10", qc_binomial(qcr(5.0), qcr(2.0)), qcr(10.0), 1e-28);

    /* beta_pdf(x,a,b) = x^(a-1)*(1-x)^(b-1)/B(a,b) */
    check_qc("beta_pdf(0.5,1,1) = 1", qc_beta_pdf(qcr(0.5), qcr(1.0), qcr(1.0)), qcr(1.0), 1e-29);
    check_qc("beta_pdf(0.5,2,2) = 1.5", qc_beta_pdf(qcr(0.5), qcr(2.0), qcr(2.0)), qcr(1.5), 1e-29);

    {
        qcomplex_t x2 = qcr(0.3);
        qcomplex_t a2 = qcr(2.5);
        qcomplex_t b2 = qcr(1.5);
        check_qc_rel("exp(logbeta_pdf(x,a,b)) = beta_pdf(x,a,b)", qc_beta_pdf(x2, a2, b2),
                     qc_exp(qc_logbeta_pdf(x2, a2, b2)), 1e-28);
    }
}

/* ====================================================================
   Normal distribution
   ==================================================================== */

static void test_normal(void)
{
    printf(C_CYAN "TEST: normal (pdf/cdf/logpdf)\n" C_RESET);

    /* φ(0) = 1/√(2π) */
    check_qc_rel("normal_pdf(0) = 1/√(2π)", qc_normal_pdf(qcr(0.0)),
                 qcrs("0.39894228040143267793994605993438186847585863116494"), 1e-28);

    /* symmetry */
    {
        qcomplex_t z = qcr(1.5);
        check_qc("normal_pdf(-z) = normal_pdf(z)", qc_normal_pdf(qc_neg(z)), qc_normal_pdf(z), 1e-29);
    }

    /* logpdf consistency */
    {
        qcomplex_t z = qcr(0.8);
        check_qc_rel("exp(normal_logpdf(z)) = normal_pdf(z)", qc_exp(qc_normal_logpdf(z)), qc_normal_pdf(z), 1e-28);
    }

    /* ln φ(0) = -½ ln(2π) */
    check_qc_rel("normal_logpdf(0) = -½ln(2π)", qc_normal_logpdf(qcr(0.0)),
                 qcrs("-0.91893853320467274178032973640561763986139747363778"), 1e-28);

    /* Φ(0) = 0.5 */
    check_qc("normal_cdf(0) = 0.5", qc_normal_cdf(qcr(0.0)), qcr(0.5), 1e-29);

    /* Φ(-z) + Φ(z) = 1 */
    {
        qcomplex_t z = qcr(1.2);
        check_qc("normal_cdf(-z) + normal_cdf(z) = 1", qc_add(qc_normal_cdf(qc_neg(z)), qc_normal_cdf(z)), qcr(1.0),
                 1e-29);
    }

    /* Φ(z) = (1 + erf(z/√2)) / 2 */
    {
        qcomplex_t z = qcr(0.7);
        qcomplex_t sqrt2 = qcrs("1.41421356237309504880168872420969807856967187537694");
        qcomplex_t rhs = qc_ldexp(qc_add(qcr(1.0), qc_erf(qc_div(z, sqrt2))), -1);
        check_qc_rel("normal_cdf(z) = (1+erf(z/√2))/2", qc_normal_cdf(z), rhs, 1e-28);
    }
}

/* ====================================================================
   Product log (Lambert W)
   ==================================================================== */

static void test_productlog(void)
{
    printf(C_CYAN "TEST: productlog (Lambert W)\n" C_RESET);

    check_qc("W(0) = 0", qc_productlog(qcr(0.0)), qcr(0.0), 1e-30);

    check_qc("W(e) = 1", qc_productlog(qcrs("2.71828182845904523536028747135266249775724709369996")), qcr(1.0), 1e-26);

    double zs[] = {1.0, 2.0, 5.0, 0.5, 10.0};
    for (int i = 0; i < 5; i++) {
        qcomplex_t z = qcr(zs[i]);
        qcomplex_t w = qc_productlog(z);
        char label[64];
        snprintf(label, sizeof(label), "W(%.1f)*exp(W(%.1f)) = %.1f", zs[i], zs[i], zs[i]);
        check_qc_rel(label, qc_mul(w, qc_exp(w)), z, 1e-25);
    }

    {
        qcomplex_t zc = qcz(1.0, 1.0);
        qcomplex_t wc = qc_productlog(zc);
        check_qc_rel("W(1+i)*exp(W(1+i)) = 1+i", qc_mul(wc, qc_exp(wc)), zc, 1e-24);
    }
}

static void test_lambert_wm1(void)
{
    printf(C_CYAN "TEST: lambert_Wm1 (complex branch)\n" C_RESET);

    check_qc("W_-1(-0.2) matches real branch", qc_lambert_Wm1(qcr(-0.2)), qcrf(qf_lambert_Wm1(qf_from_double(-0.2))),
             1e-28);

    {
        qcomplex_t z = qcz(-0.2, -0.1);
        qcomplex_t w = qc_lambert_Wm1(z);
        qcomplex_t w0 = qc_productlog(z);

        check_qc_rel("W_-1(-0.2-0.1i) * exp(W_-1(-0.2-0.1i)) = -0.2-0.1i", qc_mul(w, qc_exp(w)), z, 1e-24);
        check_bool("W_-1(-0.2-0.1i) is distinct from W0", qf_gt(qc_abs(qc_sub(w, w0)), qf_from_double(1e-8)));
        check_bool("W_-1(-0.2-0.1i) has negative imaginary part", qf_lt(qc_imag(w), qf_from_double(0.0)));
    }
}

static void test_lambert_wn(void)
{
    printf(C_CYAN "TEST: lambert_Wn (integer complex branch)\n" C_RESET);

    {
        qcomplex_t z = qcz(-2.0, 0.25);
        qcomplex_t w = qc_lambert_Wn(2, z);
        qcomplex_t w0 = qc_productlog(z);

        check_qc_rel("W_2(-2+0.25i) * exp(W_2(-2+0.25i)) = -2+0.25i", qc_mul(w, qc_exp(w)), z, 1e-24);
        check_bool("W_2(-2+0.25i) is distinct from W0", qf_gt(qc_abs(qc_sub(w, w0)), qf_from_double(1e-8)));
    }

    check_qc("W_n branch 0 delegates to W0", qc_lambert_Wn(0, qcz(1.0, 0.5)), qc_productlog(qcz(1.0, 0.5)), 1e-28);
    check_qc("W_n branch -1 delegates to W_-1", qc_lambert_Wn(-1, qcz(-0.2, -0.1)), qc_lambert_Wm1(qcz(-0.2, -0.1)),
             1e-28);
}

/* ====================================================================
   Incomplete gamma
   ==================================================================== */

static void test_gammainc(void)
{
    printf(C_CYAN "TEST: gammainc (lower/upper/P/Q)\n" C_RESET);

    double xs[] = {0.5, 1.0, 2.0, 5.0};
    for (int i = 0; i < 4; i++) {
        qcomplex_t s = qcr(1.0);
        qcomplex_t x = qcr(xs[i]);
        qcomplex_t exp_val = qc_sub(qcr(1.0), qc_exp(qc_neg(x)));
        char label[64];
        snprintf(label, sizeof(label), "γ(1, %.1f) = 1-exp(-%.1f)", xs[i], xs[i]);
        check_qc(label, qc_gammainc_lower(s, x), exp_val, 1e-26);
    }

    {
        qcomplex_t s2 = qcr(2.0);
        qcomplex_t x2 = qcr(1.5);
        check_qc("P(s,x) + Q(s,x) = 1", qc_add(qc_gammainc_P(s2, x2), qc_gammainc_Q(s2, x2)), qcr(1.0), 1e-26);
    }

    {
        qcomplex_t s3 = qcr(2.5);
        qcomplex_t x3 = qcr(1.0);
        check_qc_rel("γ(s,x) + Γ(s,x) = Γ(s)", qc_add(qc_gammainc_lower(s3, x3), qc_gammainc_upper(s3, x3)),
                     qc_gamma(s3), 1e-26);
    }
}

/* ====================================================================
   Exponential integrals
   ==================================================================== */

static void test_Ei_E1(void)
{
    printf(C_CYAN "TEST: ei/e1\n" C_RESET);

    check_qc_rel("Ei(1) = 1.89511...", qc_Ei(qcr(1.0)), qcrs("1.89511781635593675546652093433163253689966848312547"),
                 1e-26);

    check_qc_rel("E1(1) = 0.21938...", qc_E1(qcr(1.0)), qcrs("0.21938393439552027367716377546049389941229571528030"),
                 1e-26);
    /* Principal E1(i) = -Ci(1) + i*(Si(1)-pi/2), and reflection below the cut. */
    qcomplex_t e1_i = qc_make(qf_from_string("-0.33740392290096813466264620388915"),
                             qf_from_string("-0.62471325642771360428996837781657"));
    check_qc_rel("E1(i) principal branch", qc_E1(qcz(0.0, 1.0)), e1_i, 1e-26);
    check_qc_rel("E1(-i) conjugate branch", qc_E1(qcz(0.0, -1.0)), qc_conj(e1_i), 1e-26);

    double zs[] = {0.5, 1.0, 2.0};
    for (int i = 0; i < 3; i++) {
        qcomplex_t z = qcr(zs[i]);
        char label[64];
        snprintf(label, sizeof(label), "E1(%.1f) = -Ei(-%.1f)", zs[i], zs[i]);
        check_qc_rel(label, qc_E1(z), qc_neg(qc_Ei(qc_neg(z))), 1e-27);
    }

    check_bool("Ei monotone on positive real axis", qf_gt(qc_abs(qc_Ei(qcr(2.0))), qc_abs(qc_Ei(qcr(1.0)))));

    {
        qcomplex_t z = qcz(2.0, 0.5);

        check_qc_rel("Li(z) = Ei(log(z))", qc_Li(z), qc_Ei(qc_log(z)), 1e-27);
    }

    {
        qcomplex_t zc = qcz(1.0, 0.5);
        qcomplex_t e1c = qc_E1(zc);
        check_bool("E1(1+0.5i) is finite", !qc_isnan(e1c) && !qc_isinf(e1c));
    }
}

/* ====================================================================
   Difficult identities and branch cases
   ==================================================================== */

static void test_difficult_cases(void)
{
    printf(C_CYAN "TEST: difficult identities / branch cases\n" C_RESET);

    check_qc("log(-1 + 1e-20i) = iπ", qc_log(qczs("-1", "1e-20")),
             qcis("3.14159265358979323846264338327950288419716939937510"), 1e-26);

    check_qc("log(-1 - 1e-20i) = -iπ", qc_log(qczs("-1", "-1e-20")),
             qc_neg(qcis("3.14159265358979323846264338327950288419716939937510")), 1e-26);

    {
        qcomplex_t z = qcz(0.75, 1.25);
        check_qc("exp(log(0.75+1.25i)) = 0.75+1.25i", qc_exp(qc_log(z)), z, 1e-24);
    }

    {
        qcomplex_t z = qcz(1.0, 1.0);
        qcomplex_t w = qc_productlog(z);
        check_qc_rel("productlog(1+i) * exp(productlog(1+i)) = 1+i", qc_mul(w, qc_exp(w)), z, 1e-24);
    }

    {
        qcomplex_t z = qcz(1.5, 0.7);
        check_qc_rel("exp(lgamma(1.5+0.7i)) = gamma(1.5+0.7i)", qc_exp(qc_lgamma(z)), qc_gamma(z), 1e-24);
    }
}

/* ====================================================================
   Utility
   ==================================================================== */

static void test_utility(void)
{
    printf(C_CYAN "TEST: utility (ldexp/floor/hypot)\n" C_RESET);

    qcomplex_t z = qcz(3.0, 5.0);
    check_qc("ldexp(3+5i, 2) = 12+20i", qc_ldexp(z, 2), qcz(12.0, 20.0), 1e-30);
    check_qc("ldexp(3+5i, -1) = 1.5+2.5i", qc_ldexp(z, -1), qcz(1.5, 2.5), 1e-30);
    check_qc("floor(3.7 - 2.1i) = 3 - 3i", qc_floor(qcz(3.7, -2.1)), qcz(3.0, -3.0), 1e-30);
    check_qc("round(2.5 - 1.5i) = 3 - 2i", qc_round(qcz(2.5, -1.5)), qcz(3.0, -2.0), 1e-30);
    check_qc("roundn coordinates", qc_roundn(qcz(125.0, -15.0), -1), qcz(130.0, -20.0), 1e-30);
    check_qc("rounds coordinates", qc_rounds(qcz(1250.0, -125.0), 2u), qcz(1300.0, -130.0), 1e-30);
    check_qc("round(2.49 - 1.49i) = 2 - i", qc_round(qcz(2.49, -1.49)), qcz(2.0, -1.0), 1e-30);
    check_qc("hypot(3, 4) = 5", qc_hypot(qcr(3.0), qcr(4.0)), qcr(5.0), 1e-30);

    {
        qcomplex_t x2 = qcz(1.0, 2.0);
        qcomplex_t y2 = qcz(3.0, -1.0);
        qfloat_t h2_ref = qf_sqrt(qf_add(qf_sqr(qc_abs(x2)), qf_sqr(qc_abs(y2))));
        check_qf("hypot agrees with sqrt(|x|²+|y|²)", qc_abs(qc_hypot(x2, y2)), h2_ref, 1e-28);
    }
}

/* ====================================================================
   Comparison
   ==================================================================== */

static void test_comparison(void)
{
    printf(C_CYAN "TEST: comparison predicates\n" C_RESET);

    qcomplex_t a = qcz(1.0, 2.0);
    qcomplex_t b = qcz(1.0, 2.0);
    qcomplex_t c = qcz(1.0, 3.0);
    check_bool("qc_eq: equal and unequal", qc_eq(a, b) && !qc_eq(a, c));

    qcomplex_t nan_z = qc_make(qf_from_double(0.0 / 0.0), qf_from_double(0.0));
    check_bool("qc_isnan: NaN detected", qc_isnan(nan_z) && !qc_isnan(a));

    double inf = 1.0 / 0.0;
    qcomplex_t inf_z = qc_make(qf_from_double(inf), qf_from_double(0.0));
    check_bool("qc_isinf: inf detected", qc_isinf(inf_z) && !qc_isinf(a));

    qcomplex_t posinf = qc_make(qf_from_double(inf), qf_from_double(0.0));
    qcomplex_t neginf = qc_make(qf_from_double(-inf), qf_from_double(0.0));
    check_bool("qc_isposinf", qc_isposinf(posinf) && !qc_isposinf(neginf));
    check_bool("qc_isneginf", qc_isneginf(neginf) && !qc_isneginf(posinf));
}

/* ====================================================================
   Polar form
   ==================================================================== */

static void test_polar(void)
{
    printf(C_CYAN "TEST: qc_from_polar / qc_to_polar\n" C_RESET);

    /* from_polar then to_polar round-trips */
    {
        qfloat_t r = qf_from_double(5.0);
        qfloat_t theta = QF_PI_2;
        qcomplex_t z = qc_from_polar(r, theta);
        check_qc("from_polar(5, π/2) = 5i", z, qcz(0.0, 5.0), 1e-28);
    }
    {
        qfloat_t r = qf_from_double(1.0);
        qfloat_t theta = QF_PI;
        qcomplex_t z = qc_from_polar(r, theta);
        check_qc("from_polar(1, π) = -1", z, qcr(-1.0), 1e-28);
    }
    {
        qfloat_t r = qf_from_double(2.0);
        qfloat_t theta = qf_from_double(0.0);
        qcomplex_t z = qc_from_polar(r, theta);
        check_qc("from_polar(2, 0) = 2", z, qcr(2.0), 1e-30);
    }
    {
        /* Euler: e^(iπ/4) = (1+i)/√2 */
        qfloat_t r = qf_from_double(1.0);
        qfloat_t theta = qf_ldexp(QF_PI, -2); /* π/4 */
        qcomplex_t z = qc_from_polar(r, theta);
        qfloat_t inv_sqrt2 = qf_div(qf_from_double(1.0), qf_sqrt(qf_from_double(2.0)));
        check_qc("from_polar(1, π/4) = (1+i)/√2", z, qc_make(inv_sqrt2, inv_sqrt2), 1e-28);
    }

    /* to_polar recovers r and theta */
    {
        qcomplex_t z = qcz(3.0, 4.0);
        qfloat_t r, theta;
        qc_to_polar(z, &r, &theta);
        check_qf("to_polar(3+4i): r = 5", r, qf_from_double(5.0), 1e-30);
        check_qf("to_polar(3+4i): theta = atan2(4,3)", theta, qf_atan2(qf_from_double(4.0), qf_from_double(3.0)),
                 1e-30);
    }
    {
        qcomplex_t z = qcr(-2.0);
        qfloat_t r, theta;
        qc_to_polar(z, &r, &theta);
        check_qf("to_polar(-2): r = 2", r, qf_from_double(2.0), 1e-30);
        check_qf("to_polar(-2): theta = π", theta, QF_PI, 1e-30);
    }

    /* from_polar(to_polar(z)) == z */
    {
        qcomplex_t z = qcz(1.5, -2.5);
        qfloat_t r, theta;
        qc_to_polar(z, &r, &theta);
        check_qc("round-trip: from_polar(to_polar(1.5-2.5i))", qc_from_polar(r, theta), z, 1e-28);
    }
}

/* ====================================================================
   printf (qc_sprintf / qc_vsprintf)
   ==================================================================== */

static void check_str(const char *label, const char *got, const char *want)
{
    int ok = (strcmp(got, want) == 0);
    if (!ok)
        test_mark_failure(__FILE__, __LINE__, label);
    if (ok)
        printf(C_GREEN "  OK: %s\n" C_RESET, label);
    else
        printf(C_RED "  FAIL: %s\n    got      = \"%s\"\n    want = \"%s\"\n" C_RESET, label, got, want);
}

static void test_printf(void)
{
    char buf[512];
    qcomplex_t z35 = qcz(3.0, 5.0);
    qcomplex_t zneg = qcz(3.0, -5.0);
    qcomplex_t pure_im = qci(2.5);
    qcomplex_t pure_re = qcr(-1.0);

    /* Basic fixed %z */
    qc_sprintf(buf, sizeof(buf), "%z", z35);
    check_str("%z basic positive im", buf, "3 + 5i");

    qc_sprintf(buf, sizeof(buf), "%z", zneg);
    check_str("%z negative im", buf, "3 - 5i");

    /* Precision */
    qc_sprintf(buf, sizeof(buf), "%.2z", z35);
    check_str("%.2z precision 2", buf, "3.00 + 5.00i");

    qc_sprintf(buf, sizeof(buf), "%.4z", qcz(1.5, -2.25));
    check_str("%.4z negative im precision 4", buf, "1.5000 - 2.2500i");

    /* Scientific %Z */
    qc_sprintf(buf, sizeof(buf), "%.2Z", z35);
    check_str("%.2Z scientific", buf, "3.00e+0 + 5.00e+0i");

    /* Width and alignment */
    qc_sprintf(buf, sizeof(buf), "%20.2z", z35);
    check_str("%20.2z right-align", buf, "                3.00 +                 5.00i");

    qc_sprintf(buf, sizeof(buf), "%-20.2z|", z35);
    check_str("%-20.2z left-align", buf, "3.00                 + 5.00                i|");

    qc_sprintf(buf, sizeof(buf), "%*.*z/%d", -8, 2, z35, 7);
    check_str("dynamic complex fields consume arguments once", buf, "3.00     + 5.00    i/7");

    qc_sprintf(buf, sizeof(buf), "%*.*Z/%d", 0, 2, z35, 7);
    check_str("dynamic scientific fields consume arguments once", buf, "3.00e+0 + 5.00e+0i/7");

    qc_sprintf(buf, sizeof(buf), "%*.*q/%d", -8, 2, qf_from_double(1.25), 7);
    check_str("dynamic real fields consume arguments once", buf, "1.25    /7");

    qc_sprintf(buf, sizeof(buf), "%.*z", -1, z35);
    check_str("negative dynamic precision retains defaults", buf, "3 + 5i");

    /* Pure imaginary / pure real */
    qc_sprintf(buf, sizeof(buf), "%.1z", pure_im);
    check_str("%.1z pure imaginary", buf, "2.5i");

    qc_sprintf(buf, sizeof(buf), "%.1z", pure_re);
    check_str("%.1z pure real", buf, "-1.0");

    /* %q / %Q passthrough */
    qfloat_t pi = QF_PI;
    qc_sprintf(buf, sizeof(buf), "%.5q", pi);
    char ref[64];
    qf_sprintf(ref, sizeof(ref), "%.5q", pi);
    check_str("%q delegates to qf_sprintf", buf, ref);

    qc_sprintf(buf, sizeof(buf), "%.3Q", pi);
    qf_sprintf(ref, sizeof(ref), "%.3Q", pi);
    check_str("%Q delegates to qf_sprintf", buf, ref);

    /* Standard specifiers */
    qc_sprintf(buf, sizeof(buf), "%d + %s", 42, "hello");
    check_str("%d and %s", buf, "42 + hello");

    qc_sprintf(buf, sizeof(buf), "%.2f", 3.14159);
    check_str("%.2f", buf, "3.14");

    qc_sprintf(buf, sizeof(buf), "%%");
    check_str("%%%%", buf, "%");

    /* Mixed complex and standard in one format */
    qc_sprintf(buf, sizeof(buf), "z=%.2z n=%d", z35, 7);
    check_str("mixed %%z and %%d", buf, "z=3.00 + 5.00i n=7");

    /* Return value: count of characters */
    int n = qc_sprintf(buf, sizeof(buf), "%.1z", z35);
    check_bool("qc_sprintf return value matches strlen", n == (int)strlen(buf));

    /* Dry-run (NULL buffer): count only */
    int n2 = qc_sprintf(NULL, 0, "%.1z", z35);
    check_bool("qc_sprintf dry-run count matches", n == n2);
}

/* ====================================================================
   Test groups
   ==================================================================== */

static void test_arithmetic_group(void)
{
    TEST_RUN_SUBTEST(test_add_sub, NULL);
    TEST_RUN_SUBTEST(test_mul_div, NULL);
    TEST_RUN_SUBTEST(test_conj, NULL);
    TEST_RUN_SUBTEST(test_abs_arg, NULL);
    TEST_RUN_SUBTEST(test_polar, NULL);
}

static void test_elementary_group(void)
{
    TEST_RUN_SUBTEST(test_exp, NULL);
    TEST_RUN_SUBTEST(test_log, NULL);
    TEST_RUN_SUBTEST(test_pow_sqrt, NULL);
}

static void test_trig_group(void)
{
    TEST_RUN_SUBTEST(test_trig, NULL);
    TEST_RUN_SUBTEST(test_hyperbolic, NULL);
}

static void test_cylinder_axis_compatibility(void)
{
    static qcomplex_t (*const functions[])(qcomplex_t, qcomplex_t) = {
        qc_bessel_J, qc_bessel_I, qc_bessel_Y, qc_struve_H, qc_struve_L
    };
    qcomplex_t order = qcz(0.25, 0.375);
    qcomplex_t upper = qcz(-1.25, 0.0), signed_axis = qcz(-1.25, -0.0);
    for (size_t i = 0; i < sizeof functions / sizeof *functions; ++i)
        check_qc("cylinder signed axis retains documented upper bank", functions[i](order, signed_axis),
                 functions[i](order, upper), 1e-28);
    check_qc("Lommel signed axis retains documented upper bank", qc_lommel_S(order, qcr(0.5), signed_axis),
             qc_lommel_S(order, qcr(0.5), upper), 1e-28);
}

static void test_bessel_i(void)
{
    qcomplex_t points[] = {qcz(1.25, 0.75), qcz(-1.25, 0.75), qcz(-1.25, -0.75), qci(3.0)};
    for (size_t k = 0; k < sizeof(points) / sizeof(points[0]); ++k) {
        qcomplex_t z = points[k];
        qcomplex_t scale = qc_sqrt(qc_div(qcr(2.0), qc_mul(qc_make(QF_PI, QF_ZERO), z)));
        check_qc("I_1/2 complex identity", qc_bessel_I(qcr(0.5), z), qc_mul(scale, qc_sinh(z)), 1e-27);
        check_qc("I_-1/2 complex identity", qc_bessel_I(qcr(-0.5), z), qc_mul(scale, qc_cosh(z)), 1e-27);
        check_qc("I_-3 = I_3 at complex argument", qc_bessel_I(qcr(-3.0), z), qc_bessel_I(qcr(3.0), z), 1e-27);
        qcomplex_t nu = qcz(0.25, 0.375);
        qcomplex_t value = qc_bessel_I(nu, z);
        check_qc("Bessel I complex-order conjugation", qc_bessel_I(qc_conj(nu), qc_conj(z)), qc_conj(value), 1e-27);
        check_qc("Bessel I complex-order recurrence",
                 qc_sub(qc_bessel_I(qc_sub(nu, QC_ONE), z), qc_bessel_I(qc_add(nu, QC_ONE), z)),
                 qc_mul(qc_div(qc_mul(qcr(2.0), nu), z), value), 1e-26);
    }
    check_qc("I_0(i) = J_0(1)", qc_bessel_I(QC_ZERO, qci(1.0)),
             qc_make(qf_bessel_J(QF_ZERO, QF_ONE), QF_ZERO), 1e-28);
    qcomplex_t nu = qcz(0.25, 0.375);
    qcomplex_t phase = qc_exp(qc_mul(qci(1.0), qc_mul(qc_make(QF_PI, QF_ZERO), nu)));
    qcomplex_t positive = qc_bessel_I(nu, qcr(1.25));
    check_qc("Bessel I upper bank", qc_bessel_I(nu, qcr(-1.25)), qc_mul(phase, positive), 1e-26);
    check_qc("Bessel I signed zero uses upper bank", qc_bessel_I(nu, qcz(-1.25, -0.0)),
             qc_mul(phase, positive), 1e-26);
    check_qc("Bessel I lower bank limit", qc_bessel_I(nu, qcz(-1.25, -1e-28)), qc_div(positive, phase), 1e-25);
    check_qc("I_0(0) = 1", qc_bessel_I(QC_ZERO, QC_ZERO), QC_ONE, 1e-30);
    check_qc("I_-2(0) = 0", qc_bessel_I(qcr(-2.0), QC_ZERO), QC_ZERO, 1e-30);
    check_qc("complex-order I zero limit", qc_bessel_I(nu, QC_ZERO), QC_ZERO, 1e-30);
    TEST_ASSERT_TRUE(qc_isnan(qc_bessel_I(qci(1.0), QC_ZERO)), "Bessel I oscillatory zero limit rejected");
    TEST_ASSERT_TRUE(qc_isnan(qc_bessel_I(QC_NAN, QC_ONE)), "Bessel I NaN order rejected");
    TEST_ASSERT_TRUE(qc_isnan(qc_bessel_I(qcr(1001.0), QC_ONE)), "Bessel I order range guard");
}

static void test_struve_l(void)
{
    qcomplex_t points[] = {qcz(1.25, 0.75), qcz(-1.25, 0.75), qcz(-1.25, -0.75), qci(3.0)};
    for (size_t k = 0; k < sizeof(points) / sizeof(points[0]); ++k) {
        qcomplex_t z = points[k];
        qcomplex_t scale = qc_sqrt(qc_div(qcr(2.0), qc_mul(qc_make(QF_PI, QF_ZERO), z)));
        check_qc("L_-1/2 complex identity", qc_struve_L(qcr(-0.5), z), qc_mul(scale, qc_sinh(z)), 1e-27);
        check_qc("L_1/2 complex identity", qc_struve_L(qcr(0.5), z),
                 qc_mul(scale, qc_sub(qc_cosh(z), QC_ONE)), 1e-27);
        check_qc("L_-3/2 reciprocal-gamma zero", qc_struve_L(qcr(-1.5), z),
                 qc_mul(scale, qc_sub(qc_cosh(z), qc_div(qc_sinh(z), z))), 1e-27);
        qcomplex_t nu = qcz(0.25, 0.375);
        check_qc("Struve complex-order conjugation", qc_struve_L(qc_conj(nu), qc_conj(z)),
                 qc_conj(qc_struve_L(nu, z)), 1e-27);
    }
    qcomplex_t nu = qcz(0.25, 0.375);
    qcomplex_t phase = qc_exp(qc_mul(qci(1.0), qc_mul(qc_make(QF_PI, QF_ZERO), qc_add(nu, QC_ONE))));
    qcomplex_t positive = qc_struve_L(nu, qcr(1.25));
    check_qc("Struve upper bank", qc_struve_L(nu, qcr(-1.25)), qc_mul(phase, positive), 1e-26);
    check_qc("Struve cut signed zero uses upper bank", qc_struve_L(nu, qcz(-1.25, -0.0)),
             qc_mul(phase, positive), 1e-26);
    check_qc("Struve lower bank limit", qc_struve_L(nu, qcz(-1.25, -1e-28)),
             qc_div(positive, phase), 1e-25);
    check_qc("Struve upper bank limit", qc_struve_L(nu, qcz(-1.25, 1e-28)),
             qc_mul(positive, phase), 1e-25);
    check_qc("complex-order zero limit", qc_struve_L(nu, QC_ZERO), QC_ZERO, 1e-30);
    TEST_ASSERT_TRUE(qc_isnan(qc_struve_L(qcz(-1.0, 1.0), QC_ZERO)), "oscillatory zero limit rejected");
    TEST_ASSERT_TRUE(qc_isnan(qc_struve_L(qcr(-2.0), QC_ZERO)), "divergent zero limit rejected");
    TEST_ASSERT_TRUE(qc_isnan(qc_struve_L(QC_NAN, QC_ONE)), "NaN order rejected");
    TEST_ASSERT_TRUE(qc_isnan(qc_struve_L(qcr(1001.0), QC_ONE)), "order range guard");
}

static void test_struve_h(void)
{
    qcomplex_t points[] = {qcz(1.25, 0.75), qcz(-1.25, 0.75), qcz(-1.25, -0.75), qcz(1.25, -0.75), qci(3.0)};
    for (size_t k = 0; k < sizeof(points) / sizeof(points[0]); ++k) {
        qcomplex_t z = points[k];
        qcomplex_t scale = qc_sqrt(qc_div(qcr(2.0), qc_mul(qc_make(QF_PI, QF_ZERO), z)));
        check_qc("H_-1/2 complex identity", qc_struve_H(qcr(-0.5), z), qc_mul(scale, qc_sin(z)), 1e-27);
        check_qc("H_1/2 complex identity", qc_struve_H(qcr(0.5), z),
                 qc_mul(scale, qc_sub(QC_ONE, qc_cos(z))), 1e-27);
        check_qc("H_-3/2 reciprocal-gamma zero", qc_struve_H(qcr(-1.5), z),
                 qc_mul(scale, qc_sub(qc_cos(z), qc_div(qc_sin(z), z))), 1e-27);
        qcomplex_t nu = qcz(0.25, 0.375);
        check_qc("H complex-order conjugation", qc_struve_H(qc_conj(nu), qc_conj(z)),
                 qc_conj(qc_struve_H(nu, z)), 1e-27);
    }
    qcomplex_t nu = qcz(0.25, 0.375);
    qcomplex_t phase = qc_exp(qc_mul(qci(1.0), qc_mul(qc_make(QF_PI, QF_ZERO), qc_add(nu, QC_ONE))));
    qcomplex_t positive = qc_struve_H(nu, qcr(1.25));
    check_qc("H upper bank", qc_struve_H(nu, qcr(-1.25)), qc_mul(phase, positive), 1e-26);
    check_qc("H signed zero uses upper bank", qc_struve_H(nu, qcz(-1.25, -0.0)),
             qc_mul(phase, positive), 1e-26);
    check_qc("H lower bank limit", qc_struve_H(nu, qcz(-1.25, -1e-28)), qc_div(positive, phase), 1e-25);
    check_qc("H upper bank limit", qc_struve_H(nu, qcz(-1.25, 1e-28)), qc_mul(phase, positive), 1e-25);
    check_qc("H_0(i) = i L_0(1)", qc_struve_H(QC_ZERO, qci(1.0)),
             qc_mul(qci(1.0), qc_struve_L(QC_ZERO, QC_ONE)), 1e-28);
    check_qc("H complex-order zero limit", qc_struve_H(nu, QC_ZERO), QC_ZERO, 1e-30);
    TEST_ASSERT_TRUE(qc_isnan(qc_struve_H(qcz(-1.0, 1.0), QC_ZERO)), "H oscillatory zero limit rejected");
    TEST_ASSERT_TRUE(qc_isnan(qc_struve_H(qcr(-2.0), QC_ZERO)), "H divergent zero limit rejected");
    TEST_ASSERT_TRUE(qc_isnan(qc_struve_H(QC_NAN, QC_ONE)), "H NaN order rejected");
    TEST_ASSERT_TRUE(qc_isnan(qc_struve_H(qcr(1001.0), QC_ONE)), "H order range guard");
}

static void example_struve_h(void)
{
    /* README example: ordinary Struve H (docs/qcomplex.md). */
    qcomplex_t ordinary = qc_struve_H(QC_ZERO, QC_ONE);
    fmt_print("H_0(1) = {ordinary:.15q}\n", FMT(ordinary));
    char output[80];
    qc_sprintf(output, sizeof(output), "H_0(1) = %.15z", ordinary);
    TEST_ASSERT_TRUE(strcmp(output, "H_0(1) = 0.568656627048288") == 0, "Struve H README output");
}

static void example_struve_l(void)
{
    /* README example: modified Struve L (docs/qcomplex.md). */
    qcomplex_t value = qc_struve_L(QC_ZERO, QC_ONE);
    fmt_print("L_0(1) = {value:.16q}\n", FMT(value));
    char output[80];
    qc_sprintf(output, sizeof(output), "L_0(1) = %.16z", value);
    TEST_ASSERT_TRUE(strcmp(output, "L_0(1) = 0.7102431859378909") == 0, "Struve L README output");
}

static void example_bessel_i(void)
{
    /* README example: modified Bessel I (docs/qcomplex.md). */
    qcomplex_t bessel = qc_bessel_I(QC_ZERO, QC_ONE);
    fmt_print("I_0(1) = {bessel:.16q}\n", FMT(bessel));
    char output[80];
    qc_sprintf(output, sizeof(output), "I_0(1) = %.16z", bessel);
    TEST_ASSERT_TRUE(strcmp(output, "I_0(1) = 1.2660658777520083") == 0, "Bessel I README output");
}

static void test_sgn_case(const void *data)
{
    const test_database_case_t *row = data;
    qcomplex_t input = qc_from_text(row->input), expected = qc_from_text(row->expected);
    qcomplex_t actual = qc_sgn(input);
    check_qc("complex direction", actual, expected, pow(10.0, -(double)row->precision));
    if (!qc_eq(input, QC_ZERO))
        check_qf("unit magnitude", qc_abs(actual), QF_ONE, 1e-28);
    check_qc("odd direction", qc_sgn(qc_neg(input)), qc_neg(actual), 1e-28);
    check_qc("conjugate direction", qc_sgn(qc_conj(input)), qc_conj(actual), 1e-28);
}

static void test_sgn(void)
{
    qfloat_t positive[] = {QF_ONE, QF_HALF, QF_TWO, qf_from_string("1e-300"), QF_INF};

    for (size_t i = 0u; i < sizeof(positive) / sizeof(positive[0]); ++i) {
        qcomplex_t plus = qc_sgn(qc_make(positive[i], QF_ZERO));
        qcomplex_t minus = qc_sgn(qc_make(qf_neg(positive[i]), qf_from_double(-0.0)));
        TEST_ASSERT_TRUE(qf_eq(qc_real(plus), QF_ONE) && qf_eq(qc_imag(plus), QF_ZERO), "positive real signum");
        TEST_ASSERT_TRUE(qf_eq(qc_real(minus), QF_NEG_ONE) && qf_eq(qc_imag(minus), QF_ZERO),
                         "negative real signum with signed imaginary zero");
    }
    qcomplex_t zero = qc_sgn(qc_make(qf_from_double(-0.0), qf_from_double(-0.0)));
    TEST_ASSERT_TRUE(qf_eq(qc_real(zero), QF_ZERO) && qf_eq(qc_imag(zero), QF_ZERO), "signed zero signum");
    test_run_database_cases(__FILE__, __LINE__, "qcomplex.sgn", "tests.test_special_group.test_sgn", test_sgn_case);
    TEST_ASSERT_TRUE(qc_isnan(qc_sgn(qc_make(QF_NAN, QF_ZERO))), "real NaN signum");
    TEST_ASSERT_TRUE(qc_isnan(qc_sgn(qc_make(QF_ONE, QF_NAN))), "imaginary NaN signum");
    TEST_ASSERT_TRUE(qc_isnan(qc_sgn(qc_make(QF_ONE, QF_INF))), "imaginary infinity rejected");
}

static void example_sgn(void)
{
    /* README example: real signs and complex directions (docs/qcomplex.md). */
    qcomplex_t sign = qc_sgn(qc_make(QF_NEG_ONE, QF_ZERO));
    fmt_print("sgn(-1 + 0i) = {real:.0f} + {imaginary:.0f}i\n",
        FMT(real, qf_to_double(qc_real(sign))),
        FMT(imaginary, qf_to_double(qc_imag(sign))));
    char output[80];
    snprintf(output, sizeof(output), "sgn(-1 + 0i) = %.0f + %.0fi\n",
             qf_to_double(qc_real(sign)), qf_to_double(qc_imag(sign)));
    TEST_ASSERT_TRUE(strcmp(output, "sgn(-1 + 0i) = -1 + 0i\n") == 0, "signum README output");
    qcomplex_t direction = qc_sgn(qc_make(qf_from_double(3), qf_from_double(4)));
    string_t *text = fmt_string("sgn(3 + 4i) = {direction:.1q}\n", FMT(direction));
    fmt_print("{text}", FMT(text));
    TEST_ASSERT_TRUE(text && !strcmp(string_c_str(text), "sgn(3 + 4i) = 0.6 + 0.8i\n"),
                     "complex signum README output");
    string_free(text);
}

static void test_special_group(void)
{
    TEST_RUN_SUBTEST(test_sgn, "qcomplex,signal,sgn");
    TEST_RUN_SUBTEST(test_cylinder_axis_compatibility, NULL);
    TEST_RUN_SUBTEST(test_bessel_i, NULL);
    TEST_RUN_SUBTEST(test_struve_l, NULL);
    TEST_RUN_SUBTEST(test_struve_h, NULL);
    TEST_RUN_SUBTEST(test_erf, NULL);
    TEST_RUN_SUBTEST(test_erfinv, NULL);
    TEST_RUN_SUBTEST(test_gamma, NULL);
    TEST_RUN_SUBTEST(test_digamma, NULL);
    TEST_RUN_SUBTEST(test_polylog, NULL);
    TEST_RUN_SUBTEST(test_gammainv, NULL);
    TEST_RUN_SUBTEST(test_beta, NULL);
    TEST_RUN_SUBTEST(test_normal, NULL);
    TEST_RUN_SUBTEST(test_productlog, NULL);
    TEST_RUN_SUBTEST(test_lambert_wm1, NULL);
    TEST_RUN_SUBTEST(test_lambert_wn, NULL);
    TEST_RUN_SUBTEST(test_gammainc, NULL);
    TEST_RUN_SUBTEST(test_Ei_E1, NULL);
    TEST_RUN_SUBTEST(test_difficult_cases, NULL);
}

static void test_util_group(void)
{
    TEST_RUN_SUBTEST(test_utility, NULL);
    TEST_RUN_SUBTEST(test_comparison, NULL);
    TEST_RUN_SUBTEST(test_printf, NULL);
}

/* ====================================================================
   qc_from_string — full coverage tests with file/line reporting
   ==================================================================== */
static void test_from_string(void)
{
    printf(C_CYAN "TEST: qc_from_string\n" C_RESET);

    struct {
        const char *file;
        int line;
        const char *desc;
        const char *input;
        const char *re_exp; /* NULL => special handling (polar) */
        const char *im_exp;
        double tol;
        int want_nan;
    } cases[] = {

        /* PURE REAL */
        {__FILE__, __LINE__, "pure real: integer", "3", "3", "0", 1e-60, 0},

        {__FILE__, __LINE__, "pure real: negative", "-2.5", "-2.5", "0", 1e-60, 0},

        {__FILE__, __LINE__, "pure real: scientific", "1e-30", "1e-30", "0", 1e-60, 0},

        {__FILE__, __LINE__, "pure real: high precision", "3.14159265358979323846264338327950288419716939937510",
         "3.14159265358979323846264338327950288419716939937510", "0", 1e-60, 0},

        /* PURE IMAGINARY */
        {__FILE__, __LINE__, "pure imaginary: i", "i", "0", "1", 1e-60, 0},

        {__FILE__, __LINE__, "pure imaginary: -i", "-i", "0", "-1", 1e-60, 0},

        {__FILE__, __LINE__, "pure imaginary: +i", "+i", "0", "1", 1e-60, 0},

        {__FILE__, __LINE__, "pure imaginary: 5i", "5i", "0", "5", 1e-60, 0},

        {__FILE__, __LINE__, "pure imaginary: scientific", "1e2j", "0", "100", 1e-60, 0},

        {__FILE__, __LINE__, "pure imaginary: high precision", "2.71828182845904523536028747135266249775724709369996i",
         "0", "2.71828182845904523536028747135266249775724709369996", 1e-60, 0},

        /* a ± bi */
        {__FILE__, __LINE__, "a + i", "1 + i", "1", "1", 1e-60, 0},

        {__FILE__, __LINE__, "a - i", "1 - i", "1", "-1", 1e-60, 0},

        {__FILE__, __LINE__, "a + 1i", "1 + 1i", "1", "1", 1e-60, 0},

        {__FILE__, __LINE__, "a - 1j", "1 - 1j", "1", "-1", 1e-60, 0},

        {__FILE__, __LINE__, "a + bi (high precision)",
         "1.23456789012345678901234567890123456789012345678901 + "
         "9.87654321098765432109876543210987654321098765432109i",
         "1.23456789012345678901234567890123456789012345678901", "9.87654321098765432109876543210987654321098765432109",
         1e-60, 0},

        {__FILE__, __LINE__, "bi + a", "2j+4", "4", "2", 1e-60, 0},

        {__FILE__, __LINE__, "bi - a", "2j-4", "-4", "2", 1e-60, 0},

        /* (a,b) tuple */
        {__FILE__, __LINE__, "(a,b) tuple", "(1,2)", "1", "2", 1e-60, 0},

        {__FILE__, __LINE__, "(a,b) high precision",
         "(3.14159265358979323846264338327950288419716939937510,"
         "2.71828182845904523536028747135266249775724709369996)",
         "3.14159265358979323846264338327950288419716939937510", "2.71828182845904523536028747135266249775724709369996",
         1e-60, 0},

        /* Scientific a + bj */
        {__FILE__, __LINE__, "scientific a + bj", "-1.0e-3 + 1.0e2j", "-1.0e-3", "1.0e2", 1e-60, 0},

        /* Polar r*exp(theta i) — want computed dynamically */
        {__FILE__, __LINE__, "polar: r*exp(theta i)", "1.732*exp(2.2i)", NULL, NULL, 1e-30, 0},

        /* Full complex exponent r*exp(a+bi) — want computed dynamically */
        {__FILE__, __LINE__, "polar: r*exp(a+bi)", "1.732*exp(1.1+2.2i)", NULL, NULL, 1e-30, 0},

        /* Whitespace */
        {__FILE__, __LINE__, "whitespace: a + i", "   1   +   i   ", "1", "1", 1e-60, 0},

        {__FILE__, __LINE__, "whitespace: (a,b)", " ( 1 , 2 ) ", "1", "2", 1e-60, 0},

        /* FAILURE CASES — only those that actually yield NaN */
        {__FILE__, __LINE__, "fail: empty", "", NULL, NULL, 0, 1},

        {__FILE__, __LINE__, "fail: (1 2)", "(1 2)", NULL, NULL, 0, 1},

        {__FILE__, __LINE__, "fail: exp(2i) (missing r*)", "exp(2i)", NULL, NULL, 0, 1},

        {__FILE__, __LINE__, "fail: 1*exp()", "1*exp()", NULL, NULL, 0, 1},

        {__FILE__, __LINE__, "fail: 1*exp(1+)", "1*exp(1+)", NULL, NULL, 0, 1},

        {__FILE__, __LINE__, "fail: 1*exp(i)", "1*exp(i)", NULL, NULL, 0, 1},

        {__FILE__, __LINE__, "fail: 1*exp(1+i (missing ')')", "1*exp(1+i", NULL, NULL, 0, 1},
    };

    const size_t N = sizeof(cases) / sizeof(cases[0]);

    for (size_t i = 0; i < N; i++) {

        const char *desc = cases[i].desc;
        const char *input = cases[i].input;
        const char *file = cases[i].file;
        int line = cases[i].line;
        double tol = cases[i].tol;
        int want_nan = cases[i].want_nan;

        qcomplex_t z = qc_from_string(input);

        printf(C_YELLOW "TEST: %s (%s:%d)\n" C_RESET, desc, file, line);
        printf("    input    = \"%s\"\n", input);

        /* Failure cases: want NaN */
        if (want_nan) {
            int ok = qc_isnan(z);
            if (!ok)
                test_mark_failure(file, line, desc);

            printf(ok ? C_GREEN "  OK\n" C_RESET : C_RED "  FAIL\n" C_RESET);

            print_qc("    got     ", z);
            print_qc("    want", qc_make(QF_NAN, QF_NAN));
            print_qc("    error   ", qc_make(QF_NAN, QF_NAN));
            // printf("\n");
            continue;
        }

        /* Success cases */

        qcomplex_t want;

        /* Polar cases: compute want dynamically */
        if (cases[i].re_exp == NULL && cases[i].im_exp == NULL && strstr(desc, "polar: r*exp(theta i)") == desc) {

            qfloat_t r = qf_from_string("1.732");
            qfloat_t t = qf_from_string("2.2");
            want = qc_make(qf_mul(r, qf_cos(t)), qf_mul(r, qf_sin(t)));

        } else if (cases[i].re_exp == NULL && cases[i].im_exp == NULL && strstr(desc, "polar: r*exp(a+bi)") == desc) {

            qfloat_t r = qf_from_string("1.732");
            qcomplex_t e = qc_exp(qc_make(qf_from_string("1.1"), qf_from_string("2.2")));
            want = qc_mul(qc_make(r, qf_from_double(0.0)), e);

        } else {
            qfloat_t re_exp = qf_from_string(cases[i].re_exp);
            qfloat_t im_exp = qf_from_string(cases[i].im_exp);
            want = qc_make(re_exp, im_exp);
        }

        qcomplex_t diff = qc_sub(z, want);
        double err = qf_to_double(qc_abs(diff));

        int ok = err < tol;
        if (!ok)
            test_mark_failure(file, line, desc);

        printf(ok ? C_GREEN "  OK\n" C_RESET : C_RED "  FAIL\n" C_RESET);

        print_qc("    got     ", z);
        print_qc("    want", want);
        print_qc("    error   ", diff);
    }
}

/* ====================================================================
   Entry point
   ==================================================================== */

static bool exact_qfloat_components(qfloat_t got, qfloat_t want)
{
    return got.hi == want.hi && got.lo == want.lo && !!signbit(got.hi) == !!signbit(want.hi) &&
           !!signbit(got.lo) == !!signbit(want.lo);
}

static void test_native_coefficient_case(const void *data)
{
    const test_database_case_t *row = data;
    qcomplex_t got = qc_from_text(row->input);
    qcomplex_t want = qc_from_text(row->expected);

    TEST_ASSERT_TRUE(exact_qfloat_components(qc_real(got), qc_real(want)) &&
                     exact_qfloat_components(qc_imag(got), qc_imag(want)),
                     "implicit coefficients retain exact native components, including signed zeros");
}

static void test_native_coefficients(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qcomplex.native_coefficients", "tests.test_native_coefficients",
                            test_native_coefficient_case);
}

static bool reference_component_close(qfloat_t got, qfloat_t expected, qfloat_t tolerance, bool signed_zero)
{
    if (qf_isnan(expected))
        return qf_isnan(got);
    if (qf_isinf(expected))
        return qf_isinf(got) && !!qf_signbit(got) == !!qf_signbit(expected);
    if (qf_isnan(got) || qf_isinf(got))
        return false;
    if (qf_eq(expected, QF_ZERO))
        return qf_eq(got, QF_ZERO) && (!signed_zero || !!qf_signbit(got) == !!qf_signbit(expected));
    if (fabs(expected.hi) < 0x1p-968) {
        /* At the exponent floor, accept one representable subnormal step in addition to the relative budget. */
        qfloat_t budget = qf_add(qf_mul(qf_abs(expected), tolerance), (qfloat_t){0x1p-1074, 0});
        return qf_le(qf_abs(qf_sub(got, expected)), budget);
    }
    return qf_le(qf_abs(qf_div(qf_sub(got, expected), expected)), tolerance);
}

static void test_sqrt_reference_case(const void *data)
{
    const test_database_case_t *row = data;
    qcomplex_t input, expected = QC_NAN;
    bool parsed = sscanf(string_c_str(row->input), "%la %la %la %la", &input.re.hi, &input.re.lo,
                         &input.im.hi, &input.im.lo) == 4;
    parsed = parsed && sscanf(string_c_str(row->expected), "%la %la %la %la", &expected.re.hi, &expected.re.lo,
                               &expected.im.hi, &expected.im.lo) == 4;
    qcomplex_t got = parsed ? qc_sqrt(input) : QC_NAN;
    qfloat_t tolerance = qf_pow10(-(int)row->precision);
    bool ok = parsed && reference_component_close(got.re, expected.re, tolerance, true) &&
              reference_component_close(got.im, expected.im, tolerance, true);
    if (!ok)
        fmt_print("sqrt reference {name}: got {got:q}; expected {expected:q}\n",
                  FMT(name, row->name), FMT(got), FMT(expected));
    TEST_ASSERT_TRUE(ok, "principal square root meets independent MPC references in each signed component");
}

static void test_sqrt_references(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qcomplex.sqrt_references", "tests.test_sqrt_references",
                            test_sqrt_reference_case);
}

static qcomplex_t reference_from_polar(qcomplex_t input)
{
    return qc_from_polar(input.re, input.im);
}

static void test_transcendental_reference_case(const void *data)
{
    static qcomplex_t (*const operations[])(qcomplex_t) = {
        qc_exp, qc_sin, qc_cos, qc_sinh, qc_cosh, qc_tanh, qc_coth, qc_atan, qc_log, qc_log10, qc_asin, qc_acos,
        qc_asinh, qc_acosh, qc_atanh, qc_tan, qc_cot, reference_from_polar,
        qc_sinc, qc_normal_pdf, qc_normal_logpdf, qc_cubrt, qci_inv, qc_sec, qc_cosec, qc_sech, qc_cosech,
        qc_digamma, qc_trigamma, qc_tetragamma
    };
    const test_database_case_t *row = data;
    unsigned operation = 0;
    qcomplex_t input, expected = QC_NAN;
    bool parsed = sscanf(string_c_str(row->input), "%u %la %la %la %la", &operation, &input.re.hi, &input.re.lo,
                         &input.im.hi, &input.im.lo) == 5 && operation < sizeof operations / sizeof *operations &&
                  sscanf(string_c_str(row->expected), "%la %la %la %la", &expected.re.hi, &expected.re.lo,
                           &expected.im.hi, &expected.im.lo) == 4;
    qcomplex_t got = parsed ? operations[operation](input) : QC_NAN;
    qfloat_t tolerance = qf_pow10(-(int)row->precision);
    bool ok = parsed && reference_component_close(got.re, expected.re, tolerance, false) &&
              reference_component_close(got.im, expected.im, tolerance, false);
    if (!ok)
        fmt_print("transcendental reference {name}: got {got:q}; expected {expected:q}\n",
                  FMT(name, row->name), FMT(got), FMT(expected));
    TEST_ASSERT_TRUE(ok, "elementary complex functions meet independent MPC references");
}

static void test_transcendental_references(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qcomplex.transcendental_references",
                            "tests.test_transcendental_references", test_transcendental_reference_case);
}

static qcomplex_t reference_chebyshev_Tn(qcomplex_t x, qcomplex_t degree)
{
    return qc_chebyshev_Tn((unsigned long)degree.re.hi, x);
}

static qcomplex_t reference_chebyshev_Un(qcomplex_t x, qcomplex_t degree)
{
    return qc_chebyshev_Un((unsigned long)degree.re.hi, x);
}

static qcomplex_t reference_hermite_Hn(qcomplex_t x, qcomplex_t degree)
{
    return qc_hermite_Hn((unsigned long)degree.re.hi, x);
}

static qcomplex_t reference_mul_real(qcomplex_t x, qcomplex_t factor)
{
    return qci_mul_real(x, factor.re);
}

static qcomplex_t reference_mul_double(qcomplex_t x, qcomplex_t factor)
{
    return qci_mul_double(x, factor.re.hi);
}

static qcomplex_t reference_div_real(qcomplex_t x, qcomplex_t divisor)
{
    return qci_div_real(x, divisor.re);
}

static void test_binary_reference_case(const void *data)
{
    static qcomplex_t (*const operations[])(qcomplex_t, qcomplex_t) = {
        qc_div, qc_pow, reference_chebyshev_Tn, reference_chebyshev_Un, reference_hermite_Hn,
        reference_mul_real, reference_mul_double, reference_div_real
    };
    const test_database_case_t *row = data;
    unsigned operation = 0;
    qcomplex_t left, right, expected = QC_NAN;
    bool parsed = sscanf(string_c_str(row->input), "%u %la %la %la %la %la %la %la %la", &operation,
                         &left.re.hi, &left.re.lo, &left.im.hi, &left.im.lo,
                         &right.re.hi, &right.re.lo, &right.im.hi, &right.im.lo) == 9 &&
                  operation < sizeof operations / sizeof *operations &&
                  sscanf(string_c_str(row->expected), "%la %la %la %la", &expected.re.hi, &expected.re.lo,
                         &expected.im.hi, &expected.im.lo) == 4;
    qcomplex_t result = parsed ? operations[operation](left, right) : QC_NAN;
    qfloat_t tolerance = qf_pow10(-(int)row->precision);
    bool ok = parsed && reference_component_close(result.re, expected.re, tolerance, false) &&
              reference_component_close(result.im, expected.im, tolerance, false);
    if (!ok)
        fmt_print("Binary reference {name}: actual {result:q}; expected {expected:q}\n",
                  FMT(name, row->name), FMT(result), FMT(expected));
    TEST_ASSERT_TRUE(ok, "complex arithmetic, powers and polynomials meet independent component references");
}

static void test_binary_references(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qcomplex.binary_references", "tests.test_binary_references",
                            test_binary_reference_case);
}

static void test_magnitude_comparison_case(const void *data)
{
    static bool (*const comparisons[])(qcomplex_t, qfloat_t) = {
        qci_abs_lt, qci_abs_le, qci_abs_gt, qci_abs_ge
    };
    const test_database_case_t *row = data;
    unsigned operation = 0, expected = 0;
    qcomplex_t input;
    qfloat_t bound;
    bool parsed = sscanf(string_c_str(row->input), "%u %la %la %la %la %la %la", &operation,
                         &input.re.hi, &input.re.lo, &input.im.hi, &input.im.lo, &bound.hi, &bound.lo) == 7 &&
                  operation < sizeof comparisons / sizeof *comparisons &&
                  sscanf(string_c_str(row->expected), "%u", &expected) == 1 && expected <= 1;
    bool result = parsed && comparisons[operation](input, bound);
    if (!parsed || result != (bool)expected)
        fmt_print("Magnitude comparison {name}: actual {result}; expected {expected}\n",
                  FMT(name, row->name), FMT(result), FMT(expected));
    TEST_ASSERT_TRUE(parsed && result == (bool)expected,
                     "guarded magnitude comparisons agree with independent nominal-precision references");
}

static void test_magnitude_comparisons(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qcomplex.magnitude_comparisons", "tests.test_magnitude_comparisons",
                            test_magnitude_comparison_case);
}

static void test_qc_random_case(const void *data)
{
    const test_database_case_t *row = data;
    uint64_t words[4] = {0};
    qcomplex_t expected = QC_NAN;
    bool parsed = fmt_scan(row->input, "{real_high:x} {real_low:x} {imag_high:x} {imag_low:x}",
                           SCAN(real_high, words[0]), SCAN(real_low, words[1]),
                           SCAN(imag_high, words[2]), SCAN(imag_low, words[3])) &&
                  sscanf(string_c_str(row->expected), "%la %la %la %la", &expected.re.hi, &expected.re.lo,
                         &expected.im.hi, &expected.im.lo) == 4;
    test_random_begin(words, sizeof words);
    qcomplex_t result = qc_rand();
    size_t used = test_random_end();
    TEST_ASSERT_TRUE(parsed && used == sizeof words && qc_eq(result, expected) &&
                     qf_ge(result.re, QF_ZERO) && qf_lt(result.re, QF_ONE) &&
                     qf_ge(result.im, QF_ZERO) && qf_lt(result.im, QF_ONE),
                     "random complex consumes distinct full-width draws in real then imaginary order");
}

static void test_qc_random(void)
{
    test_run_database_cases(__FILE__, __LINE__, "qcomplex.random", "tests.test_qc_random", test_qc_random_case);
    unsigned char unused = 0;
    test_random_begin(&unused, 0);
    test_random_fail_init(true);
    qcomplex_t failed = qc_rand();
    TEST_ASSERT_TRUE(test_random_end() == 0 && qf_isnan(failed.re) && qf_isnan(failed.im),
                     "random complex source initialisation failure returns canonical complex NaN");
    bool in_range = true;
    for (unsigned i = 0; i < 128; ++i) {
        qcomplex_t value = qc_rand();
        in_range = in_range && !qc_isnan(value) && qf_ge(value.re, QF_ZERO) && qf_lt(value.re, QF_ONE) &&
                   qf_ge(value.im, QF_ZERO) && qf_lt(value.im, QF_ONE);
    }
    TEST_ASSERT_TRUE(in_range, "live random complex draws stay in the Cartesian unit square");
}

int tests_main(void)
{
    TEST_RUN_IN_GROUP(test_arithmetic_group, tests, NULL);
    TEST_RUN_IN_GROUP(test_qc_random, tests, "qcomplex,random,precision");
    TEST_RUN_IN_GROUP(test_elementary_group, tests, NULL);
    TEST_RUN_IN_GROUP(test_trig_group, tests, NULL);
    TEST_RUN_IN_GROUP(test_special_group, tests, NULL);
    TEST_RUN_IN_GROUP(test_util_group, tests, NULL);
    TEST_RUN_IN_GROUP(test_from_string, tests, NULL);
    TEST_RUN_IN_GROUP(test_native_coefficients, tests, "qcomplex,parse,coefficients");
    TEST_RUN_IN_GROUP(test_sqrt_references, tests, "qcomplex,sqrt,reference,precision");
    TEST_RUN_IN_GROUP(test_transcendental_references, tests, "qcomplex,transcendental,reference,precision");
    TEST_RUN_IN_GROUP(test_binary_references, tests, "qcomplex,arithmetic,power,precision");
    TEST_RUN_IN_GROUP(test_magnitude_comparisons, tests, "qcomplex,magnitude,comparison,precision");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_euler_identity, readme_examples, "qcomplex,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_struve_l, readme_examples, "qcomplex,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_bessel_i, readme_examples, "qcomplex,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_struve_h, readme_examples, "qcomplex,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_sgn, readme_examples, "qcomplex,readme,output,sgn");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_qcomplex_chebyshev_approximation, readme_examples, "qcomplex,readme,chebyshev");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_qcomplex_fourier_approximation, readme_examples, "qcomplex,readme,fourier");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_qcomplex_hermite_approximation, readme_examples, "qcomplex,readme,hermite");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_qcomplex_laguerre_approximation, readme_examples, "qcomplex,readme,laguerre");

    return TESTS_EXIT_CODE();
}
