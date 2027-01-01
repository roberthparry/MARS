/**
 * @file numc_hurwitz.c
 * @brief Principal complex-shift Hurwitz sums and their analytic exponent derivatives.
 *
 * Native Cartesian power and logarithm kernels supply finite terms. A coupled Euler--Maclaurin
 * recurrence supplies the fallback tail; cached exponent polynomials share shortened Cartesian Horner work.
 * Moving the endpoint into a narrow right-hand sector permits an
 * explicit angular remainder majorant; independent wider agreement belongs to Number's coordinator.
 * No reference arithmetic or public intermediate numerical owners participate in this work.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>

#define MARS_NUMBER_CONTROL_INTERNAL_ACCESS
#include "number_control.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric.h"
#define MARS_NUMBER_ZETA_INTERNAL_ACCESS
#include "number_zeta.h"
#define MARS_NUMC_ZETA_INTERNAL_ACCESS
#include "numc_zeta.h"
#define MARS_NUMC_DIRICHLET_INTERNAL_ACCESS
#include "numc_dirichlet.h"

static bool replace_pair(numc_zeta_pair_t *value, numc_zeta_pair_t next)
{
    if (!next.part[0]) { numc_zeta_pair_clear(&next); return false; }
    numc_zeta_pair_clear(value);
    *value = next;
    return true;
}

static numc_zeta_pair_t logarithm(const numc_zeta_pair_t *value, size_t working, bool lower_bank)
{
    numc_zeta_pair_t result = {0};
    if (!value->part[1] && numf_sign(value->part[0]) > 0)
        result.part[0] = numf_eval_work(NUMF_LOG, value->part[0], working);
    else {
        numf_t *zero = value->part[1] ? NULL : numf_scaled_take(numf_small(0, working), 0, lower_bank);
        if (value->part[1] || zero)
            numc_elementary_work_parts(value->part[0], value->part[1] ? value->part[1] : zero,
                                        NUMF_LOG, working, result.part, result.part + 1);
        numf_free(zero);
    }
    return result;
}

/* Each finite Cartesian norm is strictly below 2^result; the sentinel denotes exact zero. */
static __int128 magnitude(const numc_zeta_pair_t *value)
{
    __int128 a = numf_top(value->part[0]), b = value->part[1] ? numf_top(value->part[1]) : INT64_MIN;
    __int128 top = a > b ? a : b;
    return top == INT64_MIN ? INT64_MIN : top + 1;
}

static __int128 product_bound(__int128 a, __int128 b)
{
    return a == INT64_MIN || b == INT64_MIN ? INT64_MIN : a + b;
}

static __int128 sum_bound(__int128 a, __int128 b)
{
    if (a == INT64_MIN) return b;
    if (b == INT64_MIN) return a;
    return (a > b ? a : b) + 1;
}

/* With w=x+iy, x>=1 and |y|/x<=1/16, the periodic-Bernoulli remainder is bounded by
 * |C_m| |s+2m-1|/(sigma+2m-1) times
 * (|w|/x)^(sigma+2m-1) exp(2|Im(s)| |arg(w)|).
 * log2(|w|/x)<=1/256 and 2|arg(w)|/ln(2)<=1/4. Four extra bits cover trial
 * endpoint bounds. Differentiation also bounds the logarithm in the remainder integral;
 * the recurrence retains C'_m, avoiding division by possibly vanishing Pochhammer factors. */
static bool tail_bounded(const numc_zeta_pair_t *term, const numc_zeta_pair_t *slope,
                           const numc_zeta_pair_t *last, double real, double imaginary,
                           const numc_zeta_pair_t *endpoint_log, unsigned order, size_t working)
{
    long denominator = (long)floor(real) + (long)(2 * order) - 2;
    if (denominator <= 0) return false;
    unsigned divisor = (unsigned)(sizeof(unsigned long) * CHAR_BIT - 1 - __builtin_clzl((unsigned long)denominator));
    __int128 angular = (__int128)ceil(fmax(0, real + 2 * order) / 256 + fabs(imaginary) / 4) + 4;
    __int128 remainder = product_bound(magnitude(term), magnitude(last));
    if (remainder != INT64_MIN) remainder += angular - divisor;
    if (remainder >= 16 - (__int128)working) return false;
    if (!slope) return true;
    __int128 differentiated = sum_bound(product_bound(magnitude(slope), magnitude(last)), magnitude(term));
    if (differentiated != INT64_MIN) differentiated += angular - divisor;
    __int128 log_bound = magnitude(endpoint_log);
    if (log_bound < 2) log_bound = 2;
    __int128 complete = sum_bound(differentiated, product_bound(remainder, log_bound + 2));
    return complete < 16 - (__int128)working;
}

/* Form one quadratic step directly; short differentiated tails avoid difference-state setup. */
static bool tail_factor(const numc_zeta_pair_t *first, const numc_zeta_pair_t *inverse_square,
                          size_t working, numc_zeta_pair_t *factor, numc_zeta_pair_t *slope)
{
    numc_zeta_pair_t next = numc_zeta_pair_shift(first, 1, working);
    bool ok = next.part[0] && replace_pair(factor, numc_zeta_pair_product(first, &next, working)) &&
              replace_pair(factor, numc_zeta_pair_product(factor, inverse_square, working));
    if (ok && slope)
        ok = replace_pair(slope, numc_zeta_pair_binary(first, &next, NUMF_ADD, working)) &&
             replace_pair(slope, numc_zeta_pair_product(slope, inverse_square, working));
    numc_zeta_pair_clear(&next);
    return ok;
}

static bool finite_sum(const numc_zeta_pair_t *source, const numc_zeta_pair_t *shift,
                         unsigned count, size_t working, bool lower_bank,
                         numc_zeta_pair_t *sum, numc_zeta_pair_t *slope)
{
    bool differentiated = slope != NULL;
    /* The positive-real half-plane has no signed-zero branch ambiguity. Reuse coefficient work only;
     * every invocation still forms its finite sum and bounded tail at the requested work precision. */
    numc_dirichlet_t *bank = !lower_bank && numf_sign(shift->part[0]) > 0 ?
        numc_dirichlet_acquire(source, shift, count, working, differentiated) : NULL;
    if (bank) {
        int status = numc_dirichlet_sum(bank, count, working, sum, slope);
        numc_dirichlet_release(bank);
        if (status) return status > 0;
    }
    *sum = numc_zeta_pair_small(0, working);
    if (differentiated) *slope = numc_zeta_pair_small(0, working);
    bool ok = sum->part[0] && (!differentiated || slope->part[0]);
    for (unsigned k = 0; ok && k < count; ++k) {
        if (!(k & 15) && !number_work_step("Hurwitz finite sum")) { ok = false; break; }
        numc_zeta_pair_t base = numc_zeta_pair_shift(shift, k, working + 32);
        numc_zeta_pair_t log = base.part[0] ? logarithm(&base, working + 32, lower_bank) : (numc_zeta_pair_t){0};
        numc_zeta_pair_t power = log.part[0] ? numc_dirichlet_power(source, &base, &log, working) :
                                              (numc_zeta_pair_t){0};
        numc_zeta_pair_t correction = differentiated && power.part[0] ?
            numc_zeta_pair_product(&power, &log, working) : (numc_zeta_pair_t){0};
        ok = power.part[0] && (!differentiated || correction.part[0]) &&
             replace_pair(sum, numc_zeta_pair_binary(sum, &power, NUMF_ADD, working)) &&
             (!differentiated || replace_pair(slope, numc_zeta_pair_binary(slope, &correction, NUMF_SUBTRACT, working)));
        numc_zeta_pair_clear(&base); numc_zeta_pair_clear(&log);
        numc_zeta_pair_clear(&power); numc_zeta_pair_clear(&correction);
    }
    return ok;
}

static bool add_endpoint(const numc_zeta_pair_t *offset,
                           const numc_zeta_pair_t *base, const numc_zeta_pair_t *log,
                           const numc_zeta_pair_t *power, size_t working,
                           numc_zeta_pair_t *sum, numc_zeta_pair_t *slope)
{
    numc_zeta_pair_t unit = numc_zeta_pair_small(1, working);
    numc_zeta_pair_t inverse = unit.part[0] ? numc_zeta_pair_quotient(&unit, offset, working) :
                                              (numc_zeta_pair_t){0};
    numc_zeta_pair_t integral = inverse.part[0] ? numc_zeta_pair_product(power, base, working) :
                                                 (numc_zeta_pair_t){0};
    bool ok = integral.part[0] && replace_pair(&integral, numc_zeta_pair_product(&integral, &inverse, working));
    numc_zeta_pair_t half = ok ? numc_zeta_pair_with_long(power, 2, NUMF_DIVIDE, working) : (numc_zeta_pair_t){0};
    ok = ok && half.part[0] && replace_pair(sum, numc_zeta_pair_binary(sum, &integral, NUMF_ADD, working)) &&
         replace_pair(sum, numc_zeta_pair_binary(sum, &half, NUMF_ADD, working));
    if (ok && slope) {
        numc_zeta_pair_t factor = numc_zeta_pair_binary(log, &inverse, NUMF_ADD, working);
        numc_zeta_pair_t correction = factor.part[0] ? numc_zeta_pair_product(&integral, &factor, working) :
                                                      (numc_zeta_pair_t){0};
        numc_zeta_pair_t half_slope = numc_zeta_pair_product(&half, log, working);
        ok = correction.part[0] && half_slope.part[0] &&
             replace_pair(slope, numc_zeta_pair_binary(slope, &correction, NUMF_SUBTRACT, working)) &&
             replace_pair(slope, numc_zeta_pair_binary(slope, &half_slope, NUMF_SUBTRACT, working));
        numc_zeta_pair_clear(&factor); numc_zeta_pair_clear(&correction); numc_zeta_pair_clear(&half_slope);
    }
    numc_zeta_pair_clear(&unit); numc_zeta_pair_clear(&inverse);
    numc_zeta_pair_clear(&integral); numc_zeta_pair_clear(&half);
    return ok;
}

/* The owning coordinator already supplies finite captures and an independent original pole distance. */
bool numc_hurwitz_complex_work_parts(const numf_t *const exponent[2], const numf_t *const offset_parts[2],
                                      const numf_t *const shift_parts[2], size_t working,
                                      numf_t *value[2], numf_t *derivative[2])
{
    if (!exponent || !offset_parts || !shift_parts || !value || value == derivative ||
        !exponent[0] || !exponent[1] || !offset_parts[0] || !offset_parts[1] ||
        !shift_parts[0] || !shift_parts[1] || working < 64 || working > 32768) {
        errno = EINVAL; return false;
    }
    numc_zeta_pair_t source = {{(numf_t *)exponent[0], (numf_t *)exponent[1]}};
    numc_zeta_pair_t offset = {{(numf_t *)offset_parts[0], (numf_t *)offset_parts[1]}};
    numc_zeta_pair_t shift = {{(numf_t *)shift_parts[0], (numf_t *)shift_parts[1]}};
    if (numf_top(source.part[1]) == INT64_MIN) source.part[1] = NULL;
    if (numf_top(offset.part[1]) == INT64_MIN) offset.part[1] = NULL;
    bool lower_bank = numf_top(shift.part[1]) == INT64_MIN && numf_signbit(shift.part[1]);
    if (numf_top(shift.part[1]) == INT64_MIN) shift.part[1] = NULL;
    double real = numf_to_double(source.part[0]), imaginary = source.part[1] ? numf_to_double(source.part[1]) : 0;
    double a = numf_to_double(shift.part[0]), b = shift.part[1] ? numf_to_double(shift.part[1]) : 0;
    if (!isfinite(real) || !isfinite(imaginary) || !isfinite(a) || !isfinite(b) ||
        fabs(real) > 4096 || fabs(imaginary) > 1024 || fabs(a) > 4096 || fabs(b) > 4096) {
        errno = ERANGE; return false;
    }
    if (magnitude(&offset) == INT64_MIN) { errno = EDOM; return false; }
    unsigned count = 16 + working / 6 + (unsigned)ceil(fabs(imaginary) / 2 + fmax(0, -real) +
                                                    fmax(0, -a) + 16 * fabs(b));
    numc_zeta_pair_t base = numc_zeta_pair_shift(&shift, count, working + 32);
    numc_zeta_pair_t log = base.part[0] ? logarithm(&base, working + 32, lower_bank) : (numc_zeta_pair_t){0};
    numc_zeta_pair_t unit = numc_zeta_pair_small(1, working);
    numc_zeta_pair_t reciprocal = base.part[0] && unit.part[0] ?
        numc_zeta_pair_quotient(&unit, &base, working) : (numc_zeta_pair_t){0};
    numc_zeta_pair_t inverse_square = reciprocal.part[0] ?
        numc_zeta_pair_product(&reciprocal, &reciprocal, working) : (numc_zeta_pair_t){0};
    numc_zeta_pair_t power = log.part[0] ? numc_dirichlet_power(&source, &base, &log, working) :
                                          (numc_zeta_pair_t){0};
    numc_zeta_pair_t sum = {0}, slope = {0}, scaled = {0}, scaled_slope = {0};
    numc_zeta_pair_t factor = {0}, increment = {0}, second_difference = {0};
    numc_zeta_pair_t factor_slope = {0}, slope_increment = {0};
    numc_zeta_pair_t leading = power.part[0] ? numc_zeta_pair_product(&power, &reciprocal, working) :
                                             (numc_zeta_pair_t){0};
    bool ok = leading.part[0] && inverse_square.part[0];
    numf_t *sector = base.part[1] ? numf_scaled(base.part[1], 4, numf_signbit(base.part[1]), working) : NULL;
    ok = ok && numf_sign(base.part[0]) > 0 && (!base.part[1] ||
         (sector && numf_order(base.part[0], sector) >= 0));
    numf_free(sector);
    if (ok) scaled = numc_zeta_pair_product(&leading, &source, working);
    if (ok && derivative) {
        numc_zeta_pair_t source_log = numc_zeta_pair_product(&source, &log, working);
        numc_zeta_pair_t difference = source_log.part[0] ?
            numc_zeta_pair_binary(&unit, &source_log, NUMF_SUBTRACT, working) : (numc_zeta_pair_t){0};
        if (difference.part[0]) scaled_slope = numc_zeta_pair_product(&leading, &difference, working);
        numc_zeta_pair_clear(&source_log); numc_zeta_pair_clear(&difference);
    }
    ok = ok && scaled.part[0] && (!derivative || scaled_slope.part[0]) &&
         finite_sum(&source, &shift, count, working, lower_bank, &sum, derivative ? &slope : NULL) &&
         add_endpoint(&offset, &base, &log, &power, working, &sum, derivative ? &slope : NULL);
    bool bounded = false;
    if (ok && working >= 512) {
        numc_zeta_pair_t tail = {0}, tail_slope = {0};
        int status = numc_zeta_cartesian_tail(&source, &base, &power, &log, working,
                                                derivative != NULL, &tail, &tail_slope);
        ok = status >= 0;
        if (status > 0) {
            ok = replace_pair(&sum, numc_zeta_pair_binary(&sum, &tail, NUMF_ADD, working)) &&
                 (!derivative || replace_pair(&slope,
                     numc_zeta_pair_binary(&slope, &tail_slope, NUMF_ADD, working)));
            bounded = ok;
        }
        numc_zeta_pair_clear(&tail); numc_zeta_pair_clear(&tail_slope);
    }
    bool differenced = !derivative || working >= 512;
    if (ok && !bounded && differenced) {
        /* F_m=(s+2m-1)(s+2m)/w^2 has constant second difference 8/w^2.
         * Its exponent derivative advances by 4/w^2. These Cartesian differences
         * avoid rebuilding both products at every term, including at Pochhammer zeros. */
        numc_zeta_pair_t first = numc_zeta_pair_shift(&source, 1, working);
        increment = numc_zeta_pair_with_long(&source, 4, NUMF_MULTIPLY, working);
        second_difference = numc_zeta_pair_with_long(&inverse_square, 8, NUMF_MULTIPLY, working);
        ok = first.part[0] && increment.part[0] && second_difference.part[0] &&
             tail_factor(&first, &inverse_square, working, &factor, derivative ? &factor_slope : NULL) &&
             replace_pair(&increment, numc_zeta_pair_shift(&increment, 10, working)) &&
             replace_pair(&increment, numc_zeta_pair_product(&increment, &inverse_square, working));
        if (ok && derivative) {
            slope_increment = numc_zeta_pair_with_long(&inverse_square, 4, NUMF_MULTIPLY, working);
            ok = slope_increment.part[0] != NULL;
        }
        numc_zeta_pair_clear(&first);
    }
    for (unsigned order = 1; ok && !bounded && order <= 8192; ++order) {
        if (!(order & 31) && !number_work_step("Hurwitz tail")) { ok = false; break; }
        size_t contribution = numc_zeta_tail_precision(&scaled, derivative ? &scaled_slope : NULL,
                                                         false, order, working);
        const numf_t *coefficient = numf_zeta_coefficient(order, contribution);
        numc_zeta_pair_t term = coefficient ? numc_zeta_tail_scale(&scaled, coefficient, contribution, working) :
                                               (numc_zeta_pair_t){0};
        numc_zeta_pair_t term_slope = coefficient && derivative ?
            numc_zeta_tail_scale(&scaled_slope, coefficient, contribution, working) : (numc_zeta_pair_t){0};
        numc_zeta_pair_t last = numc_zeta_pair_shift(&source, 2 * order - 1, working);
        ok = term.part[0] && last.part[0] && (!derivative || term_slope.part[0]) &&
             replace_pair(&sum, numc_zeta_pair_binary(&sum, &term, NUMF_ADD, working)) &&
             (!derivative || replace_pair(&slope, numc_zeta_pair_binary(&slope, &term_slope, NUMF_ADD, working)));
        bounded = ok && order >= 2 && tail_bounded(&term, derivative ? &term_slope : NULL, &last,
                                                    real, imaginary, &log, order, working);
        numc_zeta_pair_clear(&term); numc_zeta_pair_clear(&term_slope);
        if (ok && !bounded) {
            if (!differenced)
                ok = tail_factor(&last, &inverse_square, working, &factor, derivative ? &factor_slope : NULL);
            if (ok && derivative) {
                numc_zeta_pair_t first = ok ? numc_zeta_pair_product(&scaled_slope, &factor, working) :
                                              (numc_zeta_pair_t){0};
                numc_zeta_pair_t second = ok ? numc_zeta_pair_product(&scaled, &factor_slope, working) :
                                               (numc_zeta_pair_t){0};
                ok = ok && first.part[0] && second.part[0] && replace_pair(&scaled_slope,
                    numc_zeta_pair_binary(&first, &second, NUMF_ADD, working)) &&
                    (!differenced || replace_pair(&factor_slope,
                        numc_zeta_pair_binary(&factor_slope, &slope_increment, NUMF_ADD, working)));
                numc_zeta_pair_clear(&first); numc_zeta_pair_clear(&second);
            }
            ok = ok && replace_pair(&scaled, numc_zeta_pair_product(&scaled, &factor, working));
            if (ok && differenced)
                ok = replace_pair(&factor, numc_zeta_pair_binary(&factor, &increment, NUMF_ADD, working)) &&
                     replace_pair(&increment, numc_zeta_pair_binary(&increment, &second_difference, NUMF_ADD, working));
        }
        numc_zeta_pair_clear(&last);
    }
    ok = ok && bounded;
    if (ok && !sum.part[1]) sum.part[1] = numf_small(0, working);
    if (ok && derivative && !slope.part[1]) slope.part[1] = numf_small(0, working);
    ok = ok && sum.part[1] && (!derivative || slope.part[1]);
    if (ok) for (unsigned c = 0; c < 2; ++c) {
        value[c] = sum.part[c]; sum.part[c] = NULL;
        if (derivative) { derivative[c] = slope.part[c]; slope.part[c] = NULL; }
    }
    numc_zeta_pair_clear(&base); numc_zeta_pair_clear(&log); numc_zeta_pair_clear(&unit);
    numc_zeta_pair_clear(&reciprocal); numc_zeta_pair_clear(&inverse_square); numc_zeta_pair_clear(&power);
    numc_zeta_pair_clear(&leading); numc_zeta_pair_clear(&scaled); numc_zeta_pair_clear(&scaled_slope);
    numc_zeta_pair_clear(&sum); numc_zeta_pair_clear(&slope);
    numc_zeta_pair_clear(&factor); numc_zeta_pair_clear(&increment); numc_zeta_pair_clear(&second_difference);
    numc_zeta_pair_clear(&factor_slope); numc_zeta_pair_clear(&slope_increment);
    if (!ok && !errno) errno = ERANGE;
    return ok;
}
