/**
 * @file number2_sinc.c
 * @brief Representation dispatch and exact identities for native normalised sinc and its real inverse.
 *
 * Numr owns integrality decisions; Numf owns original-source real and imaginary-axis evaluation,
 * and Numc owns bounded non-real component work. Mathematically real axes publish scalar owners.
 * Integer zeros and the zero-argument unit value retain exact immortal storage without scratch.
 * No reference numerical engine supplies a value, coefficient or acceptance decision.
 */
#include <errno.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"

static number2_t real_value(const numr_t *source, size_t precision)
{
    if (numr_is_zero(source))
        return num2_with_display(num2_clone(NUM2_ONE), NUM2_DISPLAY_FLOATING);
    if (numr_is_integer(source))
        return num2_with_display(num2_clone(NUM2_ZERO), NUM2_DISPLAY_FLOATING);
    return num2_float_publish(numf_sinc(source, precision));
}

/* Keep exact real identities and independently captured complex coordinates in their owning families. */
number2_t num2_sinc(number2_t source)
{
    const number2_backend_t *backend = num2_backend_of(&source);
    if (!backend) {
        errno = EINVAL;
        return (number2_t){0};
    }
    size_t precision = num2_get_effective_prec_bits(source);
    if (backend->kind != NUMBER2_COMPLEX) {
        numr_t real = num2_real_borrow(source);
        return real_value(&real, precision);
    }
    const numc_t *value = num2_payload(&source);
    const numr_t *real = numc_component(value, NUMC_REAL), *imaginary = numc_component(value, NUMC_IMAGINARY);
    if (numr_is_zero(imaginary))
        return real_value(real, precision);
    if (numr_is_zero(real))
        return num2_float_publish(numf_sinc_imaginary(imaginary, precision));
    return num2_complex_publish(numc_sinc(real, imaginary, precision));
}

/* Real-axis complex targets retain the inverse germ's oppositely signed imaginary zero. */
number2_t num2_invsinc(number2_t source)
{
    const number2_backend_t *backend = num2_backend_of(&source);
    if (!backend) {
        errno = EINVAL;
        return (number2_t){0};
    }
    if (backend->kind != NUMBER2_COMPLEX) {
        numr_t real = num2_real_borrow(source);
        if (numr_is_zero(&real))
            return num2_with_display(num2_clone(NUM2_ONE), NUM2_DISPLAY_FLOATING);
        if (numr_is_integer(&real) && num2_is_one(source))
            return num2_with_display(num2_clone(NUM2_ZERO), NUM2_DISPLAY_FLOATING);
        return num2_float_publish(numf_sinc_inverse(&real, num2_get_effective_prec_bits(source)));
    }
    const numc_t *value = num2_payload(&source);
    const numr_t *imaginary = numc_component(value, NUMC_IMAGINARY);
    if (!numr_is_zero(imaginary)) {
        errno = EDOM;
        return (number2_t){0};
    }
    size_t precision = num2_get_effective_prec_bits(source);
    numf_t *root = numf_sinc_inverse(numc_component(value, NUMC_REAL), precision);
    numf_t *zero = root ? numf_small(0, precision) : NULL;
    zero = numf_scaled_take(zero, 0, !numr_signbit(imaginary));
    numr_t real_owner = {0}, imaginary_owner = {0};
    if (root && zero) {
        real_owner = numr_take_float(&root);
        imaginary_owner = numr_take_float(&zero);
    }
    numc_t *result = numr_kind(&real_owner) != NUMR_INVALID && numr_kind(&imaginary_owner) != NUMR_INVALID ?
        numc_take(&real_owner, &imaginary_owner) : NULL;
    numf_free(root);
    numf_free(zero);
    numr_destroy(&real_owner);
    numr_destroy(&imaginary_owner);
    return num2_complex_publish(result);
}
