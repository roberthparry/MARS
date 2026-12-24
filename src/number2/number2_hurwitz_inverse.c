/**
 * @file number2_hurwitz_inverse.c
 * @brief Original-source dispatch for monotone Hurwitz inverses and inverse Riemann-zeta derivative.
 *
 * Borrowed original real components remain live throughout native inverse work. The greater stored input
 * budget governs the answer; the native finite engine escapes its accepted owner before publication.
 * Real-valued Cartesian arguments preserve their container without exposing component representations.
 */
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_SCOPE_INTERNAL_ACCESS
#include "number2_scope_internal.h"
#define MARS_NUMBER2_HURWITZ_INVERSE_INTERNAL_ACCESS
#include "number2_hurwitz_inverse_internal.h"

typedef struct {
    int target_sign;
    bool strict_parameter, target_above_one_at_one;
} domain_t;

static const domain_t domains[NUMBER2_INVERSE_ZETA_COUNT] = {
    [NUMBER2_INVERSE_HURWITZ_SHIFT]    = { 1, true,  false},
    [NUMBER2_INVERSE_HURWITZ_EXPONENT] = { 1, false, true },
    [NUMBER2_INVERSE_ZETA_DERIVATIVE]  = {-1, false, false},
};

static number2_t inverse(number2_t target, number2_t parameter, number2_zeta_inverse_kind_t kind)
{
    if (!num2_is_valid(target) || !num2_is_valid(parameter)) { errno = EINVAL; return (number2_t){0}; }
    const domain_t *domain = domains + kind;
    if (!num2_is_finite(target) || !num2_is_finite(parameter) || !num2_is_real(target) || !num2_is_real(parameter) ||
        num2_sign(target) != domain->target_sign ||
        (domain->strict_parameter ? !num2_gt(parameter, NUM2_ONE) : !num2_ge(parameter, NUM2_ONE)) ||
        (domain->target_above_one_at_one && num2_eq(parameter, NUM2_ONE) && !num2_gt(target, NUM2_ONE))) {
        errno = EDOM; return (number2_t){0};
    }
    size_t precision = num2_get_prec_bits(target), other = num2_get_prec_bits(parameter);
    if (other > precision) precision = other;
    if (!precision) precision = num2_get_default_prec_bits();
    if (precision > 8192) { errno = ERANGE; return (number2_t){0}; }
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    number2_t y = num2_real_part(target), fixed = num2_real_part(parameter);
    if (!num2_is_valid(y) || !num2_is_valid(fixed)) return (number2_t){0};
    numr_t original_y = num2_real_borrow(y), original_fixed = num2_real_borrow(fixed);
    numf_t *root = numf_hurwitz_inverse(&original_y, &original_fixed, kind, precision);
    number2_t result = num2_float_publish(root);
    bool cartesian = num2_backend_of(&target)->kind == NUMBER2_COMPLEX ||
                     num2_backend_of(&parameter)->kind == NUMBER2_COMPLEX;
    if (num2_is_valid(result) && cartesian) {
        number2_t imaginary = num2_float_publish(numf_small(0, precision));
        result = num2_is_valid(imaginary) ? num2_create_from_parts(result, imaginary) : (number2_t){0};
    }
    return num2_scope_result(&scope, result);
}

/* Recover the unique positive shift while borrowing both original real inputs unchanged. */
number2_t num2_invzetah_a(number2_t target, number2_t exponent)
{
    return inverse(target, exponent, NUMBER2_INVERSE_HURWITZ_SHIFT);
}

/* Recover the unique exponent above one on the fixed-shift positive monotone branch. */
number2_t num2_invzetah_s(number2_t target, number2_t shift)
{
    return inverse(target, shift, NUMBER2_INVERSE_HURWITZ_EXPONENT);
}

/* Recover the positive real inverse derivative without exposing the private fixed shift. */
number2_t num2_zetapinv(const number2_t target)
{
    return inverse(target, NUM2_ONE, NUMBER2_INVERSE_ZETA_DERIVATIVE);
}
