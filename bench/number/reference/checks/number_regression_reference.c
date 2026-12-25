/**
 * @file number_regression_reference.c
 * @brief Benchmark-only native/MPFR/MPC interchange for the established numerical regression suite.
 *
 * Candidate values retain complete coordinates before independent reference arithmetic. Historical private
 * kernel checks remain available against the namespaced archived oracle, while public regression calls use
 * the active implementation. No reference representation or dependency enters production MARS libraries.
 */
#include <mpc.h>

#include "number-t.h"
#include "legacy_number-t.h"
#define MARS_SHARED_FORMAT_PRECISION_INTERNAL_ACCESS
#include "format_precision_internal.h"
#include "test_numeric_reference.h"
#include "test_number_reference.h"
#define MARS_NUMBER_REFERENCE_INTERNAL_ACCESS
#include "number_oracle_internal.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "number_internal.h"

/* Keep finite source coordinates independent of the native handle layout. */
bool test_number_to_mpc(mpc_ptr output, number_t input)
{
    number_t real = num_real_part(input), imaginary = num_imag_part(input);
    bool ok = test_num_snapshot_to_mpfr(real, mpc_realref(output)) &&
              test_num_snapshot_to_mpfr(imaginary, mpc_imagref(output));
    num_destroy(&real);
    num_destroy(&imaginary);
    return ok;
}

/* Import complete reference coordinates before the one explicitly requested native rounding. */
number_t test_number_from_mpc(mpc_srcptr input, size_t precision)
{
    number_t real = test_num_from_mpfr(mpc_realref(input));
    number_t imaginary = test_num_from_mpfr(mpc_imagref(input));
    number_t value = num_create_from_parts(real, imaginary);
    num_destroy(&real);
    num_destroy(&imaginary);
    if (num_is_valid(value) && num_set_prec_bits(&value, precision))
        num_destroy(&value);
    return value;
}

/* Compare copied physical digits, rather than allowing a shared symbolic name to decide equality. */
bool test_number_same_bits(number_t left, number_t right)
{
    size_t bits = num_get_prec_bits(left);
    if (!bits || bits != num_get_prec_bits(right))
        return false;
    mpfr_t a, b;
    mpfr_inits2(bits, a, b, (mpfr_ptr)0);
    bool ok = test_num_snapshot_to_mpfr(left, a) && test_num_snapshot_to_mpfr(right, b) &&
              mpfr_equal_p(a, b) && (!mpfr_zero_p(a) || mpfr_signbit(a) == mpfr_signbit(b));
    mpfr_clears(a, b, (mpfr_ptr)0);
    return ok;
}

/* Require an independent mathematical rounding, rather than reproducing a previous backend's last-bit error. */
bool test_number_unary_reference(number_t actual, number_t input,
                                 int (*evaluate)(mpc_ptr, mpc_srcptr, mpc_rnd_t))
{
    size_t bits = num_get_prec_bits(actual);
    if (!bits || bits > 32768 || !evaluate || !num_is_finite(actual))
        return false;
    mpfr_prec_t working = (mpfr_prec_t)bits + 256;
    mpc_t argument, reference, rounded;
    mpc_init2(argument, working); mpc_init2(reference, working); mpc_init2(rounded, (mpfr_prec_t)bits);
    bool ok = test_number_to_mpc(argument, input);
    if (ok) {
        evaluate(reference, argument, MPC_RNDNN);
        mpfr_srcptr coordinates[] = {mpc_realref(reference), mpc_imagref(reference)};
        for (unsigned i = 0; ok && i < 2; ++i)
            ok = mpfr_number_p(coordinates[i]) && (mpfr_zero_p(coordinates[i]) ||
                mpfr_can_round(coordinates[i], working - 2, MPFR_RNDN, MPFR_RNDN, (mpfr_prec_t)bits));
    }
    number_t expected = {0};
    if (ok) {
        mpc_set(rounded, reference, MPC_RNDNN);
        expected = test_number_from_mpc(rounded, bits);
        ok = num_is_valid(expected) && num_eq(actual, expected);
    }
    num_destroy(&expected);
    mpc_clear(argument); mpc_clear(reference); mpc_clear(rounded);
    return ok;
}

typedef legacy_number_t (*archived_unary_t)(legacy_number_t input, unsigned parameter);

static legacy_number_t archived_lambert(legacy_number_t input, unsigned parameter)
{
    (void)parameter;
    return legacy_num_lambert_W0(input);
}

static legacy_number_t archived_polygamma(legacy_number_t input, unsigned order)
{
    return legacy_num_polygamma(order, input);
}

/* Two independently widened calculations must agree after rounding to the candidate's advertised budget. */
static bool archived_rounded_reference(number_t actual, number_t input, unsigned parameter, archived_unary_t evaluate)
{
    size_t bits = num_get_prec_bits(actual), saved = legacy_num_get_default_prec_bits();
    if (!bits || bits > 32768 || !num_is_finite(actual)) return false;
    size_t display_precision = fmt_precision_digits();
    bool ok = true;
    for (size_t extra = 256; ok && extra <= 512; extra *= 2) {
        size_t working = bits + extra;
        legacy_number_t source = LEGACY_NUM_NAN, value = LEGACY_NUM_NAN;
        mpc_t reference;
        mpc_init2(reference, (mpfr_prec_t)working);
        ok = bench_number_try_from_number(input, working, true, &source);
        if (ok) {
            value = evaluate(source, parameter);
            ok = bench_number_to_mpc(value, reference);
        }
        number_t expected = ok ? test_number_from_mpc(reference, bits) : (number_t){0};
        ok = ok && num_is_valid(expected) && num_eq(actual, expected);
        num_destroy(&expected);
        legacy_num_destroy(&value); legacy_num_destroy(&source);
        mpc_clear(reference);
    }
    legacy_num_set_default_prec_bits(saved);
    return fmt_precision_digits() == display_precision && ok;
}

/* The old variable-precision algorithm is independent of the new finite kernels and fixed qfloat result. */
bool test_number_lambert_reference(number_t actual, number_t input)
{
    return archived_rounded_reference(actual, input, 0, archived_lambert);
}

/* Fixed-component containers are checked at their actual precision, with independent wider real/complex work. */
bool test_number_polygamma_reference(number_t actual, number_t input, unsigned order)
{
    return archived_rounded_reference(actual, input, order, archived_polygamma);
}

/* Preserve the archived attempt's reject-without-writing contract and its original full-width inputs. */
bool test_number_lerch_integer_reference(mpc_ptr output, number_t argument, number_t offset,
                                          unsigned degree, mpfr_prec_t target)
{
    size_t saved = legacy_num_get_default_prec_bits();
    legacy_number_t x = LEGACY_NUM_NAN, y = LEGACY_NUM_NAN;
    bool valid = bench_number_try_from_number(argument, target, num_is_complex_backend(argument), &x) &&
                 bench_number_try_from_number(offset, target, num_is_complex_backend(offset), &y);
    bool ok = valid && legacy_number_lerch_integer(output, x, y, degree, target);
    legacy_num_destroy(&x);
    legacy_num_destroy(&y);
    legacy_num_set_default_prec_bits(saved);
    return ok;
}
