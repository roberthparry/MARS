/**
 * @file number_qdigamma.c
 * @brief Original-input q-digamma dispatch, real pole offsets and principal Cartesian continuation.
 *
 * Real positive bases retain the distance from one before work captures. Negative real arguments
 * retain their original distance from the nearest pole rather than subtracting rounded captures.
 * The finite implementation uses independent native arithmetic; every refinement starts from the
 * same borrowed sources. Cartesian bases use their principal logarithms and a geometric modulus tail.
 * Result scopes and the widest effective input precision follow Number policy.
 */
#include <errno.h>
#include <math.h>

#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer.h"
#define MARS_NUMBER_DISPATCH_INTERNAL_ACCESS
#include "number_dispatch.h"
#define MARS_NUMBER_COMPLEX_INTERNAL_ACCESS
#include "number_complex.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric.h"
#define MARS_NUMBER_SCOPE_INTERNAL_ACCESS
#include "number_scope.h"

typedef struct {
    numr_t sources[6];
    unsigned shifts;
    bool reciprocal;
} qdigamma_request_t;

typedef struct {
    number_t q;
    number_t z;
    number_t offset;
    bool regenerate_offset;
} complex_request_t;

/* Capture each real component independently; exact and named sources regenerate on every retry. */
static number_t work_capture(number_t source, size_t precision)
{
    if (num_backend_of(&source)->kind != NUMBER_COMPLEX) {
        numr_t real = num_real_borrow(source);
        return num_float_publish(numr_float_copy(&real, precision));
    }
    const numc_t *value = num_payload(&source);
    numf_t *real = numr_float_copy(numc_component(value, NUMC_REAL), precision);
    numf_t *imaginary = real ? numr_float_copy(numc_component(value, NUMC_IMAGINARY), precision) : NULL;
    numc_t *result = imaginary ? numc_capture_floats(real, imaginary) : NULL;
    numf_free(real); numf_free(imaginary);
    return num_complex_publish(result);
}

/* Retain the smaller output coordinate when selecting contribution precision. Exact zero
 * coordinates decline shortening, so a tiny emerging imaginary result cannot inherit a fixed floor. */
static size_t series_precision(number_t power, number_t sum, size_t working, long tail_exponent)
{
    if (working < 1024) return working;
    NUM_SCOPE(scope);
    number_t snapshot = num_const_prec(sum, 64);
    number_t real = num_abs(num_real_part(snapshot)), imaginary = num_abs(num_imag_part(snapshot));
    if (num_is_zero(real) || num_is_zero(imaginary)) return working;
    long scale = num_get_exponent2(real), other = num_get_exponent2(imaginary);
    if (other < scale) scale = other;
    number_t magnitude = num_abs(num_const_prec(power, 64));
    if (!num_is_finite(magnitude) || num_is_zero(magnitude)) return working;
    __int128 needed = (__int128)working + num_get_exponent2(magnitude) - scale + 64;
    if (tail_exponent > 0) needed += tail_exponent;
    if (needed >= (__int128)working) return working;
    return needed < 128 ? 128 : (size_t)needed;
}

/* Interchange the absolutely convergent double series when |q^z|<|q|. Both forms
 * retain principal logarithms; positive geometric bounds decide termination independently. */
static number_t complex_work(const void *context, size_t precision)
{
    const complex_request_t *request = context;
    NUM_SCOPE(scope);
    if (!scope) return (number_t){0};
    number_t q = work_capture(request->q, precision), z = work_capture(request->z, precision);
    if (!num_is_valid(q) || !num_is_valid(z)) return (number_t){0};
    number_t original_log = num_log(q), magnitude = num_abs(q);
    if (!num_is_valid(original_log) || !num_is_valid(magnitude)) return (number_t){0};
    bool reciprocal = num_gt(magnitude, NUM_ONE);
    if (reciprocal) q = num_div(NUM_ONE, q);
    number_t logarithm = reciprocal ? num_log(q) : original_log;
    number_t reduced_magnitude = reciprocal ? num_abs(q) : magnitude;
    if (!num_is_valid(q) || !num_is_valid(logarithm) || !num_is_valid(reduced_magnitude))
        return (number_t){0};
    if (!num_lt(reduced_magnitude, NUM_ONE)) { errno = EDOM; return (number_t){0}; }
    number_t sum = num_neg(num_log1p(num_neg(q)));
    number_t product = num_mul(logarithm, z), power = num_exp(product);
    number_t power_size = num_abs(power);
    bool transposed = num_lt(power_size, reduced_magnitude);
    number_t numerator_step = num_clone(transposed ? power : q);
    number_t denominator_power = transposed ? num_clone(q) : (number_t){0};
    number_t gap = num_sub(NUM_ONE, reduced_magnitude);
    if (transposed) gap = num_mul(gap, num_sub(NUM_ONE, power_size));
    number_t tail_factor = num_div(num_ldexp(num_abs(logarithm), 1), gap);
    if (!num_is_valid(sum) || !num_is_valid(power) || !num_is_valid(tail_factor)) return (number_t){0};
    long factor_exponent = num_get_exponent2(tail_factor);
    bool done = false;
    for (unsigned k = 0; k < 100000; ++k) {
        size_t bits = series_precision(power, sum, precision, factor_exponent);
        number_t numerator = num_const_prec(power, bits), step = num_const_prec(numerator_step, bits);
        number_t small_log = num_const_prec(logarithm, bits);
        number_t reduced = transposed ? num_const_prec(denominator_power, bits) : num_clone(numerator);
        number_t denominator = k ? num_sub(NUM_ONE, reduced) :
            num_const_prec(num_neg(num_expm1(transposed ? logarithm : product)), bits);
        number_t quotient = num_div(numerator, denominator);
        number_t term = num_mul(small_log, quotient);
        number_t next_sum = num_add(sum, term), next_power = num_mul(numerator, step);
        number_t base_step = transposed ? num_const_prec(q, bits) : (number_t){0};
        number_t next_denominator_power = transposed ? num_mul(reduced, base_step) : (number_t){0};
        num_destroy(&denominator); num_destroy(&quotient); num_destroy(&term);
        num_destroy(&numerator); num_destroy(&step); num_destroy(&small_log); num_destroy(&reduced);
        num_destroy(&base_step);
        num_destroy(&sum); num_destroy(&power);
        sum = next_sum; power = next_power;
        if (transposed) {
            num_destroy(&denominator_power); denominator_power = next_denominator_power;
        }
        if (!num_is_valid(sum) || !num_is_valid(power) ||
            (transposed && !num_is_valid(denominator_power))) return (number_t){0};
        if ((k & 7u) == 7u) {
            number_t short_power = num_const_prec(power, 64), short_sum = num_const_prec(sum, 64);
            number_t power_size = num_abs(short_power), sum_size = num_abs(short_sum);
            num_destroy(&short_power); num_destroy(&short_sum);
            if (!num_is_valid(power_size) || !num_is_valid(sum_size)) return (number_t){0};
            long power_exponent = num_get_exponent2(power_size), sum_exponent = num_get_exponent2(sum_size);
            done = power_exponent < -1 &&
                (__int128)factor_exponent + power_exponent + 4 < (__int128)sum_exponent - precision - 12;
            num_destroy(&power_size); num_destroy(&sum_size);
            if (done) break;
        }
    }
    if (!done) { errno = ERANGE; return (number_t){0}; }
    if (reciprocal) {
        number_t half_three = num_div(num_create_from_long(3), NUM_TWO);
        number_t offset = request->regenerate_offset ? num_sub(z, half_three) :
                                                       work_capture(request->offset, precision);
        sum = num_add(sum, num_mul(offset, original_log));
    }
    return number_scope_result(&scope, sum);
}

static number_t complex_family(number_t q, number_t z)
{
    if (num_is_zero(q)) { errno = EDOM; return (number_t){0}; }
    size_t precision = number_pair_precision(q, z);
    if (precision > 63000) { errno = EOVERFLOW; return (number_t){0}; }
    if (num_is_real(q)) {
        numr_t base = num_backend_of(&q)->kind == NUMBER_COMPLEX ?
            *numc_component(num_payload(&q), NUMC_REAL) : num_real_borrow(q);
        if (!numr_is_named(&base) && num_eq(numr_borrow_number(&base), NUM_ONE))
            return num_digamma_precision(z, precision);
    }
    if (num_is_real(q) && num_sign(q) > 0 && !num_is_real(z)) {
        numr_t sources[] = {
            num_backend_of(&q)->kind == NUMBER_COMPLEX ?
                *numc_component(num_payload(&q), NUMC_REAL) : num_real_borrow(q),
            *numc_component(num_payload(&z), NUMC_REAL), *numc_component(num_payload(&z), NUMC_IMAGINARY)
        };
        numc_t *answer = NULL;
        int status = numc_qdigamma_short(sources, precision, &answer);
        if (status) return status > 0 ? num_complex_publish(answer) : (number_t){0};
    }
    NUM_SCOPE(scope);
    if (!scope) return (number_t){0};
    numr_t real = num_backend_of(&z)->kind == NUMBER_COMPLEX ?
        *numc_component(num_payload(&z), NUMC_REAL) : num_real_borrow(z);
    bool named = numr_is_named(&real);
    number_t offset = named ? NUM_ZERO : num_sub(z, num_create_from_frac(3, 2));
    if (!num_is_valid(offset)) return (number_t){0};
    complex_request_t request = {q, z, offset, named};
    return number_scope_result(&scope, num_refine_math_guarded(&request, precision, 64, complex_work));
}

/* Named identities must be separated from one before their coarse display snapshots are consulted. */
static bool base_side(number_t base, int *side)
{
    numr_t original = num_real_borrow(base);
    if (!numr_is_named(&original)) {
        *side = num_gt(base, NUM_ONE) ? 1 : num_eq(base, NUM_ONE) ? 0 : -1;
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
number_t num_qdigamma(const number_t q, const number_t z)
{
    if (!num_is_valid(q) || !num_is_valid(z)) { errno = EINVAL; return (number_t){0}; }
    if (!num_is_real(q) || !num_is_real(z)) return complex_family(q, z);
    NUM_SCOPE(scope);
    if (!scope) return (number_t){0};
    number_t base = num_backend_of(&q)->kind == NUMBER_COMPLEX ? num_real_part(q) : q;
    number_t argument = num_backend_of(&z)->kind == NUMBER_COMPLEX ? num_real_part(z) : z;
    if (!num_is_valid(base) || !num_is_valid(argument)) return (number_t){0};
    if (num_sign(base) <= 0 || (num_sign(argument) <= 0 && num_is_integer(argument))) {
        errno = EDOM;
        return (number_t){0};
    }
    size_t precision = number_pair_precision(q, z);
    if (precision > 63000) { errno = EOVERFLOW; return (number_t){0}; }
    int side;
    if (!base_side(base, &side)) return (number_t){0};
    if (!side) {
        number_t result = num_digamma_precision(argument, precision);
        if (num_backend_of(&q)->kind == NUMBER_COMPLEX || num_backend_of(&z)->kind == NUMBER_COMPLEX)
            result = num_create_from_parts(result, NUM_ZERO);
        return number_scope_result(&scope, result);
    }
    qdigamma_request_t request = {.reciprocal = side > 0};
    number_t shifted = argument, below = {0};
    double estimate = num_to_double(argument);
    if (!isfinite(estimate) || fabs(estimate) > 1024) { errno = ERANGE; return (number_t){0}; }
    if (num_sign(argument) < 0) {
        number_t floor = num_integer_capture(num_floor(argument));
        long index;
        if (!num_is_valid(floor) || !num_to_long(floor, &index)) return (number_t){0};
        request.shifts = (unsigned)-index;
        shifted = num_add(argument, num_create_from_long((long)request.shifts));
        below = num_sub(shifted, NUM_ONE);
        if (!num_is_valid(shifted) || !num_is_valid(below)) return (number_t){0};
    } else below = NUM_ZERO;
    numr_t original_base = num_real_borrow(base);
    numr_t original_argument = num_real_borrow(argument);
    unsigned step = 0, start = 0;
    long exponent = num_get_exponent2(base);
    const numf_t *ordinary_base = numr_ordinary_float_borrow(&original_base);
    if (!numr_is_named(&original_base) && !request.shifts && exponent && exponent >= -16 && exponent <= 16 &&
        (ordinary_base ? numf_significand_bits(ordinary_base) == 1 :
                         num_eq(base, num_ldexp(NUM_ONE, (int)exponent)))) {
        long magnitude = exponent < 0 ? -exponent : exponent;
        step = (unsigned)magnitude;
        double index = estimate * magnitude;
        long integral;
        if (num_is_integer(argument) && num_to_long(num_integer_capture(argument), &integral) &&
            integral > 0 && integral <= 1024) {
            start = (unsigned)(integral * magnitude);
        } else if (!numr_is_named(&original_argument) && index >= 1 && index <= 65536 && index == floor(index)) {
            number_t numerator = num_create_from_long((long)index);
            number_t denominator = num_create_from_long(magnitude);
            number_t rational = num_div(numerator, denominator);
            if (num_is_valid(rational) && num_eq(argument, rational)) {
                start = (unsigned)index;
            }
        }
    }
    /* Outside[1/4,4), direct logarithms need no separately owned cancellation offset. */
    bool near_one = exponent >= -2 && exponent <= 1;
    number_t delta = step || numr_is_named(&original_base) || !near_one ?
        NUM_ZERO : num_sub(base, NUM_ONE);
    if (!num_is_valid(delta)) return (number_t){0};
    number_t correction = request.reciprocal && !numr_is_named(&original_argument) ?
        num_sub(argument, num_create_from_frac(3, 2)) : NUM_ZERO;
    if (!num_is_valid(correction)) return (number_t){0};
    number_t originals[] = {base, delta, shifted, below, argument, correction};
    for (unsigned i = 0; i < 6; ++i) request.sources[i] = num_real_borrow(originals[i]);
    number_t result = num_float_publish(numf_qdigamma_real(request.sources, request.shifts,
                                                           request.reciprocal, step, start, precision));
    if (num_is_valid(result) &&
        (num_backend_of(&q)->kind == NUMBER_COMPLEX || num_backend_of(&z)->kind == NUMBER_COMPLEX))
        result = num_create_from_parts(result, NUM_ZERO);
    return number_scope_result(&scope, result);
}
