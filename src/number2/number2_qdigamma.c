/**
 * @file number2_qdigamma.c
 * @brief Original-input q-digamma dispatch, real pole offsets and principal Cartesian continuation.
 *
 * Real positive bases retain the distance from one before work captures. Negative real arguments
 * retain their original distance from the nearest pole rather than subtracting rounded captures.
 * The finite implementation uses independent native arithmetic; every refinement starts from the
 * same borrowed sources. Cartesian bases use their principal logarithms and a geometric modulus tail.
 * Result scopes and the widest effective input precision follow Number2 policy.
 */
#include <errno.h>
#include <math.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_SCOPE_INTERNAL_ACCESS
#include "number2_scope_internal.h"

typedef struct {
    numr_t sources[6];
    unsigned shifts;
    bool reciprocal;
} qdigamma_request_t;

typedef struct {
    number2_t q;
    number2_t z;
    number2_t offset;
    bool regenerate_offset;
} complex_request_t;

/* Capture each real component independently; exact and named sources regenerate on every retry. */
static number2_t work_capture(number2_t source, size_t precision)
{
    if (num2_backend_of(&source)->kind != NUMBER2_COMPLEX) {
        numr_t real = num2_real_borrow(source);
        return num2_float_publish(numr_float_copy(&real, precision));
    }
    const numc_t *value = num2_payload(&source);
    numf_t *real = numr_float_copy(numc_component(value, NUMC_REAL), precision);
    numf_t *imaginary = real ? numr_float_copy(numc_component(value, NUMC_IMAGINARY), precision) : NULL;
    numc_t *result = imaginary ? numc_capture_floats(real, imaginary) : NULL;
    numf_free(real); numf_free(imaginary);
    return num2_complex_publish(result);
}

/* The complex series retains principal logarithms and uses a geometric modulus bound on its tail. */
static number2_t complex_work(const void *context, size_t precision)
{
    const complex_request_t *request = context;
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    number2_t q = work_capture(request->q, precision), z = work_capture(request->z, precision);
    if (!num2_is_valid(q) || !num2_is_valid(z)) return (number2_t){0};
    number2_t original_log = num2_log(q), magnitude = num2_abs(q);
    if (!num2_is_valid(original_log) || !num2_is_valid(magnitude)) return (number2_t){0};
    bool reciprocal = num2_gt(magnitude, NUM2_ONE);
    if (reciprocal) q = num2_div(NUM2_ONE, q);
    number2_t logarithm = reciprocal ? num2_log(q) : original_log;
    number2_t reduced_magnitude = reciprocal ? num2_abs(q) : magnitude;
    if (!num2_is_valid(q) || !num2_is_valid(logarithm) || !num2_is_valid(reduced_magnitude))
        return (number2_t){0};
    if (!num2_lt(reduced_magnitude, NUM2_ONE)) { errno = EDOM; return (number2_t){0}; }
    number2_t sum = num2_neg(num2_log1p(num2_neg(q)));
    number2_t product = num2_mul(logarithm, z), power = num2_exp(product);
    number2_t tail_factor = num2_div(num2_ldexp(num2_abs(logarithm), 1),
                                    num2_sub(NUM2_ONE, reduced_magnitude));
    if (!num2_is_valid(sum) || !num2_is_valid(power) || !num2_is_valid(tail_factor)) return (number2_t){0};
    long factor_exponent = num2_get_exponent2(tail_factor);
    bool done = false;
    for (unsigned k = 0; k < 100000; ++k) {
        number2_t denominator = k ? num2_sub(NUM2_ONE, power) : num2_neg(num2_expm1(product));
        number2_t quotient = num2_div(power, denominator);
        number2_t term = num2_mul(logarithm, quotient);
        number2_t next_sum = num2_add(sum, term), next_power = num2_mul(power, q);
        num2_destroy(&denominator); num2_destroy(&quotient); num2_destroy(&term);
        num2_destroy(&sum); num2_destroy(&power);
        sum = next_sum; power = next_power;
        if (!num2_is_valid(sum) || !num2_is_valid(power)) return (number2_t){0};
        if ((k & 7u) == 7u) {
            number2_t power_size = num2_abs(power), sum_size = num2_abs(sum);
            if (!num2_is_valid(power_size) || !num2_is_valid(sum_size)) return (number2_t){0};
            long power_exponent = num2_get_exponent2(power_size), sum_exponent = num2_get_exponent2(sum_size);
            done = power_exponent < -1 &&
                (__int128)factor_exponent + power_exponent + 2 < (__int128)sum_exponent - precision - 8;
            num2_destroy(&power_size); num2_destroy(&sum_size);
            if (done) break;
        }
    }
    if (!done) { errno = ERANGE; return (number2_t){0}; }
    if (reciprocal) {
        number2_t half_three = num2_div(num2_create_from_long(3), NUM2_TWO);
        number2_t offset = request->regenerate_offset ? num2_sub(z, half_three) :
                                                       work_capture(request->offset, precision);
        sum = num2_add(sum, num2_mul(offset, original_log));
    }
    return num2_scope_result(&scope, sum);
}

static number2_t complex_family(number2_t q, number2_t z)
{
    if (num2_is_zero(q)) { errno = EDOM; return (number2_t){0}; }
    size_t precision = num2_get_effective_prec_bits(q), other = num2_get_effective_prec_bits(z);
    if (other > precision) precision = other;
    if (precision > 63000) { errno = EOVERFLOW; return (number2_t){0}; }
    if (num2_is_real(q)) {
        numr_t base = num2_backend_of(&q)->kind == NUMBER2_COMPLEX ?
            *numc_component(num2_payload(&q), NUMC_REAL) : num2_real_borrow(q);
        if (!numr_is_named(&base) && num2_eq(numr_borrow_number(&base), NUM2_ONE))
            return num2_digamma_precision(z, precision);
    }
    if (num2_is_real(q) && num2_sign(q) > 0 && !num2_is_real(z)) {
        numr_t sources[] = {
            num2_backend_of(&q)->kind == NUMBER2_COMPLEX ?
                *numc_component(num2_payload(&q), NUMC_REAL) : num2_real_borrow(q),
            *numc_component(num2_payload(&z), NUMC_REAL), *numc_component(num2_payload(&z), NUMC_IMAGINARY)
        };
        numc_t *answer = NULL;
        int status = numc_qdigamma_short(sources, precision, &answer);
        if (status) return status > 0 ? num2_complex_publish(answer) : (number2_t){0};
    }
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    numr_t real = num2_backend_of(&z)->kind == NUMBER2_COMPLEX ?
        *numc_component(num2_payload(&z), NUMC_REAL) : num2_real_borrow(z);
    bool named = numr_is_named(&real);
    number2_t offset = named ? NUM2_ZERO : num2_sub(z, num2_create_from_frac(3, 2));
    if (!num2_is_valid(offset)) return (number2_t){0};
    complex_request_t request = {q, z, offset, named};
    return num2_scope_result(&scope, num2_refine_math_guarded(&request, precision, 64, complex_work));
}

/* Named identities must be separated from one before their coarse display snapshots are consulted. */
static bool base_side(number2_t base, int *side)
{
    numr_t original = num2_real_borrow(base);
    if (!numr_is_named(&original)) {
        *side = num2_gt(base, NUM2_ONE) ? 1 : num2_eq(base, NUM2_ONE) ? 0 : -1;
        return true;
    }
    for (size_t precision = 64; precision <= 32768; precision *= 2) {
        numf_t *value = numr_float_copy(&original, precision), *one = numf_small(1, precision);
        bool ok = value && one;
        int comparison = ok ? numf_order(value, one) : 0;
        numf_free(value); numf_free(one);
        if (!ok) return false;
        if (comparison) { *side = comparison; return true; }
    }
    errno = ERANGE;
    return false;
}

/* Preserve original pole distances and the real reciprocal-base relation before work captures. */
number2_t num2_qdigamma(const number2_t q, const number2_t z)
{
    if (!num2_is_valid(q) || !num2_is_valid(z)) { errno = EINVAL; return (number2_t){0}; }
    if (!num2_is_real(q) || !num2_is_real(z)) return complex_family(q, z);
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    number2_t base = num2_backend_of(&q)->kind == NUMBER2_COMPLEX ? num2_real_part(q) : q;
    number2_t argument = num2_backend_of(&z)->kind == NUMBER2_COMPLEX ? num2_real_part(z) : z;
    if (!num2_is_valid(base) || !num2_is_valid(argument)) return (number2_t){0};
    if (num2_sign(base) <= 0 || (num2_sign(argument) <= 0 && num2_is_integer(argument))) {
        errno = EDOM;
        return (number2_t){0};
    }
    size_t precision = num2_get_effective_prec_bits(q), other = num2_get_effective_prec_bits(z);
    if (other > precision) precision = other;
    if (precision > 63000) { errno = EOVERFLOW; return (number2_t){0}; }
    int side;
    if (!base_side(base, &side)) return (number2_t){0};
    if (!side) {
        number2_t result = num2_digamma_precision(argument, precision);
        if (num2_backend_of(&q)->kind == NUMBER2_COMPLEX || num2_backend_of(&z)->kind == NUMBER2_COMPLEX)
            result = num2_create_from_parts(result, NUM2_ZERO);
        return num2_scope_result(&scope, result);
    }
    qdigamma_request_t request = {.reciprocal = side > 0};
    number2_t shifted = argument, below = {0};
    double estimate = num2_to_double(argument);
    if (!isfinite(estimate) || fabs(estimate) > 1024) { errno = ERANGE; return (number2_t){0}; }
    if (num2_sign(argument) < 0) {
        number2_t floor = num2_floor(argument);
        long index;
        if (!num2_is_valid(floor) || !num2_to_long(floor, &index)) return (number2_t){0};
        request.shifts = (unsigned)-index;
        shifted = num2_add(argument, num2_create_from_long((long)request.shifts));
        below = num2_sub(shifted, NUM2_ONE);
        if (!num2_is_valid(shifted) || !num2_is_valid(below)) return (number2_t){0};
    } else below = NUM2_ZERO;
    numr_t original_base = num2_real_borrow(base);
    numr_t original_argument = num2_real_borrow(argument);
    unsigned step = 0, start = 0;
    long exponent = num2_get_exponent2(base);
    const numf_t *ordinary_base = numr_ordinary_float_borrow(&original_base);
    if (!numr_is_named(&original_base) && !request.shifts && exponent && exponent >= -16 && exponent <= 16 &&
        (ordinary_base ? numf_significand_bits(ordinary_base) == 1 :
                         num2_eq(base, num2_ldexp(NUM2_ONE, (int)exponent)))) {
        long magnitude = exponent < 0 ? -exponent : exponent;
        step = (unsigned)magnitude;
        double index = estimate * magnitude;
        long integral;
        if (num2_is_integer(argument) && num2_to_long(argument, &integral) && integral > 0 && integral <= 1024) {
            start = (unsigned)(integral * magnitude);
        } else if (!numr_is_named(&original_argument) && index >= 1 && index <= 65536 && index == floor(index)) {
            number2_t numerator = num2_create_from_long((long)index);
            number2_t denominator = num2_create_from_long(magnitude);
            number2_t rational = num2_div(numerator, denominator);
            if (num2_is_valid(rational) && num2_eq(argument, rational)) {
                start = (unsigned)index;
            }
        }
    }
    /* Outside[1/4,4), direct logarithms need no separately owned cancellation offset. */
    bool near_one = exponent >= -2 && exponent <= 1;
    number2_t delta = step || numr_is_named(&original_base) || !near_one ?
        NUM2_ZERO : num2_sub(base, NUM2_ONE);
    if (!num2_is_valid(delta)) return (number2_t){0};
    number2_t correction = request.reciprocal && !numr_is_named(&original_argument) ?
        num2_sub(argument, num2_create_from_frac(3, 2)) : NUM2_ZERO;
    if (!num2_is_valid(correction)) return (number2_t){0};
    number2_t originals[] = {base, delta, shifted, below, argument, correction};
    for (unsigned i = 0; i < 6; ++i) request.sources[i] = num2_real_borrow(originals[i]);
    number2_t result = num2_float_publish(numf_qdigamma_real(request.sources, request.shifts,
                                                           request.reciprocal, step, start, precision));
    if (num2_is_valid(result) &&
        (num2_backend_of(&q)->kind == NUMBER2_COMPLEX || num2_backend_of(&z)->kind == NUMBER2_COMPLEX))
        result = num2_create_from_parts(result, NUM2_ZERO);
    return num2_scope_result(&scope, result);
}
