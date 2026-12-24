/**
 * @file number2_bessel.c
 * @brief Principal Bessel, Struve and Lommel functions through native cylinder work and original parameter offsets.
 *
 * The normalised entire series shares Number2's native pFq implementation. Negative integral orders
 * are reduced before Gamma poles can appear; negative Struve half orders reduce to Bessel functions.
 * Original exact and named operands are recaptured at each guarded budget, while ordinary captured
 * digits remain unchanged. Lommel parameter combinations
 * retain exact ordinary dyadic offsets before pole classification. Cartesian components retain
 * independent real storage. Real negative-axis Lommel continuations reuse positive-axis work and
 * attach only their principal phase, retaining exact half-integral zero coordinates. No reference
 * numerical engine enters the implementation.
 */
#include <errno.h>
#include <math.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_PRIMITIVE_INTERNAL_ACCESS
#include "number2_primitive_internal.h"
#define MARS_NUMBER2_RATIONAL_INTERNAL_ACCESS
#include "number2_rational_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_SCOPE_INTERNAL_ACCESS
#include "number2_scope_internal.h"
#define MARS_NUMBER2_MATH_INTERNAL_ACCESS
#include "number2_math_internal.h"

typedef struct {
    number2_t order;
    number2_t argument;
    unsigned long integer_order;
    int twice_order;
    size_t conditioning;
    bool integral;
    bool half_integral;
    bool half_closed;
    bool reverse_sign;
    bool modified;
    bool cartesian;
} bessel_request_t;

/* Read exact original integer/half-integer traits once, before a work capture can change a nearby order. */
static bool order_traits(bessel_request_t *request)
{
    number2_t order = request->order;
    request->integral = num2_is_real(order) && num2_is_integer(order);
    if (request->integral) {
        int index;
        if (!num2_int_argument(order, &index)) return false;
        request->integer_order = index < 0 ? 0ul - (unsigned long)index : (unsigned long)index;
        request->reverse_sign = !request->modified && index < 0 && (request->integer_order & 1);
    } else if (num2_is_real(order)) {
        number2_t real = num2_real_part(order), twice = {0};
        if (!num2_is_valid(real)) return false;
        numr_t original = num2_real_borrow(real);
        bool ok = true;
        if (!numr_is_named(&original)) {
            twice = num2_ldexp(real, 1);
            ok = num2_is_valid(twice);
            if (ok) request->half_integral = num2_is_integer(twice) &&
                num2_int_argument(twice, &request->twice_order) && (request->twice_order % 2 != 0);
        }
        num2_destroy(&twice); num2_destroy(&real);
        if (!ok) return false;
    }
    return true;
}

/* Every coordinate participates at the work budget, including an originally exact Cartesian coordinate. */
static number2_t working_value(number2_t source, size_t precision)
{
    if (num2_backend_of(&source)->kind != NUMBER2_COMPLEX) {
        numr_t real = num2_real_borrow(source);
        return num2_float_publish(numr_float_copy(&real, precision));
    }
    const numc_t *value = num2_payload(&source);
    numf_t *real = numr_float_copy(numc_component(value, NUMC_REAL), precision);
    numf_t *imaginary = real ? numr_float_copy(numc_component(value, NUMC_IMAGINARY), precision) : NULL;
    numc_t *result = imaginary ? numc_capture_floats(real, imaginary) : NULL;
    numf_free(real);
    numf_free(imaginary);
    return num2_complex_publish(result);
}

/* Divide by the principal square root of z, rather than taking the square root of1/z;
 * the latter changes the side of the negative-real cut. The enclosing work scope owns intermediates. */
static number2_t half_scale(number2_t argument, size_t precision)
{
    number2_t pi = num2_const_prec(NUM2_PI, precision);
    number2_t scale = num2_sqrt(num2_div(NUM2_TWO, pi));
    number2_t root = num2_sqrt(argument);
    return num2_div(scale, root);
}

static number2_t half_order(const bessel_request_t *request, number2_t argument, size_t precision)
{
    number2_t base = half_scale(argument, precision);
    bool positive = request->twice_order > 0;
    bool higher = request->twice_order == 3 || request->twice_order == -3;
    number2_t sine = {0}, cosine = {0}, factor = {0};
    if (positive || higher)
        sine = num2_unary_math_work(request->argument, request->modified ? NUMF_SINH : NUMF_SIN, precision);
    if (!positive || higher)
        cosine = num2_unary_math_work(request->argument, request->modified ? NUMF_COSH : NUMF_COS, precision);
    if (!higher) factor = positive ? sine : cosine;
    else if (positive) {
        number2_t quotient = num2_div(sine, argument);
        factor = request->modified ? num2_sub(cosine, quotient) : num2_sub(quotient, cosine);
    } else {
        number2_t quotient = num2_div(cosine, argument);
        factor = request->modified ? num2_sub(sine, quotient) : num2_neg(num2_add(quotient, sine));
    }
    return num2_mul(base, factor);
}

/* The positive three-halves identity loses relative digits near zero; its entire series remains stable. */
static bool closed_half_order(const bessel_request_t *request)
{
    if (!request->half_integral || request->twice_order < -3 || request->twice_order > 3)
        return false;
    if (request->twice_order != 3)
        return true;
    number2_t real = num2_real_part(request->argument), imaginary = num2_imag_part(request->argument);
    double magnitude = hypot(num2_to_double(real), num2_to_double(imaginary));
    num2_destroy(&real);
    num2_destroy(&imaginary);
    return magnitude >= .0625;
}

typedef struct {
    number2_t source[3];
    size_t precision;
} prefactor_request_t;

/* Compose exp(nu*log(z/2)-logGamma(1+nu)) inside the caller's outer refinement. The continuous
 * log-Gamma phase disappears under the exponential; log(z/2) retains the principal power branch.
 * Neither Gamma nor power needs a second complete refinement nested inside this one. */
static void *prefactor_work(void *context)
{
    const prefactor_request_t *request = context;
    size_t precision = request->precision;
    numf_t *input[3][2] = {{0}}, *logarithm[2] = {0}, *gamma[2] = {0};
    numf_t *product[2] = {0}, *difference[2] = {0}, *exponential[2] = {0};
    bool ok = true;
    for (unsigned i = 0; i < 3 && ok; ++i) {
        number2_t source = request->source[i];
        if (num2_backend_of(&source)->kind == NUMBER2_COMPLEX) {
            const numc_t *value = num2_payload(&source);
            for (unsigned part = 0; part < 2; ++part)
                input[i][part] = numr_float_copy(numc_component(value, part), precision + 32);
        } else {
            numr_t real = num2_real_borrow(source);
            input[i][0] = numr_float_copy(&real, precision + 32);
            input[i][1] = numf_small(0, precision + 32);
        }
        ok = input[i][0] && input[i][1];
    }
    if (ok) ok = numc_elementary_work_parts(input[2][0], input[2][1], NUMF_LOG, precision,
                                            logarithm, logarithm + 1);
    const numf_t *left[] = {input[0][0], input[0][1]};
    const numf_t *right[] = {logarithm[0], logarithm[1]};
    if (ok) ok = numc_product_work_parts(left, right, precision, product);
    if (ok) ok = numc_lgamma_work_parts(input[1][0], input[1][1], precision, gamma);
    if (ok) {
        for (unsigned part = 0; part < 2; ++part)
            difference[part] = numf_binary(product[part], gamma[part], NUMF_SUBTRACT, precision);
        ok = difference[0] && difference[1];
    }
    if (ok) ok = numc_elementary_work_parts(difference[0], difference[1], NUMF_EXP, precision,
                                            exponential, exponential + 1);
    numc_t *result = ok ? numc_capture_floats(exponential[0], exponential[1]) : NULL;
    for (unsigned i = 0; i < 3; ++i) numf_clear(input[i], 2);
    numf_clear(logarithm, 2); numf_clear(gamma, 2); numf_clear(product, 2);
    numf_clear(difference, 2); numf_clear(exponential, 2);
    return result;
}

/* Multiplying by sqrt(z), rather than taking sqrt(1/z), preserves the principal negative-real cut. */
static number2_t half_power(number2_t half, int twice)
{
    number2_t root = num2_sqrt(half);
    int whole = twice / 2;
    number2_t integral = whole ? num2_pow_int(half, whole) : num2_clone(NUM2_ONE);
    if (!num2_is_valid(root) || !num2_is_valid(integral)) return (number2_t){0};
    return twice > 0 ? num2_mul(integral, root) : num2_div(integral, root);
}

static number2_t bessel_work(const void *context, size_t precision)
{
    const bessel_request_t *request = context;
    if (precision > 63840 || request->conditioning > 63840 - precision) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    precision += request->conditioning;
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    number2_t argument = working_value(request->argument, precision);
    if (request->half_closed) {
        number2_t result = half_order(request, argument, precision);
        if (num2_is_valid(result) && request->cartesian && num2_backend_of(&result)->kind != NUMBER2_COMPLEX)
            result = num2_create_from_parts(result, NUM2_ZERO);
        return num2_scope_result(&scope, result);
    }
    number2_t order = request->integral ? num2_create_from_long((long)request->integer_order) :
                                       working_value(request->order, precision);
    number2_t lower = num2_is_valid(order) ? num2_add_long(order, 1) : (number2_t){0};
    number2_t half = num2_is_valid(argument) ? num2_ldexp(argument, -1) : (number2_t){0};
    number2_t square = num2_is_valid(half) ? num2_sqr(half) : (number2_t){0};
    number2_t coordinate = request->modified ? num2_clone(square) : num2_neg(square);
    number2_t series = num2_is_valid(coordinate) && num2_is_valid(lower) ?
        num2_hypergeometric_pFq(NULL, 0, &lower, 1, coordinate) : (number2_t){0};
    number2_t result = series;
    if (!request->integral || request->integer_order != 0) {
        if (!num2_is_real(order)) {
            prefactor_request_t prefactor = {{order, lower, half}, precision};
            number2_t coefficient = num2_is_valid(series) ?
                num2_complex_publish(numf_workspace_run(prefactor_work, &prefactor)) : (number2_t){0};
            result = num2_is_valid(coefficient) ? num2_mul(coefficient, series) : (number2_t){0};
            return num2_scope_result(&scope, result);
        }
        number2_t power = {0};
        if (num2_is_valid(series)) {
            if (request->half_integral) {
                power = half_power(half, request->twice_order);
            } else if (request->integral && request->integer_order <= 2) {
                power = num2_clone(request->integer_order == 1 ? half : square);
            } else {
                power = num2_pow(half, order);
            }
        }
        number2_t gamma = {0};
        if (num2_is_valid(power)) {
            if (request->integral) gamma = num2_factorial(request->integer_order);
            else if (request->half_integral && request->twice_order == 3) {
                /* Gamma(5/2)=3*sqrt(pi)/4. The stable small-argument series needs no log-Gamma. */
                number2_t root_pi = num2_const_prec(NUM2_SQRT_PI, precision);
                gamma = num2_ldexp(num2_mul_long(root_pi, 3), -2);
            } else gamma = num2_gamma(lower);
        }
        number2_t normalised = num2_is_valid(gamma) ? num2_div(power, gamma) : (number2_t){0};
        result = num2_is_valid(normalised) ? num2_mul(normalised, series) : (number2_t){0};
    }
    if (num2_is_valid(result) && request->reverse_sign) result = num2_neg(result);
    if (num2_is_valid(result) && request->cartesian && num2_backend_of(&result)->kind != NUMBER2_COMPLEX)
        result = num2_create_from_parts(result, NUM2_ZERO);
    return num2_scope_result(&scope, result);
}

/* Magnitude probes choose the admitted resource region; they never supply result digits. */
static bool bounded_source(number2_t source)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    double a = num2_to_double(real), b = num2_to_double(imaginary);
    num2_destroy(&real);
    num2_destroy(&imaginary);
    return isfinite(a) && isfinite(b) && fabs(a) <= 1000 && fabs(b) <= 1000;
}

/* Closed finite formulas do not share the entire-series argument bound. */
static bool admitted_argument(number2_t argument, bool closed)
{
    return num2_is_finite(argument) && (closed || bounded_source(argument));
}

/* Preserve an original distance from a shifted Gamma/series pole before capturing the order.
 * Connection formulas also reflect positive orders, so their allowance covers both signs.
 * This fixed conditioning allowance accompanies each independently growing outer guard budget. */
static bool order_conditioning(number2_t source, bool reflected, size_t *extra)
{
    NUM2_SCOPE(scope);
    if (!scope) return false;
    number2_t real = num2_real_part(source);
    if (!num2_is_valid(real)) return false;
    if (!reflected && num2_sign(real) >= 0) return true;
    number2_t twice = num2_ldexp(source, 1);
    number2_t nearest = num2_floor(num2_add(num2_real_part(twice), NUM2_HALF));
    number2_t distance = num2_abs(num2_sub(twice, nearest));
    if (!num2_is_valid(distance)) return false;
    if (num2_is_zero(distance)) return true;
    int saved = errno;
    errno = 0;
    long exponent = num2_get_exponent2(distance);
    if (errno) return false;
    errno = saved;
    if (exponent < 0) {
        unsigned long gap = (unsigned long)(-(exponent + 1)) + 1;
        if (gap > 63800) { errno = EOVERFLOW; return false; }
        *extra = (size_t)gap + 4;
    }
    return true;
}

/* A Cauchy enclosure justifies rounding a tiny real order perturbation from an integer centre.
 * For |nu-n|<=1/2, |n|<=4 and1/2<=x<=2, shift1/Gamma(nu+k+1) by five factors.
 * On Re(w)>=1/2, |Im(w)|<=1/2, the Gamma product gives1/|Gamma(w)|<48:
 * Gamma(Re(w))>1/16 by its integral on[1,2], and the modulus ratio exceeds exp(-3/4).
 * The five shifted factors are bounded by(k+10)^5. Its exponential sum is below2^23,
 * since sum(k^5/k!)=52e and(a+b)^5<=16*(a^5+b^5). The power prefactor is at most512.
 * Thus both cylinder functions have modulus below2^38 on the circle. Cauchy's derivative
 * bound on its inner quarter disk is below2^41;2^48 is a conservative Lipschitz allowance.
 * The Struve centre at-3/2 has the same bound:1/Gamma(k+3/2)<=2/k!, shifting the other
 * reciprocal Gamma costs the same five factors and the power prefactor is below four.
 * Centre rounding and this perturbation radius must have identical final endpoints.
 * Non-real orders are excluded: a small imaginary component must never be discarded. */
static int near_real_order(const numr_t *order, const numr_t *argument, bool modified, bool struve,
                         size_t precision, numf_t **answer)
{
    if (numr_is_named(order) || numr_is_named(argument)) return 0;
    number2_t x = numr_borrow_number(argument), nu = numr_borrow_number(order);
    if (num2_cmp(x, NUM2_HALF) < 0 || num2_cmp(x, NUM2_TWO) > 0) return 0;
    NUM2_SCOPE(scope);
    if (!scope) return -1;
    number2_t nearest = struve ? num2_create_from_frac(-3, 2) : num2_floor(num2_add(nu, NUM2_HALF));
    if (!num2_is_valid(nearest)) return -1;
    long index = -1;
    if (!struve && (!num2_to_long(nearest, &index) || index < -4 || index > 4)) return 0;
    number2_t difference = num2_sub(nu, nearest);
    if (!num2_is_valid(difference)) return -1;
    if (num2_is_zero(difference)) return 0;
    int saved = errno;
    errno = 0;
    long exponent = num2_get_exponent2(difference);
    if (errno) return -1;
    errno = saved;
    if (exponent >= -((long)precision + 80)) return 0;
    unsigned long magnitude = index < 0 ? (unsigned long)-index : (unsigned long)index;
    for (size_t extra = 8; extra <= 32; extra *= 2) {
        size_t working = precision + extra;
        numf_t *centre = struve ? numf_bessel_three_halves(argument, modified, working) :
                                 numf_bessel_integer(argument, magnitude, modified, working);
        if (!centre) return -1;
        if (!modified && index < 0 && (magnitude & 1)) centre = numf_scaled_take(centre, 0, true);
        if (!centre) return -1;
        __int128 rounding = numf_top(centre) - working, perturbation = (__int128)exponent + 50;
        __int128 radius = (rounding > perturbation ? rounding : perturbation) + 1;
        int status = numf_round_absolute(centre, radius, precision, answer);
        numf_free(centre);
        if (status) return status;
    }
    return 0;
}

/* Real Taylor coefficients keep the small imaginary response separate. The same order-circle
 * bound used above gives real remainder<=2^48*epsilon^2 and imaginary remainder<=2^48*|epsilon|^3.
 * Derivative error, original-epsilon capture and multiplication error accompany the imaginary
 * component. Both components must pass their own endpoint test; neither is silently zeroed. */
static int near_imaginary_order(const numr_t *epsilon_source, const numr_t *argument,
                                 unsigned magnitude, bool modified, bool struve, size_t precision, numc_t **answer)
{
    if (numr_is_zero(epsilon_source) || numr_is_named(epsilon_source) || numr_is_named(argument)) return 0;
    number2_t x = numr_borrow_number(argument), epsilon_value = numr_borrow_number(epsilon_source);
    if (num2_cmp(x, NUM2_HALF) < 0 || num2_cmp(x, NUM2_TWO) > 0) return 0;
    int saved = errno;
    errno = 0;
    long exponent = num2_get_exponent2(epsilon_value);
    if (errno) return -1;
    errno = saved;
    if (exponent >= -((long)precision + 80)) return 0;
    __int128 epsilon_top = (__int128)exponent + 1;
    for (size_t extra = 64; extra <= 256; extra *= 2) {
        size_t working = precision + extra;
        __int128 derivative_error = 0;
        numf_t *centre = struve ? numf_bessel_three_halves(argument, modified, working + 32) :
                                 numf_bessel_integer(argument, magnitude, modified, working + 32);
        numf_t *derivative = NULL;
        if (centre) derivative = struve ? numf_struve_order_derivative(argument, modified, working, &derivative_error) :
                                         numf_bessel_order_derivative(argument, magnitude, modified,
                                                                      working, &derivative_error);
        numf_t *epsilon = derivative ? numr_float_copy(epsilon_source, working + 32) : NULL;
        numf_t *imaginary = epsilon ? numf_binary(epsilon, derivative, NUMF_MULTIPLY, working) : NULL;
        if (!imaginary) {
            numf_free(centre); numf_free(derivative); numf_free(epsilon);
            return -1;
        }
        if (!modified && (magnitude & 1)) centre = numf_scaled_take(centre, 0, true);
        if (!centre) { numf_free(derivative); numf_free(epsilon); numf_free(imaginary); return -1; }
        __int128 real_error = numf_top(centre) - working - 32;
        __int128 real_tail = 2 * epsilon_top + 48;
        if (real_tail > real_error) real_error = real_tail;
        ++real_error;
        __int128 imaginary_error = epsilon_top + derivative_error;
        __int128 capture = epsilon_top - working + 16, rounding = numf_top(imaginary) - working;
        __int128 imaginary_tail = 3 * epsilon_top + 48;
        if (capture > imaginary_error) imaginary_error = capture;
        if (rounding > imaginary_error) imaginary_error = rounding;
        if (imaginary_tail > imaginary_error) imaginary_error = imaginary_tail;
        imaginary_error += 2;
        numf_t *rounded[2] = {0};
        int status = numf_round_absolute(centre, real_error, precision, rounded);
        if (status > 0) status = numf_round_absolute(imaginary, imaginary_error, precision, rounded + 1);
        numf_free(centre); numf_free(derivative); numf_free(epsilon); numf_free(imaginary);
        if (status > 0) {
            *answer = numc_capture_floats(rounded[0], rounded[1]);
            if (!*answer) status = -1;
        }
        numf_clear(rounded, 2);
        if (status) return status;
    }
    return 0;
}

static number2_t bessel(number2_t order, number2_t argument, bool modified)
{
    const number2_backend_t *a = num2_backend_of(&order), *b = num2_backend_of(&argument);
    if (!a || !b) { errno = EINVAL; return (number2_t){0}; }
    bool cartesian = a->kind == NUMBER2_COMPLEX || b->kind == NUMBER2_COMPLEX;
    if (num2_is_zero(argument)) {
        number2_t real = num2_real_part(order);
        bool one = num2_is_zero(order), zero = num2_sign(real) > 0 || num2_is_integer(order);
        num2_destroy(&real);
        if (!one && !zero) { errno = EDOM; return (number2_t){0}; }
        number2_t result = num2_clone(one ? NUM2_ONE : NUM2_ZERO);
        if (cartesian) {
            number2_t combined = num2_create_from_parts(result, NUM2_ZERO);
            num2_destroy(&result);
            result = combined;
        }
        return result;
    }
    size_t precision = num2_get_effective_prec_bits(order), other = num2_get_effective_prec_bits(argument);
    if (other > precision) precision = other;
    if (!bounded_source(order) || precision > 63000) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    bessel_request_t request = {.order = order, .argument = argument, .modified = modified, .cartesian = cartesian};
    if (!order_traits(&request)) return (number2_t){0};
    request.half_closed = closed_half_order(&request);
    if (!admitted_argument(argument, request.half_closed)) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    if (request.half_integral && request.twice_order == 3 && num2_is_real(argument) &&
        num2_sign(argument) > 0 && num2_cmp(argument, NUM2_TWO) <= 0) {
        numr_t real = b->kind == NUMBER2_COMPLEX ? *numc_component(num2_payload(&argument), NUMC_REAL) :
                                                  num2_real_borrow(argument);
        number2_t result = num2_float_publish(numf_bessel_three_halves(&real, modified, precision));
        if (cartesian && num2_is_valid(result)) {
            number2_t combined = num2_create_from_parts(result, NUM2_ZERO);
            num2_destroy(&result);
            result = combined;
        }
        return result;
    }
    if (request.integral && num2_is_real(argument)) {
        numr_t real = b->kind == NUMBER2_COMPLEX ? *numc_component(num2_payload(&argument), NUMC_REAL) :
                                                  num2_real_borrow(argument);
        numf_t *value = numf_bessel_integer(&real, request.integer_order, modified, precision);
        if (value && request.reverse_sign) value = numf_scaled_take(value, 0, true);
        number2_t result = num2_float_publish(value);
        if (cartesian && num2_is_valid(result)) {
            number2_t combined = num2_create_from_parts(result, NUM2_ZERO);
            num2_destroy(&result);
            result = combined;
        }
        return result;
    }
    if (!request.integral && num2_is_real(order) && num2_is_real(argument)) {
        numr_t real_order = a->kind == NUMBER2_COMPLEX ? *numc_component(num2_payload(&order), NUMC_REAL) :
                                                        num2_real_borrow(order);
        numr_t real_argument = b->kind == NUMBER2_COMPLEX ? *numc_component(num2_payload(&argument), NUMC_REAL) :
                                                           num2_real_borrow(argument);
        numf_t *value = NULL;
        int status = near_real_order(&real_order, &real_argument, modified, false, precision, &value);
        if (status < 0) return (number2_t){0};
        if (status > 0) {
            number2_t result = num2_float_publish(value);
            if (cartesian && num2_is_valid(result)) {
                number2_t combined = num2_create_from_parts(result, NUM2_ZERO);
                num2_destroy(&result);
                result = combined;
            }
            return result;
        }
    }
    if (a->kind == NUMBER2_COMPLEX && !num2_is_real(order) && num2_is_real(argument)) {
        const numc_t *value = num2_payload(&order);
        const numr_t *real_order = numc_component(value, NUMC_REAL);
        int index;
        if (numr_is_integer(real_order) && num2_int_argument(numr_borrow_number(real_order), &index) &&
            index >= -4 && index <= 0) {
            numr_t real_argument = b->kind == NUMBER2_COMPLEX ? *numc_component(num2_payload(&argument), NUMC_REAL) :
                                                               num2_real_borrow(argument);
            numc_t *result = NULL;
            int status = near_imaginary_order(numc_component(value, NUMC_IMAGINARY), &real_argument,
                                               (unsigned)-index, modified, false, precision, &result);
            if (status) return status > 0 ? num2_complex_publish(result) : (number2_t){0};
        }
    }
    size_t guard = precision < 16 ? 32 - precision : 16;
    if (!order_conditioning(order, false, &request.conditioning)) return (number2_t){0};
    return num2_refine_math_guarded(&request, precision, guard, bessel_work);
}

/* Exact primitive zero limits need neither precision selection nor a materialised component owner. */
static const number2_t *primitive_zero_limit(const number2_t *order, const number2_t *argument)
{
    const number2_backend_t *a = num2_backend_of(order), *b = num2_backend_of(argument);
    if (!a || !b || !a->primitive || !b->primitive || !num2_primitive_is_zero(argument)) return NULL;
    return num2_primitive_is_zero(order) ? &NUM2_ONE : &NUM2_ZERO;
}

/* Evaluate principal J after reducing negative integral orders before any Gamma denominator is formed. */
number2_t num2_bessel_J(const number2_t order, const number2_t argument)
{
    const number2_t *result = primitive_zero_limit(&order, &argument);
    if (result) return *result;
    return bessel(order, argument, false);
}

/* Evaluate principal I with the same entire-series dispatch and the identity I(-n,z)=I(n,z). */
number2_t num2_bessel_I(const number2_t order, const number2_t argument)
{
    const number2_t *result = primitive_zero_limit(&order, &argument);
    if (result) return *result;
    return bessel(order, argument, true);
}

/* Halving a recorded circular constant retains its exact phase identity before any finite capture. */
static number2_t half_phase_factor(const bessel_request_t *request, size_t precision)
{
    number2_t argument = request->argument;
    if (!request->modified) {
        const number2_backend_t *backend = num2_backend_of(&argument);
        numr_t source = backend->kind == NUMBER2_COMPLEX ?
            *numc_component(num2_payload(&argument), NUMC_REAL) : num2_real_borrow(argument);
        if (numr_is_named(&source) && num2_is_real(argument)) {
            static const number2_t *const halves[NUMF_CONST_COUNT] = {
                [NUMF_CONST_PI]   = &NUM2_PI_2,
                [NUMF_CONST_2PI]  = &NUM2_PI,
                [NUMF_CONST_PI_2] = &NUM2_PI_4,
            };
            numf_t *owned = NULL;
            const numf_t *value = numr_float_operand(&source, precision, &owned);
            numf_constant_t identity;
            const number2_t *half = value && numf_constant_identity(value, &identity) ? halves[identity] : NULL;
            numf_free(owned);
            if (!value)
                return (number2_t){0};
            if (half)
                return num2_unary_math_work(*half, NUMF_SIN, precision);
        }
    }
    number2_t half = num2_ldexp(argument, -1);
    number2_t result = num2_is_valid(half) ?
        num2_unary_math_work(half, request->modified ? NUMF_SINH : NUMF_SIN, precision) : (number2_t){0};
    num2_destroy(&half);
    return result;
}

/* Integer orders use2*z^(n+1)/(pi*(2*n+1)!!) for n>=0. At order-n, n>=1,
 * the leading coefficient is(-1)^(n-1)*2*(2*n-3)!!*z^(1-n)/pi, with(-1)!!=1.
 * Both identities avoid a general half-integer Gamma evaluation and retain real signs exactly. */
static number2_t struve_work(const void *context, size_t precision)
{
    const bessel_request_t *request = context;
    if (precision > 63840 || request->conditioning > 63840 - precision) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    precision += request->conditioning;
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    number2_t argument = working_value(request->argument, precision);
    if (request->half_integral && request->twice_order == 1) {
        /* H_(1/2)=2*sqrt(2/pi)/sqrt(z)*sin(z/2)^2; L uses sinh. No near-equal subtraction occurs. */
        number2_t base = half_scale(argument, precision);
        number2_t factor = half_phase_factor(request, precision);
        number2_t result = num2_is_valid(factor) ? num2_ldexp(num2_mul(base, num2_sqr(factor)), 1) :
                                                 (number2_t){0};
        if (num2_is_valid(result) && request->cartesian && num2_backend_of(&result)->kind != NUMBER2_COMPLEX)
            result = num2_create_from_parts(result, NUM2_ZERO);
        return num2_scope_result(&scope, result);
    }
    number2_t order = working_value(request->order, precision);
    number2_t lower[2] = {num2_const_prec(NUM2_ONE_AND_HALF, precision),
                         num2_add(order, NUM2_ONE_AND_HALF)};
    number2_t half = num2_ldexp(argument, -1);
    number2_t square = num2_sqr(half);
    number2_t coordinate = request->modified ? num2_clone(square) : num2_neg(square);
    number2_t series = num2_is_valid(lower[1]) && num2_is_valid(coordinate) ?
        num2_hypergeometric_pFq(&NUM2_ONE, 1, lower, 2, coordinate) : (number2_t){0};
    number2_t coefficient = {0};
    if (num2_is_valid(series) && request->integral) {
        long index = num2_sign(request->order) < 0 ? -(long)request->integer_order :
                                                   (long)request->integer_order;
        number2_t power = num2_pow_int(argument, index + 1);
        number2_t numerator = num2_is_valid(power) ? num2_ldexp(power, 1) : (number2_t){0};
        number2_t denominator = num2_const_prec(NUM2_PI, precision);
        if (index >= 0) {
            number2_t factorial = num2_multifactorial(2 * (unsigned long)index + 1, 2);
            number2_t factor = num2_is_valid(factorial) ? working_value(factorial, precision) : (number2_t){0};
            denominator = num2_is_valid(factor) ? num2_mul(denominator, factor) : (number2_t){0};
        } else if (index < -1) {
            number2_t factorial = num2_multifactorial(2 * (unsigned long)-index - 3, 2);
            number2_t factor = num2_is_valid(factorial) ? working_value(factorial, precision) : (number2_t){0};
            numerator = num2_is_valid(factor) ? num2_mul(numerator, factor) : (number2_t){0};
            if (((unsigned long)-index - 1) & 1) numerator = num2_neg(numerator);
        }
        if (num2_is_valid(numerator) && num2_is_valid(denominator))
            coefficient = num2_div(numerator, denominator);
    } else if (num2_is_valid(series) && !num2_is_real(order)) {
        number2_t exponent = num2_add_long(order, 1);
        prefactor_request_t prefactor = {{exponent, lower[1], half}, precision};
        coefficient = num2_complex_publish(numf_workspace_run(prefactor_work, &prefactor));
        if (num2_is_valid(coefficient))
            coefficient = num2_mul(coefficient, num2_const_prec(NUM2_2_SQRTPI, precision));
    } else if (num2_is_valid(series)) {
        number2_t exponent = num2_add_long(order, 1);
        number2_t power = request->half_integral ? half_power(half, request->twice_order + 2) :
                                                  num2_pow(half, exponent);
        number2_t gamma = {0};
        if (num2_is_valid(power))
            gamma = request->half_integral ? num2_factorial((unsigned long)(request->twice_order + 1) / 2) :
                                            num2_gamma(lower[1]);
        if (num2_is_valid(gamma))
            coefficient = num2_div(num2_mul(power, num2_const_prec(NUM2_2_SQRTPI, precision)), gamma);
    }
    number2_t result = num2_is_valid(coefficient) ? num2_mul(coefficient, series) : (number2_t){0};
    if (num2_is_valid(result) && request->cartesian && num2_backend_of(&result)->kind != NUMBER2_COMPLEX)
        result = num2_create_from_parts(result, NUM2_ZERO);
    return num2_scope_result(&scope, result);
}

static number2_t struve(number2_t order, number2_t argument, bool modified)
{
    const number2_backend_t *a = num2_backend_of(&order), *b = num2_backend_of(&argument);
    if (!a || !b) { errno = EINVAL; return (number2_t){0}; }
    size_t precision = num2_get_effective_prec_bits(order), other = num2_get_effective_prec_bits(argument);
    if (other > precision) precision = other;
    if (!bounded_source(order) || precision > 63000) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    bessel_request_t request = {.order = order, .argument = argument, .modified = modified,
                                .cartesian = a->kind == NUMBER2_COMPLEX || b->kind == NUMBER2_COMPLEX};
    if (!order_traits(&request)) return (number2_t){0};
    bool closed = request.half_integral && request.twice_order >= -3 && request.twice_order <= 1;
    if (!admitted_argument(argument, closed)) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    number2_t result = {0};
    if (request.half_integral && request.twice_order < 0) {
        /* Reciprocal-Gamma zeros reduce exactly to a positive half-order Bessel function. */
        number2_t reflected = num2_neg(order);
        result = modified ? num2_bessel_I(reflected, argument) : num2_bessel_J(reflected, argument);
        unsigned parity = ((unsigned)-request.twice_order - 1) / 2;
        if (!modified && (parity & 1) && num2_is_valid(result)) result = num2_neg(result);
    } else if (num2_is_zero(argument)) {
        number2_t exponent = num2_add_long(order, 1), real = num2_real_part(exponent);
        if (num2_sign(real) > 0) result = num2_clone(NUM2_ZERO);
        else if (num2_is_zero(exponent)) {
            const numf_t *constant = numf_constant_borrow(NUMF_CONST_2_PI, precision);
            numf_view_t view;
            if (constant && numf_borrow(constant, &view))
                result = num2_float_publish(numf_from_words(view.words, view.count, view.scale,
                                                            view.negative, precision));
        } else errno = EDOM;
    } else if (request.integral && num2_is_real(argument)) {
        numr_t real = b->kind == NUMBER2_COMPLEX ? *numc_component(num2_payload(&argument), NUMC_REAL) :
                                                  num2_real_borrow(argument);
        long index = num2_sign(order) < 0 ? -(long)request.integer_order : (long)request.integer_order;
        result = num2_float_publish(numf_struve_integer(&real, index, modified, precision));
    } else {
        int status = 0;
        if (num2_is_real(argument)) {
            numr_t real_argument = b->kind == NUMBER2_COMPLEX ?
                *numc_component(num2_payload(&argument), NUMC_REAL) : num2_real_borrow(argument);
            if (num2_is_real(order)) {
                numr_t real_order = a->kind == NUMBER2_COMPLEX ?
                    *numc_component(num2_payload(&order), NUMC_REAL) : num2_real_borrow(order);
                numf_t *value = NULL;
                status = near_real_order(&real_order, &real_argument, modified, true, precision, &value);
                if (status > 0) result = num2_float_publish(value);
            } else if (a->kind == NUMBER2_COMPLEX) {
                const numc_t *value = num2_payload(&order);
                const numr_t *real = numc_component(value, NUMC_REAL);
                number2_t centre = num2_create_from_frac(-3, 2);
                if (!num2_is_valid(centre)) return (number2_t){0};
                if (!numr_is_named(real) && num2_eq(numr_borrow_number(real), centre)) {
                    numc_t *answer = NULL;
                    status = near_imaginary_order(numc_component(value, NUMC_IMAGINARY), &real_argument,
                                                   1, modified, true, precision, &answer);
                    if (status > 0) result = num2_complex_publish(answer);
                }
            }
        }
        if (status < 0) return (number2_t){0};
        if (!status) {
            if (!order_conditioning(order, false, &request.conditioning)) return (number2_t){0};
            size_t guard = precision < 16 ? 32 - precision : 16;
            result = num2_refine_math_guarded(&request, precision, guard, struve_work);
        }
    }
    if (num2_is_valid(result) && request.cartesian && num2_backend_of(&result)->kind != NUMBER2_COMPLEX)
        result = num2_create_from_parts(result, NUM2_ZERO);
    return num2_scope_result(&scope, result);
}

/* Evaluate the ordinary Struve series, retaining exact reciprocal-Gamma zero reductions. */
number2_t num2_struve_H(const number2_t order, const number2_t argument)
{
    return struve(order, argument, false);
}

/* Evaluate the modified Struve series through the same original-source guarded work. */
number2_t num2_struve_L(const number2_t order, const number2_t argument)
{
    return struve(order, argument, true);
}

/* Half-order K is an exponential times a finite Bessel polynomial; half-order Y is a signed J. */
static number2_t second_kind_half(const bessel_request_t *request, number2_t argument, size_t precision)
{
    if (!request->modified) {
        bessel_request_t reflected = *request;
        reflected.twice_order = -request->twice_order;
        number2_t result = closed_half_order(&reflected) ? half_order(&reflected, argument, precision) :
            num2_bessel_J(num2_neg(request->order), argument);
        int residue = (request->twice_order % 4 + 4) % 4;
        return residue == 1 && num2_is_valid(result) ? num2_neg(result) : result;
    }
    unsigned magnitude = request->twice_order < 0 ? (unsigned)-request->twice_order : (unsigned)request->twice_order;
    unsigned degree = (magnitude - 1) / 2;
    number2_t term = num2_const_prec(NUM2_ONE, precision), sum = num2_clone(term);
    for (unsigned k = 1; k <= degree && num2_is_valid(sum); ++k) {
        long coefficient = (long)(degree + k) * (long)(degree - k + 1);
        number2_t denominator = num2_mul_long(argument, 2 * (long)k);
        term = num2_div(num2_mul_long(term, coefficient), denominator);
        sum = num2_is_valid(term) ? num2_add(sum, term) : (number2_t){0};
    }
    number2_t normaliser = num2_div(num2_const_prec(NUM2_SQRT_PI_OVER_TWO, precision), num2_sqrt(argument));
    number2_t exponential = num2_unary_math_work(num2_neg(request->argument), NUMF_EXP, precision);
    return num2_is_valid(sum) && num2_is_valid(normaliser) && num2_is_valid(exponential) ?
           num2_mul(num2_mul(normaliser, exponential), sum) : (number2_t){0};
}

static number2_t second_kind_work(const void *context, size_t precision)
{
    const bessel_request_t *request = context;
    if (precision > 63808 || request->conditioning > 63808 - precision) { errno = EOVERFLOW; return (number2_t){0}; }
    precision += request->conditioning;
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    number2_t result = {0};
    if (request->integral) {
        numr_t source[2] = {num2_real_borrow(NUM2_ZERO), num2_real_borrow(NUM2_ZERO)};
        if (num2_backend_of(&request->argument)->kind == NUMBER2_COMPLEX) {
            const numc_t *value = num2_payload(&request->argument);
            source[0] = *numc_component(value, NUMC_REAL); source[1] = *numc_component(value, NUMC_IMAGINARY);
        } else source[0] = num2_real_borrow(request->argument);
        result = num2_complex_publish(numc_bessel_second_integer_work(source, request->integer_order,
                                                                      request->modified, precision));
        if (num2_is_valid(result) && request->reverse_sign) result = num2_neg(result);
    } else {
        number2_t argument = working_value(request->argument, precision);
        if (request->half_integral) result = second_kind_half(request, argument, precision);
        else {
            bessel_request_t positive = *request, negative = *request;
            positive.conditioning = 0; negative.conditioning = 0;
            negative.order = num2_neg(request->order);
            number2_t a = bessel_work(&positive, precision), b = bessel_work(&negative, precision);
            number2_t order = working_value(request->order, precision + 32);
            number2_t phase = num2_mul(order, num2_const_prec(NUM2_PI, precision + 32));
            number2_t sine = num2_unary_math_work(phase, NUMF_SIN, precision);
            if (num2_is_valid(a) && num2_is_valid(b) && num2_is_valid(sine)) {
                if (request->modified)
                    result = num2_ldexp(num2_mul(num2_const_prec(NUM2_PI, precision),
                                                 num2_div(num2_sub(b, a), sine)), -1);
                else {
                    number2_t cosine = num2_unary_math_work(phase, NUMF_COS, precision);
                    if (num2_is_valid(cosine)) result = num2_div(num2_sub(num2_mul(cosine, a), b), sine);
                }
            }
        }
    }
    if (num2_is_valid(result) && request->cartesian && num2_backend_of(&result)->kind != NUMBER2_COMPLEX)
        result = num2_create_from_parts(result, NUM2_ZERO);
    return num2_scope_result(&scope, result);
}

/* Integer continuation has no parameter pole: Y_n(-x)=(-1)^n*(Y_n(x)+/-2i*J_n(x)),
 * K_n(-x)=(-1)^n*K_n(x)-/+i*pi*I_n(x). Each real component is independently rounded.
 * Binary scaling of J is exact; the pi*I product retains both work errors in its endpoint radius. */
static number2_t second_kind_cut(const bessel_request_t *request, const numr_t *source,
                                bool lower_bank, size_t precision)
{
    numf_t *real = numf_bessel_second_integer(source, request->integer_order, request->modified, precision);
    numf_t *imaginary = NULL;
    if (!real) return (number2_t){0};
    real = numf_scaled_take(real, 0, (request->integer_order & 1) != 0);
    if (!real) return (number2_t){0};
    if (!request->modified) {
        imaginary = numf_bessel_integer(source, request->integer_order, false, precision);
        if (imaginary) imaginary = numf_scaled_take(imaginary, 1,
            lower_bank ^ ((request->integer_order & 1) != 0));
    } else {
        int status = 0;
        for (size_t extra = 16; extra <= 512 && precision + extra <= 63808; extra *= 2) {
            size_t working = precision + extra;
            numf_t *basis = numf_bessel_integer(source, request->integer_order, true, working);
            const numf_t *pi = basis ? numf_constant_borrow(NUMF_CONST_PI, working + 32) : NULL;
            numf_t *product = pi ? numf_binary(basis, pi, NUMF_MULTIPLY, working) : NULL;
            status = product ? numf_round_absolute(product, numf_top(product) - working + 2,
                                                   precision, &imaginary) : -1;
            numf_free(basis); numf_free(product);
            if (status < 0) break;
            if (status) { imaginary = numf_scaled_take(imaginary, 0, !lower_bank); break; }
        }
        if (!imaginary && !status) errno = ERANGE;
    }
    if (request->reverse_sign) {
        real = numf_scaled_take(real, 0, true);
        if (imaginary) imaginary = numf_scaled_take(imaginary, 0, true);
    }
    numc_t *result = real && imaginary ? numc_capture_floats(real, imaginary) : NULL;
    numf_free(real); numf_free(imaginary);
    return num2_complex_publish(result);
}

static number2_t second_kind(number2_t order, number2_t argument, bool modified)
{
    const number2_backend_t *a = num2_backend_of(&order), *b = num2_backend_of(&argument);
    if (!a || !b) { errno = EINVAL; return (number2_t){0}; }
    size_t precision = num2_get_effective_prec_bits(order), other = num2_get_effective_prec_bits(argument);
    if (other > precision) precision = other;
    if (!bounded_source(order) || precision > 63000) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    bessel_request_t request = {.order = order, .argument = argument, .modified = modified,
                                .cartesian = a->kind == NUMBER2_COMPLEX || b->kind == NUMBER2_COMPLEX};
    if (!order_traits(&request)) return (number2_t){0};
    bool closed = request.half_integral && (modified || (request.twice_order >= -3 && request.twice_order <= 3));
    if (!admitted_argument(argument, closed)) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    number2_t result = {0};
    if (num2_is_zero(argument)) {
        if (!modified && request.half_integral && request.twice_order < 0) result = num2_clone(NUM2_ZERO);
        else errno = EDOM;
    } else if (request.integral && num2_is_real(argument) && num2_sign(argument) < 0) {
        number2_t positive = num2_neg(num2_real_part(argument));
        if (!num2_is_valid(positive)) return (number2_t){0};
        bool lower_bank = b->kind == NUMBER2_COMPLEX &&
            numr_signbit(numc_component(num2_payload(&argument), NUMC_IMAGINARY));
        numr_t source = num2_real_borrow(positive);
        result = second_kind_cut(&request, &source, lower_bank, precision);
    } else if (request.integral && num2_is_real(argument) && num2_sign(argument) > 0) {
        numr_t source = b->kind == NUMBER2_COMPLEX ? *numc_component(num2_payload(&argument), NUMC_REAL) :
                                                    num2_real_borrow(argument);
        numf_t *value = numf_bessel_second_integer(&source, request.integer_order, modified, precision);
        if (value && request.reverse_sign) value = numf_scaled_take(value, 0, true);
        result = num2_float_publish(value);
    } else {
        if (!request.integral && !order_conditioning(order, true, &request.conditioning)) return (number2_t){0};
        size_t guard = 64;
        /* Only the bounded general connection series needs a magnitude-dependent cancellation budget. */
        if (!closed) {
            number2_t real = num2_real_part(argument), imaginary = num2_imag_part(argument);
            double magnitude = hypot(num2_to_double(real), num2_to_double(imaginary));
            num2_destroy(&real);
            num2_destroy(&imaginary);
            if (magnitude > 4) guard += (size_t)ceil((modified ? 3 : 2) * (magnitude - 4));
        }
        result = num2_refine_math_guarded(&request, precision, guard, second_kind_work);
    }
    if (num2_is_valid(result) && request.cartesian && num2_backend_of(&result)->kind != NUMBER2_COMPLEX)
        result = num2_create_from_parts(result, NUM2_ZERO);
    return num2_scope_result(&scope, result);
}

/* Homogeneous primitive-order and ordinary positive real calls need no temporary public components.
 * The admitted interval is inside the resource region; other inputs retain the general coordinator. */
static bool second_kind_real_fast(number2_t order, number2_t argument, bool modified, number2_t *answer)
{
    const number2_backend_t *a = num2_backend_of(&order), *b = num2_backend_of(&argument);
    if (!a || !b || !a->primitive || b->kind != NUMBER2_FLOAT) return false;
    const numf_t *value = num2_payload(&argument);
    size_t precision;
    if (!numf_positive_ordinary_precision(value, 9, &precision)) return false;
    unsigned __int128 pattern = a->native_bits(&order);
    bool negative = a->primitive_signed && ((__int128)pattern < 0);
    unsigned __int128 absolute = negative ? 0 - pattern : pattern;
    if (absolute > 1000) {
        errno = EOVERFLOW;
        *answer = (number2_t){0};
        return true;
    }
    size_t standard = num2_get_default_prec_bits();
    if (standard > precision) precision = standard;
    if (precision > 63000) { errno = EOVERFLOW; *answer = (number2_t){0}; return true; }
    unsigned long magnitude = (unsigned long)absolute;
    if (magnitude == 1) {
        numf_t *result = NULL;
        int status = numf_bessel_second_tiny_one(value, modified, precision, &result);
        if (status) {
            if (result && !modified && negative) result = numf_scaled_take(result, 0, true);
            *answer = num2_float_publish(result);
            return true;
        }
    }
    numr_t source = num2_real_borrow(argument);
    numf_t *result = numf_bessel_second_integer(&source, magnitude, modified, precision);
    if (result && !modified && negative && (magnitude & 1)) result = numf_scaled_take(result, 0, true);
    *answer = num2_float_publish(result);
    return true;
}

/* Reduced denominator two or an ordinary dyadic scale of minus one proves an exact half order.
 * Defined zero limits need no numerical work; explicit Cartesian containers retain the general path. */
static bool second_kind_zero_limit(number2_t order, number2_t argument)
{
    const number2_backend_t *a = num2_backend_of(&order), *b = num2_backend_of(&argument);
    if (!a || !b || b->kind == NUMBER2_COMPLEX || !num2_is_zero(argument)) return false;
    if (num2_get_effective_prec_bits(order) > 63000 || num2_get_effective_prec_bits(argument) > 63000) return false;
    if (a->kind == NUMBER2_RATIONAL) {
        numq_view_t view;
        return numq_borrow(num2_payload(&order), &view) && view.negative && view.denominator_count == 1 &&
               view.denominator[0] == 2 && view.numerator_count == 1 && view.numerator[0] <= 1999;
    }
    if (a->kind == NUMBER2_FLOAT) {
        const numf_t *value = num2_payload(&order);
        numf_view_t view;
        return !numf_is_named(value) && numf_borrow(value, &view) && view.negative && view.scale == -1 &&
               view.count == 1 && view.words[0] <= 1999;
    }
    return false;
}

/* Evaluate the principal second-kind cylinder solution, including its integer and half-order limits. */
number2_t num2_bessel_Y(const number2_t order, const number2_t argument)
{
    number2_t result;
    if (second_kind_real_fast(order, argument, false, &result)) return result;
    if (second_kind_zero_limit(order, argument)) return NUM2_ZERO;
    return second_kind(order, argument, false);
}

/* Evaluate the decaying modified cylinder solution through integer, half-order and connection work. */
number2_t num2_bessel_K(const number2_t order, const number2_t argument)
{
    number2_t result;
    if (second_kind_real_fast(order, argument, true, &result)) return result;
    return second_kind(order, argument, true);
}

typedef struct {
    number2_t mu;
    number2_t nu;
    number2_t argument;
    number2_t offsets[3];
    size_t conditioning;
    bool regenerate;
    bool cartesian;
} lommel_request_t;

/* Original ordinary coordinates are exact dyadics, rather than freshly rounded parameter sums. */
static number2_t lommel_parameter_component(number2_t source, bool *regenerate)
{
    numr_t real = num2_real_borrow(source);
    if (numr_is_named(&real)) {
        *regenerate = true;
        return num2_clone(source);
    }
    if (num2_is_exact(source)) return num2_clone(source);
    if (!num2_is_zero(source) && num2_get_exponent2(source) < -63800) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    number2_t numerator = {0}, denominator = {0}, result = {0};
    if (num2_get_fraction_parts(source, &numerator, &denominator)) result = num2_div(numerator, denominator);
    num2_destroy(&numerator); num2_destroy(&denominator);
    return result;
}

static number2_t lommel_parameter(number2_t source, bool *regenerate)
{
    if (num2_backend_of(&source)->kind != NUMBER2_COMPLEX)
        return lommel_parameter_component(source, regenerate);
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    number2_t a = num2_is_valid(real) ? lommel_parameter_component(real, regenerate) : (number2_t){0};
    number2_t b = num2_is_valid(imaginary) ? lommel_parameter_component(imaginary, regenerate) : (number2_t){0};
    number2_t result = num2_is_valid(a) && num2_is_valid(b) ? num2_create_from_parts(a, b) : (number2_t){0};
    num2_destroy(&real); num2_destroy(&imaginary); num2_destroy(&a); num2_destroy(&b);
    return result;
}

/* The three offsets are mu+1, mu+1-nu and mu+1+nu; exact arithmetic precedes any finite capture. */
static bool lommel_offsets(number2_t mu, number2_t nu, number2_t *offsets)
{
    offsets[0] = num2_add_long(mu, 1);
    if (!num2_is_valid(offsets[0])) return false;
    offsets[1] = num2_sub(offsets[0], nu);
    offsets[2] = num2_add(offsets[0], nu);
    return num2_is_valid(offsets[1]) && num2_is_valid(offsets[2]);
}

/* Every non-positive even offset is a denominator pole, including the initial coefficient at zero. */
static bool lommel_conditioning(lommel_request_t *request)
{
    for (unsigned i = 1; i < 3; ++i) {
        number2_t source = request->offsets[i];
        number2_t real = num2_real_part(source);
        if (!num2_is_valid(real)) return false;
        number2_t nearest = num2_ldexp(num2_floor(num2_add(num2_ldexp(real, -1), NUM2_HALF)), 1);
        if (!num2_is_valid(nearest)) return false;
        if (num2_sign(nearest) > 0) continue;
        number2_t distance = num2_abs(num2_sub(source, nearest));
        if (!num2_is_valid(distance)) return false;
        if (num2_is_zero(distance)) {
            if (!request->regenerate) { errno = EDOM; return false; }
            /* A named coordinate must be regenerated before a captured apparent pole is trusted. */
            request->conditioning = num2_get_default_prec_bits() + 128;
            continue;
        }
        long exponent = num2_get_exponent2(distance);
        if (exponent < 0) {
            unsigned long gap = (unsigned long)(-(exponent + 1)) + 1;
            if (gap > 63700) { errno = EOVERFLOW; return false; }
            if (request->conditioning < gap + 8) request->conditioning = gap + 8;
        }
    }
    return true;
}

/* Purely real parameter continuations share the positive-axis recurrence. Only the principal
 * leading power acquires a phase; exact half-integral exponents retain their exact zero coordinate. */
static number2_t lommel_real_cut(const lommel_request_t *request, number2_t exponent, size_t precision)
{
    number2_t originals[] = {request->mu, request->nu, request->argument};
    numr_t source[3], offsets[3];
    for (unsigned i = 0; i < 3; ++i) {
        source[i] = num2_backend_of(originals + i)->kind == NUMBER2_COMPLEX ?
            *numc_component(num2_payload(originals + i), NUMC_REAL) : num2_real_borrow(originals[i]);
        offsets[i] = num2_backend_of(request->offsets + i)->kind == NUMBER2_COMPLEX ?
            *numc_component(num2_payload(request->offsets + i), NUMC_REAL) : num2_real_borrow(request->offsets[i]);
    }
    number2_t positive = num2_neg(numr_borrow_number(source + 2));
    if (!num2_is_valid(positive)) return positive;
    source[2] = num2_real_borrow(positive);
    number2_t radial = num2_float_publish(numf_lommel_real(source, offsets, request->conditioning, precision));
    if (!num2_is_valid(radial)) return radial;
    bool lower = num2_backend_of(&request->argument)->kind == NUMBER2_COMPLEX &&
        numr_signbit(numc_component(num2_payload(&request->argument), NUMC_IMAGINARY));
    number2_t sine = {0}, cosine = {0};
    number2_t twice = request->regenerate ? (number2_t){0} : num2_ldexp(num2_real_part(request->offsets[0]), 1);
    if (num2_is_valid(twice) && num2_is_integer(twice)) {
        static const long real[] = {1, 0, -1, 0};
        static const long imaginary[] = {0, 1, 0, -1};
        number2_t quadrant = num2_mod(num2_floor(twice), num2_create_from_long(4));
        if (!num2_is_valid(quadrant)) return quadrant;
        long captured;
        if (!num2_to_long(quadrant, &captured)) return (number2_t){0};
        unsigned index = (unsigned)captured;
        cosine = num2_create_from_long(real[index]);
        sine = num2_create_from_long(lower ? -imaginary[index] : imaginary[index]);
    } else {
        number2_t phase = num2_mul(num2_real_part(exponent), num2_const_prec(NUM2_PI, precision + 32));
        if (lower) phase = num2_neg(phase);
        if (!num2_is_valid(phase) || num2_sincos(phase, &sine, &cosine)) return (number2_t){0};
    }
    if (!num2_is_valid(sine) || !num2_is_valid(cosine)) return (number2_t){0};
    number2_t real = num2_mul(radial, cosine);
    if (!request->cartesian && num2_is_zero(sine)) return real;
    number2_t imaginary = num2_mul(radial, sine);
    return num2_is_valid(real) && num2_is_valid(imaginary) ?
        num2_create_from_parts(real, imaginary) : (number2_t){0};
}

/* Native1F2 supplies the entire normalised series; original offsets preserve near-pole information. */
static number2_t lommel_work(const void *context, size_t precision)
{
    const lommel_request_t *request = context;
    if (precision > 63800 || request->conditioning > 63800 - precision) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    precision += request->conditioning;
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    number2_t offsets[3] = {0};
    if (request->regenerate) {
        number2_t mu = working_value(request->mu, precision), nu = working_value(request->nu, precision);
        if (!num2_is_valid(mu) || !num2_is_valid(nu) || !lommel_offsets(mu, nu, offsets)) return (number2_t){0};
    } else {
        for (unsigned i = 0; i < 3; ++i) offsets[i] = working_value(request->offsets[i], precision);
    }
    if (num2_is_real(request->mu) && num2_is_real(request->nu) && num2_is_real(request->argument)) {
        number2_t real = num2_real_part(request->argument);
        if (num2_sign(real) < 0)
            return num2_scope_result(&scope, lommel_real_cut(request, offsets[0], precision));
    }
    number2_t z = working_value(request->argument, precision);
    number2_t lower[2] = {num2_ldexp(num2_add_long(offsets[1], 2), -1),
                         num2_ldexp(num2_add_long(offsets[2], 2), -1)};
    number2_t coordinate = num2_neg(num2_ldexp(num2_sqr(z), -2));
    number2_t series = num2_is_valid(coordinate) && num2_is_valid(lower[0]) && num2_is_valid(lower[1]) ?
        num2_hypergeometric_pFq(&NUM2_ONE, 1, lower, 2, coordinate) : (number2_t){0};
    number2_t power = num2_is_zero(offsets[0]) ? num2_clone(NUM2_ONE) : num2_pow(z, offsets[0]);
    number2_t denominator = num2_mul(offsets[1], offsets[2]);
    number2_t result = num2_is_valid(series) && num2_is_valid(power) && num2_is_valid(denominator) ?
        num2_mul(num2_div(power, denominator), series) : (number2_t){0};
    if (num2_is_valid(result) && request->cartesian && num2_backend_of(&result)->kind != NUMBER2_COMPLEX)
        result = num2_create_from_parts(result, NUM2_ZERO);
    return num2_scope_result(&scope, result);
}

/* Principal lower-case Lommel s retains Number's historical public capital-S spelling. */
number2_t num2_lommel_S(const number2_t mu, const number2_t nu, const number2_t argument)
{
    const number2_backend_t *a = num2_backend_of(&mu), *b = num2_backend_of(&nu), *c = num2_backend_of(&argument);
    if (!a || !b || !c) { errno = EINVAL; return (number2_t){0}; }
    size_t precision = num2_get_effective_prec_bits(mu), other = num2_get_effective_prec_bits(nu);
    if (other > precision) precision = other;
    other = num2_get_effective_prec_bits(argument);
    if (other > precision) precision = other;
    if (precision > 63000) { errno = EOVERFLOW; return (number2_t){0}; }
    if (a->primitive && b->primitive && c->kind != NUMBER2_COMPLEX) {
        const number2_t parameters[] = {mu, nu};
        const number2_backend_t *const backends[] = {a, b};
        long indices[2];
        bool bounded = true;
        for (unsigned i = 0; i < 2; ++i) {
            unsigned __int128 pattern = backends[i]->native_bits(parameters + i);
            bool negative = backends[i]->primitive_signed && (__int128)pattern < 0;
            unsigned __int128 magnitude = negative ? 0 - pattern : pattern;
            if (magnitude > 1000) { bounded = false; break; }
            indices[i] = negative ? -(long)magnitude : (long)magnitude;
        }
        double coordinate = bounded ? num2_to_double(argument) : INFINITY;
        if (isfinite(coordinate) && fabs(coordinate) <= 1000) {
            numr_t source = num2_real_borrow(argument);
            return num2_float_publish(numf_lommel_integer(&source, indices[0], indices[1], precision));
        }
    }
    if (num2_is_zero(argument)) {
        numr_t real_mu = a->kind == NUMBER2_COMPLEX ?
            *numc_component(num2_payload(&mu), NUMC_REAL) : num2_real_borrow(mu);
        numr_t real_nu = b->kind == NUMBER2_COMPLEX ?
            *numc_component(num2_payload(&nu), NUMC_REAL) : num2_real_borrow(nu);
        number2_t first = numr_borrow_number(&real_mu), second = numr_borrow_number(&real_nu);
        number2_t minus_half = num2_create_from_frac(-1, 2);
        number2_t minus_quarter = num2_create_from_frac(-1, 4);
        bool pole_free = num2_cmp(first, minus_half) >= 0 &&
            num2_cmp(second, minus_quarter) >= 0 && num2_cmp(second, NUM2_QUARTER) <= 0;
        num2_destroy(&minus_half); num2_destroy(&minus_quarter);
        if (pole_free) {
            /* Both parameter offsets have real part at least1/4 and Re(mu+1)>=1/2. */
            bool cartesian = a->kind == NUMBER2_COMPLEX || b->kind == NUMBER2_COMPLEX || c->kind == NUMBER2_COMPLEX;
            return cartesian ? num2_create_from_parts(NUM2_ZERO, NUM2_ZERO) : num2_clone(NUM2_ZERO);
        }
    }
    if (a->kind != NUMBER2_COMPLEX && b->kind != NUMBER2_COMPLEX && c->kind != NUMBER2_COMPLEX &&
        (b->kind != NUMBER2_FLOAT || !numf_is_named(num2_payload(&nu))) &&
        num2_sign(mu) >= 0 && num2_sign(nu) >= 0 && num2_sign(argument) > 0) {
        bool small_order = num2_cmp(nu, NUM2_HALF) <= 0;
        if (!small_order) {
            number2_t twice = num2_ldexp(nu, 1);
            if (!num2_is_valid(twice)) return twice;
            small_order = num2_cmp(twice, NUM2_ONE_AND_HALF) <= 0;
            num2_destroy(&twice);
        }
        number2_t limit = num2_create_from_long(1000);
        bool bounded = small_order && num2_cmp(mu, limit) <= 0 && num2_cmp(argument, limit) <= 0;
        num2_destroy(&limit);
        if (bounded) {
            /* Both original offsets are at least one quarter, so no exact-ratio owner is needed. */
            numr_t sources[] = {num2_real_borrow(mu), num2_real_borrow(nu), num2_real_borrow(argument)};
            return num2_float_publish(numf_lommel_real(sources, NULL, 0, precision));
        }
    }
    if (!bounded_source(mu) || !bounded_source(nu) || !bounded_source(argument)) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    lommel_request_t request = {.mu = mu, .nu = nu, .argument = argument,
        .cartesian = a->kind == NUMBER2_COMPLEX || b->kind == NUMBER2_COMPLEX || c->kind == NUMBER2_COMPLEX};
    number2_t exact_mu = lommel_parameter(mu, &request.regenerate), exact_nu = lommel_parameter(nu, &request.regenerate);
    if (!num2_is_valid(exact_mu) || !num2_is_valid(exact_nu)) return (number2_t){0};
    if (request.regenerate) {
        exact_mu = working_value(mu, precision + 128);
        exact_nu = working_value(nu, precision + 128);
    }
    if (!lommel_offsets(exact_mu, exact_nu, request.offsets) || !lommel_conditioning(&request))
        return (number2_t){0};
    if (num2_is_zero(argument)) {
        number2_t real = num2_real_part(request.offsets[0]);
        if (num2_sign(real) > 0) {
            number2_t result = request.cartesian ? num2_create_from_parts(NUM2_ZERO, NUM2_ZERO) : num2_clone(NUM2_ZERO);
            return num2_scope_result(&scope, result);
        }
        if (!num2_is_zero(request.offsets[0])) { errno = EDOM; return (number2_t){0}; }
    }
    if (num2_is_real(mu) && num2_is_real(nu) && num2_is_real(argument) && num2_sign(argument) > 0) {
        const number2_t originals[] = {mu, nu, argument};
        numr_t sources[3], offsets[3];
        for (unsigned i = 0; i < 3; ++i) {
            sources[i] = num2_backend_of(originals + i)->kind == NUMBER2_COMPLEX ?
                *numc_component(num2_payload(originals + i), NUMC_REAL) : num2_real_borrow(originals[i]);
            offsets[i] = num2_backend_of(request.offsets + i)->kind == NUMBER2_COMPLEX ?
                *numc_component(num2_payload(request.offsets + i), NUMC_REAL) : num2_real_borrow(request.offsets[i]);
        }
        number2_t result = num2_float_publish(numf_lommel_real(sources, offsets, request.conditioning, precision));
        if (num2_is_valid(result) && request.cartesian) result = num2_create_from_parts(result, NUM2_ZERO);
        return num2_scope_result(&scope, result);
    }
    double size = fabs(num2_to_double(num2_real_part(argument))) + fabs(num2_to_double(num2_imag_part(argument)));
    size_t guard = 32 + (size_t)(2 * size);
    number2_t result = num2_refine_math_guarded(&request, precision, guard, lommel_work);
    return num2_scope_result(&scope, result);
}
