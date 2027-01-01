/**
 * @file number_zeta_index.c
 * @brief Shared native disk probes and winding-based height ordering of zeta preimages.
 *
 * Euler--Maclaurin uses independently generated Bernoulli coefficients and scaled rising products.
 * Disk arithmetic propagates source and coefficient uncertainty; the periodic-Bernoulli integral
 * bounds the omitted tail. Separate centre uncertainty and derivative-integral Taylor bounds tighten
 * contour disks without discarding cancellation. Conservative native elementary allowances remain experimental and are
 * checked independently before probes are used to accept an index. These probes locate roots and
 * never provide the digits of a public arbitrary-precision result.
 * High zero ordinals use global Riemann--von Mangoldt counts from bounded continuous theta and
 * horizontal argument variation. Nonzero targets retain complete rectangle winding counts.
 */
#include <complex.h>
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>

#define MARS_SHARED_NUMBER_ZETA_INVERSE_INTERNAL_ACCESS
#include "number_zeta_inverse.h"
#define MARS_NUMBER_ZETA_LIMITS_INTERNAL_ACCESS
#include "number_zeta_limits.h"

typedef struct {
    long double complex centre;
    long double radius;
    long double point_radius;
} disk_t;

enum { COEFFICIENTS = 64, PROBE_LOGS = NUMBER_ZETA_ENDPOINT_LIMIT + 1, ZERO_CACHE_SLOTS = 64 };
static long double coefficients[COEFFICIENTS];
static long double integer_logs[PROBE_LOGS];
static unsigned integer_factors[PROBE_LOGS];
static bool coefficients_ready;
static unsigned logs_ready = 1;
static pthread_mutex_t coefficient_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t zero_lock = PTHREAD_MUTEX_INITIALIZER;
static struct {
    unsigned index;
    number_zeta_box_t box;
} zero_cache[ZERO_CACHE_SLOTS];
static const long double allowance = 0x1p-46L;

/* The first sixteen Bernoulli fractions are exact integer data. Higher orders use the
 * absolutely convergent even-zeta formula; summing through eight leaves less than2^-96
 * relatively from order17. Native rounding is covered by the wider coefficient allowance. */
static bool prepare_coefficients(unsigned endpoint)
{
    static const long double numerators[16] = {
        1, -1, 1, -1, 5, -691, 7, -3617, 43867, -174611, 854513, -236364091,
        8553103, -23749461029.0L, 8615841276005.0L, -7709321041217.0L
    };
    static const long double denominators[16] = {
        6, 30, 42, 30, 66, 2730, 6, 510, 798, 330, 138, 2730, 6, 870, 14322, 510
    };
    pthread_mutex_lock(&coefficient_lock);
    for (unsigned k = logs_ready; k <= endpoint; ++k) integer_logs[k] = logl(k);
    if (logs_ready <= endpoint) {
        for (unsigned prime = 2; prime <= endpoint; ++prime) {
            if (!integer_factors[prime]) integer_factors[prime] = prime;
            if (integer_factors[prime] != prime || prime > endpoint / prime) continue;
            unsigned first = prime * prime;
            if (first < logs_ready) first = ((logs_ready + prime - 1) / prime) * prime;
            for (unsigned composite = first; composite <= endpoint; composite += prime)
                if (!integer_factors[composite]) integer_factors[composite] = prime;
        }
        logs_ready = endpoint + 1;
    }
    if (!coefficients_ready) {
        long double factorial = 1, inverse_square = 1 / (4 * acosl(-1.0L) * acosl(-1.0L));
        long double power = inverse_square;
        for (unsigned i = 1; i <= COEFFICIENTS; ++i) {
            factorial *= (2 * (long double)i - 1) * (2 * (long double)i);
            if (i <= 16)
                coefficients[i - 1] = numerators[i - 1] / denominators[i - 1] / factorial;
            else {
                long double zeta = 1;
                for (unsigned k = 2; k <= 8; ++k)
                    zeta += powl(k, -2 * (long double)i);
                coefficients[i - 1] = (i % 2 ? 2 : -2) * zeta * power;
            }
            power *= inverse_square;
        }
        coefficients_ready = true;
    }
    pthread_mutex_unlock(&coefficient_lock);
    return true;
}

static long double inflated(long double value)
{
    return (value + LDBL_MIN) * (1 + allowance);
}

static disk_t add(disk_t a, disk_t b)
{
    long double complex centre = a.centre + b.centre;
    long double rounding = allowance * (cabsl(a.centre) + cabsl(b.centre) + cabsl(centre));
    return (disk_t){centre, inflated(a.radius + b.radius + rounding),
                            inflated(a.point_radius + b.point_radius + rounding)};
}

static disk_t negate(disk_t a)
{
    return (disk_t){-a.centre, a.radius, a.point_radius};
}

static disk_t product(disk_t a, disk_t b)
{
    long double aa = cabsl(a.centre), bb = cabsl(b.centre);
    return (disk_t){a.centre * b.centre, inflated(aa * b.radius + bb * a.radius +
        a.radius * b.radius + 4 * allowance * aa * bb),
        inflated(aa * b.point_radius + bb * a.point_radius +
            a.point_radius * b.point_radius + 4 * allowance * aa * bb)};
}

static disk_t scalar(long double value)
{
    return (disk_t){value, 0, 0};
}

static disk_t scale(disk_t a, long double value)
{
    return product(a, scalar(value));
}

static disk_t exponential(disk_t a)
{
    long double complex centre = cexpl(a.centre);
    long double norm = cabsl(centre);
    return (disk_t){centre, inflated(norm * (expm1l(a.radius) + 8 * allowance)),
                            inflated(norm * (expm1l(a.point_radius) + 8 * allowance))};
}

static long double magnitude(disk_t a)
{
    return inflated(cabsl(a.centre) + a.radius);
}

/* Multiplying the pole term analytically leaves N^(1-s), including at the removable point s=1. */
bool number_zeta_probe(const long double point[2], long double radius, const long double target[2],
                      long double target_radius, long double result[2], long double *error,
                      long double slope[2])
{
    if (!point || !target || !result || !error || radius < 0 || target_radius < 0 ||
        !isfinite(radius) || !isfinite(target_radius) || !isfinite(point[0]) || !isfinite(point[1]) ||
        !isfinite(target[0]) || !isfinite(target[1])) {
        errno = EINVAL;
        return false;
    }
    if (radius > 1 || point[0] < 0 || point[0] > 64 || fabsl(point[1]) > NUMBER_ZETA_HEIGHT_LIMIT) {
        result[0] = result[1] = 0;
        *error = INFINITY;
        return true;
    }
    if (!slope) {
        long double value[2], uncertainty;
        int status = number_zeta_rs_probe(point, radius, value, &uncertainty);
        if (status < 0) return false;
        if (status > 0) {
            disk_t zeta = {CMPLXL(value[0], value[1]), uncertainty, uncertainty};
            disk_t captured = {CMPLXL(target[0], target[1]), target_radius, target_radius};
            disk_t offset = {CMPLXL(point[0] - 1, point[1]), radius, 0};
            disk_t whole = product(offset, add(zeta, negate(captured)));
            result[0] = creall(whole.centre);
            result[1] = cimagl(whole.centre);
            *error = whole.radius;
            return true;
        }
    }
    unsigned divisor = fabsl(point[1]) > NUMBER_ZETA_HIGH_THRESHOLD ? 4 : 2;
    unsigned endpoint = 32 + (unsigned)ceill((fabsl(point[0]) + fabsl(point[1])) / divisor);
    if (!prepare_coefficients(endpoint))
        return false;
    disk_t s = {CMPLXL(point[0], point[1]), radius, 0};
    disk_t target_value = {CMPLXL(target[0], target[1]), target_radius, target_radius};
    bool differentiated = slope || radius > 0;
    disk_t sum = scalar(0), derivative = scalar(0), second_derivative = scalar(0);
    disk_t *powers = malloc(endpoint * sizeof(*powers));
    if (!powers) { errno = ENOMEM; return false; }
    for (unsigned k = 1; k < endpoint; ++k) {
        long double logarithm = integer_logs[k];
        long double log_error = inflated(allowance * fabsl(logarithm));
        disk_t log_value = {logarithm, log_error, log_error};
        unsigned prime = integer_factors[k];
        disk_t term = k == 1 ? scalar(1) : prime != k ? product(powers[prime], powers[k / prime]) :
            exponential(negate(product(s, log_value)));
        powers[k] = term;
        sum = add(sum, term);
        if (differentiated) {
            disk_t first = negate(product(term, log_value));
            derivative = add(derivative, first);
            if (radius > 0) second_derivative = add(second_derivative, negate(product(first, log_value)));
        }
    }
    long double logarithm = integer_logs[endpoint];
    free(powers);
    long double log_error = inflated(allowance * fabsl(logarithm));
    disk_t log_value = {logarithm, log_error, log_error};
    disk_t power = exponential(negate(product(s, log_value)));
    sum = add(sum, scale(power, .5L));
    if (differentiated) derivative = add(derivative, scale(product(power, log_value), -.5L));
    disk_t log_square = radius > 0 ? product(log_value, log_value) : scalar(0);
    if (radius > 0) second_derivative = add(second_derivative, scale(product(power, log_square), .5L));
    disk_t rising = scalar(1), rising_derivative = scalar(0), rising_second = scalar(0), term = scalar(0);
    long double tail = INFINITY;
    unsigned degree = 0;
    for (unsigned order = 1; order <= COEFFICIENTS; ++order) {
        while (degree < 2 * order - 1) {
            disk_t factor = scale(add(s, scalar(degree)), 1.0L / endpoint);
            if (radius > 0)
                rising_second = add(product(rising_second, factor), scale(rising_derivative, 2.0L / endpoint));
            if (differentiated)
                rising_derivative = add(product(rising_derivative, factor), scale(rising, 1.0L / endpoint));
            rising = product(rising, factor);
            ++degree;
        }
        long double coefficient_error = inflated(16 * allowance * fabsl(coefficients[order - 1]));
        disk_t coefficient = {coefficients[order - 1], coefficient_error, coefficient_error};
        disk_t common = product(power, coefficient);
        term = product(common, rising);
        sum = add(sum, term);
        if (differentiated) {
            disk_t term_derivative = product(common, add(rising_derivative, negate(product(rising, log_value))));
            derivative = add(derivative, term_derivative);
            if (radius > 0) {
                disk_t factor = add(add(rising_second, scale(product(rising_derivative, log_value), -2)),
                                    product(rising, log_square));
                second_derivative = add(second_derivative, product(common, factor));
            }
        }
        long double denominator = point[0] - radius + 2 * order - 1;
        long double last_factor = magnitude(add(s, scalar(2 * order - 1)));
        tail = denominator > 0 ? inflated(magnitude(term) * last_factor / denominator) : INFINITY;
        if (order >= 2 && tail < 0x1p-70L)
            break;
    }
    disk_t offset = add(s, scalar(-1)), difference = add(sum, negate(target_value));
    disk_t whole = add(product(offset, difference), scale(power, endpoint));
    long double finite_error = whole.radius;
    if (differentiated) {
        disk_t d = add(add(difference, product(offset, derivative)),
                       negate(scale(product(power, log_value), endpoint)));
        /* The finite Euler--Maclaurin expression is entire after removing the pole.
         * Integrating its derivative along each radial segment bounds its variation.
         * A second-derivative enclosure also bounds the quadratic Taylor remainder.
         * Centre uncertainty and the uniform analytic tail remain separate: the tail
         * is added once below, so no derivative estimate of that tail is required. */
        if (radius > 0) {
            long double integrated = inflated(whole.point_radius + inflated(radius * magnitude(d)));
            if (integrated < finite_error) finite_error = integrated;
            disk_t second = add(add(scale(derivative, 2), product(offset, second_derivative)),
                                scale(product(power, log_square), endpoint));
            long double linear = inflated(radius * inflated(cabsl(d.centre) + d.point_radius));
            long double quadratic = inflated(inflated(radius * radius / 2) * magnitude(second));
            long double taylor = inflated(whole.point_radius + inflated(linear + quadratic));
            if (taylor < finite_error) finite_error = taylor;
        }
        if (slope) {
            slope[0] = creall(d.centre);
            slope[1] = cimagl(d.centre);
        }
    }
    whole.radius = inflated(finite_error + magnitude(offset) * tail);
    result[0] = creall(whole.centre);
    result[1] = cimagl(whole.centre);
    *error = whole.radius;
    return true;
}

typedef struct {
    long double point[2];
    long double value[2];
    long double error;
} observation_t;

typedef struct {
    long double target[2];
    long double target_error;
    size_t evaluations;
    bool fatal;
    bool real_target;
    number_zeta_checkpoint_t checkpoint;
    void *checkpoint_context;
    number_zeta_box_t roots[512];
    size_t count;
} search_t;

static bool observe(search_t *search, const long double point[2], long double radius,
                     observation_t *result)
{
    if (search->checkpoint && !search->checkpoint(search->checkpoint_context)) {
        search->fatal = true;
        if (!errno) errno = ECANCELED;
        return false;
    }
    if (++search->evaluations > 2000000) {
        errno = ERANGE;
        return false;
    }
    result->point[0] = point[0];
    result->point[1] = point[1];
    if (!number_zeta_probe(point, radius, search->target, search->target_error,
                          result->value, &result->error, NULL)) {
        search->fatal = true;
        return false;
    }
    return true;
}

/* The actual image and endpoint uncertainty remain in one convex disk avoiding zero, so their
 * endpoint chord has the same local winding. Native angle error is checked against an integer below. */
static bool edge(search_t *search, const observation_t *left, const observation_t *right,
                  unsigned depth, long double *angle)
{
    if (depth > 48 || hypotl(left->value[0], left->value[1]) <= left->error ||
        hypotl(right->value[0], right->value[1]) <= right->error) {
        errno = ERANGE;
        return false;
    }
    long double point[2] = {(left->point[0] + right->point[0]) / 2,
                            (left->point[1] + right->point[1]) / 2};
    long double radius = hypotl(left->point[0] - right->point[0], left->point[1] - right->point[1]) / 2;
    observation_t disk;
    if (!observe(search, point, radius, &disk))
        return false;
    long double enclosure = disk.error;
    enclosure = fmaxl(enclosure, hypotl(left->value[0] - disk.value[0],
                                        left->value[1] - disk.value[1]) + left->error);
    enclosure = fmaxl(enclosure, hypotl(right->value[0] - disk.value[0],
                                        right->value[1] - disk.value[1]) + right->error);
    if (isfinite(enclosure) && enclosure * (1 + 0x1p-40L) < hypotl(disk.value[0], disk.value[1])) {
        long double cross = left->value[0] * right->value[1] - left->value[1] * right->value[0];
        long double dot = left->value[0] * right->value[0] + left->value[1] * right->value[1];
        *angle += atan2l(cross, dot);
        return true;
    }
    observation_t middle;
    if (!observe(search, point, 0, &middle))
        return false;
    return edge(search, left, &middle, depth + 1, angle) &&
           edge(search, &middle, right, depth + 1, angle);
}

static int count(search_t *search, const number_zeta_box_t *box)
{
    const long double corners[4][2] = {{box->left, box->bottom}, {box->right, box->bottom},
                                      {box->right, box->top}, {box->left, box->top}};
    observation_t values[4];
    for (unsigned i = 0; i < 4; ++i)
        if (!observe(search, corners[i], 0, values + i))
            return -1;
    long double angle = 0;
    for (unsigned i = 0; i < 4; ++i)
        if (!edge(search, values + i, values + (i + 1) % 4, 0, &angle))
            return -1;
    long double winding = angle / (2 * acosl(-1.0L));
    long double nearest = roundl(winding);
    if (!isfinite(nearest) || nearest < 0 || nearest > INT_MAX || fabsl(winding - nearest) > 0x1p-16L) {
        errno = ERANGE;
        return -1;
    }
    return (int)nearest;
}

static bool isolate(search_t *search, const number_zeta_box_t *box, int roots, unsigned depth,
                      long double height_tolerance)
{
    if (!roots || box->top <= 0)
        return true;
    if (depth > 96 || search->count == sizeof(search->roots) / sizeof(*search->roots)) {
        errno = ERANGE;
        return false;
    }
    if (roots == 1 && search->real_target && box->bottom < 0 && box->top > 0) {
        long double half = fminl(-box->bottom, box->top) / 2;
        number_zeta_box_t symmetric = {box->left, box->right, -half, half};
        int real = count(search, &symmetric);
        if (real == 1)
            return true;
        if (search->fatal)
            return false;
    }
    long double width = box->right - box->left, height = box->top - box->bottom;
    /* This rectangle establishes order, not result digits. Precision-aware refinement follows
     * separately, so avoid repeatedly counting contours after disjoint heights are already available. */
    if (roots == 1 && box->bottom > 0 && width < .25L && height < height_tolerance) {
        search->roots[search->count++] = *box;
        return true;
    }
    bool horizontal = height > width || (roots == 1 && width < .25L);
    const long double fractions[] = {.5L, .375L, .625L, .25L, .75L};
    for (unsigned trial = 0; trial < sizeof(fractions) / sizeof(*fractions); ++trial) {
        number_zeta_box_t a = *box, b = *box;
        if (horizontal)
            a.top = b.bottom = box->bottom + fractions[trial] * height;
        else
            a.right = b.left = box->left + fractions[trial] * width;
        int left = count(search, &a);
        if (search->fatal)
            return false;
        if (left < 0 || left > roots)
            continue;
        int right = count(search, &b);
        if (search->fatal)
            return false;
        if (right < 0 || left + right != roots)
            continue;
        return isolate(search, &a, left, depth + 1, height_tolerance) &&
               isolate(search, &b, right, depth + 1, height_tolerance);
    }
    errno = ERANGE;
    return false;
}

static int compare_height(const void *left, const void *right)
{
    const number_zeta_box_t *a = left, *b = right;
    long double aa = a->bottom + a->top, bb = b->bottom + b->top;
    return aa < bb ? -1 : aa > bb;
}

/* The analytic log-gamma branch in Re(z)>0 supplies the continuous theta phase.
 * The first omitted Stirling term times sec(arg(z)/2)^32 bounds the remainder;
 * sec(arg(z)/2)^32<=2^16 here. Native elementary allowances remain explicit. */
bool number_zeta_theta_probe(long double height, long double *value, long double *error)
{
    if (!value || !error) { errno = EINVAL; return false; }
    if (!isfinite(height) || height < 16 || height > NUMBER_ZETA_HEIGHT_LIMIT) {
        errno = ERANGE;
        return false;
    }
    if (!prepare_coefficients(1)) return false;
    long double complex z = CMPLXL(.25L, height / 2), inverse = 1 / z;
    long double complex square = inverse * inverse, power = inverse;
    long double complex logarithm = (z - .5L) * clogl(z) - z;
    long double factorial = 1, remainder = 0;
    for (unsigned order = 1; order <= 16; ++order) {
        long double coefficient = coefficients[order - 1] * factorial;
        if (order == 16) remainder = ldexpl(fabsl(coefficient) * cabsl(power), 16);
        else logarithm += coefficient * power;
        factorial *= (2 * (long double)order - 1) * (2 * (long double)order);
        power *= square;
    }
    long double pi = acosl(-1.0L);
    *value = cimagl(logarithm) - height * logl(pi) / 2;
    *error = inflated(2 * remainder + 128 * allowance *
        (1 + cabsl(logarithm) + height * fabsl(logl(pi))));
    return isfinite(*value) && isfinite(*error);
}

/* N(T)=1+(theta(T)+arg(zeta(1/2+iT)))/pi counts every non-trivial zero.
 * At Re(s)=2, |zeta(s)-1|<1 fixes the initial argument. Only the horizontal
 * continuation needs contour subdivision; no hypothesis about zero locations is used. */
static bool zero_count(search_t *search, long double height, unsigned *result)
{
    long double theta, uncertainty;
    if (!number_zeta_theta_probe(height, &theta, &uncertainty)) return false;
    const long double right_point[2] = {2, height}, left_point[2] = {.5L, height};
    observation_t right, left;
    if (!observe(search, right_point, 0, &right) || !observe(search, left_point, 0, &left)) return false;
    long double right_norm = hypotl(right.value[0], right.value[1]);
    long double left_norm = hypotl(left.value[0], left.value[1]);
    if (!(right.error < right_norm / 4 && left.error < left_norm / 4)) { errno = ERANGE; return false; }
    long double angle = 0;
    if (!edge(search, &right, &left, 0, &angle)) return false;
    long double phase = atan2l(right.value[1], right.value[0]) + angle - atan2l(height, -.5L);
    long double pi = acosl(-1.0L), raw = 1 + (theta + phase) / pi, nearest = roundl(raw);
    long double angular_error = 2 * right.error / right_norm + 2 * left.error / left_norm +
        128 * allowance * (1 + fabsl(angle) + search->evaluations);
    long double radius = inflated((uncertainty + angular_error) / pi + 64 * allowance * (1 + fabsl(raw)));
    if (!isfinite(nearest) || nearest < 0 || nearest > INT_MAX || radius >= .25L ||
        fabsl(raw - nearest) > radius) { errno = ERANGE; return false; }
    *result = (unsigned)nearest;
    return true;
}

/* Expose only the copied integer count, not the contour controller's representation. */
bool number_zeta_zero_count(long double height, number_zeta_checkpoint_t checkpoint,
                             void *checkpoint_context, unsigned *result)
{
    if (!result) { errno = EINVAL; return false; }
    search_t search = {.real_target = true, .checkpoint = checkpoint, .checkpoint_context = checkpoint_context};
    return zero_count(&search, height, result);
}

/* A unique global zero is simple and lies on the critical line by reflection symmetry.
 * The continuous theta rotation makes zeta real there, so enclosed signs refine that
 * already established ordinal without repeating a horizontal argument count. */
static int critical_sign(search_t *search, long double height)
{
    long double theta, theta_error;
    if (!number_zeta_theta_probe(height, &theta, &theta_error)) return 0;
    const long double point[2] = {.5L, height};
    observation_t value;
    if (!observe(search, point, 0, &value)) return 0;
    long double denominator = hypotl(.5L, height);
    long double norm = inflated(hypotl(value.value[0], value.value[1]) / denominator);
    long double complex zeta = CMPLXL(value.value[0], value.value[1]) / CMPLXL(-.5L, height);
    long double complex hardy = zeta * cexpl(CMPLXL(0, theta));
    long double error = inflated(value.error / denominator + 2 * theta_error * norm +
                                  128 * allowance * (1 + norm));
    if (!isfinite(error) || fabsl(cimagl(hardy)) > error || fabsl(creall(hardy)) <= error) {
        errno = ERANGE;
        return 0;
    }
    return creall(hardy) < 0 ? -1 : 1;
}

static bool narrow_zero(search_t *search, long double lower, long double upper, number_zeta_box_t *result)
{
    int left = critical_sign(search, lower), right = critical_sign(search, upper);
    if (!left || !right || left == right) { if (!search->fatal) errno = ERANGE; return false; }
    static const long double fractions[] = {.5L, .375L, .625L, .25L, .75L};
    for (unsigned depth = 0; depth < 96; ++depth) {
        if (upper - lower < .125L) {
            *result = (number_zeta_box_t){.375L, .625L, lower, upper};
            return true;
        }
        bool moved = false;
        for (size_t trial = 0; trial < sizeof fractions / sizeof *fractions; ++trial) {
            long double middle = lower + fractions[trial] * (upper - lower);
            int sign = critical_sign(search, middle);
            if (search->fatal) return false;
            if (!sign) continue;
            if (sign == left) lower = middle;
            else upper = middle;
            moved = true;
            break;
        }
        if (!moved) { errno = ERANGE; return false; }
    }
    errno = ERANGE;
    return false;
}

/* An asymptotic height is only a proposal: both global endpoint counts establish
 * the ordinal. A count jump of one also excludes a reflected off-line pair. */
static bool zero_box(search_t *search, unsigned index, number_zeta_box_t *result)
{
    long double pi = acosl(-1.0L), x = fmaxl(3, index / logl(index + 3.0L));
    for (unsigned iteration = 0; iteration < 12; ++iteration) {
        long double step = (x * (logl(x) - 1) + .875L - (index - .5L)) / logl(x);
        x = fmaxl(3, x - step);
    }
    long double centre = 2 * pi * x;
    if (centre > NUMBER_ZETA_HEIGHT_LIMIT - 2) { errno = ERANGE; return false; }
    long double lower = 0, upper = 0;
    unsigned below = 0, above = 0;
    bool bracketed = false;
    for (long double span = 2; span <= NUMBER_ZETA_HEIGHT_LIMIT; span *= 2) {
        lower = fmaxl(16, centre - span);
        upper = fminl(NUMBER_ZETA_HEIGHT_LIMIT, centre + span);
        if (zero_count(search, lower, &below) && zero_count(search, upper, &above) &&
            below < index && above >= index) { bracketed = true; break; }
        if (search->fatal) return false;
        if (lower == 16 && upper == NUMBER_ZETA_HEIGHT_LIMIT) break;
    }
    if (!bracketed) { errno = ERANGE; return false; }
    static const long double fractions[] = {.5L, .375L, .625L, .25L, .75L};
    for (unsigned depth = 0; depth < 96; ++depth) {
        if (below + 1 == index && above == index) return narrow_zero(search, lower, upper, result);
        bool moved = false;
        for (size_t trial = 0; trial < sizeof fractions / sizeof *fractions; ++trial) {
            long double height = lower + fractions[trial] * (upper - lower);
            unsigned middle;
            if (!zero_count(search, height, &middle)) {
                if (search->fatal) return false;
                continue;
            }
            if (middle < below || middle > above) continue;
            if (middle < index) { lower = height; below = middle; }
            else { upper = height; above = middle; }
            moved = true;
            break;
        }
        if (!moved) { errno = ERANGE; return false; }
    }
    errno = ERANGE;
    return false;
}

/* All roots in an upper-only rectangle count towards its height order. Refine just the selected
 * horizontal rank; earlier and later roots need no individual rectangles or numerical digits. */
static bool select_upper(search_t *search, const number_zeta_box_t *box, int roots,
                          unsigned index, unsigned depth)
{
    if (!index || index > (unsigned)roots || depth > 96) { errno = ERANGE; return false; }
    if (roots == 1)
        return isolate(search, box, roots, depth, .25L);
    const long double fractions[] = {.5L, .375L, .625L, .25L, .75L};
    for (unsigned trial = 0; trial < sizeof(fractions) / sizeof(*fractions); ++trial) {
        number_zeta_box_t lower = *box, upper = *box;
        lower.top = upper.bottom = box->bottom + fractions[trial] * (box->top - box->bottom);
        if (lower.top == box->bottom || lower.top == box->top) continue;
        int below = count(search, &lower);
        if (search->fatal) return false;
        if (below < 0 || below > roots) continue;
        /* Parent and lower contours cover every outer and shared boundary segment. Additivity
         * therefore supplies the upper count without re-evaluating an already certified contour. */
        int above = roots - below;
        return index <= (unsigned)below ? select_upper(search, &lower, below, index, depth + 1) :
            select_upper(search, &upper, above, index - (unsigned)below, depth + 1);
    }
    errno = ERANGE;
    return false;
}

/* A failed count is never replaced by a guessed Newton ordinal. */
bool number_zeta_indexed_box(const long double target[2], long double target_radius, long double right,
                            bool real_target, unsigned index, number_zeta_checkpoint_t checkpoint,
                            void *checkpoint_context, number_zeta_box_t *result)
{
    if (!target || !result || !index || right <= 1 || !isfinite(right) || target_radius < 0) {
        errno = EINVAL;
        return false;
    }
    if (right > 64 || index > INT_MAX) {
        errno = ERANGE;
        return false;
    }
    bool unit = target[0] == 1 && target[1] == 0 && target_radius == 0;
    long double gap = (hypotl(target[0] - 1, target[1]) - target_radius) * (1 - 0x1p-40L);
    if (!unit && !(gap > 0)) { errno = ERANGE; return false; }
    if (unit && right < 4) right = 4;
    while (!unit && 3 * exp2l(-right) >= gap && right <= 64) right += 1;
    if (right > 64) { errno = ERANGE; return false; }
    bool zeros = target_radius == 0 && target[0] == 0 && target[1] == 0;
    if (checkpoint && !checkpoint(checkpoint_context)) return false;
    if (zeros) {
        pthread_mutex_lock(&zero_lock);
        bool cached = zero_cache[index % ZERO_CACHE_SLOTS].index == index;
        if (cached) *result = zero_cache[index % ZERO_CACHE_SLOTS].box;
        pthread_mutex_unlock(&zero_lock);
        if (cached) return true;
    }
    search_t search = {.target = {target[0], target[1]}, .target_error = target_radius,
                       .real_target = real_target, .checkpoint = checkpoint, .checkpoint_context = checkpoint_context};
    if (zeros && index >= 64) {
        if (!zero_box(&search, index, result)) return false;
        pthread_mutex_lock(&zero_lock);
        zero_cache[index % ZERO_CACHE_SLOTS].box = *result;
        zero_cache[index % ZERO_CACHE_SLOTS].index = index;
        pthread_mutex_unlock(&zero_lock);
        return true;
    }
    /* On the positive real axis zeta is negative below its pole and greater than one above it.
     * Targets in [0,1] therefore admit a contour on the real axis without a boundary root. */
    bool upper_only = fabsl(target[1]) > target_radius ||
        (real_target && target[1] == 0 && target[0] - target_radius >= 0 && target[0] + target_radius <= 1);
    /* This only chooses the first outer rectangle. Its winding count still covers
     * the entire interval from the real axis, including every preceding root.
     * A failed speculative contour falls back to the original height sequence. */
    unsigned initial_height = 16;
    while (initial_height < NUMBER_ZETA_HEIGHT_LIMIT && initial_height / 2 < index) initial_height *= 2;
    for (unsigned height = initial_height; height <= NUMBER_ZETA_HEIGHT_LIMIT; height *= 2) {
        number_zeta_box_t box = {0, right, upper_only ? 0 : -(long double)height, height};
        int roots = count(&search, &box);
        if (roots < 0) {
            if (!search.fatal && height == initial_height && initial_height > 16) {
                initial_height = 16;
                height = 8;
                continue;
            }
            return false;
        }
        if ((unsigned)roots < index)
            continue;
        search.count = 0;
        if (upper_only) {
            if (!select_upper(&search, &box, roots, index, 0) || search.count != 1)
                return false;
            *result = search.roots[0];
        } else {
            if (!isolate(&search, &box, roots, 0, 0x1p-10L))
                return false;
            if (search.count < index)
                continue;
            qsort(search.roots, search.count, sizeof(*search.roots), compare_height);
            for (size_t i = 1; i < search.count; ++i)
                if (search.roots[i - 1].top >= search.roots[i].bottom) {
                    errno = ERANGE;
                    return false;
                }
            *result = search.roots[index - 1];
        }
        if (zeros) {
            pthread_mutex_lock(&zero_lock);
            zero_cache[index % ZERO_CACHE_SLOTS].box = *result;
            zero_cache[index % ZERO_CACHE_SLOTS].index = index;
            pthread_mutex_unlock(&zero_lock);
        }
        return true;
    }
    errno = ERANGE;
    return false;
}
