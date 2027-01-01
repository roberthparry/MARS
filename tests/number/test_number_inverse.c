/**
 * @file test_number_inverse.c
 * @brief SQL-backed branch, precision and storage checks for selected special-function inverses.
 *
 * Exercises independently authored targets and forward identities for MPFR, MPC, double, double-double and
 * complex double-double values. Database rows select direct-index dispatch; C retains the numerical assertions.
 */
#include <complex.h>
#include <string.h>

#include "format-t.h"
#include "computation-t.h"
#include "number-t.h"
#include "qfloat-t.h"
#include "qcomplex-t.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_number.h"

typedef struct {
    number_t (*forward)(number_t);
    number_t (*inverse)(number_t);
    qfloat_t (*real)(qfloat_t);
    qcomplex_t (*complex_value)(qcomplex_t);
} inverse_fixture_t;

static number_t factorial_forward(number_t x)
{
    NUM_SCOPE(scope);
    return num_scope_detach(num_gamma(num_add(x, NUM_ONE)));
}

static const inverse_fixture_t inverse_fixtures[] = {
    [ 0] = {num_zeta, num_zetainv, qf_zetainv, qc_zetainv},
    [ 1] = {num_digamma, num_digammainv, qf_digammainv, qc_digammainv},
    [ 2] = {num_trigamma, num_trigammainv, qf_trigammainv, qc_trigammainv},
    [ 3] = {num_tetragamma, num_tetragammainv, qf_tetragammainv, qc_tetragammainv},
    [ 4] = {num_E1, num_invE1, qf_invE1, qc_invE1},
    [ 5] = {num_Ei, num_invEi, qf_invEi, qc_invEi},
    [ 6] = {num_Li, num_invLi, qf_invLi, qc_invLi},
    [ 7] = {num_dilog, num_diloginv, qf_diloginv, qc_diloginv},
    [ 8] = {num_polylog1, num_polylog1inv, qf_polylog1inv, qc_polylog1inv},
    [ 9] = {num_lgamma, num_lgammainv, qf_lgammainv, qc_lgammainv},
    [10] = {factorial_forward, num_factorialinv, qf_factorialinv, qc_factorialinv},
    [11] = {num_normal_pdf, num_normal_pdfinv, qf_normal_pdfinv, qc_normal_pdfinv},
    [12] = {num_normal_logpdf, num_normal_logpdfinv, qf_normal_logpdfinv, qc_normal_logpdfinv},
    [13] = {num_sinc, num_invsinc, qf_invsinc, qc_invsinc},
    [14] = {num_clausen2, num_clausen2inv, qf_clausen2inv, qc_clausen2inv},
    [15] = {num_zetap, num_zetapinv, qf_zetapinv, qc_zetapinv},
    [18] = {num_gamma, num_gammainv_m1, qf_gammainv_m1, qc_gammainv_m1},
    [19] = {num_lgamma, num_lgammainv_m1, qf_lgammainv_m1, qc_lgammainv_m1},
    [20] = {num_gamma, num_gammainv, qf_gammainv, qc_gammainv},
};

static qcomplex_t inverse_fixture_complex(number_t value)
{
    number_t real = num_real_part(value), imaginary = num_imag_part(value);
    qcomplex_t result = qc_make(num_to_qfloat(real), num_to_qfloat(imaginary));
    num_destroy(&real); num_destroy(&imaginary);
    return result;
}

static number_t inverse_fixture_apply(unsigned index, unsigned backend, number_t y, number_t parameter)
{
    if (backend == 1) {
        y = num_create_from_double(num_to_double(y));
        parameter = num_create_from_double(num_to_double(parameter));
    }
    if (backend == 4) {
        number_t re = num_real_part(y), im = num_imag_part(y);
        y = num_create_from_cdouble(num_to_double(re) + I * num_to_double(im));
        re = num_real_part(parameter);
        im = num_imag_part(parameter);
        parameter = num_create_from_cdouble(num_to_double(re) + I * num_to_double(im));
    }
    if (index == 16) {
        if (backend == 2) return num_create_from_qfloat(qf_invzetah_s(num_to_qfloat(y), num_to_qfloat(parameter)));
        if (backend == 3) return num_create_from_qcomplex(qc_invzetah_s(inverse_fixture_complex(y),
                                                                     inverse_fixture_complex(parameter)));
        return num_invzetah_s(y, parameter);
    }
    if (index == 17) {
        if (backend == 2) return num_create_from_qfloat(qf_invzetah_a(num_to_qfloat(y), num_to_qfloat(parameter)));
        if (backend == 3) return num_create_from_qcomplex(qc_invzetah_a(inverse_fixture_complex(y),
                                                                     inverse_fixture_complex(parameter)));
        return num_invzetah_a(y, parameter);
    }
    if (backend == 2) return num_create_from_qfloat(inverse_fixtures[index].real(num_to_qfloat(y)));
    if (backend == 3) return num_create_from_qcomplex(inverse_fixtures[index].complex_value(inverse_fixture_complex(y)));
    return inverse_fixtures[index].inverse(y);
}

/* The real log-density component subtracts terms of size |z|^2; its tiny imaginary component has no cancellation. */
static bool inverse_fixture_logdensity_close(number_t root, number_t actual, number_t expected, unsigned bits)
{
    NUM_SCOPE(scope);
    number_t real_scale = num_add(num_sqr(num_real_part(root)), num_sqr(num_imag_part(root)));
    number_t expected_real = num_abs(num_real_part(expected));
    if (num_gt(expected_real, real_scale)) real_scale = expected_real;
    number_t real_error = num_abs(num_sub(num_real_part(actual), num_real_part(expected)));
    number_t imaginary_error = num_abs(num_sub(num_imag_part(actual), num_imag_part(expected)));
    number_t imaginary_scale = num_abs(num_imag_part(expected));
    number_t rounding = num_ldexp(NUM_ONE, 12 - (int)bits);
    return num_le(real_error, num_mul(real_scale, rounding)) &&
           num_le(imaginary_error, num_mul(imaginary_scale, rounding));
}

static void number_inverse_row(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    size_t precision = num_get_default_prec_bits();
    unsigned index = 0, backend = 0, mode = 0;
    bool ok = fmt_scan(row->operation, "{index}:{backend}:{mode}", SCAN(index), SCAN(backend), SCAN(mode)) &&
              index < 21 && backend < 5 && mode < 4;
    size_t count = 0;
    string_t **parts = string_split(row->input, ";", &count);
    ok = ok && parts && count >= 1 && count <= 2;
    number_t argument = ok ? num_create_from_text(parts[0]) : NUM_NAN;
    number_t parameter = ok && count == 2 ? num_create_from_text(parts[1]) : NUM_ZERO;
    number_t original = num_clone(argument), y = argument;
    if (ok && mode < 3 && mode != 1) {
        number_t forward_argument = mode == 2 && backend == 2 ? num_create_from_qfloat(num_to_qfloat(argument)) :
                                    mode == 2 && backend == 3 ? num_create_from_qcomplex(inverse_fixture_complex(argument)) :
                                    argument;
        y = index == 16 ? num_zetah(forward_argument, parameter) : index == 17 ? num_zetah(parameter, forward_argument) :
            inverse_fixtures[index].forward(forward_argument);
    }
    number_t result = ok ? inverse_fixture_apply(index, backend, y, parameter) : NUM_NAN;
    number_t inverse_result = result;
    if (ok && mode == 3) {
        /* Check inverse accuracy against the multiprecision forward function, independently of fixed-backend error. */
        if (backend == 4) result = num_create_from_qcomplex(inverse_fixture_complex(result));
        result = num_const_prec(num_is_real(result) ? num_real_part(result) : result, precision);
        result = index == 16 ? num_zetah(result, parameter) : index == 17 ? num_zetah(parameter, result) :
                 inverse_fixtures[index].forward(result);
    }
    bool reject = !strcmp(string_c_str(row->expected), "NAN");
    number_t expected = reject ? NUM_NAN : num_create_from_text(row->expected);
    number_t error = num_abs(num_sub(result, expected));
    number_t scale = num_abs(expected);
    if (num_is_zero(scale)) scale = NUM_ONE;
    unsigned bits = backend == 1 || backend == 4 ? 53 : backend ? 100 : (unsigned)precision;
    number_t tolerance = num_mul(scale, num_ldexp(NUM_ONE, 12 - (int)bits));
    bool accurate = mode == 3 && index == 12 ? inverse_fixture_logdensity_close(inverse_result, result, expected, bits) :
                                             num_le(error, tolerance);
    if (mode == 3 && (index == 18 || index == 19) && num_is_real(inverse_result))
        accurate = num_le(num_digamma(inverse_result), NUM_ZERO) && accurate;
    ok = ok && (reject ? num_is_nan(result) : num_is_finite(result) && accurate) &&
         num_get_default_prec_bits() == precision &&
         (num_is_nan(original) ? num_is_nan(argument) : num_cmp(original, argument) == 0);
    string_t *actual = num_to_string(result);
    test_detail_output("actual = %s\n        expected = %s", actual ? string_c_str(actual) : "unavailable",
                       string_c_str(row->expected));
    string_free(actual);
    string_split_free(parts, count);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "inverse branch, precision, backend, input ownership and caller context agree");
}

static bool inverse_controlled(void *data)
{
    number_t *result = data;
    *result = num_zetainv(NUM_TWO);
    return num_is_finite(*result);
}

static bool indexed_inverse_controlled(void *data)
{
    number_t *result = data;
    *result = num_zetainvn(NUM_ZERO, NUM_ONE);
    return num_is_finite(*result);
}

static void number_inverse_control(void)
{
    NUM_SCOPE(scope);
    size_t precision = num_get_default_prec_bits();
    computation_options_t options = {.work_limit = 1};
    computation_t *control = computation_new(&options);
    number_t result = NUM_NAN;
    bool ok = control && !computation_run(control, inverse_controlled, &result) && num_is_nan(result) &&
              computation_status(control) == COMPUTATION_BUDGET_EXHAUSTED && computation_current() == NULL;
    computation_free(control);
    control = computation_new(&options);
    ok = control && !computation_run(control, indexed_inverse_controlled, &result) && num_is_nan(result) &&
         computation_status(control) == COMPUTATION_BUDGET_EXHAUSTED && computation_current() == NULL && ok;
    computation_free(control);
    control = computation_new(NULL);
    computation_cancel(control);
    ok = control && !computation_run(control, inverse_controlled, &result) &&
         computation_status(control) == COMPUTATION_CANCELLED && computation_current() == NULL && ok;
    computation_free(control);
    ok = num_get_default_prec_bits() == precision && ok;
    TEST_ASSERT_TRUE(ok, "inverse iterations honour cancellation and work limits without changing caller precision");
}

static void number_inverse_mixed_precision(void)
{
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    const struct {
        number_t (*apply)(number_t, number_t);
        double target;
        double parameter;
    } operations[] = {
        {num_zetah, 2.0, 1.5},
        {num_zatahp, 2.0, 1.5},
        {num_invzetah_s, 1.0, 1.5},
        {num_invzetah_a, 1.0, 2.0},
    };
    bool ok = true;
    for (size_t i = 0; i < sizeof operations / sizeof *operations; ++i) {
        for (unsigned order = 0; order < 2; ++order) {
            size_t target_bits = order ? 512 : 96, parameter_bits = order ? 96 : 512;
            number_t target = num_const_prec(num_create_from_double(operations[i].target), target_bits);
            number_t parameter = num_const_prec(num_create_from_double(operations[i].parameter), parameter_bits);
            number_t target_copy = num_clone(target), parameter_copy = num_clone(parameter);
            number_t mixed = operations[i].apply(target, parameter);
            number_t reference = operations[i].apply(num_const_prec(target, 512), num_const_prec(parameter, 512));
            ok = num_is_finite(mixed) && num_get_prec_bits(mixed) == 512 && num_eq(mixed, reference) &&
                 num_get_prec_bits(target) == target_bits && num_get_prec_bits(parameter) == parameter_bits &&
                 num_eq(target, target_copy) && num_eq(parameter, parameter_copy) &&
                 num_get_default_prec_bits() == saved && ok;
        }
    }
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "forward and inverse Hurwitz functions share widest-operand dispatch without mutating inputs");
}

static void indexed_zeta_row(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    size_t precision = num_get_default_prec_bits();
    char index[64] = {0};
    unsigned backend = 0;
    unsigned explicit_bits = 0;
    bool ok = fmt_scan(row->operation, "{index}:{backend}:{explicit_bits}",
                       SCAN(index), SCAN(backend), SCAN(explicit_bits)) ||
        fmt_scan(row->operation, "{index}:{backend}", SCAN(index), SCAN(backend));
    if (explicit_bits) {
        ok = num_set_default_prec_bits(explicit_bits) == 0 && ok;
        precision = num_get_default_prec_bits();
    }
    number_t target = num_create_from_text(row->input), original = num_clone(target);
    number_t ordinal = num_create_from_string(index), result = NUM_NAN;
    ok = num_is_valid(ordinal) && ok;
    if (ok && backend == 0) result = num_zetainvn(target, ordinal);
    if (ok && backend == 1)
        result = num_create_from_qcomplex(qc_zetainvn(inverse_fixture_complex(target), inverse_fixture_complex(ordinal)));
    if (ok && backend == 2) result = num_create_from_qfloat(qf_zetainvn(num_to_qfloat(target), num_to_qfloat(ordinal)));
    if (ok && backend == 3) result = num_zetainv(target);
    bool reject = !strcmp(string_c_str(row->expected), "NAN");
    if (reject) ok = ok && num_is_nan(result);
    else {
        number_t reference = !strcmp(string_c_str(row->expected), "germ") ?
            num_zetainv(target) : num_create_from_text(row->expected);
        number_t residual = num_sub(num_zeta(result), target);
        unsigned bits = backend == 1 ? 100 : (unsigned)precision;
        number_t tolerance = num_mul(num_add(NUM_ONE, num_abs(target)), num_ldexp(NUM_ONE, 12 - (int)bits));
        if (num_is_finite(result) && num_is_finite(residual) && num_gt(num_abs(residual), tolerance)) {
            /* A fixed absolute residual budget cannot cover the rounding step of a large root.
             * Propagate its relative ulp through the local derivative, independently of the index. */
            number_t slope = num_zetap(result);
            number_t rounding = num_mul(num_ldexp(NUM_ONE, 2 - (int)bits),
                num_mul(num_add(NUM_ONE, num_abs(result)), num_add(NUM_ONE, num_abs(slope))));
            if (num_is_finite(rounding) && num_gt(rounding, tolerance)) tolerance = rounding;
        }
        ok = ok && num_is_finite(result) && num_gt(num_real_part(result), NUM_ZERO) &&
            num_le(num_abs(num_sub(result, reference)), num_create_from_string("1e-12")) &&
            num_le(num_abs(residual), tolerance) &&
            (backend == 1 || num_get_prec_bits(result) == precision);
        string_t *error = num_to_string(residual);
        test_detail_output("forward residual = %s; result precision = %zu bits",
                           error ? string_c_str(error) : "missing", num_get_prec_bits(result));
        string_free(error);
    }
    ok = ok && (num_is_nan(original) ? num_is_nan(target) : num_eq(original, target)) &&
        num_get_default_prec_bits() == precision;
    string_t *actual = num_to_string(result);
    test_detail_output("actual = %s\n        expected = %s", actual ? string_c_str(actual) : "missing",
                       string_c_str(row->expected));
    string_free(actual);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "indexed zeta preimages retain their ordinal, precision, residual and input ownership");
}

/* Run the database's selected inverse fixtures sequentially. */
void run_number_inverse_tests(void)
{
    test_run_database_cases(__FILE__, __LINE__, "number.inverse", "tests.run_number_inverse_tests", number_inverse_row);
    number_inverse_control();
    number_inverse_mixed_precision();
    test_run_database_cases(__FILE__, __LINE__, "number.indexed_zeta", "tests.run_number_inverse_tests", indexed_zeta_row);
}

/* README example: recover zeta parameters and select both positive gamma branches. */
void example_number_inverse(void)
{
    NUM_SCOPE(scope);
    number_t pi = num_const(NUM_PI);
    number_t zeta_two = num_div(num_sqr(pi), num_create_from_long(6));
    number_t exponent = num_zetainv(zeta_two);
    number_t zero = num_zetainvn(NUM_ZERO, NUM_ONE);
    number_t zero_real = num_real_part(zero), zero_imaginary = num_imag_part(zero);
    number_t shift = num_create_from_frac(3, 2);
    number_t target = num_zetah(NUM_TWO, shift);
    number_t recovered_s = num_invzetah_s(target, shift);
    number_t recovered_a = num_invzetah_a(target, NUM_TWO);
    number_t upper = num_gammainv(NUM_ONE), lower = num_gammainv_m1(NUM_ONE);
    number_t log_upper = num_lgammainv(NUM_ZERO), log_lower = num_lgammainv_m1(NUM_ZERO);
    string_t *output = fmt_string("zeta inverse: {exponent:0.0(12)}\n"
                                  "First upper zeta zero: {zero_real:0.0(12)} + {zero_imaginary:0.0(12)}i\n"
                                  "Hurwitz exponent: {recovered_s:0.0(12)}\n"
                                  "Hurwitz shift: {recovered_a:0.0(12)}\n"
                                  "Gamma branches: {upper:0.0(12)}, {lower:0.0(12)}\n"
                                  "Log-gamma branches: {log_upper:0.0(12)}, {log_lower:0.0(12)}\n",
                                  FMT(exponent), FMT(zero_real), FMT(zero_imaginary), FMT(recovered_s), FMT(recovered_a),
                                  FMT(upper), FMT(lower),
                                  FMT(log_upper), FMT(log_lower));
    if (output) fmt_print("{output}", FMT(output));
    bool ok = output && !strcmp(string_c_str(output), "zeta inverse: 2.000000000000\n"
                                                    "First upper zeta zero: 0.500000000000 + 14.134725141735i\n"
                                                    "Hurwitz exponent: 2.000000000000\n"
                                                    "Hurwitz shift: 1.500000000000\n"
                                                    "Gamma branches: 2.000000000000, 1.000000000000\n"
                                                    "Log-gamma branches: 2.000000000000, 1.000000000000\n");
    string_free(output);
    TEST_ASSERT_TRUE(ok, "inverse zeta and gamma README output matches the module guide");
}
