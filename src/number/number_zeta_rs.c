/**
 * @file number_zeta_rs.c
 * @brief Bounded low-precision Riemann--Siegel disks for high zeta contours.
 *
 * Four correction orders and Arias de Reyna's Theorem 4.2 bound the auxiliary Riemann--Siegel
 * functions. Cauchy sampling computes derivatives of the entire correction function without
 * dividing Taylor series at its removable half-integer points. Disk arithmetic covers changes
 * in the real coordinate, height, functional-equation factor and correction coefficients.
 * These portable probes establish coarse contour geometry; public result digits still come from
 * native multiprecision work. Elementary-function allowances remain experimental and are checked
 * against independent reference values in every host rounding mode.
 */
#include <complex.h>
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdbool.h>

#define MARS_SHARED_NUMBER_ZETA_INVERSE_INTERNAL_ACCESS
#include "number_zeta_inverse.h"
#define MARS_NUMBER_ZETA_LIMITS_INTERNAL_ACCESS
#include "number_zeta_limits.h"

typedef struct {
    long double complex centre;
    long double radius;
} rs_disk_t;

enum { RS_ORDER = 4, RS_DERIVATIVES = 16, RS_SAMPLES = 128 };
static const long double rs_rounding = 0x1p-46L;

static long double rs_inflate(long double value)
{
    return (value + LDBL_MIN) * (1 + 64 * rs_rounding);
}

static rs_disk_t rs_scalar(long double value)
{
    return (rs_disk_t){value, rs_inflate(rs_rounding * fabsl(value))};
}

static rs_disk_t rs_add(rs_disk_t a, rs_disk_t b)
{
    long double complex centre = a.centre + b.centre;
    return (rs_disk_t){centre, rs_inflate(a.radius + b.radius +
        8 * rs_rounding * (cabsl(a.centre) + cabsl(b.centre) + cabsl(centre)))};
}

static rs_disk_t rs_multiply(rs_disk_t a, rs_disk_t b)
{
    long double aa = cabsl(a.centre), bb = cabsl(b.centre);
    return (rs_disk_t){a.centre * b.centre, rs_inflate(aa * b.radius + bb * a.radius +
        a.radius * b.radius + 16 * rs_rounding * aa * bb)};
}

static rs_disk_t rs_scale(rs_disk_t value, long double factor)
{
    return rs_multiply(value, rs_scalar(factor));
}

static rs_disk_t rs_exponential(rs_disk_t value)
{
    long double complex centre = cexpl(value.centre);
    long double norm = cabsl(centre);
    return (rs_disk_t){centre, rs_inflate(norm * (expm1l(value.radius) +
        16 * rs_rounding * (1 + cabsl(value.centre))))};
}

/* On |z|<=2 the entire quotient F(z) is bounded by 4096. Away from its removable
 * half-integers this follows directly from |2cos(pi*z)|; near them, integrate
 * the numerator derivative from the common zero and use |sin(pi*w)|>=2|w|.
 * A radius-one Cauchy circle therefore bounds both sampling aliases and shifts. */
static bool rs_derivatives(long double p, long double displacement, rs_disk_t values[RS_DERIVATIVES + 1])
{
    const long double pi = acosl(-1.0L), root_two = sqrtl(2.0L);
    long double complex sums[RS_DERIVATIVES + 1] = {0};
    long double sample_error = 0, sample_norm = 0, factorials[21] = {1};
    for (unsigned k = 1; k < 21; ++k) factorials[k] = factorials[k - 1] * k;
    for (unsigned sample = 0; sample < RS_SAMPLES; ++sample) {
        long double angle = 2 * pi * (sample + .5L) / RS_SAMPLES;
        long double complex rotation = cexpl(CMPLXL(0, angle)), z = p + rotation / 2;
        long double complex first = cexpl(CMPLXL(0, pi) * (z * z / 2 + .375L));
        long double complex second = CMPLXL(0, root_two) * ccosl(pi * z / 2);
        long double complex denominator = 2 * ccosl(pi * z), value = (first - second) / denominator;
        long double norm = cabsl(value), divisor = cabsl(denominator);
        if (!(divisor > .001L) || !isfinite(norm)) return false;
        sample_error += 512 * rs_rounding *
            (1 + cabsl(first) + cabsl(second) + norm * (1 + divisor)) / divisor;
        sample_norm += norm;
        long double complex power = 1;
        for (unsigned k = 0; k <= RS_DERIVATIVES; ++k) {
            sums[k] += value * power;
            power *= conjl(rotation);
        }
    }
    long double rounding = rs_inflate((sample_error + 128 * RS_SAMPLES * rs_rounding * sample_norm) / RS_SAMPLES);
    long double alias = rs_inflate(4096 * 0x1p-128L / (1 - 0x1p-128L));
    rs_disk_t derivatives[RS_DERIVATIVES + 1];
    for (unsigned k = 0; k <= RS_DERIVATIVES; ++k) {
        long double factor = ldexpl(factorials[k], k);
        derivatives[k] = (rs_disk_t){sums[k] * factor / RS_SAMPLES,
                                     rs_inflate(factor * rounding + factorials[k] * alias)};
    }
    if (!(displacement < .01L)) return false;
    for (unsigned k = 0; k <= 3 * RS_ORDER; ++k) {
        long double variation = 0, power = displacement;
        for (unsigned j = 1; j <= 4; ++j) {
            variation += (cabsl(derivatives[k + j].centre) + derivatives[k + j].radius) * power / factorials[j];
            power *= displacement;
        }
        variation += 4096 * factorials[k + 5] * power / (120 * (1 - 3 * displacement));
        values[k] = derivatives[k];
        values[k].radius = rs_inflate(values[k].radius + variation);
    }
    return true;
}

/* Triangular deformation coefficients, calculated from their mathematical recurrence.
 * Each row reads an immutable preceding row; the even-order constant uses (2m)!/m!. */
static rs_disk_t rs_auxiliary(long double sigma, long double height, long double radius,
                              long double a, unsigned terms, const rs_disk_t derivatives[RS_DERIVATIVES + 1])
{
    const long double pi = acosl(-1.0L), logarithm = logl(a);
    long double log_radius = rs_inflate(radius / (2 * (height - radius)) + 64 * rs_rounding * (1 + logarithm));
    rs_disk_t real = {sigma, radius}, x = rs_add(rs_scalar(1), rs_scale(real, -2));
    rs_disk_t coefficients[RS_ORDER + 1][8] = {{{0}}};
    coefficients[0][0] = rs_scalar(1);
    for (unsigned order = 1; order <= RS_ORDER; ++order) {
        unsigned last = 3 * order / 2;
        for (unsigned j = 0; j <= last; ++j) {
            unsigned degree = 3 * order - 2 * j;
            if (!degree) continue;
            rs_disk_t value = rs_scale(coefficients[order - 1][j], 1.0L / (4 * degree));
            if (j) value = rs_add(value, rs_scale(rs_multiply(x, coefficients[order - 1][j - 1]),
                                                 1.0L / (2 * degree)));
            if (j > 1) value = rs_add(value, rs_scale(coefficients[order - 1][j - 2], -(long double)(degree + 1)));
            coefficients[order][j] = value;
        }
        if (!(order % 2)) {
            long double factor = 1;
            for (unsigned m = 1; m <= last; ++m) {
                factor *= 2 * (2 * m - 1);
                coefficients[order][last] = rs_add(coefficients[order][last],
                    rs_scale(coefficients[order][last - m], m % 2 ? factor : -factor));
            }
        }
    }
    long double reciprocal = 1 / (pi * pi * a);
    rs_disk_t step = {reciprocal, rs_inflate(reciprocal * (expm1l(log_radius) + 64 * rs_rounding))};
    rs_disk_t correction = {0}, power = rs_scalar(1);
    for (unsigned order = 0; order <= RS_ORDER; ++order) {
        rs_disk_t row = {0}, imaginary_power = rs_scalar(1);
        for (unsigned j = 0; j <= 3 * order / 2; ++j) {
            rs_disk_t term = rs_multiply(coefficients[order][j], derivatives[3 * order - 2 * j]);
            row = rs_add(row, rs_multiply(term, imaginary_power));
            imaginary_power = rs_multiply(imaginary_power, (rs_disk_t){CMPLXL(0, -pi / 2), 8 * rs_rounding});
        }
        correction = rs_add(correction, rs_multiply(row, power));
        power = rs_multiply(power, step);
    }
    /* sigma lies in [-2,3], so c1<=4, Gamma(5/2)<2 and sigma+K-2>=0
     * whenever sigma is negative. This is Theorem 4.2 with K=4, uniformly on the disk. */
    long double minimum_a = sqrtl((height - radius) / (2 * pi));
    correction.radius = rs_inflate(correction.radius + 8 * powl(1.1L / minimum_a, 5));
    long double phase = -height * (logarithm - .5L) + pi / 8;
    rs_disk_t phase_value = {CMPLXL(0, phase), rs_inflate(radius * logl(a + 1) +
                                                       128 * rs_rounding * (1 + fabsl(phase) + height))};
    rs_disk_t amplitude = rs_exponential(rs_scale(rs_multiply(real, (rs_disk_t){logarithm, log_radius}), -1));
    correction = rs_multiply(correction, rs_multiply(amplitude, rs_exponential(phase_value)));
    if (!(terms % 2)) correction = rs_scale(correction, -1);
    rs_disk_t source = {CMPLXL(sigma, height), radius}, sum = rs_scalar(0);
    for (unsigned n = 1; n <= terms; ++n) {
        long double value = logl(n);
        rs_disk_t logarithm_value = {value, rs_inflate(rs_rounding * (1 + value))};
        sum = rs_add(sum, rs_exponential(rs_scale(rs_multiply(source, logarithm_value), -1)));
    }
    return rs_add(sum, correction);
}

/* Stirling work for the functional-equation factor, with its large real cancellations
 * removed analytically. Four terms and a sector bound cover the omitted log-gamma tail. */
static rs_disk_t rs_chi(long double sigma, long double height, long double radius)
{
    const long double pi = acosl(-1.0L), logarithm = logl(hypotl(1 - sigma, height));
    long double angle = atanl((1 - sigma) / height), base = logl(2 * pi);
    long double complex inverse = 1 / CMPLXL(1 - sigma, -height), square = inverse * inverse;
    long double complex correction = inverse * (1.0L / 12 + square *
        (-1.0L / 360 + square * (1.0L / 1260 - square / 1680)));
    long double real = (.5L - sigma) * (logarithm - base) + height * angle - (1 - sigma) + creall(correction);
    long double imaginary = height * (1 + base - logarithm) + (.5L - sigma) * angle + pi / 4 + cimagl(correction);
    long double point_error = 128 * rs_rounding * (1 + height + fabsl(imaginary)) + 128 * powl(height, -9);
    long double variation = radius * (logl(height + radius + 16) + 8);
    return rs_exponential((rs_disk_t){CMPLXL(real, imaginary), rs_inflate(point_error + variation)});
}

/* Only supported finite disks publish a result; all other valid requests retain the EM fallback. */
int number_zeta_rs_probe(const long double point[2], long double radius, long double value[2], long double *error)
{
    if (!point || !value || !error || !isfinite(radius) || radius < 0 ||
        !isfinite(point[0]) || !isfinite(point[1])) { errno = EINVAL; return -1; }
    long double sigma = point[0], height = point[1];
    if (radius > 1 || sigma - radius < 0 || sigma + radius > 3 ||
        height - radius <= NUMBER_ZETA_HIGH_THRESHOLD || height > NUMBER_ZETA_HEIGHT_LIMIT) return 0;
    const long double pi = acosl(-1.0L);
    long double a = sqrtl(height / (2 * pi)), minimum_a = sqrtl((height - radius) / (2 * pi));
    unsigned terms = (unsigned)floorl(a);
    long double uncertainty = rs_inflate(radius / (4 * pi * minimum_a) + 64 * rs_rounding * (1 + a));
    if (a - terms <= uncertainty || terms + 1 - a <= uncertainty) return 0;
    rs_disk_t derivatives[RS_DERIVATIVES + 1];
    if (!rs_derivatives(1 + 2 * (terms - a), 2 * uncertainty, derivatives)) return 0;
    rs_disk_t first = rs_auxiliary(sigma, height, radius, a, terms, derivatives);
    rs_disk_t second = sigma == .5L ? first : rs_auxiliary(1 - sigma, height, radius, a, terms, derivatives);
    second.centre = conjl(second.centre);
    rs_disk_t result = rs_add(first, rs_multiply(rs_chi(sigma, height, radius), second));
    if (!isfinite(result.radius) || !isfinite(creall(result.centre)) || !isfinite(cimagl(result.centre))) return 0;
    value[0] = creall(result.centre);
    value[1] = cimagl(result.centre);
    *error = result.radius;
    return 1;
}
