/**
 * @file test_number_guard_precision.c
 * @brief SQL-selected precision-boundary regressions for guarded inverse and Lambert calculations.
 *
 * Forward composition checks the real and complex inverse families at their complete requested bit budgets.
 * Shift recurrences, independent wider evaluations and intervening input changes check retained Hurwitz work.
 * Riemann generations alternate value-only and differentiated requests before rechecking both coordinates.
 * A stored independent MPC fixture checks both Lerch coordinates at the complete public precision limit.
 * An independently organised rational finite sum checks both Lambert coordinates, including the tiny
 * imaginary part produced by a rounded unit-circle source. These ordinary public-API tests use no oracle library.
 */
#include <errno.h>
#include <stdlib.h>

#include "number-t.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_number.h"

typedef struct {
    number_t (*inverse)(number_t, number_t);
    number_t (*forward)(number_t, number_t);
} precision_pair_t;

static number_t inverse_zeta(number_t value, number_t parameter)
{
    (void)parameter;
    return num_zetainv(value);
}

static number_t forward_zeta(number_t value, number_t parameter)
{
    (void)parameter;
    return num_zeta(value);
}

static number_t inverse_zeta_slope(number_t value, number_t parameter)
{
    (void)parameter;
    return num_zetapinv(value);
}

static number_t forward_zeta_slope(number_t value, number_t parameter)
{
    (void)parameter;
    return num_zetap(value);
}

static number_t forward_shift(number_t value, number_t parameter)
{
    return num_zetah(parameter, value);
}

static number_t inverse_sinc(number_t value, number_t parameter)
{
    (void)parameter;
    return num_invsinc(value);
}

static number_t forward_sinc(number_t value, number_t parameter)
{
    (void)parameter;
    return num_sinc(value);
}

static number_t inverse_dilog(number_t value, number_t parameter)
{
    (void)parameter;
    return num_diloginv(value);
}

static number_t forward_dilog(number_t value, number_t parameter)
{
    (void)parameter;
    return num_dilog(value);
}

static const precision_pair_t pairs[] = {
    [0] = {inverse_zeta,       forward_zeta},
    [1] = {inverse_zeta_slope, forward_zeta_slope},
    [2] = {num_invzetah_s,     num_zetah},
    [3] = {num_invzetah_a,     forward_shift},
    [4] = {inverse_sinc,       forward_sinc},
    [5] = {inverse_dilog,      forward_dilog}
};

static bool coordinates_close(number_t actual, number_t expected, size_t bits)
{
    NUM_SCOPE(scope);
    if (!num_is_finite(actual) || !num_is_finite(expected)) return false;
    number_t tolerance = num_ldexp(NUM_ONE, 12 - (long)bits);
    for (unsigned c = 0; c < 2; ++c) {
        number_t a = c ? num_imag_part(actual) : num_real_part(actual);
        number_t b = c ? num_imag_part(expected) : num_real_part(expected);
        if (!num_le(num_abs(num_sub(a, b)), num_mul(num_abs(b), tolerance))) return false;
    }
    return true;
}

static number_t lambert_reference_term(number_t base, long n)
{
    NUM_SCOPE(scope);
    number_t w = num_neg(num_pow_int(base, n));
    return num_scope_detach(num_mul_long(num_div(w, num_sqr(num_sub(NUM_ONE, w))), n));
}

static number_t lambert_reference(number_t base, size_t working, long count)
{
    NUM_SCOPE(scope);
    number_t q = num_const_prec(base, working), sum = num_clone(NUM_ZERO);
    for (long n = 1; n <= count; ++n) {
        number_t term = lambert_reference_term(q, n), next = num_add(sum, term);
        num_destroy(&term);
        num_destroy(&sum);
        sum = next;
        if (!num_is_finite(sum)) break;
    }
    return num_scope_detach(sum);
}

static bool hurwitz_precision(number_t source, number_t shift, size_t bits, bool derivative, number_t *result)
{
    number_t (*operation)(number_t, number_t) = derivative ? num_zatahp : num_zetah;
    *result = operation(source, shift);
    number_t repeated = operation(source, shift);
    number_t next = operation(source, num_add(shift, NUM_ONE));
    number_t power = num_pow(shift, num_neg(source));
    number_t difference = num_sub(*result, next);
    if (derivative) power = num_neg(num_mul(num_ln(shift), power));
    number_t wide_source = num_const_prec(source, bits + 128), wide_shift = num_const_prec(shift, bits + 128);
    number_t wider = operation(wide_source, wide_shift);
    number_t replacement = operation(num_add(source, NUM_HALF), num_add(shift, NUM_TWO));
    number_t restored = operation(source, shift);
    return num_is_finite(*result) && num_get_prec_bits(*result) == bits && num_eq(*result, repeated) &&
           num_eq(*result, restored) && num_is_finite(replacement) && coordinates_close(*result, wider, bits) &&
           coordinates_close(difference, power, bits);
}

static bool riemann_precision(number_t source, size_t bits, number_t *result)
{
    *result = num_zeta(source);
    number_t repeated = num_zeta(source), derivative = num_zetap(source), paired_slope = {0};
    number_t paired = num_zeta_pair(source, &paired_slope);
    number_t replacement = num_zeta(num_add(source, NUM_HALF));
    number_t restored = num_zeta(source);
    number_t wide_source = num_const_prec(source, bits + 128), wide_slope = {0};
    number_t wider = num_zeta_pair(wide_source, &wide_slope);
    return num_is_finite(replacement) && num_get_prec_bits(*result) == bits && num_eq(*result, repeated) &&
           num_eq(*result, restored) && num_eq(*result, paired) && num_eq(derivative, paired_slope) &&
           coordinates_close(*result, wider, bits) && coordinates_close(derivative, wide_slope, bits);
}

static bool lerch_precision(number_t argument, number_t order, number_t shift, size_t bits, number_t *result)
{
    *result = num_lerch_phi(argument, order, shift);
    number_t repeated = num_lerch_phi(argument, order, shift);
    number_t z = num_const_prec(argument, bits + 128), s = num_const_prec(order, bits + 128);
    number_t a = num_const_prec(shift, bits + 128), wider = num_lerch_phi(z, s, a);
    /* Negative orders can cancel many leading digits in this identity; evaluate its two large
     * terms above the checked precision instead of testing subtraction of already rounded values. */
    number_t next = num_lerch_phi(z, s, num_add(a, NUM_ONE));
    number_t difference = num_sub(wider, num_mul(z, next));
    number_t reference = num_pow(a, num_neg(s));
    return num_is_finite(*result) && num_get_prec_bits(*result) == bits && num_eq(*result, repeated) &&
           coordinates_close(difference, reference, bits) && coordinates_close(*result, wider, bits);
}

static void guard_precision_row(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits(), bits = row->precision;
    bool ok = !num_set_default_prec_bits(bits);
    unsigned index = (unsigned)strtoul(string_c_str(row->operation), NULL, 10);
    size_t count = 0;
    string_t **parts = string_split(row->input, ";", &count);
    ok = ok && parts && count >= 1 && count <= 3;
    number_t source = ok ? num_create_from_text(parts[0]) : (number_t){0};
    number_t parameter = ok && count >= 2 ? num_create_from_text(parts[1]) : NUM_ONE;
    number_t original = num_clone(source), fixed_original = num_clone(parameter), result = {0};
    int error = 0;
    if (ok && index < sizeof pairs / sizeof *pairs) {
        errno = 0;
        result = pairs[index].inverse(source, parameter);
        error = errno;
        number_t widened = num_const_prec(result, bits + 128);
        number_t fixed = num_const_prec(parameter, bits + 128);
        number_t residual = num_is_finite(result) ? pairs[index].forward(widened, fixed) : (number_t){0};
        number_t expected = num_create_from_text(row->expected);
        ok = num_is_finite(result) && num_get_prec_bits(result) == bits &&
             coordinates_close(residual, expected, bits) && ok;
    } else if (ok && index == 6) {
        number_t base = num_exp(num_mul(NUM_I, num_mul_long(source, 2)));
        long terms = 0;
        ok = num_to_long(parameter, &terms) && ok;
        errno = 0;
        result = num_lambert_S(NUM_NEG_ONE, base, NUM_ONE, NUM_ONE, NUM_NEG_ONE, parameter);
        error = errno;
        number_t reference = lambert_reference(base, 2 * bits + 256, terms);
        number_t wider = lambert_reference(base, 2 * bits + 384, terms);
        ok = num_is_finite(result) && num_get_prec_bits(result) == bits &&
             !num_is_zero(num_imag_part(reference)) && coordinates_close(reference, wider, bits + 32) &&
             coordinates_close(result, wider, bits) && ok;
        num_destroy(&reference); num_destroy(&wider);
    } else if (ok && (index == 7 || index == 8)) {
        errno = 0;
        ok = hurwitz_precision(source, parameter, bits, index == 8, &result);
        error = errno;
    } else if (ok && index == 9) {
        number_t argument = num_create_from_text(row->expected);
        errno = 0;
        ok = lerch_precision(argument, source, parameter, bits, &result);
        error = errno;
    } else if (ok && index == 10 && count == 3) {
        number_t shift = num_create_from_text(parts[2]), retained = num_clone(shift);
        number_t expected = num_create_from_text(row->expected);
        errno = 0;
        result = num_lerch_phi(source, parameter, shift);
        error = errno;
        number_t repeated = num_lerch_phi(source, parameter, shift);
        ok = num_get_prec_bits(result) == bits && num_eq(result, expected) &&
             num_eq(result, repeated) && num_eq(shift, retained) && ok;
    } else if (ok && index >= 12 && index < 15) {
        static number_t (*const inverse[])(number_t) = {num_invEi, num_invE1, num_invLi};
        static number_t (*const forward[])(number_t) = {num_Ei, num_E1, num_Li};
        errno = 0;
        result = inverse[index - 12](source);
        error = errno;
        number_t widened = num_const_prec(result, bits + 128);
        number_t residual = num_is_finite(result) ? forward[index - 12](widened) : (number_t){0};
        number_t expected = num_create_from_text(row->expected);
        ok = num_is_finite(result) && num_get_prec_bits(result) == bits &&
             coordinates_close(residual, expected, bits) && ok;
    } else if (ok && index == 11) {
        errno = 0;
        ok = riemann_precision(source, bits, &result);
        error = errno;
    } else ok = false;
    ok = num_get_default_prec_bits() == bits && num_eq(source, original) && num_eq(parameter, fixed_original) && ok;
    test_detail_output("requested = %zu bits; finite = %d; result = %zu bits; operation errno = %d",
                       bits, num_is_finite(result), num_get_prec_bits(result), error);
    string_split_free(parts, count);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "guarded work retains full component accuracy, source ownership and caller precision");
}

/* Run only the database-selected guarded-precision checks, sequentially. */
void run_number_guard_precision_tests(void)
{
    test_run_database_cases(__FILE__, __LINE__, "number.guard_precision",
                            "tests.run_number_guard_precision_tests", guard_precision_row);
}
