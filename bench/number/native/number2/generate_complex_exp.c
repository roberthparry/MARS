/**
 * @file generate_complex_exp.c
 * @brief Optional independent original-coordinate captures and complete Cartesian exponential answers.
 *
 * Fraction literals remain exact. Decimal literals are first captured at their original physical
 * precision, then independently represented as exact rational coordinates. Two restarted wider MPC
 * evaluations must agree after final target rounding. SQL records the source ratios and both complete
 * signed dyadic answers. Ordinary native tests use these rows without a runtime numerical oracle.
 * This utility never calls Number2 or updates the catalogue and is never invoked merely by building.
 */
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned identity;

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "Cartesian exponential reference failed at identity %u\n", identity);
        exit(1);
    }
}

static void capture(mpq_ptr output, const char *text, size_t precision)
{
    require(text != NULL);
    if (strpbrk(text, ".eE")) {
        mpfr_t captured;
        mpfr_init2(captured, precision);
        require(!mpfr_set_str(captured, text, 10, MPFR_RNDN) && mpfr_number_p(captured));
        mpfr_get_q(output, captured);
        mpfr_clear(captured);
    } else {
        require(!mpq_set_str(output, text, 10));
        mpq_canonicalize(output);
    }
}

static bool equal(mpfr_srcptr left, mpfr_srcptr right)
{
    return mpfr_equal_p(left, right) && mpfr_signbit(left) == mpfr_signbit(right);
}

static void emit(unsigned component, size_t precision, mpq_srcptr source, mpfr_srcptr answer)
{
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_exp_t scale = mpfr_zero_p(answer) ? 0 : mpfr_get_z_2exp(magnitude, answer);
    mpz_abs(magnitude, magnitude);
    char *numerator = mpz_get_str(NULL, 10, mpq_numref(source));
    char *denominator = mpz_get_str(NULL, 10, mpq_denref(source));
    char *hex = mpz_get_str(NULL, 16, magnitude);
    require(numerator && denominator && hex && mpfr_number_p(answer));
    printf("INSERT INTO complex_exp_expected VALUES(%u,%u,%zu,'%s','%s','%s',%ld,%u) "
           "ON CONFLICT(id,component) DO UPDATE SET bits=excluded.bits,source_numerator=excluded.source_numerator,"
           "source_denominator=excluded.source_denominator,significand=excluded.significand,"
           "scale=excluded.scale,negative=excluded.negative;\n",
           identity, component, precision, numerator, denominator, hex, (long)scale, !!mpfr_signbit(answer));
    free(numerator);
    free(denominator);
    free(hex);
    mpz_clear(magnitude);
}

static void fixture(sqlite3_stmt *row)
{
    identity = (unsigned)sqlite3_column_int(row, 0);
    size_t precision = (size_t)sqlite3_column_int64(row, 1);
    require(identity && precision);
    mpq_t coordinate[2];
    mpq_inits(coordinate[0], coordinate[1], NULL);
    for (unsigned part = 0; part < 2; ++part)
        capture(coordinate[part], (const char *)sqlite3_column_text(row, 2 + part), precision);
    mpc_t first, confirmed;
    mpc_init2(first, precision);
    mpc_init2(confirmed, precision);
    for (unsigned trial = 0; trial < 2; ++trial) {
        mpc_t input, result;
        mpc_init2(input, precision + (trial ? 512 : 256));
        mpc_init2(result, precision + (trial ? 512 : 256));
        mpfr_set_q(mpc_realref(input), coordinate[0], MPFR_RNDN);
        mpfr_set_q(mpc_imagref(input), coordinate[1], MPFR_RNDN);
        mpc_exp(result, input, MPC_RNDNN);
        mpc_set(trial ? confirmed : first, result, MPC_RNDNN);
        mpc_clear(input);
        mpc_clear(result);
    }
    require(equal(mpc_realref(first), mpc_realref(confirmed)) && equal(mpc_imagref(first), mpc_imagref(confirmed)));
    emit(0, precision, coordinate[0], mpc_realref(first));
    emit(1, precision, coordinate[1], mpc_imagref(first));
    mpq_clears(coordinate[0], coordinate[1], NULL);
    mpc_clear(first);
    mpc_clear(confirmed);
}

/* Read every original identity without altering its decimal capture or persistent fixture storage. */
int main(void)
{
    puts("-- Cartesian exponential answers agreed after independent wider MPC evaluations.");
    puts("CREATE TABLE IF NOT EXISTS complex_exp_expected ("
         "id INTEGER NOT NULL REFERENCES complex_exp_enclosure_case(id),component INTEGER NOT NULL,"
         "bits INTEGER NOT NULL,source_numerator TEXT NOT NULL,source_denominator TEXT NOT NULL,"
         "significand TEXT NOT NULL,scale INTEGER NOT NULL,negative INTEGER NOT NULL,PRIMARY KEY(id,component));");
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,real_text,imaginary_text "
                              "FROM complex_exp_enclosure_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK);
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture(rows);
        ++count;
    }
    require(status == SQLITE_DONE && count == 188 && sqlite3_finalize(rows) == SQLITE_OK &&
            sqlite3_close(database) == SQLITE_OK);
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
