/**
 * @file number2_gamma_inc.c
 * @brief Original-source public incomplete-Gamma dispatch, exact traits and principal continuation.
 *
 * Four direct output columns share validation, participating precision and independent real-only
 * component views. Original integral poles and zero-coordinate identities are decided before capture.
 * The unit-shape identity reuses the existing source-preserving elementary coordinator. Numf owns
 * real numerical work and Numc owns principal Cartesian work; neither receives a rounded public
 * intermediate or retains a caller address. The local experiment changes no production interface.
 */
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

/* A failed exact-dyadic capture declines the trait; a rounded named/rational source never supplies one. */
static bool shape_trait(const numr_t *source, int *twice)
{
    *twice = INT_MIN;
    numf_t *exact = NULL;
    const numf_t *ordinary = numr_ordinary_float_borrow(source);
    if (!ordinary) {
        int captured = numr_capture_dyadic(source, 64, &exact);
        if (captured <= 0)
            return captured == 0;
    }
    numf_view_t view;
    bool ok = numf_borrow(ordinary ? ordinary : exact, &view);
    if (ok && !view.count)
        *twice = 0;
    if (ok && view.count == 1 && view.scale >= -1 && view.scale < 30 &&
        view.words[0] <= ((uint64_t)INT_MAX >> (view.scale + 1))) {
        int magnitude = (int)(view.words[0] << (view.scale + 1));
        *twice = view.negative ? -magnitude : magnitude;
    }
    numf_free(exact);
    return ok;
}

static number2_t preserve_cartesian(number2_t result, bool cartesian)
{
    if (!cartesian || !num2_is_valid(result) || num2_backend_of(&result)->kind == NUMBER2_COMPLEX)
        return result;
    number2_t pair = num2_create_from_parts(result, NUM2_ZERO);
    num2_destroy(&result);
    return pair;
}

static number2_t small_result(long value, size_t precision, bool cartesian)
{
    return preserve_cartesian(num2_float_publish(numf_small(value, precision)), cartesian);
}

static number2_t exact_coordinate(const numr_t *source)
{
    numr_t copied = numr_clone(source);
    number2_t value = num2_real_export(&copied), numerator = {0}, denominator = {0}, result = {0};
    if (num2_is_valid(value) && num2_get_fraction_parts(value, &numerator, &denominator))
        result = num2_div(numerator, denominator);
    num2_destroy(&value);
    num2_destroy(&numerator);
    num2_destroy(&denominator);
    numr_destroy(&copied);
    return result;
}

/* Resolve an apparent polynomial zero using original exact fractions, never rounded work digits. */
int num2_gamma_inc_polynomial_zero(const numr_t coordinate[2], unsigned shape)
{
    if (!coordinate || shape < 1 || shape > 64) {
        errno = EINVAL;
        return -1;
    }
    for (unsigned part = 0; part < 2; ++part) {
        if (numr_is_named(coordinate + part))
            return 0;
        const numf_t *ordinary = numr_ordinary_float_borrow(coordinate + part);
        numf_view_t view;
        if (ordinary && (!numf_borrow(ordinary, &view) || view.scale < -65536 || view.scale > 65536))
            return 0;
    }
    number2_t real = exact_coordinate(coordinate), imaginary = exact_coordinate(coordinate + 1);
    number2_t z = num2_is_valid(real) && num2_is_valid(imaginary) ?
        num2_create_from_parts(real, imaginary) : (number2_t){0};
    num2_destroy(&real);
    num2_destroy(&imaginary);
    number2_t coefficient = num2_clone(NUM2_ONE), value = num2_clone(NUM2_ONE);
    bool ok = num2_is_valid(z) && num2_is_valid(coefficient) && num2_is_valid(value);
    for (unsigned index = shape - 1; index && ok; --index) {
        number2_t next_coefficient = num2_mul_long(coefficient, index);
        number2_t product = num2_mul(value, z);
        number2_t next = num2_is_valid(product) && num2_is_valid(next_coefficient) ?
            num2_add(product, next_coefficient) : (number2_t){0};
        num2_destroy(&product);
        num2_destroy(&coefficient);
        num2_destroy(&value);
        coefficient = next_coefficient;
        value = next;
        ok = num2_is_valid(value) && num2_is_valid(coefficient);
    }
    int result = ok ? (num2_is_zero(value) ? 1 : 0) : -1;
    num2_destroy(&coefficient);
    num2_destroy(&value);
    num2_destroy(&z);
    return result;
}

static number2_t unit_shape(number2_t coordinate, numf_gamma_inc_kind_t kind, size_t precision, bool cartesian)
{
    bool upper = (kind & 1) != 0;
    number2_t negative = num2_neg(coordinate);
    number2_t result = num2_is_valid(negative) ?
        num2_unary_math_work(negative, upper ? NUMF_EXP : NUMF_EXPM1, precision) : (number2_t){0};
    num2_destroy(&negative);
    if (!upper && num2_is_valid(result)) {
        number2_t opposite = num2_neg(result);
        num2_destroy(&result);
        result = opposite;
    }
    return preserve_cartesian(result, cartesian);
}

static number2_t incomplete_gamma(number2_t shape, number2_t coordinate, numf_gamma_inc_kind_t kind)
{
    const number2_t originals[] = {shape, coordinate};
    numr_t sources[4], zero = num2_real_borrow(NUM2_ZERO);
    size_t precision = 0;
    bool cartesian = false, real_shape = true, real_coordinate = true;
    for (unsigned index = 0; index < 2; ++index) {
        const number2_backend_t *backend = num2_backend_of(originals + index);
        if (!backend) {
            errno = EINVAL;
            return (number2_t){0};
        }
        size_t bits = num2_get_effective_prec_bits(originals[index]);
        if (bits > precision)
            precision = bits;
        bool complex_operand = backend->kind == NUMBER2_COMPLEX;
        cartesian |= complex_operand;
        const numc_t *pair = complex_operand ? num2_payload(originals + index) : NULL;
        sources[2 * index] = complex_operand ? *numc_component(pair, NUMC_REAL) :
                                              num2_real_borrow(originals[index]);
        sources[2 * index + 1] = complex_operand ? *numc_component(pair, NUMC_IMAGINARY) : zero;
        if (!index)
            real_shape = numr_is_zero(sources + 1);
        else
            real_coordinate = numr_is_zero(sources + 3);
    }
    bool coordinate_zero = numr_is_zero(sources + 2) && real_coordinate;
    bool integral_shape = real_shape && numr_is_integer(sources);
    bool pole = integral_shape && numr_sign(sources) <= 0;
    if (pole && (kind == NUMF_GAMMA_INC_LOWER || coordinate_zero)) {
        errno = EDOM;
        return (number2_t){0};
    }
    if (pole && kind >= NUMF_GAMMA_INC_P)
        return small_result(kind == NUMF_GAMMA_INC_P ? 1 : 0, precision, cartesian);
    if (coordinate_zero && kind != NUMF_GAMMA_INC_UPPER)
        return small_result(kind == NUMF_GAMMA_INC_Q ? 1 : 0, precision, cartesian);
    int twice_shape = INT_MIN;
    if (real_shape && !shape_trait(sources, &twice_shape))
        return (number2_t){0};
    if (twice_shape == 2) {
        const numf_t *ordinary = real_coordinate ? numr_ordinary_float_borrow(sources + 2) : NULL;
        numf_view_t view;
        bool bounded = ordinary && precision <= 106 && numf_top(ordinary) >= -32 &&
            numf_top(ordinary) <= 1 && numf_borrow(ordinary, &view);
        double trial = bounded ? numf_trial_value(&view) : 0;
        bool unit_region = bounded && (precision <= 53 ? trial >= -1 && trial <= 1 :
            numf_top(ordinary) >= -16 && numf_top(ordinary) <= -1);
        if (bounded && unit_region) {
            numf_t *value = numf_gamma_inc(sources, sources + 2, twice_shape, kind, precision);
            return preserve_cartesian(num2_float_publish(value), cartesian);
        }
        return unit_shape(coordinate, kind, precision, cartesian);
    }
    if (coordinate_zero && real_shape && twice_shape > 0 && !(twice_shape & 1) &&
        (unsigned)twice_shape / 2 <= 2 * precision + 16) {
        number2_t factorial = num2_factorial((unsigned)twice_shape / 2 - 1);
        numf_t *value = num2_is_valid(factorial) ? numf_from_fraction(factorial, NUM2_ONE, precision) : NULL;
        num2_destroy(&factorial);
        return preserve_cartesian(num2_float_publish(value), cartesian);
    }
    bool negative_cut = real_coordinate && numr_sign(sources + 2) < 0;
    bool real_continuation = real_shape && real_coordinate &&
        (!negative_cut || (integral_shape && numr_sign(sources) > 0));
    if (real_continuation) {
        numf_t *value = numf_gamma_inc(sources, sources + 2, twice_shape, kind, precision);
        return preserve_cartesian(num2_float_publish(value), cartesian);
    }
    return num2_complex_publish(numc_gamma_inc(sources, twice_shape, kind, precision));
}

/* Select lower incomplete Gamma without consuming either original operand. */
number2_t num2_gammainc_lower(const number2_t a, const number2_t z)
{
    return incomplete_gamma(a, z, NUMF_GAMMA_INC_LOWER);
}

/* Select the independently evaluated upper tail or its guarded complement. */
number2_t num2_gammainc_upper(const number2_t a, const number2_t z)
{
    return incomplete_gamma(a, z, NUMF_GAMMA_INC_UPPER);
}

/* Normalise the lower tail before publication at the participating precision. */
number2_t num2_gammainc_P(const number2_t a, const number2_t z)
{
    return incomplete_gamma(a, z, NUMF_GAMMA_INC_P);
}

/* Preserve small upper probabilities rather than subtracting rounded public values. */
number2_t num2_gammainc_Q(const number2_t a, const number2_t z)
{
    return incomplete_gamma(a, z, NUMF_GAMMA_INC_Q);
}
