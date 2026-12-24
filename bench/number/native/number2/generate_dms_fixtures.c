/**
 * @file generate_dms_fixtures.c
 * @brief Optional independent reference generation for the original sexagesimal fixture catalogue.
 *
 * GMP retains exact degree inputs and MPFR independently captures ordinary decimal inputs at their
 * requested precision. Named identities and radian conversion use two wider budgets, which must
 * agree before an expectation is emitted. The utility reads existing data without changing it and
 * writes reproducible SQL; it calls no Number2 function and never participates in ordinary builds.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gmp.h>
#include <mpfr.h>
#include <sqlite3.h>

static char *components(mpz_srcptr total, mpz_srcptr power, unsigned places, bool negative)
{
    mpz_t whole, fraction, degrees;
    mpz_inits(whole, fraction, degrees, NULL);
    mpz_fdiv_qr(whole, fraction, total, power);
    unsigned remainder = (unsigned)mpz_fdiv_q_ui(degrees, whole, 3600);
    char *prefix = NULL, *digits = NULL, *output = NULL;
    int bytes = gmp_asprintf(&prefix, "%s%Zd°%02u′%02u", negative ? "-" : "", degrees,
            remainder / 60, remainder % 60);
    if (bytes >= 0) {
        output = calloc((size_t)bytes + places + 5, 1);
        if (output) {
            memcpy(output, prefix, (size_t)bytes);
            size_t length = (size_t)bytes;
            if (places && mpz_sgn(fraction)) {
                digits = mpz_get_str(NULL, 10, fraction);
                if (!digits) {
                    free(output);
                    output = NULL;
                } else {
                    output[length++] = '.';
                    memset(output + length, '0', places);
                    size_t count = strlen(digits);
                    memcpy(output + length + places - count, digits, count);
                    length += places;
                    while (output[length - 1] == '0')
                        --length;
                }
            }
            if (output)
                memcpy(output + length, "″", sizeof("″"));
        }
    }
    free(prefix);
    free(digits);
    mpz_clears(whole, fraction, degrees, NULL);
    return output;
}

static char *reference(const char *source, size_t bits, bool radians, int places, size_t extra)
{
    if (places < 0) {
        size_t digits = (size_t)((long double)bits * 0.301029995663981195213738894724493027L);
        places = digits > 6 ? (int)(digits - 6) : 0;
        if (places > 100000)
            places = 100000;
    }
    bool named = source[0] == '@', ok = true, negative = source[0] == '-';
    mpq_t captured;
    mpq_init(captured);
    mpfr_t point;
    mpfr_init2(point, (mpfr_prec_t)bits);
    if (!named) {
        if (strpbrk(source, ".eE")) {
            ok = mpfr_set_str(point, source, 10, MPFR_RNDN) == 0 && mpfr_number_p(point);
            if (ok) {
                negative = mpfr_signbit(point) != 0;
                mpfr_get_q(captured, point);
            }
        } else {
            ok = mpq_set_str(captured, source, 10) == 0 && mpz_sgn(mpq_denref(captured));
            if (ok)
                mpq_canonicalize(captured);
        }
    }
    mpz_t power, total, numerator, remainder;
    mpz_inits(power, total, numerator, remainder, NULL);
    mpz_ui_pow_ui(power, 10, (unsigned)places);
    if (ok && !named && !radians) {
        mpz_abs(numerator, mpq_numref(captured));
        mpz_mul_ui(numerator, numerator, 3600);
        mpz_mul(numerator, numerator, power);
        mpz_tdiv_qr(total, remainder, numerator, mpq_denref(captured));
        mpz_mul_2exp(remainder, remainder, 1);
        if (mpz_cmp(remainder, mpq_denref(captured)) >= 0)
            mpz_add_ui(total, total, 1);
    } else if (ok) {
        size_t magnitude = mpz_sizeinbase(mpq_numref(captured), 2);
        size_t working = bits + magnitude + (size_t)(places + 16) * 4 + extra;
        mpfr_t value, pi;
        mpfr_init2(value, (mpfr_prec_t)working);
        mpfr_init2(pi, (mpfr_prec_t)working);
        if (!named)
            mpfr_set_q(value, captured, MPFR_RNDN);
        else if (!strcmp(source + 1, "π"))
            mpfr_const_pi(value, MPFR_RNDN);
        else if (!strcmp(source + 1, "e")) {
            mpfr_set_ui(value, 1, MPFR_RNDN);
            mpfr_exp(value, value, MPFR_RNDN);
        } else
            ok = false;
        if (ok) {
            mpfr_abs(value, value, MPFR_RNDN);
            mpfr_mul_ui(value, value, radians ? 648000 : 3600, MPFR_RNDN);
            mpfr_mul_z(value, value, power, MPFR_RNDN);
            if (radians) {
                mpfr_const_pi(pi, MPFR_RNDN);
                mpfr_div(value, value, pi, MPFR_RNDN);
            }
            mpfr_round(value, value);
            mpfr_get_z(total, value, MPFR_RNDN);
        }
        mpfr_clear(value);
        mpfr_clear(pi);
    }
    char *result = ok ? components(total, power, (unsigned)places, negative) : NULL;
    mpz_clears(power, total, numerator, remainder, NULL);
    mpfr_clear(point);
    mpq_clear(captured);
    return result;
}

/* Emit only independently agreeing answers; ordinary tests read the persisted catalogue. */
int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    bool ok = sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,real,radians,places,expected FROM dms_case "
            "WHERE domain_error=0 ORDER BY id", -1, &rows, NULL) == SQLITE_OK;
    puts("-- Independently captured decimal sources and two agreeing wider DMS references.");
    puts("CREATE TABLE IF NOT EXISTS dms_reference_expected (id INTEGER PRIMARY KEY REFERENCES dms_case(id),"
            "expected TEXT NOT NULL);");
    unsigned count = 0;
    int status = SQLITE_ERROR;
    while (ok && (status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
        size_t bits = (size_t)sqlite3_column_int64(rows, 1);
        const char *source = (const char *)sqlite3_column_text(rows, 2);
        bool radians = sqlite3_column_int(rows, 3) != 0;
        int places = sqlite3_column_int(rows, 4);
        char *first = reference(source, bits, radians, places, 512);
        char *second = reference(source, bits, radians, places, 1024);
        const char *existing = (const char *)sqlite3_column_text(rows, 5);
        ok = first && second && !strcmp(first, second) && (!existing || !strcmp(first, existing));
        if (ok) {
            char *sql = sqlite3_mprintf("INSERT INTO dms_reference_expected VALUES(%u,%Q);", identity, first);
            ok = sql && puts(sql) >= 0;
            sqlite3_free(sql);
            ++count;
        } else
            fprintf(stderr, "Independent DMS expectation disagreement for case %u\n", identity);
        free(first);
        free(second);
    }
    int finalised = sqlite3_finalize(rows), closed = sqlite3_close(database);
    mpfr_free_cache();
    if (!ok || status != SQLITE_DONE || count != 35 || finalised != SQLITE_OK || closed != SQLITE_OK)
        return 1;
    fprintf(stderr, "PASS 35 original DMS expectations, each with two independent wider budgets\n");
    return 0;
}
