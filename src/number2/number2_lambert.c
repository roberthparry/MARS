/**
 * @file number2_lambert.c
 * @brief Public real Lambert branches, bounded principal germ and selected complex continuations.
 *
 * The numerical facade recognises exact named -1/e and principal W(e) before floating capture. Numr
 * supplies original real-only operands to the native Numf enclosure solver. Non-axis Cartesian
 * principal targets in the bounded one-eighth rectangle use the Numc disk/residual solver.
 * The selected branch frontend additionally covers bounded Cartesian targets and axes using a
 * native local root disk and disjoint phase windows. Signed zeros and named axial identities are
 * handled before numerical continuation; the general unbounded mathematical domain remains unfinished.
 * Inputs and precision defaults are unchanged, and completed results follow normal Number2 scopes.
 */
#include <errno.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

static number2_t known_branch(number2_t source, const number2_backend_t *backend, bool lower)
{
    if (backend->kind == NUMBER2_COMPLEX) {
        if (!lower) {
            const numc_t *value = num2_payload(&source);
            return num2_complex_publish(numc_lambert_principal(numc_component(value, NUMC_REAL),
                numc_component(value, NUMC_IMAGINARY), num2_get_effective_prec_bits(source)));
        }
        errno = EDOM;
        return (number2_t){0};
    }
    numf_constant_t identity;
    if (backend->kind == NUMBER2_FLOAT && numf_constant_identity(num2_payload(&source), &identity)) {
        if (identity == NUMF_CONST_NEG_INV_E)
            return num2_clone(NUM2_NEG_ONE);
        if (!lower && identity == NUMF_CONST_E)
            return num2_clone(NUM2_ONE);
    }
    numr_t real = num2_real_borrow(source);
    if (!lower && numr_is_zero(&real))
        return num2_clone(source);
    return num2_float_publish(numf_lambert_w(&real, lower, num2_get_effective_prec_bits(source)));
}

static int named_identity(const numr_t *source, numf_constant_t *identity)
{
    if (!numr_is_named(source))
        return 0;
    numf_t *owned = NULL;
    const numf_t *value = numr_float_operand(source, 1, &owned);
    int status = value ? numf_constant_identity(value, identity) : -1;
    numf_free(owned);
    return status;
}

static number2_t axial_result(const numr_t *real, const numr_t *imaginary, int branch, size_t precision)
{
    bool lower_side = numr_signbit(imaginary);
    bool principal = branch == 0;
    bool decreasing = numr_sign(real) < 0 &&
        ((branch == -1 && !lower_side) || (branch == 1 && lower_side));
    if (!principal && !decreasing) {
        errno = EDOM;
        return (number2_t){0};
    }
    numf_constant_t identity;
    int named = named_identity(real, &identity);
    if (named < 0)
        return (number2_t){0};
    numf_t *r = NULL, *i = NULL;
    if (named && identity == NUMF_CONST_NEG_PI_2) {
        r = numf_small(0, precision);
        bool negative = principal ? lower_side : branch == -1;
        i = r ? numf_constant_work(negative ? NUMF_CONST_NEG_PI_2 : NUMF_CONST_PI_2, precision) : NULL;
    } else {
        if (named && identity == NUMF_CONST_NEG_INV_E)
            r = numf_small(-1, precision);
        else if (named && principal && identity == NUMF_CONST_E)
            r = numf_small(1, precision);
        else
            r = numf_lambert_w(real, decreasing, precision);
        i = r ? numf_small(0, precision) : NULL;
        if (i)
            i = numf_scaled_take(i, 0, lower_side != decreasing);
    }
    numc_t *value = r && i ? numc_capture_floats(r, i) : NULL;
    numf_free(r);
    numf_free(i);
    return num2_complex_publish(value);
}

static number2_t selected_branch(number2_t source, int branch)
{
    const number2_backend_t *backend = num2_backend_of(&source);
    if (!backend) {
        errno = EINVAL;
        return (number2_t){0};
    }
    if ((backend->kind != NUMBER2_COMPLEX && (branch == 0 || branch == -1)) ||
        (backend->kind == NUMBER2_COMPLEX && branch == 0)) {
        number2_t known = known_branch(source, backend, branch == -1);
        if (num2_is_valid(known) || errno != EDOM)
            return known;
    }
    numr_t scalar, zero = num2_real_borrow(NUM2_ZERO);
    const numr_t *real, *imaginary;
    if (backend->kind == NUMBER2_COMPLEX) {
        const numc_t *value = num2_payload(&source);
        real = numc_component(value, NUMC_REAL);
        imaginary = numc_component(value, NUMC_IMAGINARY);
    } else {
        scalar = num2_real_borrow(source);
        real = &scalar;
        imaginary = &zero;
    }
    if (numr_is_zero(real) && numr_is_zero(imaginary)) {
        if (!branch)
            return num2_clone(source);
        errno = EDOM;
        return (number2_t){0};
    }
    size_t precision = num2_get_effective_prec_bits(source);
    if (numr_is_zero(imaginary)) {
        number2_t axial = axial_result(real, imaginary, branch, precision);
        if (num2_is_valid(axial) || errno != EDOM)
            return axial;
    }
    return num2_complex_publish(numc_lambert_branch(real, imaginary, branch, precision));
}

/* Principal real identities and bounded complex continuation share the integer-selected root policy. */
number2_t num2_lambert_W0(const number2_t source)
{
    return selected_branch(source, 0);
}

/* Preserve the decreasing real branch and continue its minus-one complex branch through the same selector. */
number2_t num2_lambert_Wm1(const number2_t source)
{
    return selected_branch(source, -1);
}

/* Product log shares the principal operation, including its wider bounded Cartesian domain. */
number2_t num2_productlog(const number2_t source)
{
    return selected_branch(source, 0);
}

/* Validate the integer label without changing source precision before shared native continuation. */
number2_t num2_lambert_Wn(const number2_t label, const number2_t source)
{
    int branch;
    if (!num2_int_argument(label, &branch))
        return (number2_t){0};
    return selected_branch(source, branch);
}
