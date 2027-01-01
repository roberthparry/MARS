/**
 * @file qdigamma_reference.c
 * @brief Persistent q-digamma pairs with independent Lambert-series and ordinary-digamma references.
 *
 * The native candidate never enters this developer reference. Original rationals, stored dyadics and
 * named identities are imported independently before a widened result is rounded to the requested budget.
 */
#include <math.h>
#include <gmp.h>
#include <sqlite3.h>
#include <string.h>

#include "number-t.h"
#include "test_numeric_reference.h"
#include "polygamma_complex_reference.h"
#include "qdigamma_reference.h"

static number_t operand(const char *text, bool cartesian, const char *imaginary_text)
{
    number_t value = {0};
    if (*text == '@') num_constant_value(text + 1, &value);
    else value = num_create_from_string(text);
    if (!cartesian && !imaginary_text) return value;
    number_t imaginary = imaginary_text ? num_create_from_string(imaginary_text) : num_clone(NUM_ZERO);
    number_t result = num_is_valid(value) && num_is_valid(imaginary) ?
        num_create_from_parts(value, imaginary) : (number_t){0};
    num_destroy(&value); num_destroy(&imaginary);
    return result;
}

/* Catalogue loading never creates, synchronises or changes persistent test storage. */
bool test_qdigamma_fixture_load(unsigned id, test_qdigamma_fixture_t *fixture)
{
    if (!id || !fixture) return false;
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    test_qdigamma_fixture_t result = {.id = id};
    bool ok = sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(database, "SELECT c.precision,c.q,c.z,c.q_cartesian,c.z_cartesian,c.domain_error,"
                          "a.imaginary,b.imaginary,u.binary_offset,v.binary_offset FROM qdigamma_case c "
                          "LEFT JOIN qdigamma_coordinate a ON a.case_id=c.id AND a.operand=0 "
                          "LEFT JOIN qdigamma_coordinate b ON b.case_id=c.id AND b.operand=1 "
                          "LEFT JOIN qdigamma_source_adjustment u ON u.case_id=c.id AND u.operand=0 "
                          "LEFT JOIN qdigamma_source_adjustment v ON v.case_id=c.id AND v.operand=1 WHERE c.id=?1",
                          -1, &row, NULL) == SQLITE_OK &&
        sqlite3_bind_int64(row, 1, id) == SQLITE_OK && sqlite3_step(row) == SQLITE_ROW;
    if (ok) {
        result.precision = (size_t)sqlite3_column_int64(row, 0);
        result.domain_error = sqlite3_column_int(row, 5) != 0;
        ok = !num_set_default_prec_bits(result.precision);
        for (unsigned i = 0; i < 2 && ok; ++i) {
            const char *imaginary = (const char *)sqlite3_column_text(row, (int)i + 6);
            result.cartesian[i] = imaginary || sqlite3_column_int(row, (int)i + 3) != 0;
            result.source[i] = operand((const char *)sqlite3_column_text(row, (int)i + 1), result.cartesian[i], imaginary);
            ok = num_is_valid(result.source[i]);
            if (ok && sqlite3_column_type(row, (int)i + 8) != SQLITE_NULL) {
                sqlite3_int64 shift = sqlite3_column_int64(row, (int)i + 8);
                ok = shift >= -10000 && shift <= 10000;
                if (ok) {
                    number_t power = num_ldexp(NUM_ONE, (int)shift);
                    number_t adjusted = num_is_valid(power) ? num_add(result.source[i], power) : (number_t){0};
                    num_destroy(&power); num_destroy(result.source + i);
                    result.source[i] = adjusted;
                    ok = num_is_valid(adjusted);
                }
            }
        }
    }
    sqlite3_finalize(row); sqlite3_close(database);
    if (ok) *fixture = result;
    else for (unsigned i = 0; i < 2; ++i) num_destroy(result.source + i);
    return ok;
}

/* Coordinates retain independent real-only storage rather than passing through decimal text. */
bool test_qdigamma_complex_capture(number_t source, mpc_ptr output)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    bool ok = test_qdigamma_capture(real, mpc_realref(output)) &&
              test_qdigamma_capture(imaginary, mpc_imagref(output));
    num_destroy(&real); num_destroy(&imaginary);
    return ok;
}

/* Mathematical named identities regenerate independently of candidate precision snapshots. */
bool test_qdigamma_capture(number_t source, mpfr_ptr output)
{
    number_t real = num_real_part(source);
    const char *name = num_constant_name(real);
    bool ok = true;
    if (name && !strcmp(name, "π")) mpfr_const_pi(output, MPFR_RNDN);
    else if (name && !strcmp(name, "G")) mpfr_const_catalan(output, MPFR_RNDN);
    else if (name && !strcmp(name, "ln(2)")) mpfr_const_log2(output, MPFR_RNDN);
    else if (name && !strcmp(name, "√2")) mpfr_sqrt_ui(output, 2, MPFR_RNDN);
    else if (name && !strcmp(name, "e")) {
        mpfr_set_ui(output, 1, MPFR_RNDN); mpfr_exp(output, output, MPFR_RNDN);
    } else ok = test_num_real_to_mpfr(real, output);
    num_destroy(&real);
    return ok;
}

/* Original ordinary dyadics and exact ratios are shifted as independent rationals before capture. */
static bool original_shift(number_t source, long numerator, unsigned denominator, mpfr_ptr output)
{
    number_t real = num_real_part(source);
    bool ok = num_is_valid(real);
    if (ok && num_constant_name(real)) {
        ok = test_qdigamma_capture(real, output);
        if (ok) mpfr_sub_d(output, output, (double)numerator / denominator, MPFR_RNDN);
    } else if (ok) {
        mpq_t value, offset;
        mpq_inits(value, offset, NULL);
        ok = test_num_to_q(real, value);
        if (ok) {
            mpq_set_si(offset, numerator, denominator); mpq_sub(value, value, offset);
            mpfr_set_q(output, value, MPFR_RNDN);
        }
        mpq_clears(value, offset, NULL);
    }
    num_destroy(&real);
    return ok;
}

/* Small Cartesian q retains its exact quadratic norm correction before taking a logarithm. */
static void complex_log_one_minus(mpc_ptr output, mpc_srcptr q)
{
    mpfr_t magnitude, u, v, w;
    mpfr_inits2(mpc_get_prec(output), magnitude, u, v, w, (mpfr_ptr)0);
    mpc_abs(magnitude, q, MPFR_RNDN);
    if (mpfr_cmp_d(magnitude, .5) < 0) {
        mpfr_sqr(u, mpc_realref(q), MPFR_RNDN); mpfr_sqr(v, mpc_imagref(q), MPFR_RNDN);
        mpfr_add(u, u, v, MPFR_RNDN); mpfr_mul_2ui(v, mpc_realref(q), 1, MPFR_RNDN);
        mpfr_sub(u, u, v, MPFR_RNDN); mpfr_log1p(mpc_realref(output), u, MPFR_RNDN);
        mpfr_div_2ui(mpc_realref(output), mpc_realref(output), 1, MPFR_RNDN);
        mpfr_ui_sub(v, 1, mpc_realref(q), MPFR_RNDN); mpfr_neg(w, mpc_imagref(q), MPFR_RNDN);
        mpfr_atan2(mpc_imagref(output), w, v, MPFR_RNDN);
    } else {
        mpc_ui_sub(output, 1, q, MPC_RNDNN); mpc_log(output, output, MPC_RNDNN);
    }
    mpfr_clears(magnitude, u, v, w, (mpfr_ptr)0);
}

/* Shift until |q^z|<3/4, then sum the independently widened MPC Lambert series. */
bool test_qdigamma_pair_reference(const number_t sources[2], size_t guard, mpc_ptr output)
{
    if (num_is_real(sources[0]) && num_is_exact(sources[0]) && num_eq(sources[0], NUM_ONE) &&
        !num_is_real(sources[1]))
        return test_polygamma_complex_reference(sources[1], 0, guard < 128 ? 128 : guard, output);
    if (num_is_real(sources[0]) && num_is_real(sources[1])) {
        mpfr_set_zero(mpc_imagref(output), 1);
        return test_qdigamma_reference(sources, guard, mpc_realref(output));
    }
    size_t precision = (size_t)mpfr_get_prec(mpc_realref(output)) + guard;
    if (!guard || precision > 131000) return false;
    mpc_t q, z, logarithm, original_log, step, power, qpower, denominator, term, sum, scratch, shifted;
    mpc_init2(q, precision); mpc_init2(z, precision); mpc_init2(logarithm, precision);
    mpc_init2(original_log, precision); mpc_init2(step, precision); mpc_init2(power, precision);
    mpc_init2(qpower, precision); mpc_init2(denominator, precision); mpc_init2(term, precision);
    mpc_init2(sum, precision); mpc_init2(scratch, precision); mpc_init2(shifted, precision);
    mpfr_t magnitude, term_size, sum_size;
    mpfr_inits2(precision, magnitude, term_size, sum_size, (mpfr_ptr)0);
    bool ok = test_qdigamma_complex_capture(sources[0], q) && test_qdigamma_complex_capture(sources[1], z);
    if (!ok) goto finish;
    mpc_log(original_log, q, MPC_RNDNN); mpc_abs(magnitude, q, MPFR_RNDN);
    bool reciprocal = mpfr_cmp_ui(magnitude, 1) > 0;
    if (reciprocal) mpc_ui_div(q, 1, q, MPC_RNDNN);
    mpc_abs(magnitude, q, MPFR_RNDN);
    if (mpfr_sgn(magnitude) <= 0 || mpfr_cmp_ui(magnitude, 1) >= 0) { ok = false; goto finish; }
    mpc_log(logarithm, q, MPC_RNDNN);
    mpc_set(shifted, z, MPC_RNDNN);
    unsigned shifts = 0;
    for (;;) {
        mpc_mul(scratch, logarithm, shifted, MPC_RNDNN); mpc_exp(step, scratch, MPC_RNDNN);
        mpc_abs(magnitude, step, MPFR_RNDN);
        if (mpfr_cmp_d(magnitude, .75) < 0) break;
        if (++shifts > 1024) { ok = false; goto finish; }
        mpc_add_ui(shifted, shifted, 1, MPC_RNDNN);
    }
    complex_log_one_minus(sum, q); mpc_neg(sum, sum, MPC_RNDNN);
    mpc_set(power, step, MPC_RNDNN); mpc_set(qpower, q, MPC_RNDNN);
    bool done = false;
    for (unsigned k = 1; k < 100000; ++k) {
        mpc_ui_sub(denominator, 1, qpower, MPC_RNDNN);
        mpc_div(term, power, denominator, MPC_RNDNN); mpc_mul(term, term, logarithm, MPC_RNDNN);
        mpc_add(sum, sum, term, MPC_RNDNN);
        mpc_abs(term_size, term, MPFR_RNDN); mpc_abs(sum_size, sum, MPFR_RNDN);
        mpc_mul(power, power, step, MPC_RNDNN); mpc_mul(qpower, qpower, q, MPC_RNDNN);
        if (k > 8 && (mpfr_zero_p(term_size) ||
            mpfr_get_exp(term_size) + 32 < mpfr_get_exp(sum_size) - (mpfr_exp_t)precision)) { done = true; break; }
    }
    if (!done) { ok = false; goto finish; }
    for (unsigned j = 0; j < shifts; ++j) {
        if (!original_shift(sources[1], -(long)j, 1, mpc_realref(scratch))) { ok = false; goto finish; }
        mpfr_set(mpc_imagref(scratch), mpc_imagref(z), MPFR_RNDN);
        mpc_mul(scratch, scratch, logarithm, MPC_RNDNN); mpc_exp(power, scratch, MPC_RNDNN);
        mpc_ui_sub(denominator, 1, power, MPC_RNDNN);
        mpc_div(term, power, denominator, MPC_RNDNN); mpc_mul(term, term, logarithm, MPC_RNDNN);
        mpc_add(sum, sum, term, MPC_RNDNN);
    }
    if (reciprocal) {
        if (!original_shift(sources[1], 3, 2, mpc_realref(scratch))) { ok = false; goto finish; }
        mpfr_set(mpc_imagref(scratch), mpc_imagref(z), MPFR_RNDN);
        mpc_mul(scratch, scratch, original_log, MPC_RNDNN); mpc_add(sum, sum, scratch, MPC_RNDNN);
    }
    ok = mpfr_number_p(mpc_realref(sum)) && mpfr_number_p(mpc_imagref(sum));
    if (ok) mpc_set(output, sum, MPC_RNDNN);
finish:
    mpc_clear(q); mpc_clear(z); mpc_clear(logarithm); mpc_clear(original_log); mpc_clear(step); mpc_clear(power);
    mpc_clear(qpower); mpc_clear(denominator); mpc_clear(term); mpc_clear(sum); mpc_clear(scratch); mpc_clear(shifted);
    mpfr_clears(magnitude, term_size, sum_size, (mpfr_ptr)0);
    return ok;
}

/* The positive-argument form sums q^(n*z)/(1-q^n), rather than q^(z+k)/(1-q^(z+k)). */
bool test_qdigamma_reference(const number_t sources[2], size_t guard, mpfr_ptr output)
{
    size_t precision = (size_t)mpfr_get_prec(output) + guard;
    if (!guard || precision > 131000) return false;
    mpfr_t q, z, original, logarithm, gap, power, step, qpower, denominator, term, sum, scratch;
    mpfr_inits2((mpfr_prec_t)precision, q, z, original, logarithm, gap, power, step, qpower,
                denominator, term, sum, scratch, (mpfr_ptr)0);
    bool ok = test_qdigamma_capture(sources[0], q) && test_qdigamma_capture(sources[1], original) && mpfr_sgn(q) > 0;
    if (!ok) goto finish;
    if (!mpfr_cmp_ui(q, 1)) {
        mpfr_digamma(sum, original, MPFR_RNDN);
        ok = mpfr_number_p(sum);
        if (ok) mpfr_set(output, sum, MPFR_RNDN);
        goto finish;
    }
    bool reciprocal = mpfr_cmp_ui(q, 1) > 0;
    if (reciprocal) mpfr_ui_div(q, 1, q, MPFR_RNDN);
    mpfr_log(logarithm, q, MPFR_RNDN);
    mpfr_ui_sub(gap, 1, q, MPFR_RNDN);
    mpfr_neg(scratch, q, MPFR_RNDN); mpfr_log1p(sum, scratch, MPFR_RNDN); mpfr_neg(sum, sum, MPFR_RNDN);
    long shifts = mpfr_cmp_ui(original, 1) < 0 ? 1 - mpfr_get_si(original, MPFR_RNDD) : 0;
    mpfr_add_si(z, original, shifts, MPFR_RNDN);
    mpfr_mul(scratch, logarithm, z, MPFR_RNDN); mpfr_exp(step, scratch, MPFR_RNDN);
    mpfr_set(power, step, MPFR_RNDN); mpfr_set(qpower, q, MPFR_RNDN);
    bool done = false;
    for (unsigned k = 1; k < 1000000; ++k) {
        mpfr_ui_sub(denominator, 1, qpower, MPFR_RNDN);
        mpfr_div(term, power, denominator, MPFR_RNDN); mpfr_mul(term, term, logarithm, MPFR_RNDN);
        mpfr_add(sum, sum, term, MPFR_RNDN);
        mpfr_mul(power, power, step, MPFR_RNDN); mpfr_mul(qpower, qpower, q, MPFR_RNDN);
        if (mpfr_zero_p(term) || (mpfr_get_exp(term) + 32 < mpfr_get_exp(sum) - (mpfr_exp_t)precision && k > 8)) {
            done = true; break;
        }
    }
    if (!done) { ok = false; goto finish; }
    for (long j = 0; j < shifts; ++j) {
        if (!original_shift(sources[1], -j, 1, scratch)) { ok = false; goto finish; }
        mpfr_mul(scratch, scratch, logarithm, MPFR_RNDN);
        mpfr_expm1(denominator, scratch, MPFR_RNDN);
        mpfr_ui_div(term, 1, denominator, MPFR_RNDN); mpfr_add_ui(term, term, 1, MPFR_RNDN);
        mpfr_mul(term, term, logarithm, MPFR_RNDN); mpfr_sub(sum, sum, term, MPFR_RNDN);
    }
    if (reciprocal) {
        if (!original_shift(sources[1], 3, 2, scratch)) { ok = false; goto finish; }
        mpfr_mul(scratch, scratch, logarithm, MPFR_RNDN); mpfr_sub(sum, sum, scratch, MPFR_RNDN);
    }
    ok = mpfr_number_p(sum);
    if (ok) mpfr_set(output, sum, MPFR_RNDN);
finish:
    mpfr_clears(q, z, original, logarithm, gap, power, step, qpower, denominator, term, sum, scratch, (mpfr_ptr)0);
    return ok;
}
