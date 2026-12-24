/**
 * @file hypergeometric_reference.c
 * @brief Read-only local hypergeometric catalogue and independent widened mathematical references.
 *
 * SQLite supplies original rational coordinates and reference policies. Elementary MPC identities
 * independently cover exponential, binomial, cosine, sinc and logarithmic profiles. Other bounded
 * fixtures use a distinct MPC recurrence with a positive geometric tail. No reference operation is
 * linked into the independent numerical archive, and loading never creates or updates a database.
 */
#include <math.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpc.h>
#include <sqlite3.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "hypergeometric_reference.h"

/* Indexed enumeration visits every retained identity without assuming contiguous fixture numbering. */
bool test_pfq_fixture_next(unsigned after, unsigned *id)
{
    if (!id) return false;
    sqlite3 *database = NULL;
    sqlite3_stmt *statement = NULL;
    bool ok = sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(database, "SELECT id FROM hyper_case WHERE id>? ORDER BY id LIMIT 1", -1,
                           &statement, NULL) == SQLITE_OK &&
        sqlite3_bind_int64(statement, 1, after) == SQLITE_OK;
    int status = ok ? sqlite3_step(statement) : SQLITE_ERROR;
    sqlite3_int64 next = status == SQLITE_ROW ? sqlite3_column_int64(statement, 0) : 0;
    ok = (status == SQLITE_ROW && next > 0 && (unsigned long long)next <= UINT_MAX) || status == SQLITE_DONE;
    if (ok) *id = (unsigned)next;
    sqlite3_finalize(statement); sqlite3_close(database);
    return ok;
}

/* Export only original coordinates; the reference owns all arithmetic thereafter. */
bool test_pfq_export(number2_t value, mpc_ptr result)
{
    number2_t re = num2_real_part(value), im = num2_imag_part(value);
    bool ok = test_num2_real_to_mpfr(re, mpc_realref(result)) &&
              test_num2_real_to_mpfr(im, mpc_imagref(result));
    num2_destroy(&re); num2_destroy(&im);
    return ok;
}

static number2_t scalar(const char *text, bool stored, size_t bits)
{
    number2_t value = num2_create_from_string(text);
    if (!stored || !num2_is_valid(value)) return value;
    mpfr_t point;
    mpfr_init2(point, bits);
    number2_t result = test_num2_real_to_mpfr(value, point) ? test_num2_from_mpfr(point) : (number2_t){0};
    mpfr_clear(point);
    num2_destroy(&value);
    return result;
}

static number2_t coordinate(const char *real, const char *imaginary, bool container, bool stored, size_t bits)
{
    number2_t re = scalar(real, stored, bits), im = scalar(imaginary, stored, bits), result = {0};
    if (num2_is_valid(re) && num2_is_valid(im))
        result = container || !num2_is_zero(im) ? num2_create_from_parts(re, im) : num2_clone(re);
    num2_destroy(&re); num2_destroy(&im);
    return result;
}

/* Release the loaded public owners without opening or modifying their fixture catalogue. */
void test_pfq_fixture_clear(test_pfq_fixture_t *fixture)
{
    if (!fixture) return;
    for (size_t i = 0; i < 8; ++i) {
        num2_destroy(fixture->upper + i);
        num2_destroy(fixture->lower + i);
    }
    num2_destroy(&fixture->argument); num2_destroy(&fixture->expected);
    memset(fixture, 0, sizeof(*fixture));
}

/* Construction is transactional and the persistent database is always opened read-only. */
bool test_pfq_fixture_load(unsigned id, bool stored, size_t precision, test_pfq_fixture_t *fixture)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *statement = NULL;
    test_pfq_fixture_t next = {0};
    bool ok = false, container = false;
    if (!fixture || !precision || sqlite3_open_v2("tests/tests.db", &database,
                                                 SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) goto finish;
    const char *query = "SELECT name,real,imaginary,cartesian,oracle,expected_real,expected_imaginary "
                        "FROM hyper_case WHERE id=?1";
    if (sqlite3_prepare_v2(database, query, -1, &statement, NULL) != SQLITE_OK ||
        sqlite3_bind_int64(statement, 1, id) != SQLITE_OK || sqlite3_step(statement) != SQLITE_ROW) goto finish;
    const char *name = (const char *)sqlite3_column_text(statement, 0);
    if (!name || strlen(name) >= sizeof(next.name)) goto finish;
    memcpy(next.name, name, strlen(name) + 1);
    container = sqlite3_column_int(statement, 3) != 0;
    next.identity = (unsigned)sqlite3_column_int(statement, 4);
    next.argument = coordinate((const char *)sqlite3_column_text(statement, 1),
                              (const char *)sqlite3_column_text(statement, 2), container, stored, precision);
    bool specified = sqlite3_column_type(statement, 5) != SQLITE_NULL;
    if (specified)
        next.expected = coordinate((const char *)sqlite3_column_text(statement, 5),
                                   (const char *)sqlite3_column_text(statement, 6), container, false, precision);
    if (!num2_is_valid(next.argument) || (specified && !num2_is_valid(next.expected))) goto finish;
    sqlite3_finalize(statement); statement = NULL;
    query = "SELECT side,ordinal,real,imaginary FROM hyper_parameter WHERE case_id=?1 ORDER BY side,ordinal";
    if (sqlite3_prepare_v2(database, query, -1, &statement, NULL) != SQLITE_OK ||
        sqlite3_bind_int64(statement, 1, id) != SQLITE_OK) goto finish;
    int status;
    while ((status = sqlite3_step(statement)) == SQLITE_ROW) {
        unsigned side = (unsigned)sqlite3_column_int(statement, 0);
        size_t ordinal = (size_t)sqlite3_column_int64(statement, 1);
        size_t *count = side ? &next.lower_count : &next.upper_count;
        if (side > 1 || ordinal != *count || ordinal >= 8) goto finish;
        number2_t value = coordinate((const char *)sqlite3_column_text(statement, 2),
                                     (const char *)sqlite3_column_text(statement, 3), container, stored, precision);
        if (!num2_is_valid(value)) goto finish;
        (side ? next.lower : next.upper)[(*count)++] = value;
    }
    if (status != SQLITE_DONE || next.identity > 7) goto finish;
    *fixture = next;
    next = (test_pfq_fixture_t){0};
    ok = true;
finish:
    sqlite3_finalize(statement);
    if (database) sqlite3_close(database);
    test_pfq_fixture_clear(&next);
    return ok;
}

static bool defining(const test_pfq_fixture_t *fixture, mpc_t *upper, mpc_t *lower,
                     mpc_srcptr z, mpc_ptr result, size_t working)
{
    mpc_t term, sum, shift;
    mpc_init2(term, working); mpc_init2(sum, working); mpc_init2(shift, working);
    mpc_set_ui(term, 1, MPC_RNDNN); mpc_set_ui(sum, 1, MPC_RNDNN);
    mpfr_t magnitude, tolerance;
    mpfr_inits2(working, magnitude, tolerance, (mpfr_ptr)0);
    bool ok = false;
    for (unsigned n = 0; n < 50000; ++n) {
        mpc_mul(term, term, z, MPC_RNDNN);
        mpc_div_ui(term, term, n + 1, MPC_RNDNN);
        for (size_t i = 0; i < fixture->upper_count; ++i) {
            mpc_add_ui(shift, upper[i], n, MPC_RNDNN);
            mpc_mul(term, term, shift, MPC_RNDNN);
        }
        for (size_t i = 0; i < fixture->lower_count; ++i) {
            mpc_add_ui(shift, lower[i], n, MPC_RNDNN);
            if (!mpc_cmp_si_si(shift, 0, 0)) goto finish;
            mpc_div(term, term, shift, MPC_RNDNN);
        }
        mpc_add(sum, sum, term, MPC_RNDNN);
        if (!mpc_cmp_si_si(term, 0, 0)) { ok = true; break; }
        if (n < 64) continue;
        mpc_abs(magnitude, term, MPFR_RNDU);
        mpc_abs(tolerance, sum, MPFR_RNDD);
        if (mpfr_cmp_ui(tolerance, 1) < 0) mpfr_set_ui(tolerance, 1, MPFR_RNDN);
        mpfr_mul_2si(tolerance, tolerance, -(long)working + 16, MPFR_RNDD);
        /* Non-terminating catalogue series have |z|<=.500001 and parameter norms below5.
         * For n>=64 the normalised ratio bound is below3/4; four term magnitudes enclose the tail. */
        mpfr_mul_ui(magnitude, magnitude, 4, MPFR_RNDU);
        if (mpfr_cmp(magnitude, tolerance) < 0) { ok = true; break; }
    }
    if (ok) mpc_set(result, sum, MPC_RNDNN);
finish:
    mpc_clear(term); mpc_clear(sum); mpc_clear(shift);
    mpfr_clears(magnitude, tolerance, (mpfr_ptr)0);
    return ok;
}

/* Conjugate coefficient products are real squared norms. This independent MPFR recurrence
 * neither rounds a complex cancellation nor infers zero from a small imaginary residue. */
static bool paired_defining(const test_pfq_fixture_t *fixture, mpc_t *a, mpc_t *b,
                            mpc_srcptr z, mpc_ptr result, size_t working)
{
    bool upper_pair = fixture->upper_count == 2;
    mpc_srcptr pair = upper_pair ? a[0] : b[0], other = upper_pair ? b[0] : a[0];
    mpfr_t sum, term, shift, norm, linear, tail, tolerance;
    mpfr_inits2(working, sum, term, shift, norm, linear, tail, tolerance, (mpfr_ptr)0);
    mpfr_set_ui(sum, 1, MPFR_RNDN); mpfr_set_ui(term, 1, MPFR_RNDN);
    bool ok = false;
    for (unsigned n = 0; n < 50000; ++n) {
        mpfr_add_ui(shift, mpc_realref(pair), n, MPFR_RNDN);
        mpfr_sqr(norm, mpc_imagref(pair), MPFR_RNDN);
        mpfr_fma(norm, shift, shift, norm, MPFR_RNDN);
        mpfr_add_ui(linear, mpc_realref(other), n, MPFR_RNDN);
        mpfr_mul(term, term, mpc_realref(z), MPFR_RNDN);
        mpfr_mul(term, term, upper_pair ? norm : linear, MPFR_RNDN);
        mpfr_div(term, term, upper_pair ? linear : norm, MPFR_RNDN);
        mpfr_div_ui(term, term, n + 1, MPFR_RNDN);
        mpfr_add(sum, sum, term, MPFR_RNDN);
        if (n < 64) continue;
        mpfr_abs(tail, term, MPFR_RNDU);
        mpfr_mul_ui(tail, tail, 4, MPFR_RNDU);
        mpfr_abs(tolerance, sum, MPFR_RNDD);
        mpfr_mul_2si(tolerance, tolerance, -(long)working + 16, MPFR_RNDD);
        if (mpfr_cmp(tail, tolerance) < 0) { ok = true; break; }
    }
    if (ok) { mpfr_set(mpc_realref(result), sum, MPFR_RNDN); mpfr_set_zero(mpc_imagref(result), 1); }
    mpfr_clears(sum, term, shift, norm, linear, tail, tolerance, (mpfr_ptr)0);
    return ok;
}

/* Independent closed identities and a separately widened defining recurrence supply expected digits. */
bool test_pfq_reference(const test_pfq_fixture_t *fixture, size_t extra, mpc_ptr result)
{
    if (!fixture || extra < 128 || fixture->identity > 7) return false;
    size_t working = (size_t)mpc_get_prec(result) + extra;
    mpc_t z, a[8], b[8], value, temporary;
    mpc_init2(z, working); mpc_init2(value, working); mpc_init2(temporary, working);
    for (size_t i = 0; i < 8; ++i) { mpc_init2(a[i], working); mpc_init2(b[i], working); }
    bool ok = test_pfq_export(fixture->argument, z);
    for (size_t i = 0; i < fixture->upper_count && ok; ++i) ok = test_pfq_export(fixture->upper[i], a[i]);
    for (size_t i = 0; i < fixture->lower_count && ok; ++i) ok = test_pfq_export(fixture->lower[i], b[i]);
    if (!ok) goto finish;
    /* This bounded eight-policy dispatch belongs solely to the independent fixture catalogue. */
    switch (fixture->identity) {
        case 0:
            mpc_exp(value, z, MPC_RNDNN);
            break;
        case 1:
            mpc_ui_sub(value, 1, z, MPC_RNDNN);
            mpc_neg(temporary, a[0], MPC_RNDNN);
            mpc_pow(value, value, temporary, MPC_RNDNN);
            break;
        case 2:
            mpc_exp(value, z, MPC_RNDNN);
            mpc_sub_ui(value, value, 1, MPC_RNDNN);
            mpc_div(value, value, z, MPC_RNDNN);
            break;
        case 3:
            mpc_ui_sub(value, 1, z, MPC_RNDNN);
            mpc_log(value, value, MPC_RNDNN);
            mpc_neg(value, value, MPC_RNDNN);
            mpc_div(value, value, z, MPC_RNDNN);
            break;
        case 4:
        case 5:
            mpc_sqrt(temporary, z, MPC_RNDNN);
            mpc_mul_ui(temporary, temporary, 2, MPC_RNDNN);
            if (fixture->identity == 4) mpc_cosh(value, temporary, MPC_RNDNN);
            else {
                mpc_sinh(value, temporary, MPC_RNDNN);
                mpc_div(value, value, temporary, MPC_RNDNN);
            }
            break;
        case 6:
            ok = defining(fixture, a, b, z, value, working);
            break;
        case 7:
            ok = paired_defining(fixture, a, b, z, value, working);
            break;
    }
    if (ok) mpc_set(result, value, MPC_RNDNN);
finish:
    for (size_t i = 0; i < 8; ++i) { mpc_clear(a[i]); mpc_clear(b[i]); }
    mpc_clear(z); mpc_clear(value); mpc_clear(temporary);
    return ok;
}
