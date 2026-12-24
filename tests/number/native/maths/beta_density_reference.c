/**
 * @file beta_density_reference.c
 * @brief Independent MPFR beta-density compositions with exact endpoint distances and widened shapes.
 *
 * Exact rational subtraction supplies the smaller endpoint distance before MPFR conversion. Shape
 * source widths enlarge working precision so an exact near-integer parameter cannot silently become
 * an integer. MPFR log-Gamma values provide the general normalisation; the exact one-shape recurrence
 * supplies an independent stable identity when one shape is one. No candidate output or native
 * coefficient enters these test-only references, and every temporary reference owner is released.
 */
#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <gmp.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "beta_density_reference.h"

static bool named_irrational(number2_t source)
{
    return num2_constant_name(source) && !num2_is_exact(source);
}

static bool capture(number2_t source, mpfr_ptr output)
{
    const char *name = num2_constant_name(source);
    /* This bounded fixture vocabulary selects independent definitions, never native digits. */
    if (name && !strcmp(name, "π")) {
        mpfr_const_pi(output, MPFR_RNDN);
        return true;
    }
    if (name && !strcmp(name, "e")) {
        mpfr_set_ui(output, 1, MPFR_RNDN);
        mpfr_exp(output, output, MPFR_RNDN);
        return true;
    }
    if (name && !strcmp(name, "ln(2)")) {
        mpfr_const_log2(output, MPFR_RNDN);
        return true;
    }
    return !named_irrational(source) && test_num2_real_to_mpfr(source, output);
}

static size_t source_width(number2_t source)
{
    if (named_irrational(source))
        return 0;
    mpq_t exact;
    mpq_init(exact);
    size_t width = 0;
    if (test_num2_to_q(source, exact)) {
        size_t numerator = mpz_sizeinbase(mpq_numref(exact), 2);
        size_t denominator = mpz_sizeinbase(mpq_denref(exact), 2);
        width = numerator > denominator ? numerator : denominator;
    }
    mpq_clear(exact);
    return width;
}

/* Keep a tiny1-x in rational storage instead of subtracting a rounded MPFR coordinate from one. */
static bool endpoint(number2_t source, mpfr_ptr value, bool *mirrored)
{
    mpq_t exact, opposite;
    mpq_inits(exact, opposite, NULL);
    bool captured = !named_irrational(source) && test_num2_to_q(source, exact), valid = false;
    if (captured) {
        if (mpq_sgn(exact) > 0 && mpq_cmp_ui(exact, 1, 1) < 0) {
            *mirrored = mpq_cmp_ui(exact, 1, 2) > 0;
            if (*mirrored) {
                mpq_set_ui(opposite, 1, 1);
                mpq_sub(opposite, opposite, exact);
            }
            mpfr_set_q(value, *mirrored ? opposite : exact, MPFR_RNDN);
            valid = true;
        }
    } else if (capture(source, value) && mpfr_sgn(value) > 0 && mpfr_cmp_ui(value, 1) < 0) {
        *mirrored = mpfr_cmp_d(value, .5) > 0;
        if (*mirrored)
            mpfr_ui_sub(value, 1, value, MPFR_RNDN);
        valid = true;
    }
    mpq_clears(exact, opposite, NULL);
    return valid;
}

/* Integer shapes make the density a rational polynomial: settle exact halfway results before logs. */
static int polynomial(const number2_t sources[3], bool logarithmic, size_t guard, mpfr_ptr output)
{
    mpq_t x, a, b, complement, result, power, delta;
    mpq_inits(x, a, b, complement, result, power, delta, NULL);
    bool valid = !named_irrational(sources[0]) && !named_irrational(sources[1]) &&
        !named_irrational(sources[2]) && test_num2_to_q(sources[0], x) && test_num2_to_q(sources[1], a) &&
        test_num2_to_q(sources[2], b) && mpq_sgn(x) > 0 && mpq_cmp_ui(x, 1, 1) < 0 &&
        mpz_cmp_ui(mpq_denref(a), 1) == 0 && mpz_cmp_ui(mpq_denref(b), 1) == 0 &&
        mpq_sgn(a) > 0 && mpq_sgn(b) > 0 && mpq_cmp_ui(a, 64, 1) <= 0 && mpq_cmp_ui(b, 64, 1) <= 0;
    int status = 0;
    if (!valid)
        goto finish;
    unsigned long first = mpz_get_ui(mpq_numref(a)), second = mpz_get_ui(mpq_numref(b));
    mpq_set_ui(complement, 1, 1);
    mpq_sub(complement, complement, x);
    mpz_bin_uiui(mpq_numref(result), first + second - 2, first - 1);
    mpz_mul_ui(mpq_numref(result), mpq_numref(result), first + second - 1);
    mpz_set_ui(mpq_denref(result), 1);
    mpz_pow_ui(mpq_numref(power), mpq_numref(x), first - 1);
    mpz_pow_ui(mpq_denref(power), mpq_denref(x), first - 1);
    mpq_mul(result, result, power);
    mpz_pow_ui(mpq_numref(power), mpq_numref(complement), second - 1);
    mpz_pow_ui(mpq_denref(power), mpq_denref(complement), second - 1);
    mpq_mul(result, result, power);
    if (!logarithmic) {
        mpfr_set_q(output, result, MPFR_RNDN);
        status = 1;
    } else {
        bool one_plus = mpq_cmp_ui(result, 1, 2) >= 0 && mpq_cmp_ui(result, 2, 1) <= 0;
        if (one_plus) {
            mpq_set_ui(delta, 1, 1);
            mpq_sub(delta, result, delta);
        }
        mpfr_t lower, upper, rounded_lower, rounded_upper;
        mpfr_inits2(mpfr_get_prec(output), rounded_lower, rounded_upper, (mpfr_ptr)0);
        mpfr_inits2(mpfr_get_prec(output) + (mpfr_prec_t)guard, lower, upper, (mpfr_ptr)0);
        status = -1;
        for (size_t extra = guard; extra <= 65536; extra *= 2) {
            size_t working = (size_t)mpfr_get_prec(output) + extra;
            if (working > 131072)
                break;
            mpfr_set_prec(lower, (mpfr_prec_t)working);
            mpfr_set_prec(upper, (mpfr_prec_t)working);
            mpfr_set_q(lower, one_plus ? delta : result, MPFR_RNDD);
            mpfr_set_q(upper, one_plus ? delta : result, MPFR_RNDU);
            if (one_plus) {
                mpfr_log1p(rounded_lower, lower, MPFR_RNDN);
                mpfr_log1p(rounded_upper, upper, MPFR_RNDN);
            } else {
                mpfr_log(rounded_lower, lower, MPFR_RNDN);
                mpfr_log(rounded_upper, upper, MPFR_RNDN);
            }
            if (mpfr_equal_p(rounded_lower, rounded_upper)) {
                mpfr_set(output, rounded_lower, MPFR_RNDN);
                status = 1;
                break;
            }
        }
        mpfr_clears(lower, upper, rounded_lower, rounded_upper, (mpfr_ptr)0);
    }
finish:
    mpq_clears(x, a, b, complement, result, power, delta, NULL);
    return status;
}

/* References remain ordinary developer code, with no retained numerical or source ownership. */
bool test_beta_density_reference(const number2_t sources[3], bool logarithmic, size_t guard, mpfr_ptr output)
{
    if (!sources || !output || !guard || guard > 65536 ||
        (size_t)mpfr_get_prec(output) > 131072 - guard)
        return false;
    int exact = polynomial(sources, logarithmic, guard, output);
    if (exact)
        return exact > 0;
    size_t precision = (size_t)mpfr_get_prec(output), width = source_width(sources[1]);
    size_t right = source_width(sources[2]);
    if (right > width)
        width = right;
    mpq_t coordinate;
    mpq_init(coordinate);
    if (!named_irrational(sources[0]) && test_num2_to_q(sources[0], coordinate) && mpq_cmp_ui(coordinate, 1, 4) >= 0 &&
        mpq_cmp_ui(coordinate, 3, 4) <= 0) {
        size_t central = source_width(sources[0]);
        if (central > width)
            width = central;
    }
    mpq_clear(coordinate);
    if (guard > SIZE_MAX - precision || width > SIZE_MAX - precision - guard ||
        precision + guard + width > 131072)
        return false;
    size_t working = precision + guard + width;
    mpfr_t x, a, b, sum, log_small, log_large, normalisation, first, second, result;
    mpfr_inits2((mpfr_prec_t)working, x, a, b, sum, log_small, log_large,
                normalisation, first, second, result, (mpfr_ptr)0);
    bool mirrored = false, valid = endpoint(sources[0], x, &mirrored) &&
        capture(sources[1], a) && capture(sources[2], b) && mpfr_sgn(a) > 0 && mpfr_sgn(b) > 0;
    if (!valid)
        goto finish;
    mpfr_log(log_small, x, MPFR_RNDN);
    mpfr_neg(x, x, MPFR_RNDN);
    mpfr_log1p(log_large, x, MPFR_RNDN);
    if (mpfr_cmp_ui(a, 1) == 0 || mpfr_cmp_ui(b, 1) == 0) {
        mpfr_log(normalisation, mpfr_cmp_ui(a, 1) == 0 ? b : a, MPFR_RNDN);
        mpfr_neg(normalisation, normalisation, MPFR_RNDN);
    } else {
        mpfr_add(sum, a, b, MPFR_RNDN);
        mpfr_lngamma(first, a, MPFR_RNDN);
        mpfr_lngamma(second, b, MPFR_RNDN);
        mpfr_add(normalisation, first, second, MPFR_RNDN);
        mpfr_lngamma(result, sum, MPFR_RNDN);
        mpfr_sub(normalisation, normalisation, result, MPFR_RNDN);
    }
    mpfr_sub_ui(a, a, 1, MPFR_RNDN);
    mpfr_sub_ui(b, b, 1, MPFR_RNDN);
    mpfr_mul(first, mirrored ? b : a, log_small, MPFR_RNDN);
    mpfr_mul(second, mirrored ? a : b, log_large, MPFR_RNDN);
    mpfr_add(result, first, second, MPFR_RNDN);
    mpfr_sub(result, result, normalisation, MPFR_RNDN);
    if (!logarithmic)
        mpfr_exp(result, result, MPFR_RNDN);
    valid = mpfr_number_p(result);
    if (valid)
        mpfr_set(output, result, MPFR_RNDN);
finish:
    mpfr_clears(x, a, b, sum, log_small, log_large, normalisation, first, second, result, (mpfr_ptr)0);
    return valid;
}
