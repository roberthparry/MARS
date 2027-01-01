/**
 * @file numc_lambert_radial.c
 * @brief Separated radial work for finite Li-minus-one Lambert sections near the unit circle.
 *
 * Ordinary stored base coordinates supply an exact squared-norm defect before numerical capture
 * can erase it. Integer powers propagate that defect separately from their Cartesian phase. The
 * rational polylogarithm then retains its tiny imaginary coordinate without subtracting unit-sized
 * products at twice the result precision. Separated denominators admit this bounded optimisation;
 * other inputs retain the ordinary Lambert kernel. Independent final refinement belongs to the
 * original-source controller, and this work does not claim universal correct rounding.
 */
#include <errno.h>
#include <math.h>
#include <stdint.h>

#include "number-t.h"
#define MARS_NUMBER_CONTROL_INTERNAL_ACCESS
#include "number_control.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric.h"
#define MARS_NUMBER_LAMBERT_SUM_INTERNAL_ACCESS
#include "number_lambert_sum.h"
#define MARS_NUMC_ZETA_INTERNAL_ACCESS
#include "numc_zeta.h"

/* (1+a)(1+b)-1 retains the small result without adding and subtracting one. The
 * shortened product has sixteen extra absolute bits beneath the full addition grid. */
static numf_t *combine_defects(const numf_t *a, const numf_t *b, size_t working)
{
    __int128 first = numf_top(a), second = numf_top(b);
    if (first == INT64_MIN) return numf_with_precision(b, working);
    if (second == INT64_MIN) return numf_with_precision(a, working);
    __int128 peak = first > second ? first : second;
    __int128 needed = (__int128)working + first + second - peak + 16;
    size_t bits = needed < 128 ? 128 : needed > (__int128)working ? working : (size_t)needed;
    numf_t *v[4] = {numf_with_precision(a, bits + 16), numf_with_precision(b, bits + 16)};
    v[2] = v[0] && v[1] ? numf_binary(v[0], v[1], NUMF_MULTIPLY, bits) : NULL;
    v[3] = v[2] ? numf_binary(a, b, NUMF_ADD, working) : NULL;
    numf_t *result = v[3] ? numf_binary(v[3], v[2], NUMF_ADD, working) : NULL;
    numf_clear(v, 4);
    return result;
}

static numf_t *defect_power(const numf_t *source, unsigned exponent, size_t working)
{
    numf_t *value = numf_small(0, working), *factor = numf_with_precision(source, working);
    bool ok = value && factor;
    while (ok && exponent) {
        if (exponent & 1u) ok = numf_replace(&value, combine_defects(value, factor, working));
        exponent >>= 1;
        if (ok && exponent) ok = numf_replace(&factor, combine_defects(factor, factor, working));
    }
    numf_free(factor);
    if (!ok) { numf_free(value); return NULL; }
    return value;
}

/* The coordinate spread is at most 32 bits. Two exact significand products and their
 * sum therefore fit in twice the largest significand plus 128 bits, including subtraction. */
static numf_t *base_defect(const numf_t *const source[2], size_t working)
{
    size_t first = numf_significand_bits(source[0]), second = numf_significand_bits(source[1]);
    size_t exact = first > second ? first : second;
    if (exact > (65504 - 128) / 2) { errno = ERANGE; return NULL; }
    exact = 2 * exact + 128;
    numf_t *v[4] = {numf_binary(source[0], source[0], NUMF_MULTIPLY, exact),
                      numf_binary(source[1], source[1], NUMF_MULTIPLY, exact)};
    v[2] = v[0] && v[1] ? numf_binary(v[0], v[1], NUMF_ADD, exact) : NULL;
    v[3] = v[2] ? numf_with_long(v[2], 1, NUMF_SUBTRACT, exact) : NULL;
    numf_t *result = v[3] ? numf_with_precision(v[3], working) : NULL;
    numf_clear(v, 4);
    return result;
}

/* Li_-1(a+ib) has denominator D=2(1-a)+delta and coordinates
 * -1/D+(a-1)*delta/D^2, -b*delta/D^2, where delta=|a+ib|^2-1. */
static int radial_term(const numc_zeta_pair_t *point, const numf_t *defect, size_t working,
                       numf_t *result[2])
{
    numf_t *v[8] = {numf_with_long(point->part[0], 1, NUMF_SUBTRACT, working)};
    v[1] = v[0] ? numf_scaled(v[0], 1, true, working) : NULL;
    v[2] = v[1] ? numf_binary(v[1], defect, NUMF_ADD, working) : NULL;
    int status = -1;
    if (!v[2]) goto finish;
    if (numf_sign(v[2]) <= 0 || numf_top(v[2]) < -8) { status = 0; goto finish; }
    v[3] = numf_small(1, working);
    v[4] = v[3] ? numf_binary(v[3], v[2], NUMF_DIVIDE, working) : NULL;
    v[5] = v[4] ? numf_binary(v[4], v[4], NUMF_MULTIPLY, working) : NULL;
    v[6] = v[5] ? numf_binary(defect, v[5], NUMF_MULTIPLY, working) : NULL;
    v[7] = v[6] ? numf_binary(v[0], v[6], NUMF_MULTIPLY, working) : NULL;
    if (!v[7]) goto finish;
    result[0] = numf_binary(v[7], v[4], NUMF_SUBTRACT, working);
    result[1] = point->part[1] ?
        numf_scaled_take(numf_binary(point->part[1], v[6], NUMF_MULTIPLY, working), 0, true) :
        numf_small(0, working);
    if (result[0] && result[1]) status = 1;
finish:
    numf_clear(v, 8);
    if (status < 1) numf_clear(result, 2);
    return status;
}

/* Only ordinary captured dyadics enter; the controller retains named and exact-rational sources. */
int numc_lambert_radial_work(const numf_t *const sources[3][2], unsigned weight, size_t count,
                             size_t working, numf_t *result[2])
{
    if (!sources || !result || weight > 64 || working < 128 || working > NUMBER_LAMBERT_RATIONAL_WORK_MAX) {
        errno = EINVAL; return -1;
    }
    for (unsigned k = 0; k < 3; ++k)
        for (unsigned c = 0; c < 2; ++c) if (!sources[k][c]) { errno = EINVAL; return -1; }
    if (!count || count > 100000 || numf_top(sources[0][1]) != INT64_MIN ||
        numf_top(sources[2][1]) != INT64_MIN || !numf_is_integer(sources[0][0]) ||
        !numf_is_integer(sources[2][0])) return 0;
    double multiplier = numf_to_double(sources[0][0]), coordinate = numf_to_double(sources[2][0]);
    if (fabs(multiplier) != 1 || !(coordinate >= 0 && coordinate <= 100000)) return 0;
    __int128 real_top = numf_top(sources[1][0]), imaginary_top = numf_top(sources[1][1]);
    if (real_top == INT64_MIN || imaginary_top == INT64_MIN || real_top - imaginary_top > 32 ||
        imaginary_top - real_top > 32 || real_top > 2 || imaginary_top > 2) return 0;
    /* A separated phase arc proves every denominator before consuming a term budget.
     * The binary64 probe has ample margin from zero and pi; the native term check remains.
     * At most 200000 factors amplify a norm defect below 2^-32 by less than 2^18. */
    double phase = fabs(atan2(numf_to_double(sources[1][1]), numf_to_double(sources[1][0])));
    double last_phase = phase * (coordinate + (double)count - 1);
    if (!(last_phase < 2.5) || (multiplier > 0 && !(phase * coordinate > .25))) return 0;
    int saved = errno, status = -1;
    numf_t *delta = base_defect(sources[1], working), *current_delta = NULL;
    numc_zeta_pair_t base = {0}, point = {0}, sum = numc_zeta_pair_small(0, working);
    if (!delta) goto finish;
    if (numf_top(delta) > -32) { status = 0; goto finish; }
    base.part[0] = numf_with_precision(sources[1][0], working);
    base.part[1] = numf_with_precision(sources[1][1], working);
    point = numc_zeta_pair_small(1, working);
    bool ok = base.part[0] && base.part[1] && point.part[0] && sum.part[0];
    unsigned exponent = (unsigned)coordinate;
    numc_zeta_pair_t factor = {{base.part[0] ? numf_with_precision(base.part[0], working) : NULL,
                               base.part[1] ? numf_with_precision(base.part[1], working) : NULL}};
    while (ok && exponent) {
        if (exponent & 1u) {
            numc_zeta_pair_t next = numc_zeta_pair_product(&point, &factor, working);
            numc_zeta_pair_clear(&point); point = next; ok = point.part[0] != NULL;
        }
        exponent >>= 1;
        if (ok && exponent) {
            numc_zeta_pair_t next = numc_zeta_pair_product(&factor, &factor, working);
            numc_zeta_pair_clear(&factor); factor = next; ok = factor.part[0] != NULL;
        }
    }
    numc_zeta_pair_clear(&factor);
    if (ok && multiplier < 0) {
        for (unsigned c = 0; c < 2; ++c)
            if (point.part[c]) ok = numf_replace(point.part + c, numf_scaled(point.part[c], 0, true, working)) && ok;
    }
    current_delta = ok ? defect_power(delta, (unsigned)coordinate, working) : NULL;
    if (!current_delta) goto finish;
    for (size_t n = 0; ok && n < count; ++n) {
        if (!number_work_step("Lambert radial terms")) { ok = false; break; }
        numf_t *term[2] = {0}, *location = NULL, *polynomial = NULL;
        int evaluated = radial_term(&point, current_delta, working, term);
        if (evaluated < 1) { status = evaluated; ok = false; break; }
        if (weight) {
            location = numf_small((long)coordinate + (long)n, working);
            polynomial = location ? numf_integer_power_work(location, weight, working) : NULL;
            for (unsigned c = 0; c < 2 && polynomial; ++c)
                ok = numf_replace(term + c, numf_binary(term[c], polynomial, NUMF_MULTIPLY, working)) && ok;
            ok = polynomial && ok;
        }
        for (unsigned c = 0; c < 2 && ok; ++c) {
            if (!sum.part[c]) sum.part[c] = numf_small(0, working);
            ok = sum.part[c] && numf_replace(sum.part + c, numf_binary(sum.part[c], term[c], NUMF_ADD, working));
        }
        numf_free(location); numf_free(polynomial); numf_clear(term, 2);
        if (ok && n + 1 < count) {
            numc_zeta_pair_t next = numc_zeta_pair_product(&point, &base, working);
            numc_zeta_pair_clear(&point); point = next;
            ok = point.part[0] && numf_replace(&current_delta, combine_defects(current_delta, delta, working));
        }
    }
    if (ok) {
        if (!sum.part[1]) sum.part[1] = numf_small(0, working);
        ok = sum.part[0] && sum.part[1];
    }
    if (ok) { result[0] = sum.part[0]; result[1] = sum.part[1]; sum = (numc_zeta_pair_t){0}; status = 1; }
finish:
    numf_free(delta); numf_free(current_delta);
    numc_zeta_pair_clear(&base); numc_zeta_pair_clear(&point); numc_zeta_pair_clear(&sum);
    if (!status) errno = saved;
    return status;
}
