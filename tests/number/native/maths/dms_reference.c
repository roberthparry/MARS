/**
 * @file dms_reference.c
 * @brief Independent exact-rational and widened MPFR reference for sexagesimal presentation.
 *
 * Source bits are captured through ordinary public fixture helpers. Exact degree halfway cases stay
 * rational; named values and radian conversion use separately widened reference arithmetic. Rendering
 * splits whole seconds before decimal fractions, independently of the candidate's component division.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gmp.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "dms_reference.h"

static string_t *reference_components(mpz_srcptr total, mpz_srcptr power, int places, bool negative)
{
    mpz_t whole, fraction, degrees;
    mpz_inits(whole, fraction, degrees, NULL);
    mpz_fdiv_qr(whole, fraction, total, power);
    unsigned remainder = (unsigned)mpz_fdiv_q_ui(degrees, whole, 3600);
    char *prefix = NULL;
    int bytes = gmp_asprintf(&prefix, "%s%Zd°%02u′%02u", negative ? "-" : "", degrees, remainder / 60, remainder % 60);
    string_t *result = bytes >= 0 ? string_new_with(prefix) : NULL;
    free(prefix);
    if (result && places > 0 && mpz_sgn(fraction)) {
        char *digits = mpz_get_str(NULL, 10, fraction);
        char *padded = calloc((size_t)places + 1, 1);
        if (!digits || !padded) { string_free(result); result = NULL; }
        else {
            memset(padded, '0', (size_t)places);
            size_t count = strlen(digits), length = (size_t)places;
            memcpy(padded + length - count, digits, count);
            while (length && padded[length - 1] == '0') --length;
            if (string_append_char(result, '.') || string_append_chars(result, padded, length)) {
                string_free(result); result = NULL;
            }
        }
        free(digits); free(padded);
    }
    if (result && string_append_cstr(result, "″")) { string_free(result); result = NULL; }
    mpz_clears(whole, fraction, degrees, NULL);
    return result;
}

static void exact_arcseconds(mpz_ptr result, mpq_srcptr source, mpz_srcptr power)
{
    mpz_t numerator, remainder;
    mpz_inits(numerator, remainder, NULL);
    mpz_abs(numerator, mpq_numref(source));
    mpz_mul_ui(numerator, numerator, 3600);
    mpz_mul(numerator, numerator, power);
    mpz_tdiv_qr(result, remainder, numerator, mpq_denref(source));
    mpz_mul_2exp(remainder, remainder, 1);
    if (mpz_cmp(remainder, mpq_denref(source)) >= 0) mpz_add_ui(result, result, 1);
    mpz_clears(numerator, remainder, NULL);
}

/* Reference arithmetic and output ownership remain wholly outside the candidate numerical archive. */
string_t *test_dms_reference(number2_t source, const char *named_real, bool radians, int places, size_t extra)
{
    if (!num2_is_valid(source) || !num2_is_real(source) || places < -1 || places > 100000 || extra < 256) {
        errno = EINVAL; return NULL;
    }
    size_t bits = num2_get_effective_prec_bits(source), defaults = num2_get_default_prec_bits();
    if (bits < defaults) bits = defaults;
    if (places < 0) {
        size_t digits = (size_t)floorl((long double)bits * 0.301029995663981195213738894724493027L);
        places = digits > 6 ? (int)(digits - 6) : 0;
        if (places > 100000) places = 100000;
    }
    number2_t real = num2_real_part(source);
    bool negative = num2_sign(real) < 0 || (num2_is_zero(real) && signbit(num2_to_double(real)));
    mpq_t captured;
    mpq_init(captured);
    bool ok = named_real || test_num2_to_q(real, captured);
    mpz_t power, total;
    mpz_inits(power, total, NULL);
    mpz_ui_pow_ui(power, 10, (unsigned)places);
    if (ok && !radians && !named_real) exact_arcseconds(total, captured, power);
    else if (ok) {
        long exponent = num2_get_exponent2(real);
        size_t positive_exponent = exponent > 0 ? (size_t)exponent : 0;
        size_t working = bits + positive_exponent + (size_t)(places + 16) * 4 + extra;
        if (working > 4194304) { errno = EOVERFLOW; ok = false; }
        else {
            mpfr_t value, pi;
            mpfr_init2(value, (mpfr_prec_t)working); mpfr_init2(pi, (mpfr_prec_t)working);
            if (!named_real) mpfr_set_q(value, captured, MPFR_RNDN);
            else if (!strcmp(named_real, "π")) mpfr_const_pi(value, MPFR_RNDN);
            else if (!strcmp(named_real, "e")) { mpfr_set_ui(value, 1, MPFR_RNDN); mpfr_exp(value, value, MPFR_RNDN); }
            else { errno = EINVAL; ok = false; }
            if (ok) {
                mpfr_abs(value, value, MPFR_RNDN);
                mpfr_mul_ui(value, value, radians ? 648000 : 3600, MPFR_RNDN);
                mpfr_mul_z(value, value, power, MPFR_RNDN);
                if (radians) { mpfr_const_pi(pi, MPFR_RNDN); mpfr_div(value, value, pi, MPFR_RNDN); }
                mpfr_round(value, value);
                mpfr_get_z(total, value, MPFR_RNDN);
            }
            mpfr_clear(value); mpfr_clear(pi);
        }
    }
    string_t *result = ok ? reference_components(total, power, places, negative) : NULL;
    mpz_clears(power, total, NULL); mpq_clear(captured); num2_destroy(&real);
    return result;
}
