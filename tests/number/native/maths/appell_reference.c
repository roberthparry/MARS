/**
 * @file appell_reference.c
 * @brief Independent Appell reference and Lauricella binomial-coefficient convolution.
 *
 * Complete original inputs are imported at separately selected wider budgets. Established Appell
 * work checks two-variable values; factored identities and an independently convolved defining
 * series cover the remaining stored fixtures. Large convolutions use independently packed GMP
 * coefficient polynomials; MPC still supplies the coefficients and final weighted sum. Exact
 * power-of-two rescaling bounds their intermediate exponents. No candidate recurrence or answer supplies digits.
 */
#include <limits.h>
#include <gmp.h>
#include <stdlib.h>
#include <string.h>
#include <mpfr.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#include "appell_reference.h"
#include "appell_family_reference.h"

static mpfr_exp_t coefficient_exponent(mpc_t *values, size_t count)
{
    mpfr_exp_t largest = 0;
    for (size_t n = 0; n < count; ++n) {
        mpfr_srcptr parts[] = {mpc_realref(values[n]), mpc_imagref(values[n])};
        for (unsigned c = 0; c < 2; ++c)
            if (!mpfr_zero_p(parts[c]) && mpfr_get_exp(parts[c]) > largest) largest = mpfr_get_exp(parts[c]);
    }
    return largest;
}

/* Separate positive and negative fields avoid a quadratic sequence of expanding shifts.
 * GMP's public limb interface is used only by this independent reference implementation. */
static void pack_coefficients(mpz_ptr out, mpc_t *values, size_t count, unsigned component,
                               size_t block_words, mpfr_prec_t fractional)
{
    mpz_t positive, negative, integer;
    mpz_inits(positive, negative, integer, NULL);
    size_t words = block_words * count;
    mp_limb_t *p = mpz_limbs_write(positive, (mp_size_t)words);
    mp_limb_t *m = mpz_limbs_write(negative, (mp_size_t)words);
    memset(p, 0, words * sizeof(*p)); memset(m, 0, words * sizeof(*m));
    mpfr_t scaled;
    mpfr_init2(scaled, mpc_get_prec(values[0]));
    for (size_t n = 0; n < count; ++n) {
        mpfr_srcptr value = component ? mpc_imagref(values[n]) : mpc_realref(values[n]);
        mpfr_mul_2si(scaled, value, fractional, MPFR_RNDN);
        mpfr_get_z(integer, scaled, MPFR_RNDZ);
        size_t written = 0;
        mp_limb_t *destination = (mpz_sgn(integer) < 0 ? m : p) + n * block_words;
        mpz_export(destination, &written, -1, sizeof(*destination), 0, GMP_NAIL_BITS, integer);
    }
    size_t positive_words = words, negative_words = words;
    while (positive_words && !p[positive_words - 1]) --positive_words;
    while (negative_words && !m[negative_words - 1]) --negative_words;
    mpz_limbs_finish(positive, (mp_size_t)positive_words);
    mpz_limbs_finish(negative, (mp_size_t)negative_words);
    mpz_sub(out, positive, negative);
    mpfr_clear(scaled); mpz_clears(positive, negative, integer, NULL);
}

/* Balanced radix fields recover signed coefficients without shifting the complete product per term. */
static void unpack_coefficients(mpz_srcptr polynomial, mpc_t *values, size_t count, unsigned component,
                                 size_t block_words, mpfr_prec_t fractional)
{
    mpz_t digit, radix, half;
    mpz_inits(digit, radix, half, NULL);
    mp_bitcnt_t block_bits = (mp_bitcnt_t)block_words * GMP_NUMB_BITS;
    mpz_setbit(radix, block_bits); mpz_setbit(half, block_bits - 1);
    const mp_limb_t *words = mpz_limbs_read(polynomial);
    size_t available = mpz_size(polynomial);
    bool carry = false, negative = mpz_sgn(polynomial) < 0;
    for (size_t n = 0; n < count; ++n) {
        size_t start = n * block_words, readable = available > start ? available - start : 0;
        if (readable > block_words) readable = block_words;
        if (readable) mpz_import(digit, readable, -1, sizeof(*words), 0, GMP_NAIL_BITS, words + start);
        else mpz_set_ui(digit, 0);
        if (carry) mpz_add_ui(digit, digit, 1);
        carry = mpz_cmp(digit, half) >= 0;
        if (carry) mpz_sub(digit, digit, radix);
        if (negative) mpz_neg(digit, digit);
        mpfr_ptr output = component ? mpc_imagref(values[n]) : mpc_realref(values[n]);
        mpfr_set_z(output, digit, MPFR_RNDN);
        mpfr_div_2si(output, output, 2 * fractional, MPFR_RNDN);
    }
    mpz_clears(digit, radix, half, NULL);
}

/* Quantisation contributes less than 2^(-working-64) after any supplied common weight.
 * A radix wider than every signed convolution coefficient prevents overlap between fields.
 * Exact GMP polynomial multiplication remains independent of the native Appell recurrence. */
static bool packed_convolution(mpc_t *a, mpc_t *b, mpc_t *weights, size_t count,
                                 size_t working, mpc_t *result)
{
    if (working < 2048 || count < 512) return false;
    mpfr_exp_t first = coefficient_exponent(a, count), second = coefficient_exponent(b, count);
    mpfr_exp_t weight = coefficient_exponent(weights, count);
    unsigned logarithm = 0;
    for (size_t n = count; n; n >>= 1) ++logarithm;
    if (first > 65536 || second > 65536 || weight > 65536) return false;
    mpfr_prec_t fractional = (mpfr_prec_t)working + (first > second ? first : second) + weight + 2 * logarithm + 96;
    size_t bits = 2 * (size_t)fractional + first + second + logarithm + 8;
    size_t block_words = (bits + GMP_NUMB_BITS - 1) / GMP_NUMB_BITS;
    if (block_words > ((size_t)1 << 29) / GMP_NUMB_BITS / count) return false;
    mpz_t packed[4], real, imaginary, cross, sum_a, sum_b;
    for (unsigned c = 0; c < 4; ++c) mpz_init(packed[c]);
    mpz_inits(real, imaginary, cross, sum_a, sum_b, NULL);
    pack_coefficients(packed[0], a, count, 0, block_words, fractional);
    pack_coefficients(packed[1], a, count, 1, block_words, fractional);
    pack_coefficients(packed[2], b, count, 0, block_words, fractional);
    pack_coefficients(packed[3], b, count, 1, block_words, fractional);
    mpz_mul(real, packed[0], packed[2]); mpz_mul(cross, packed[1], packed[3]);
    mpz_add(sum_a, packed[0], packed[1]); mpz_add(sum_b, packed[2], packed[3]);
    mpz_mul(imaginary, sum_a, sum_b);
    mpz_sub(imaginary, imaginary, real); mpz_sub(imaginary, imaginary, cross);
    mpz_sub(real, real, cross);
    for (unsigned c = 0; c < 4; ++c) mpz_clear(packed[c]);
    mpz_clears(cross, sum_a, sum_b, NULL);
    unpack_coefficients(real, result, count, 0, block_words, fractional);
    unpack_coefficients(imaginary, result, count, 1, block_words, fractional);
    mpz_clears(real, imaginary, NULL);
    return true;
}

static bool coordinate(number_t source, mpfr_ptr result)
{
    const char *name = num_constant_name(source);
    if (name && !strcmp(name, "π")) { mpfr_const_pi(result, MPFR_RNDN); return true; }
    return test_num_real_to_mpfr(source, result);
}

static bool capture(number_t source, mpc_ptr result)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    bool ok = coordinate(real, mpc_realref(result)) && coordinate(imaginary, mpc_imagref(result));
    num_destroy(&real); num_destroy(&imaginary);
    return ok;
}

/* Unnamed stored floats fit exactly at this reference budget; rounded rationals do not qualify. */
static bool exact_stored_capture(number_t source, mpc_srcptr captured, size_t working)
{
    bool ok = true;
    for (unsigned c = 0; ok && c < 2; ++c) {
        number_t part = c ? num_imag_part(source) : num_real_part(source);
        mpfr_srcptr ordinate = c ? mpc_imagref(captured) : mpc_realref(captured);
        ok = num_is_zero(part) ? mpfr_zero_p(ordinate) :
             !num_is_exact(part) && !num_constant_name(part) &&
             num_get_prec_bits(part) <= working && !mpfr_zero_p(ordinate);
        num_destroy(&part);
    }
    return ok;
}

/* Conjugate original binomial factors have real Taylor coefficients throughout the admitted disc. */
static bool real_conjugate_pair(const number_t *inputs, mpc_t *sources, size_t variables, size_t working)
{
    if (variables != 2 || !num_is_real(inputs[0]) || !num_is_real(inputs[1])) return false;
    mpfr_t temporary;
    mpfr_init2(temporary, working);
    bool ok = true;
    for (unsigned k = 0; ok && k < 4; ++k)
        ok = exact_stored_capture(inputs[2 + k], sources[2 + k], working);
    for (unsigned k = 0; ok && k < 2; ++k) {
        ok = mpfr_equal_p(mpc_realref(sources[2 + k]), mpc_realref(sources[4 + k]));
        mpfr_neg(temporary, mpc_imagref(sources[2 + k]), MPFR_RNDN);
        ok = ok && mpfr_equal_p(temporary, mpc_imagref(sources[4 + k]));
    }
    mpfr_clear(temporary);
    return ok;
}

static size_t terminating_degree(mpc_srcptr source)
{
    if (!mpfr_zero_p(mpc_imagref(source)) || !mpfr_integer_p(mpc_realref(source)) ||
        mpfr_sgn(mpc_realref(source)) > 0 || mpfr_cmp_si(mpc_realref(source), -256) < 0) return SIZE_MAX;
    return (size_t)-mpfr_get_si(mpc_realref(source), MPFR_RNDN);
}

static bool established(mpc_t *sources, size_t working, mpfr_ptr real, mpfr_ptr imaginary)
{
    size_t saved = legacy_num_get_default_prec_bits();
    legacy_number_t captured[6];
    for (unsigned k = 0; k < 6; ++k) captured[k] = bench_number_from_mpc(sources[k], working);
    legacy_num_set_default_prec_bits(working);
    legacy_number_t value = legacy_num_appell_F1(captured[0], captured[2], captured[4], captured[1], captured[3], captured[5]);
    legacy_number_t x = legacy_num_real_part(value), y = legacy_num_imag_part(value);
    bool ok = legacy_num_is_finite(value) && bench_number_to_mpfr(x, real) && bench_number_to_mpfr(y, imaginary);
    legacy_num_destroy(&x); legacy_num_destroy(&y); legacy_num_destroy(&value);
    for (unsigned k = 0; k < 6; ++k) legacy_num_destroy(captured + k);
    legacy_num_set_default_prec_bits(saved);
    return ok;
}

/* Positive coarse fixture bounds prove that a discarded tail is far below the reference budget. */
static bool convolution_bounds(mpc_t *sources, size_t variables, unsigned *band)
{
    mpfr_t magnitude, total;
    mpfr_inits2(64, magnitude, total, (mpfr_ptr)0);
    mpc_abs(magnitude, sources[0], MPFR_RNDU);
    bool normal = mpfr_cmp_ui(magnitude, 4) <= 0 && mpfr_cmp_d(mpc_realref(sources[1]), 0.5) >= 0;
    bool positive_weight = mpfr_zero_p(mpc_imagref(sources[0])) && mpfr_zero_p(mpc_imagref(sources[1])) &&
        mpfr_sgn(mpc_realref(sources[0])) >= 0 && mpfr_cmp(mpc_realref(sources[0]), mpc_realref(sources[1])) <= 0;
    mpfr_set_zero(total, 1);
    bool ok = true, half = true, quarter = true, small = true;
    for (size_t k = 0; k < variables; ++k) {
        mpc_abs(magnitude, sources[3 + 2 * k], MPFR_RNDU);
        ok = ok && mpfr_cmp_d(magnitude, 0.75) <= 0;
        half = half && mpfr_cmp_d(magnitude, 0.5) <= 0;
        quarter = quarter && mpfr_cmp_d(magnitude, 0.25) <= 0;
        small = small && mpfr_cmp_d(magnitude, 0.0625) <= 0;
        mpc_abs(magnitude, sources[2 + 2 * k], MPFR_RNDU);
        mpfr_add(total, total, magnitude, MPFR_RNDU);
    }
    if (ok && normal && mpfr_cmp_ui(total, 8) <= 0) *band = quarter ? 2 : half ? 1 : 3;
    else if (small && positive_weight && mpfr_cmp_ui(total, 128) <= 0) *band = 4;
    else ok = false;
    mpfr_clears(magnitude, total, (mpfr_ptr)0);
    return ok;
}

/* Independent convolution uses univariate binomial sequences, not the candidate differential equation. */
static bool convolution(mpc_t *sources, size_t variables, size_t degree, size_t working,
                         mpfr_ptr real, mpfr_ptr imaginary)
{
    bool finite = degree != SIZE_MAX;
    unsigned band = 0;
    if (!finite && !convolution_bounds(sources, variables, &band)) return false;
    /* The majorant is at most8*(n+7)^11*rho^n. For these budgets, the retained extra
     *512 decay bits dominate its polynomial factor and the remaining geometric tail. */
    /* When0<=a<=c are real, the common weight is at most one. With total upper norm128
     * and rho<=1/16, (n+127)^127*2^(-4*n) permits the extra positive-weight band. */
    /* For rho<=3/4, four terms per working bit plus1024 terms dominate the same
     * degree-eleven majorant, including its geometric remainder, from512 working bits. */
    size_t count = finite ? degree : band == 2 ? working / 2 + 256 :
                                   band == 4 ? working / 2 + 512 :
                                   band == 3 ? 4 * working + 1024 : working + 512;
    mpc_t *coefficients = calloc(count + 1, sizeof(*coefficients));
    mpc_t *axis = calloc(count + 1, sizeof(*axis)), *next = calloc(count + 1, sizeof(*next));
    mpc_t *weights = calloc(count + 1, sizeof(*weights));
    if (!coefficients || !axis || !next || !weights) {
        free(coefficients); free(axis); free(next); free(weights); return false;
    }
    for (size_t n = 0; n <= count; ++n) {
        mpc_init2(coefficients[n], working); mpc_set_ui(coefficients[n], n == 0, MPC_RNDNN);
        mpc_init2(axis[n], working); mpc_init2(next[n], working); mpc_init2(weights[n], working);
    }
    mpc_t term, factor, weight, denominator, sum;
    mpc_init2(term, working); mpc_init2(factor, working); mpc_init2(weight, working);
    mpc_init2(denominator, working); mpc_init2(sum, working);
    bool ok = true;
    mpc_set_ui(weights[0], 1, MPC_RNDNN);
    for (size_t n = 1; ok && n <= count; ++n) {
        mpc_add_ui(factor, sources[0], n - 1, MPC_RNDNN);
        mpc_add_ui(denominator, sources[1], n - 1, MPC_RNDNN);
        ok = mpc_cmp_si(denominator, 0) != 0;
        if (ok) {
            mpc_mul(weights[n], weights[n - 1], factor, MPC_RNDNN);
            mpc_div(weights[n], weights[n], denominator, MPC_RNDNN);
        }
    }
    for (size_t k = 0; k < variables; ++k) {
        if (!mpc_cmp_si(sources[2 + 2 * k], 0) || !mpc_cmp_si(sources[3 + 2 * k], 0)) continue;
        mpc_set_ui(axis[0], 1, MPC_RNDNN);
        for (size_t n = 1; n <= count; ++n) {
            mpc_add_ui(factor, sources[2 + 2 * k], n - 1, MPC_RNDNN);
            mpc_mul(term, axis[n - 1], factor, MPC_RNDNN);
            mpc_mul(axis[n], term, sources[3 + 2 * k], MPC_RNDNN);
            mpc_div_ui(axis[n], axis[n], n, MPC_RNDNN);
        }
        if (!k) {
            for (size_t n = 0; n <= count; ++n) mpc_set(coefficients[n], axis[n], MPC_RNDNN);
            continue;
        }
        if (!ok) break;
        if (!packed_convolution(coefficients, axis, weights, count + 1, working, next)) {
            for (size_t n = 0; n <= count; ++n) {
                mpc_set_ui(next[n], 0, MPC_RNDNN);
                for (size_t j = 0; j <= n; ++j) {
                    mpc_mul(term, coefficients[n - j], axis[j], MPC_RNDNN);
                    mpc_add(next[n], next[n], term, MPC_RNDNN);
                }
            }
        }
        mpc_t *temporary = coefficients; coefficients = next; next = temporary;
    }
    mpc_set_ui(weight, 1, MPC_RNDNN); mpc_set_ui(sum, 1, MPC_RNDNN);
    for (size_t n = 1; ok && n <= count; ++n) {
        mpc_mul(term, weights[n], coefficients[n], MPC_RNDNN); mpc_add(sum, sum, term, MPC_RNDNN);
    }
    ok = ok && mpfr_number_p(mpc_realref(sum)) && mpfr_number_p(mpc_imagref(sum));
    if (ok) { mpfr_set(real, mpc_realref(sum), MPFR_RNDN); mpfr_set(imaginary, mpc_imagref(sum), MPFR_RNDN); }
    mpc_clear(term); mpc_clear(factor); mpc_clear(weight); mpc_clear(denominator); mpc_clear(sum);
    for (size_t n = 0; n <= count; ++n) {
        mpc_clear(coefficients[n]); mpc_clear(axis[n]); mpc_clear(next[n]); mpc_clear(weights[n]);
    }
    free(coefficients); free(axis); free(next); free(weights);
    return ok;
}

/* Rebuild independent reference inputs for every wider attempt; no native mathematical answer is used. */
bool test_appell_reference(const number_t *inputs, size_t variables, size_t working,
                           mpfr_ptr real, mpfr_ptr imaginary)
{
    if (!inputs || variables > 16 || working < 512 || working > 16384 || !real || !imaginary || real == imaginary)
        return false;
    mpc_t sources[34];
    size_t count = 2 + 2 * variables;
    for (size_t k = 0; k < count; ++k) mpc_init2(sources[k], working);
    bool ok = true;
    for (size_t k = 0; ok && k < count; ++k) ok = capture(inputs[k], sources[k]);
    size_t degree = ok ? terminating_degree(sources[0]) : SIZE_MAX, axes_degree = 0;
    bool axes_terminate = true;
    for (size_t k = 0; ok && k < variables; ++k) {
        size_t next = !mpc_cmp_si(sources[3 + 2 * k], 0) ? 0 : terminating_degree(sources[2 + 2 * k]);
        if (next == SIZE_MAX || axes_degree > 256 - next) axes_terminate = false;
        else axes_degree += next;
    }
    if (axes_terminate && axes_degree < degree) degree = axes_degree;
    if (ok && (!variables || !degree)) {
        mpfr_set_ui(real, 1, MPFR_RNDN); mpfr_set_zero(imaginary, 1);
    } else if (ok && degree == SIZE_MAX && !mpc_cmp(sources[0], sources[1])) {
        mpc_t value, base, exponent, term;
        mpc_init2(value, working); mpc_init2(base, working); mpc_init2(exponent, working); mpc_init2(term, working);
        mpc_set_ui(value, 1, MPC_RNDNN);
        for (size_t k = 0; k < variables; ++k) {
            mpc_ui_sub(base, 1, sources[3 + 2 * k], MPC_RNDNN);
            mpc_neg(exponent, sources[2 + 2 * k], MPC_RNDNN);
            mpc_pow(term, base, exponent, MPC_RNDNN); mpc_mul(value, value, term, MPC_RNDNN);
        }
        ok = mpfr_number_p(mpc_realref(value)) && mpfr_number_p(mpc_imagref(value));
        if (ok) { mpfr_set(real, mpc_realref(value), MPFR_RNDN);
                  mpfr_set(imaginary, mpc_imagref(value), MPFR_RNDN); }
        mpc_clear(value); mpc_clear(base); mpc_clear(exponent); mpc_clear(term);
    } else if (ok && variables == 2) {
        ok = convolution(sources, variables, degree, working, real, imaginary);
        if (!ok) ok = established(sources, working, real, imaginary);
    } else if (ok) ok = convolution(sources, variables, degree, working, real, imaginary);
    if (ok && real_conjugate_pair(inputs, sources, variables, working)) mpfr_set_zero(imaginary, 1);
    for (size_t k = 0; k < count; ++k) mpc_clear(sources[k]);
    return ok;
}

static size_t original_degree(number_t source, mpc_srcptr captured)
{
    return num_is_real(source) && num_is_integer(source) ? terminating_degree(captured) : SIZE_MAX;
}

static bool family_real_symmetry(unsigned family, const number_t *inputs, mpc_t *sources, size_t working)
{
    static const unsigned left[5][3] = {
        [2] = {1, 3, 5},
        [3] = {0, 2, 5},
        [4] = {2, 4, 0}
    };
    static const unsigned right[5][3] = {
        [2] = {2, 4, 6},
        [3] = {1, 3, 6},
        [4] = {3, 5, 0}
    };
    bool ok = family == 2 ? num_is_real(inputs[0]) : family == 3 ? num_is_real(inputs[4]) :
        num_is_real(inputs[0]) && num_is_real(inputs[1]);
    mpfr_t temporary;
    mpfr_init2(temporary, working);
    for (unsigned k = 0; ok && k < (family == 4 ? 2u : 3u); ++k) {
        unsigned a = left[family][k], b = right[family][k];
        ok = exact_stored_capture(inputs[a], sources[a], working) &&
             exact_stored_capture(inputs[b], sources[b], working) &&
             mpfr_equal_p(mpc_realref(sources[a]), mpc_realref(sources[b]));
        mpfr_neg(temporary, mpc_imagref(sources[a]), MPFR_RNDN);
        ok = ok && mpfr_equal_p(temporary, mpc_imagref(sources[b]));
    }
    mpfr_clear(temporary); return ok;
}

/* The retained extra768 decay bits dominate the selected at-most14-degree positive majorant. */
static bool family_reference_bounds(unsigned family, mpc_t *z, const size_t axis_degree[2], unsigned *half_bits)
{
    unsigned argument = family == 4 ? 4 : 5;
    mpfr_t x, y, a, b, temporary;
    mpfr_inits2(64, x, y, a, b, temporary, (mpfr_ptr)0);
    mpc_abs(x, z[argument], MPFR_RNDU); mpc_abs(y, z[argument + 1], MPFR_RNDU);
    if (!axis_degree[0]) mpfr_set_zero(x, 1);
    if (!axis_degree[1]) mpfr_set_zero(y, 1);
    bool ok = true;
    if (family == 3) {
        mpfr_set_ui(a, 0, MPFR_RNDN); mpfr_set_ui(b, 0, MPFR_RNDN);
        for (unsigned axis = 0; axis < 2; ++axis) {
            if (!axis_degree[axis]) continue;
            mpc_abs(temporary, z[axis], MPFR_RNDU); mpfr_add(a, a, temporary, MPFR_RNDU);
            mpc_abs(temporary, z[axis + 2], MPFR_RNDU); mpfr_add(b, b, temporary, MPFR_RNDU);
        }
        ok = mpfr_cmp_ui(mpc_realref(z[4]), 1) >= 0;
        mpfr_max(x, x, y, MPFR_RNDU);
    } else {
        mpc_abs(a, z[0], MPFR_RNDU); mpfr_set_ui(b, 0, MPFR_RNDN);
        if (family == 2) {
            for (unsigned axis = 0; axis < 2; ++axis) {
                if (!axis_degree[axis]) continue;
                mpc_abs(temporary, z[axis + 1], MPFR_RNDU); mpfr_add(b, b, temporary, MPFR_RNDU);
            }
            mpfr_add(x, x, y, MPFR_RNDU);
        } else {
            mpc_abs(b, z[1], MPFR_RNDU);
            mpfr_sqrt(x, x, MPFR_RNDU); mpfr_sqrt(y, y, MPFR_RNDU);
            mpfr_add(x, x, y, MPFR_RNDU); mpfr_sqr(x, x, MPFR_RNDU);
        }
        unsigned lower = family == 2 ? 3 : 2;
        for (unsigned axis = 0; axis < 2; ++axis)
            if (axis_degree[axis] && mpfr_cmp_ui(mpc_realref(z[lower + axis]), 1) < 0) ok = false;
    }
    ok = ok && mpfr_cmp_ui(a, 8) <= 0 && mpfr_cmp_ui(b, 8) <= 0 && mpfr_cmp_d(x, 0.5) <= 0;
    *half_bits = 2;
    if (mpfr_cmp_d(x, 0.25) <= 0) *half_bits = 4;
    else {
        mpfr_mul_ui(temporary, x, 3, MPFR_RNDU);
        if (mpfr_cmp_ui(temporary, 1) <= 0) *half_bits = 3;
    }
    mpfr_clears(x, y, a, b, temporary, (mpfr_ptr)0); return ok;
}

/* F3 deliberately uses unnormalised2F0 coefficients, independently of the candidate fallback's binomial weights. */
bool test_appell_family_reference(unsigned family, const number_t *inputs, size_t working,
                                   mpfr_ptr real, mpfr_ptr imaginary)
{
    if (family < 2 || family > 4 || !inputs || working < 512 || working > 16384 ||
        !real || !imaginary || real == imaginary) return false;
    unsigned count = family == 4 ? 6 : 7, argument = count - 2;
    mpc_t z[7];
    for (unsigned k = 0; k < count; ++k) mpc_init2(z[k], working);
    bool ok = true;
    for (unsigned k = 0; ok && k < count; ++k) ok = capture(inputs[k], z[k]);
    size_t degree = SIZE_MAX, axis_degree[2] = {SIZE_MAX, SIZE_MAX};
    if (ok && family != 3) degree = original_degree(inputs[0], z[0]);
    if (ok && family == 4) {
        size_t other = original_degree(inputs[1], z[1]);
        if (other < degree) degree = other;
    }
    for (unsigned axis = 0; ok && axis < 2; ++axis) {
        if (num_is_zero(inputs[argument + axis])) axis_degree[axis] = 0;
        else if (family != 4) {
            unsigned upper = family == 2 ? axis + 1 : axis;
            axis_degree[axis] = original_degree(inputs[upper], z[upper]);
            if (family == 3) {
                size_t other = original_degree(inputs[axis + 2], z[axis + 2]);
                if (other < axis_degree[axis]) axis_degree[axis] = other;
            }
        }
    }
    if (axis_degree[0] != SIZE_MAX && axis_degree[1] != SIZE_MAX && axis_degree[0] + axis_degree[1] < degree)
        degree = axis_degree[0] + axis_degree[1];
    unsigned half_bits = 4;
    if (ok && degree == SIZE_MAX) ok = family_reference_bounds(family, z, axis_degree, &half_bits);
    if (degree != SIZE_MAX && degree > 256) ok = false;
    /* The majorant is bounded by (n+7)^14*rho^n. At working<=16384, 384 extra
     * terms cover this polynomial and the geometric tail in every admitted band. */
    size_t limit = degree == SIZE_MAX ? (2 * working + half_bits - 1) / half_bits + 384 : degree;
    mpc_t *storage = ok ? calloc(4 * (limit + 1), sizeof(*storage)) : NULL;
    if (ok && !storage) ok = false;
    mpc_t *axis[2] = {storage, storage ? storage + limit + 1 : NULL};
    mpc_t *coefficients = storage ? storage + 2 * (limit + 1) : NULL;
    mpc_t *weights = storage ? storage + 3 * (limit + 1) : NULL;
    if (storage)
        for (size_t k = 0; k < 4 * (limit + 1); ++k) {
            mpc_init2(storage[k], working); mpc_set_ui(storage[k], 0, MPC_RNDNN);
        }
    mpc_t factor, denominator, term, coefficient, weight, sum;
    mpc_init2(factor, working); mpc_init2(denominator, working); mpc_init2(term, working);
    mpc_init2(coefficient, working); mpc_init2(weight, working); mpc_init2(sum, working);
    unsigned scale = 0;
    for (size_t n = 1; n < limit + 16; n *= 2) ++scale;
    long scaling = family == 3 ? -(long)scale : family == 4 ? 2 * (long)scale : (long)scale;
    for (unsigned which = 0; ok && which < 2; ++which) {
        mpc_set_ui(axis[which][0], 1, MPC_RNDNN);
        size_t end = axis_degree[which] < limit ? axis_degree[which] : limit;
        for (size_t n = 1; ok && n <= end; ++n) {
            mpc_mul(term, axis[which][n - 1], z[argument + which], MPC_RNDNN);
            if (family == 2 || family == 3) {
                unsigned upper = family == 2 ? which + 1 : which;
                mpc_add_ui(factor, z[upper], n - 1, MPC_RNDNN); mpc_mul(term, term, factor, MPC_RNDNN);
            }
            if (family == 3) {
                mpc_add_ui(factor, z[which + 2], n - 1, MPC_RNDNN); mpc_mul(term, term, factor, MPC_RNDNN);
            } else {
                unsigned lower = family == 2 ? 3 : 2;
                mpc_add_ui(denominator, z[lower + which], n - 1, MPC_RNDNN);
                ok = mpc_cmp_si(denominator, 0) != 0;
                if (ok) mpc_div(term, term, denominator, MPC_RNDNN);
            }
            if (ok) {
                mpc_div_ui(axis[which][n], term, n, MPC_RNDNN);
                mpc_mul_2si(axis[which][n], axis[which][n], scaling, MPC_RNDNN);
            }
        }
    }
    if (ok) mpc_set_ui(weights[0], 1, MPC_RNDNN);
    for (size_t n = 1; ok && n <= limit; ++n) {
        if (family == 3) {
            mpc_add_ui(denominator, z[4], n - 1, MPC_RNDNN); ok = mpc_cmp_si(denominator, 0) != 0;
            if (ok) mpc_div(weights[n], weights[n - 1], denominator, MPC_RNDNN);
        } else {
            mpc_add_ui(factor, z[0], n - 1, MPC_RNDNN); mpc_mul(weights[n], weights[n - 1], factor, MPC_RNDNN);
            if (family == 4) {
                mpc_add_ui(factor, z[1], n - 1, MPC_RNDNN); mpc_mul(weights[n], weights[n], factor, MPC_RNDNN);
            }
        }
        if (ok) mpc_div_2si(weights[n], weights[n], scaling, MPC_RNDNN);
    }
    if (ok && !packed_convolution(axis[0], axis[1], weights, limit + 1, working, coefficients)) {
        for (size_t n = 0; n <= limit; ++n) {
            mpc_set_ui(coefficients[n], 0, MPC_RNDNN);
            for (size_t m = 0; m <= n; ++m) {
                mpc_mul(term, axis[0][m], axis[1][n - m], MPC_RNDNN);
                mpc_add(coefficients[n], coefficients[n], term, MPC_RNDNN);
            }
        }
    }
    mpc_set_ui(sum, 1, MPC_RNDNN);
    for (size_t n = 1; ok && n <= limit; ++n) {
        mpc_mul(term, weights[n], coefficients[n], MPC_RNDNN); mpc_add(sum, sum, term, MPC_RNDNN);
    }
    ok = ok && mpfr_number_p(mpc_realref(sum)) && mpfr_number_p(mpc_imagref(sum));
    if (ok) {
        mpfr_set(real, mpc_realref(sum), MPFR_RNDN); mpfr_set(imaginary, mpc_imagref(sum), MPFR_RNDN);
        if (family_real_symmetry(family, inputs, z, working)) mpfr_set_zero(imaginary, 1);
    }
    mpc_clear(factor); mpc_clear(denominator); mpc_clear(term); mpc_clear(coefficient); mpc_clear(weight); mpc_clear(sum);
    if (storage) for (size_t k = 0; k < 4 * (limit + 1); ++k) mpc_clear(storage[k]);
    free(storage);
    for (unsigned k = 0; k < count; ++k) mpc_clear(z[k]);
    return ok;
}
