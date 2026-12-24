/**
 * @file lommel_reference.c
 * @brief Read-only Lommel input triples and independent widened MPC inhomogeneous-series references.
 *
 * Original exact ratios, captured dyadics and supported immortal constants enter the reference
 * independently. The direct recurrence differs from the candidate's normalised hypergeometric route.
 * This developer support is linked only into mathematical tests and benchmarks.
 */
#include <math.h>
#include <sqlite3.h>
#include <string.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "lommel_reference.h"

static number2_t operand(const char *real_text, const char *imaginary_text)
{
    number2_t real = {0};
    if (real_text[0] == '@') num2_constant_value(real_text + 1, &real);
    else real = num2_create_from_string(real_text);
    if (!imaginary_text) return real;
    number2_t imaginary = num2_create_from_string(imaginary_text);
    number2_t result = num2_is_valid(real) && num2_is_valid(imaginary) ?
                       num2_create_from_parts(real, imaginary) : (number2_t){0};
    num2_destroy(&real); num2_destroy(&imaginary);
    return result;
}

/* Catalogue access supplies original values without creating or updating persistent storage. */
bool test_lommel_fixture_load(unsigned id, lommel_fixture_t *fixture)
{
    if (!id || !fixture) return false;
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    bool ok = sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
              sqlite3_prepare_v2(database, "SELECT precision,mu_real,mu_imaginary,nu_real,nu_imaginary,"
                                "argument_real,argument_imaginary,domain_error FROM lommel_case WHERE id=?1",
                                -1, &row, NULL) == SQLITE_OK && sqlite3_bind_int64(row, 1, id) == SQLITE_OK &&
              sqlite3_step(row) == SQLITE_ROW;
    if (ok) {
        fixture->id = id;
        fixture->precision = (size_t)sqlite3_column_int64(row, 0);
        fixture->domain_error = sqlite3_column_int(row, 7) != 0;
        ok = !num2_set_default_prec_bits(fixture->precision);
        for (unsigned i = 0; i < 3 && ok; ++i) {
            fixture->cartesian[i] = sqlite3_column_type(row, 2 * i + 2) != SQLITE_NULL;
            fixture->source[i] = operand((const char *)sqlite3_column_text(row, 2 * i + 1),
                                        (const char *)sqlite3_column_text(row, 2 * i + 2));
            ok = num2_is_valid(fixture->source[i]);
        }
    }
    sqlite3_finalize(row); sqlite3_close(database);
    if (!ok) for (unsigned i = 0; i < 3; ++i) num2_destroy(fixture->source + i);
    return ok;
}

static bool real_capture(number2_t source, mpfr_ptr output)
{
    const char *name = num2_constant_name(source);
    if (name && !strcmp(name, "π")) { mpfr_const_pi(output, MPFR_RNDN); return true; }
    if (name && !strcmp(name, "e")) {
        mpfr_set_ui(output, 1, MPFR_RNDN); mpfr_exp(output, output, MPFR_RNDN); return true;
    }
    return test_num2_real_to_mpfr(source, output);
}

/* Numerical source conversion is independent of native special-function work. */
bool test_lommel_capture(number2_t source, mpc_ptr output)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    bool ok = real_capture(real, mpc_realref(output)) && real_capture(imaginary, mpc_imagref(output));
    num2_destroy(&real); num2_destroy(&imaginary);
    return ok;
}

/* The principal real-power cut is |z|^a*(cospi(a) +/- i*sinpi(a)). Construct it explicitly:
 * the installed MPC power shortcut maps (-1-0i)^(3/2) to -i, losing its lower-bank sign.
 * MPFR's exact half-integral phase zeros also avoid spurious residual coordinates in the oracle. */
static void principal_power(mpc_ptr output, mpc_srcptr source, mpc_srcptr exponent)
{
    if (mpfr_zero_p(mpc_imagref(source)) && mpfr_sgn(mpc_realref(source)) < 0 &&
        mpfr_zero_p(mpc_imagref(exponent))) {
        mpfr_t radius;
        mpfr_init2(radius, mpfr_get_prec(mpc_realref(output)));
        mpfr_abs(radius, mpc_realref(source), MPFR_RNDN);
        mpfr_pow(radius, radius, mpc_realref(exponent), MPFR_RNDN);
        mpfr_cospi(mpc_realref(output), mpc_realref(exponent), MPFR_RNDN);
        mpfr_sinpi(mpc_imagref(output), mpc_realref(exponent), MPFR_RNDN);
        mpfr_mul(mpc_realref(output), mpc_realref(output), radius, MPFR_RNDN);
        mpfr_mul(mpc_imagref(output), mpc_imagref(output), radius, MPFR_RNDN);
        if (mpfr_signbit(mpc_imagref(source))) mpfr_neg(mpc_imagref(output), mpc_imagref(output), MPFR_RNDN);
        mpfr_clear(radius);
    } else mpc_pow(output, source, exponent, MPC_RNDNN);
}

/* Direct cylinder coefficients provide a separately widened reference for principal Lommel s. */
bool test_lommel_reference(const number2_t *source, size_t guard, mpc_ptr output)
{
    size_t target = output ? (size_t)mpfr_get_prec(mpc_realref(output)) : 0;
    if (!source || !target || !guard || guard > 32768 || target + guard > 130000) return false;
    number2_t real_z = num2_real_part(source[2]), imaginary_z = num2_imag_part(source[2]);
    double magnitude = fabs(num2_to_double(real_z)) + fabs(num2_to_double(imaginary_z));
    num2_destroy(&real_z); num2_destroy(&imaginary_z);
    if (!isfinite(magnitude) || magnitude > 2000) return false;
    size_t working = target + guard + 64 + (size_t)(4 * magnitude);
    if (working > 131072) return false;
    mpc_t mu, nu, z, square, shifted, exponent, denominator, factor, term, sum, result;
    mpc_init2(mu, working); mpc_init2(nu, working); mpc_init2(z, working); mpc_init2(square, working);
    mpc_init2(shifted, working); mpc_init2(exponent, working); mpc_init2(denominator, working);
    mpc_init2(factor, working); mpc_init2(term, working); mpc_init2(sum, working); mpc_init2(result, working);
    mpfr_t norm, bound, threshold;
    mpfr_inits2(working, norm, bound, threshold, (mpfr_ptr)0);
    bool ok = test_lommel_capture(source[0], mu) && test_lommel_capture(source[1], nu) &&
              test_lommel_capture(source[2], z), completed = false;
    if (ok) {
        mpc_add_ui(exponent, mu, 1, MPC_RNDNN);
        mpc_sqr(denominator, exponent, MPC_RNDNN);
        mpc_sqr(factor, nu, MPC_RNDNN);
        mpc_sub(denominator, denominator, factor, MPC_RNDNN);
        ok = mpfr_number_p(mpc_realref(denominator)) && mpc_cmp_si(denominator, 0);
    }
    if (ok && !mpc_cmp_si(z, 0)) {
        if (mpfr_sgn(mpc_realref(exponent)) > 0) { mpc_set_ui(result, 0, MPC_RNDNN); completed = true; }
        else if (!mpc_cmp_si(exponent, 0)) {
            mpc_ui_div(result, 1, denominator, MPC_RNDNN); completed = true;
        }
    } else if (ok) {
        principal_power(term, z, exponent);
        mpc_div(term, term, denominator, MPC_RNDNN);
        mpc_set(sum, term, MPC_RNDNN);
        mpc_sqr(square, z, MPC_RNDNN);
        for (unsigned long k = 1; k <= 50000; ++k) {
            mpc_add_ui(shifted, exponent, 2 * k, MPC_RNDNN);
            mpc_sqr(denominator, shifted, MPC_RNDNN);
            mpc_sub(denominator, denominator, factor, MPC_RNDNN);
            if (!mpc_cmp_si(denominator, 0)) { ok = false; break; }
            mpc_mul(term, term, square, MPC_RNDNN);
            mpc_div(term, term, denominator, MPC_RNDNN);
            mpc_neg(term, term, MPC_RNDNN);
            mpc_add(sum, sum, term, MPC_RNDNN);
            mpc_norm(norm, term, MPFR_RNDU); mpc_norm(bound, sum, MPFR_RNDD);
            if (mpfr_cmp_ui(bound, 1) < 0) mpfr_set_ui(bound, 1, MPFR_RNDN);
            mpfr_mul_2si(threshold, bound, -(long)(2 * working - 32), MPFR_RNDD);
            if (k > 32 && mpfr_number_p(norm) && mpfr_lessequal_p(norm, threshold)) {
                mpc_set(result, sum, MPC_RNDNN); completed = true; break;
            }
            if (!mpfr_number_p(norm)) { ok = false; break; }
        }
    }
    ok = ok && completed && mpfr_number_p(mpc_realref(result)) && mpfr_number_p(mpc_imagref(result));
    if (ok) mpc_set(output, result, MPC_RNDNN);
    mpc_clear(mu); mpc_clear(nu); mpc_clear(z); mpc_clear(square); mpc_clear(shifted); mpc_clear(exponent);
    mpc_clear(denominator); mpc_clear(factor); mpc_clear(term); mpc_clear(sum); mpc_clear(result);
    mpfr_clears(norm, bound, threshold, (mpfr_ptr)0);
    return ok;
}
