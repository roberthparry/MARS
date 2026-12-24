/**
 * @file hurwitz_reference.c
 * @brief Independent widened established Hurwitz references for ordinary tests and owning timings.
 *
 * Stored original coordinates are imported before separate MPFR/MPC-based established evaluation. Native
 * coefficient caches and recurrences never supply reference digits. Timing programmes call this only in
 * a waited child, preserving their parent engines' cold-cache state.
 */
#include <string.h>
#include <mpfr.h>
#include <mpc.h>

#include "number-t.h"
#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#include "hurwitz_reference.h"

static bool original_coordinate(number2_t source, mpfr_ptr output)
{
    const char *name = num2_constant_name(source);
    if (name && !strcmp(name, "π")) { mpfr_const_pi(output, MPFR_RNDN); return true; }
    if (num2_sign(source) < 0) {
        number2_t opposite = num2_neg(source);
        name = num2_constant_name(opposite);
        bool pi = name && !strcmp(name, "π");
        num2_destroy(&opposite);
        if (pi) { mpfr_const_pi(output, MPFR_RNDN); mpfr_neg(output, output, MPFR_RNDN); return true; }
    }
    return test_num2_real_to_mpfr(source, output);
}

/* Compute one independent wider result and round each final coordinate to its caller's reference budget. */
bool test_hurwitz_reference(number2_t exponent, number2_t shift, bool derivative,
                       size_t working, mpfr_ptr real, mpfr_ptr imaginary)
{
    mpc_t s, a;
    mpc_init2(s, working); mpc_init2(a, working);
    bool ok = true;
    number2_t sources[] = {exponent, shift};
    mpc_ptr captures[] = {s, a};
    for (unsigned k = 0; ok && k < 2; ++k) {
        number2_t x = num2_real_part(sources[k]), y = num2_imag_part(sources[k]);
        ok = original_coordinate(x, mpc_realref(captures[k])) &&
             original_coordinate(y, mpc_imagref(captures[k]));
        num2_destroy(&x); num2_destroy(&y);
    }
    if (ok && !derivative && mpfr_zero_p(mpc_imagref(s)) && mpfr_zero_p(mpc_imagref(a)) &&
        (mpfr_cmp_ui(mpc_realref(a), 1) == 0 || mpfr_cmp_d(mpc_realref(a), .5) == 0)) {
        /* This independent identity also settles exact trivial zeros without comparing two EM residues. */
        mpfr_t value, factor;
        mpfr_inits2(working, value, factor, (mpfr_ptr)0);
        mpfr_zeta(value, mpc_realref(s), MPFR_RNDN);
        if (mpfr_cmp_d(mpc_realref(a), .5) == 0) {
            mpfr_exp2(factor, mpc_realref(s), MPFR_RNDN); mpfr_sub_ui(factor, factor, 1, MPFR_RNDN);
            mpfr_mul(value, value, factor, MPFR_RNDN);
        }
        ok = mpfr_number_p(value);
        if (ok) { mpfr_set(real, value, MPFR_RNDN); mpfr_set_zero(imaginary, 1); }
        mpfr_clears(value, factor, (mpfr_ptr)0); mpc_clear(s); mpc_clear(a);
        return ok;
    }
    bool cartesian = !num2_is_real(exponent) || !num2_is_real(shift);
    number_t order = ok ? (cartesian ? bench_number_from_mpc(s, working) :
                                      bench_number_from_mpfr(mpc_realref(s), working)) : NUM_NAN;
    number_t point = ok ? (cartesian ? bench_number_from_mpc(a, working) :
                                      bench_number_from_mpfr(mpc_realref(a), working)) : NUM_NAN;
    number_t result = ok ? (derivative ? num_zatahp(order, point) : num_zetah(order, point)) : NUM_NAN;
    number_t x = num_real_part(result), y = num_imag_part(result);
    ok = ok && bench_number_to_mpfr(x, real) && bench_number_to_mpfr(y, imaginary);
    num_destroy(&x); num_destroy(&y); num_destroy(&result); num_destroy(&order); num_destroy(&point);
    mpc_clear(s); mpc_clear(a);
    return ok;
}

/* Adapt the established unary derivative inverse to the shared independent inverse dispatch. */
static number_t derivative_inverse(number_t target, number_t parameter)
{
    (void)parameter;
    return num_zetapinv(target);
}

static number_t (*const inverse_functions[])(number_t, number_t) = {
    [0] = num_invzetah_s,
    [1] = num_invzetah_a,
    [2] = derivative_inverse,
};

/* Retain original input digits through a separate established real inverse at the requested wider budget. */
bool test_hurwitz_inverse_reference(number2_t target, number2_t parameter, unsigned branch,
                                     size_t working, mpfr_ptr real, mpfr_ptr imaginary)
{
    mpfr_t y, fixed;
    mpfr_inits2(working, y, fixed, (mpfr_ptr)0);
    number2_t original_y = num2_real_part(target), original_fixed = num2_real_part(parameter);
    bool ok = branch < sizeof(inverse_functions) / sizeof(*inverse_functions) &&
              original_coordinate(original_y, y) && original_coordinate(original_fixed, fixed);
    number_t captured_y = ok ? bench_number_from_mpfr(y, working) : NUM_NAN;
    number_t captured_fixed = ok ? bench_number_from_mpfr(fixed, working) : NUM_NAN;
    number_t result = ok ? inverse_functions[branch](captured_y, captured_fixed) : NUM_NAN;
    ok = ok && bench_number_to_mpfr(result, real);
    if (ok) mpfr_set_zero(imaginary, 1);
    num_destroy(&result); num_destroy(&captured_y); num_destroy(&captured_fixed);
    num2_destroy(&original_y); num2_destroy(&original_fixed);
    mpfr_clears(y, fixed, (mpfr_ptr)0);
    return ok;
}
