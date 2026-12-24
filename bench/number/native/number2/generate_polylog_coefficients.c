/**
 * @file generate_polylog_coefficients.c
 * @brief Optional independent reciprocal-power answers for the immutable coefficient growth fixtures.
 *
 * The original ordered requests specify their exact expected storage precision. Each reciprocal
 * power is evaluated independently at two wider budgets and both final roundings must agree before
 * its complete signed dyadic answer is emitted. This utility neither calls Number2 nor updates the
 * catalogue and is never run by ordinary builds, tests, installation or application startup.
 */
#include <gmp.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned identity;

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "Reciprocal-power reference failed at identity %u\n", identity);
        exit(1);
    }
}

static void fixture(sqlite3_stmt *row)
{
    identity = (unsigned)sqlite3_column_int(row, 0);
    unsigned long order = (unsigned long)sqlite3_column_int64(row, 1);
    size_t count = (size_t)sqlite3_column_int64(row, 2);
    size_t precision = (size_t)sqlite3_column_int64(row, 3);
    require(identity && count && precision && sqlite3_column_int64(row, 4) == (sqlite3_int64)precision);
    mpfr_t answer[2];
    mpfr_init2(answer[0], precision);
    mpfr_init2(answer[1], precision);
    mpz_t magnitude;
    mpz_init(magnitude);
    for (size_t k = 1; k <= count; ++k) {
        for (unsigned trial = 0; trial < 2; ++trial) {
            mpfr_t power;
            mpfr_init2(power, precision + (trial ? 1024 : 512));
            mpfr_ui_pow_ui(power, k, order, MPFR_RNDN);
            mpfr_ui_div(power, 1, power, MPFR_RNDN);
            mpfr_set(answer[trial], power, MPFR_RNDN);
            mpfr_clear(power);
        }
        require(mpfr_equal_p(answer[0], answer[1]) && mpfr_number_p(answer[0]) && mpfr_sgn(answer[0]) > 0);
        mpfr_exp_t scale = mpfr_get_z_2exp(magnitude, answer[0]);
        char *hex = mpz_get_str(NULL, 16, magnitude);
        require(hex != NULL);
        printf("INSERT INTO polylog_coefficient_expected VALUES(%u,%zu,%zu,'%s',%ld,0);\n",
                identity, k, precision, hex, (long)scale);
        free(hex);
    }
    mpz_clear(magnitude);
    mpfr_clear(answer[0]);
    mpfr_clear(answer[1]);
}

/* Read ordered original requests and emit complete independently rounded reciprocal powers. */
int main(void)
{
    puts("-- Immutable reciprocal-power coefficients agreed at two independent wider reference budgets.");
    puts("CREATE TABLE IF NOT EXISTS polylog_coefficient_expected ("
         "id INTEGER NOT NULL REFERENCES polylog_integer_coefficient_case(id),k INTEGER NOT NULL,"
         "bits INTEGER NOT NULL,significand TEXT NOT NULL,scale INTEGER NOT NULL,negative INTEGER NOT NULL,"
         "PRIMARY KEY(id,k));");
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,orders,count,minimum,maximum "
                    "FROM polylog_integer_coefficient_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK);
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture(rows);
        ++count;
    }
    require(status == SQLITE_DONE && count == 9 && sqlite3_finalize(rows) == SQLITE_OK &&
            sqlite3_close(database) == SQLITE_OK);
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
