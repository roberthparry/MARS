/**
 * @file lerch_reference.c
 * @brief Independent widened established Lerch evaluation from complete original numerical operands.
 *
 * The reference imports exact fractions and ordinary finite values independently. Named pi uses
 * MPFR's constant generation; neither candidate powers nor candidate answers supply reference digits.
 * Owning benchmarks invoke this code in a waited child to isolate established result-cache warming.
 */
#include <string.h>
#include <mpfr.h>
#include <mpc.h>

#include "number-t.h"
#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#include "lerch_reference.h"

static bool coordinate(number2_t source, mpfr_ptr destination)
{
    const char *name = num2_constant_name(source);
    if (name && !strcmp(name, "π")) { mpfr_const_pi(destination, MPFR_RNDN); return true; }
    return test_num2_real_to_mpfr(source, destination);
}

/* Construct new established wider operands before evaluating a separate reference result. */
bool test_lerch_reference(const number2_t inputs[3], size_t working, mpfr_ptr real, mpfr_ptr imaginary)
{
    number_t sources[3] = {NUM_NAN, NUM_NAN, NUM_NAN};
    bool ok = true, cartesian = false;
    for (unsigned k = 0; k < 3; ++k) cartesian = cartesian || !num2_is_real(inputs[k]);
    for (unsigned k = 0; ok && k < 3; ++k) {
        mpc_t captured;
        mpc_init2(captured, working);
        number2_t x = num2_real_part(inputs[k]), y = num2_imag_part(inputs[k]);
        ok = coordinate(x, mpc_realref(captured)) && coordinate(y, mpc_imagref(captured));
        num2_destroy(&x); num2_destroy(&y);
        if (ok) sources[k] = cartesian ? bench_number_from_mpc(captured, working) :
            bench_number_from_mpfr(mpc_realref(captured), working);
        mpc_clear(captured);
    }
    number_t value = ok ? num_lerch_phi(sources[0], sources[1], sources[2]) : NUM_NAN;
    /* Phi(z,-2,1)=(1+z)/(1-z)^3 follows directly from differentiating the geometric
     * series twice. It also supplies a continuation where the established integer shortcut
     * declines and the fallback defining series cannot converge. No native recurrence is reused. */
    number_t negative_two = num_create_from_long(-2);
    bool identity = ok && num_eq(sources[1], negative_two) && num_eq(sources[2], NUM_ONE);
    num_destroy(&negative_two);
    if (identity) {
        mpc_t z, numerator, denominator;
        mpc_init2(z, working); mpc_init2(numerator, working); mpc_init2(denominator, working);
        ok = bench_number_to_mpc(sources[0], z);
        if (ok) {
            mpc_add_ui(numerator, z, 1, MPC_RNDNN); mpc_ui_sub(denominator, 1, z, MPC_RNDNN);
            mpc_pow_ui(denominator, denominator, 3, MPC_RNDNN); mpc_div(numerator, numerator, denominator, MPC_RNDNN);
            ok = mpfr_number_p(mpc_realref(numerator)) && mpfr_number_p(mpc_imagref(numerator));
            if (ok) { mpfr_set(real, mpc_realref(numerator), MPFR_RNDN);
                      mpfr_set(imaginary, mpc_imagref(numerator), MPFR_RNDN); }
        }
        mpc_clear(z); mpc_clear(numerator); mpc_clear(denominator);
        num_destroy(&value);
        for (unsigned k = 0; k < 3; ++k) num_destroy(sources + k);
        return ok;
    }
    number_t x = num_real_part(value), y = num_imag_part(value);
    ok = ok && bench_number_to_mpfr(x, real) && bench_number_to_mpfr(y, imaginary);
    num_destroy(&x); num_destroy(&y); num_destroy(&value);
    for (unsigned k = 0; k < 3; ++k) num_destroy(sources + k);
    return ok;
}
