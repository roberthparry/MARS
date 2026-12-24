/**
 * @file number2_waveform.c
 * @brief Exact real step, rectangular, triangular and aperture waveform profiles.
 *
 * All concrete real representations share exact support decisions. Floating bounds inspect canonical
 * dyadic exponents; rational bounds compare borrowed digits with a virtual one-bit shift. No large
 * integer or fraction is rounded merely to choose a side of a discontinuity. Complex values with zero
 * imaginary component use their real value; genuinely non-real arguments have no ordered support.
 */
#include <errno.h>
#include <stdint.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_RATIONAL_INTERNAL_ACCESS
#include "number2_rational_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"

typedef struct {
    number2_t real, owned;
    number2_kind_t kind;
    int sign;
    union {
        numf_view_t floating;
        numq_view_t fraction;
    } view;
} waveform_argument_t;

/* Borrow ordinary real storage, cloning only a real component contained in a complex owner. */
static bool waveform_argument(number2_t number, waveform_argument_t *argument)
{
    *argument = (waveform_argument_t){.real = number};
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend) {
        errno = EINVAL;
        return false;
    }
    if (backend->kind == NUMBER2_COMPLEX) {
        if (!num2_is_real(number)) {
            errno = EDOM;
            return false;
        }
        argument->owned = num2_real_part(number);
        argument->real = argument->owned;
        backend = num2_backend_of(&argument->real);
        if (!backend)
            return false;
    }
    argument->kind = backend->kind;
    if (backend->kind == NUMBER2_FLOAT) {
        numf_view_t *view = &argument->view.floating;
        if (!numf_borrow(num2_payload(&argument->real), view)) {
            num2_destroy(&argument->owned);
            return false;
        }
        argument->sign = !view->count ? 0 : view->negative ? -1 : 1;
    } else if (backend->kind == NUMBER2_RATIONAL) {
        numq_view_t *view = &argument->view.fraction;
        if (!numq_borrow(num2_payload(&argument->real), view)) {
            num2_destroy(&argument->owned);
            return false;
        }
        argument->sign = !view->numerator_count ? 0 : view->negative ? -1 : 1;
    } else
        argument->sign = num2_sign_of(&argument->real);
    return true;
}

/* Compare 2*n against d for half-radius support, or n against d for unit-radius support.
 * Equal bit lengths require an exact high-to-low digit comparison; no product or shifted owner is made. */
static int rational_radius_order(const numq_view_t *value, bool half)
{
    if (!value->numerator_count)
        return -1;
    size_t n = value->numerator_count, d = value->denominator_count;
    __int128 numerator_bits = (__int128)n * 64 - __builtin_clzll(value->numerator[n - 1]) + half;
    __int128 denominator_bits = (__int128)d * 64 - __builtin_clzll(value->denominator[d - 1]);
    if (numerator_bits != denominator_bits)
        return numerator_bits < denominator_bits ? -1 : 1;
    for (size_t i = d; i--;) {
        uint64_t word = i < n ? value->numerator[i] << half : 0;
        if (half && i && i - 1 < n)
            word |= value->numerator[i - 1] >> 63;
        if (word != value->denominator[i])
            return word < value->denominator[i] ? -1 : 1;
    }
    return 0;
}

/* Canonical non-zero floating digits are odd. At a matching top exponent, only the one-word
 * significand one equals the support radius; every other significand is strictly larger. */
static int waveform_radius_order(const waveform_argument_t *argument, bool half)
{
    if (!argument->sign)
        return -1;
    if (argument->kind == NUMBER2_FLOAT) {
        const numf_view_t *value = &argument->view.floating;
        __int128 top = (__int128)value->scale + (__int128)value->count * 64 -
                       __builtin_clzll(value->words[value->count - 1]);
        int boundary = half ? 0 : 1;
        if (top != boundary)
            return top < boundary ? -1 : 1;
        return value->count == 1 && value->words[0] == 1 ? 0 : 1;
    }
    if (argument->kind == NUMBER2_RATIONAL)
        return rational_radius_order(&argument->view.fraction, half);
    if (half)
        return 1;
    return num2_word_count(&argument->real) == 1 && num2_word(&argument->real, 0) == 1 ? 0 : 1;
}

/* Both discontinuous even profiles share their exact support and endpoint policy. */
static number2_t rectangular_profile(number2_t number, bool half)
{
    static const number2_t *const levels[] = {&NUM2_ONE, &NUM2_HALF, &NUM2_ZERO};
    waveform_argument_t argument;
    if (!waveform_argument(number, &argument))
        return (number2_t){0};
    int order = waveform_radius_order(&argument, half);
    num2_destroy(&argument.owned);
    return num2_clone(*levels[order + 1]);
}

/* Unit step preserves exact half-height at either signed zero. */
number2_t num2_step(const number2_t number)
{
    static const number2_t *const levels[] = {&NUM2_ZERO, &NUM2_HALF, &NUM2_ONE};
    waveform_argument_t argument;
    if (!waveform_argument(number, &argument))
        return (number2_t){0};
    int sign = argument.sign;
    num2_destroy(&argument.owned);
    return num2_clone(*levels[sign + 1]);
}

/* Unit-width rectangular support uses exact endpoints at minus and plus one half. */
number2_t num2_rect(const number2_t number)
{
    return rectangular_profile(number, true);
}

/* The triangular interior retains exact fractions or the original floating precision. */
number2_t num2_tri(const number2_t number)
{
    waveform_argument_t argument;
    if (!waveform_argument(number, &argument))
        return (number2_t){0};
    number2_t result;
    if (waveform_radius_order(&argument, false) >= 0)
        result = num2_clone(NUM2_ZERO);
    else if (argument.kind == NUMBER2_FLOAT) {
        const numf_t *source = num2_payload(&argument.real);
        size_t precision = num2_get_effective_prec_bits(argument.real);
        numf_t *value = numf_with_long(source, argument.sign < 0 ? 1 : -1, NUMF_ADD, precision);
        if (value && argument.sign >= 0)
            value = numf_scaled_take(value, 0, true);
        result = num2_float_publish(value);
    } else {
        number2_t magnitude = num2_abs(argument.real);
        result = num2_is_valid(magnitude) ? num2_sub(NUM2_ONE, magnitude) : (number2_t){0};
        num2_destroy(&magnitude);
    }
    num2_destroy(&argument.owned);
    return result;
}

/* The unit-radius aperture shares rectangular endpoint handling without duplicating comparisons. */
number2_t num2_circ(const number2_t number)
{
    return rectangular_profile(number, false);
}
