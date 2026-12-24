/**
 * @file generate_moderate_pairs.c
 * @brief Optional independent complete answers for paired circular and hyperbolic functions.
 *
 * Original rational coordinates stay exact; decimal coordinates are rounded once at their
 * original precision. Two independently widened evaluations must agree after target rounding.
 * This utility emits complete source ratios and signed answer bits without calling Number2 or
 * changing the catalogue. It is never invoked by an ordinary build, test, installation or launch.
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
        fprintf(stderr, "Paired-function reference failed at identity %u\n", identity);
        exit(1);
    }
}

static void capture(mpq_ptr value, const char *text, size_t precision)
{
    if (!text) {
        mpq_set_ui(value, 0, 1);
        return;
    }
    if (strpbrk(text, ".eE")) {
        mpfr_t rounded;
        mpfr_init2(rounded, precision);
        require(!mpfr_set_str(rounded, text, 10, MPFR_RNDN) && mpfr_number_p(rounded));
        mpfr_get_q(value, rounded);
        mpfr_clear(rounded);
    } else {
        require(!mpq_set_str(value, text, 10));
        mpq_canonicalize(value);
    }
}

static bool equal(mpfr_srcptr left, mpfr_srcptr right)
{
    return mpfr_equal_p(left, right) && mpfr_signbit(left) == mpfr_signbit(right);
}

static void emit_source(unsigned component, mpq_srcptr value)
{
    char *top = mpz_get_str(NULL, 10, mpq_numref(value));
    char *bottom = mpz_get_str(NULL, 10, mpq_denref(value));
    require(top && bottom);
    printf("INSERT INTO moderate_pair_source_expected VALUES(%u,%u,'%s','%s');\n", identity, component, top, bottom);
    free(top);
    free(bottom);
}

static void emit_answer(unsigned family, unsigned result, unsigned component, size_t precision, mpfr_srcptr value)
{
    require(mpfr_number_p(value));
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_exp_t scale = mpfr_zero_p(value) ? 0 : mpfr_get_z_2exp(magnitude, value);
    mpz_abs(magnitude, magnitude);
    char *hex = mpz_get_str(NULL, 16, magnitude);
    require(hex != NULL);
    printf("INSERT INTO moderate_pair_expected VALUES(%u,%u,%u,%u,%zu,'%s',%ld,%u);\n",
            identity, family, result, component, precision, hex, (long)scale, !!mpfr_signbit(value));
    free(hex);
    mpz_clear(magnitude);
}

static void fixture(sqlite3_stmt *row)
{
    identity = (unsigned)sqlite3_column_int(row, 0);
    size_t precision = (size_t)sqlite3_column_int64(row, 1);
    require(identity && precision);
    mpq_t source[2];
    mpq_inits(source[0], source[1], NULL);
    for (unsigned component = 0; component < 2; ++component) {
        capture(source[component], (const char *)sqlite3_column_text(row, 2 + component), precision);
        emit_source(component, source[component]);
    }
    mpc_t target[2][2];
    for (unsigned trial = 0; trial < 2; ++trial)
        for (unsigned result = 0; result < 2; ++result)
            mpc_init2(target[trial][result], precision);
    for (unsigned family = 0; family < 2; ++family) {
        for (unsigned trial = 0; trial < 2; ++trial) {
            size_t working = precision + (trial ? 512 : 256);
            mpc_t input, answers[2];
            mpc_init2(input, working);
            mpc_init2(answers[0], working);
            mpc_init2(answers[1], working);
            mpfr_set_q(mpc_realref(input), source[0], MPFR_RNDN);
            mpfr_set_q(mpc_imagref(input), source[1], MPFR_RNDN);
            if (family) {
                mpc_sinh(answers[0], input, MPC_RNDNN);
                mpc_cosh(answers[1], input, MPC_RNDNN);
            } else
                mpc_sin_cos(answers[0], answers[1], input, MPC_RNDNN, MPC_RNDNN);
            for (unsigned result = 0; result < 2; ++result)
                mpc_set(target[trial][result], answers[result], MPC_RNDNN);
            mpc_clear(input);
            mpc_clear(answers[0]);
            mpc_clear(answers[1]);
        }
        for (unsigned result = 0; result < 2; ++result) {
            require(equal(mpc_realref(target[0][result]), mpc_realref(target[1][result])) &&
                    equal(mpc_imagref(target[0][result]), mpc_imagref(target[1][result])));
            emit_answer(family, result, 0, precision, mpc_realref(target[0][result]));
            emit_answer(family, result, 1, precision, mpc_imagref(target[0][result]));
        }
    }
    for (unsigned trial = 0; trial < 2; ++trial)
        for (unsigned result = 0; result < 2; ++result)
            mpc_clear(target[trial][result]);
    mpq_clears(source[0], source[1], NULL);
}

/* Emit independently verified fixtures while reading the original catalogue without changes. */
int main(void)
{
    puts("-- Paired circular/hyperbolic answers agreed at two independently widened reference budgets.");
    puts("CREATE TABLE IF NOT EXISTS moderate_pair_source_expected ("
         "id INTEGER NOT NULL REFERENCES paired_moderate_case(id),component INTEGER NOT NULL,"
         "numerator TEXT NOT NULL,denominator TEXT NOT NULL,PRIMARY KEY(id,component));");
    puts("CREATE TABLE IF NOT EXISTS moderate_pair_expected ("
         "id INTEGER NOT NULL REFERENCES paired_moderate_case(id),family INTEGER NOT NULL,"
         "result INTEGER NOT NULL,component INTEGER NOT NULL,bits INTEGER NOT NULL,"
         "significand TEXT NOT NULL,scale INTEGER NOT NULL,negative INTEGER NOT NULL,"
         "PRIMARY KEY(id,family,result,component));");
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,real_text,imaginary_text FROM paired_moderate_case ORDER BY id",
                    -1, &row, NULL) == SQLITE_OK);
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(row)) == SQLITE_ROW) {
        fixture(row);
        ++count;
    }
    require(status == SQLITE_DONE && count == 424 && sqlite3_finalize(row) == SQLITE_OK &&
            sqlite3_close(database) == SQLITE_OK);
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
