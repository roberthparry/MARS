/**
 * @file number_appell_local.c
 * @brief Enclosed local corrections around small rational Appell parameters.
 *
 * A rational centre uses exact word recurrences at the requested precision. A low-precision
 * directional derivative corrects the complete original binary coordinates. The defining-series
 * majorant supplies a Cauchy bound for the derivative approximation and the omitted Taylor terms.
 * Unsupported centres and ambiguous final rounding retain the ordinary original-source evaluator.
 * No numerical answers or source-dependent derivative values are retained between calls.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric.h"
#define MARS_NUMBER_APPELL_INTERNAL_ACCESS
#include "number_appell.h"

typedef struct {
    long numerator;
    unsigned denominator;
} local_rational_t;

enum { LOCAL_DERIVATIVE_BITS = 256, LOCAL_DIFFERENCE_BITS = 80 };

/* Continued fractions need at most 32 Euclidean steps at this fixed denominator limit. */
static local_rational_t rational_centre(double source)
{
    double value = fabs(source);
    unsigned a = 0, b = 1, c = 1, d = 0;
    for (unsigned iteration = 0; iteration < 32; ++iteration) {
        double integral = floor(value);
        if (integral > 256 || !isfinite(integral)) break;
        unsigned step = (unsigned)integral, numerator = step * c + a, denominator = step * d + b;
        if (denominator > 256) break;
        a = c; b = d; c = numerator; d = denominator;
        double remainder = value - integral;
        if (!remainder) break;
        value = 1 / remainder;
    }
    long numerator = source < 0 ? -(long)c : (long)c;
    return (local_rational_t){numerator, d};
}

static unsigned common_denominator(unsigned a, unsigned b)
{
    unsigned x = a, y = b;
    while (y) { unsigned remainder = x % y; x = y; y = remainder; }
    return a / x * b;
}

/* Re(c)>1 throughout this neighbourhood bounds each lower Pochhammer by n!.
 * Vandermonde bounds leave upper orders at most 9 and 9. For radius<1/2,
 * (1-sqrt(radius))^-18 < 2^32; 2^48 bounds every directional analytic disk. */
static bool analytic_neighbourhood(unsigned family, const __int128 *coordinates, unsigned denominator)
{
    unsigned count = family == 1 || family == 4 ? 6 : 7;
    long double norms[7] = {0};
    for (unsigned k = 0; k < count; ++k) {
        long double real = (long double)coordinates[2 * k] / denominator;
        long double imaginary = (long double)coordinates[2 * k + 1] / denominator;
        norms[k] = (fabsl(real) + fabsl(imaginary)) * (1 + 0x1p-60L);
        if (norms[k] > 4) return false;
    }
    unsigned lower = family == 1 ? 1 : family == 2 ? 3 : family == 3 ? 4 : 2;
    unsigned lower_count = family == 1 || family == 3 ? 1 : 2;
    for (unsigned k = 0; k < lower_count; ++k)
        if (2 * coordinates[2 * (lower + k)] < 3 * (__int128)denominator) return false;
    unsigned x_index = family == 1 ? 3 : count - 2, y_index = family == 1 ? 5 : count - 1;
    long double x = norms[x_index] + 0x1p-6L, y = norms[y_index] + 0x1p-6L;
    long double radius = family == 2 ? x + y : fmaxl(x, y);
    if (family == 4) {
        long double total = sqrtl(x) + sqrtl(y);
        radius = total * total;
    }
    return radius * (1 + 0x1p-56L) < .5L;
}

static number_t evaluate_first(number_t *z)
{
    return num_appell_F1(z[0], z[2], z[4], z[1], z[3], z[5]);
}

static number_t evaluate_second(number_t *z)
{
    return num_appell_F2(z[0], z[1], z[2], z[3], z[4], z[5], z[6]);
}

static number_t evaluate_third(number_t *z)
{
    return num_appell_F3(z[0], z[1], z[2], z[3], z[4], z[5], z[6]);
}

static number_t evaluate_fourth(number_t *z)
{
    return num_appell_F4(z[0], z[1], z[2], z[3], z[4], z[5]);
}

typedef number_t (*local_evaluate_fn)(number_t *z);
static const local_evaluate_fn evaluators[5] = {
    [1] = evaluate_first,
    [2] = evaluate_second,
    [3] = evaluate_third,
    [4] = evaluate_fourth
};

static number_t directional_derivative(unsigned family, const __int128 *coordinates, unsigned denominator,
                                        numf_t *const *differences, int64_t scale)
{
    unsigned count = family == 1 || family == 4 ? 6 : 7;
    number_t plus[7], minus[7], zero = num_new_with_prec_bits(LOCAL_DERIVATIVE_BITS);
    for (unsigned k = 0; k < count; ++k) {
        number_t centre[2], offset[2];
        for (unsigned c = 0; c < 2; ++c) {
            unsigned index = 2 * k + c;
            centre[c] = num_create_from_frac((long)coordinates[index], denominator);
            numf_t *direction = numf_scaled_take(numf_clone(differences[index]), -scale, false);
            if (!direction) return NUM_NAN;
            number_t value = num_float_publish(direction);
            offset[c] = num_ldexp(num_const_prec(value, LOCAL_DERIVATIVE_BITS), -LOCAL_DIFFERENCE_BITS);
        }
        number_t base = num_create_from_parts(centre[0], centre[1]);
        number_t step = num_create_from_parts(offset[0], offset[1]);
        plus[k] = num_add(num_add(base, step), zero);
        minus[k] = num_add(num_sub(base, step), zero);
    }
    number_t a = evaluators[family](plus), b = evaluators[family](minus);
    return num_ldexp(num_sub(a, b), LOCAL_DIFFERENCE_BITS - 1);
}

/* All capture, Taylor and finite-difference errors are combined before public component rounding. */
int number_appell_local(unsigned family, const numr_t *const *sources, size_t precision, bool real_result,
                         numf_t *result[2])
{
    if (family < 1 || family > 4 || !sources || !result) { errno = EINVAL; return -1; }
    if (precision < 1024 || precision > 8192) return 0;
    NUM_SCOPE(scope);
    int saved_errno = errno, status = 1;
    unsigned count = family == 1 || family == 4 ? 6 : 7, denominator = 1;
    size_t working = precision + 192;
    numf_t *original[14] = {0}, *differences[14] = {0}, *centre[2] = {0}, *rounded[2] = {0};
    local_rational_t rationals[14];
    __int128 coordinates[14], largest = INT64_MIN, centre_error = INT64_MIN;
    for (unsigned k = 0; status > 0 && k < 2 * count; ++k) {
        status = numr_capture_dyadic(sources[k], 8192, original + k);
        if (status <= 0) break;
        double value = numf_to_double(original[k]);
        if (!isfinite(value) || fabs(value) > 4) { status = 0; break; }
        rationals[k] = rational_centre(value);
        if (!rationals[k].denominator) { status = 0; break; }
        denominator = common_denominator(denominator, rationals[k].denominator);
        if (denominator > 256) { status = 0; break; }
        number_t a = num_create_from_long(rationals[k].numerator);
        number_t b = num_create_from_long(rationals[k].denominator);
        numf_t *base = numf_from_fraction(a, b, working);
        differences[k] = base ? numf_binary(original[k], base, NUMF_SUBTRACT, working) : NULL;
        numf_free(base);
        if (!differences[k]) { status = -1; break; }
        numf_view_t view;
        if (!numf_borrow(differences[k], &view)) { status = -1; break; }
        if (view.count) {
            __int128 top = numf_top(differences[k]);
            if (top > 8 - (__int128)precision || top < INT64_MIN + 256) { status = 0; break; }
            if (top > largest) largest = top;
        }
    }
    for (unsigned k = 0; status > 0 && k < 2 * count; ++k)
        coordinates[k] = (__int128)rationals[k].numerator * (denominator / rationals[k].denominator);
    if (status > 0 && !analytic_neighbourhood(family, coordinates, denominator)) status = 0;
    if (status > 0) {
        status = family == 1 ? numc_appell_fd_rational_parts(coordinates, denominator, precision + 16,
                                                              centre, &centre_error) :
            numc_appell_family_rational_parts(family, coordinates, denominator, SIZE_MAX, precision + 16,
                                                working, centre, &centre_error);
    }
    number_t derivative = NUM_ZERO;
    int64_t scale = largest == INT64_MIN ? 0 : (int64_t)largest + 2;
    if (status > 0 && largest != INT64_MIN) {
        derivative = directional_derivative(family, coordinates, denominator, differences, scale);
        if (!num_is_finite(derivative)) status = 0;
    }
    /* On |t|<=1/64, |g(t)|<2^48. The step 2^-80 has central-difference error
     * below 2^-93. Here |h|<=2^(10-p): h times that error, the second Taylor
     * remainder, 256-bit evaluation and guarded source capture fit 2^(-p-64). */
    __int128 total_error = -(__int128)precision - 64;
    if (centre_error > total_error) total_error = centre_error;
    for (unsigned c = 0; status > 0 && c < (real_result ? 1u : 2u); ++c) {
        number_t part = c ? num_imag_part(derivative) : num_real_part(derivative);
        numr_t source = num_real_borrow(part);
        numf_t *correction = NULL;
        int captured = numr_capture_dyadic(&source, LOCAL_DERIVATIVE_BITS, &correction);
        if (captured <= 0) { status = captured; break; }
        correction = numf_scaled_take(correction, scale, false);
        numf_t *sum = correction ? numf_binary(centre[c], correction, NUMF_ADD, working) : NULL;
        numf_free(correction);
        status = sum ? numf_round_absolute(sum, total_error + 3, precision, rounded + c) : -1;
        numf_free(sum);
    }
    if (status > 0 && real_result) {
        rounded[1] = numf_small(0, precision);
        if (!rounded[1]) status = -1;
    }
    numf_clear(original, 2 * count); numf_clear(differences, 2 * count); numf_clear(centre, 2);
    if (status > 0) { result[0] = rounded[0]; result[1] = rounded[1]; }
    else numf_clear(rounded, 2);
    if (status >= 0) errno = saved_errno;
    return status;
}
