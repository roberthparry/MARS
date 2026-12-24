/**
 * @file generate_constant_seed_checks.c
 * @brief Optional independent complete-bit expectations for original cold constant and exponential fixtures.
 *
 * Every original dyadic input and precision remains unchanged. Direct MPFR logarithm-of-two or
 * exponential calculations are independently restarted at two wider budgets, then rounded once
 * to the recorded result precision. The resulting SQL is consumed by fresh-child ordinary native
 * tests. This utility generates no implementation seed, never calls Number2 and never updates storage.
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
        fprintf(stderr, "Cold constant reference failed at identity %u\n", identity);
        exit(1);
    }
}

static void fixture(sqlite3_stmt *row)
{
    identity = (unsigned)sqlite3_column_int(row, 0);
    size_t bits = (size_t)sqlite3_column_int64(row, 1);
    unsigned operation = (unsigned)sqlite3_column_int(row, 2);
    unsigned numerator = (unsigned)sqlite3_column_int(row, 3);
    long exponent = (long)sqlite3_column_int64(row, 4);
    require(identity && bits && operation <= 1);
    mpfr_t expected, confirmed;
    mpfr_inits2(bits, expected, confirmed, (mpfr_ptr)0);
    for (unsigned trial = 0; trial < 2; ++trial) {
        mpfr_t work;
        mpfr_init2(work, bits + (trial ? 512 : 256));
        if (!operation)
            mpfr_const_log2(work, MPFR_RNDN);
        else {
            mpfr_set_ui_2exp(work, numerator, exponent, MPFR_RNDN);
            mpfr_exp(work, work, MPFR_RNDN);
        }
        mpfr_set(trial ? confirmed : expected, work, MPFR_RNDN);
        mpfr_clear(work);
    }
    require(mpfr_number_p(expected) && mpfr_equal_p(expected, confirmed) &&
            mpfr_signbit(expected) == mpfr_signbit(confirmed));
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_exp_t scale = mpfr_get_z_2exp(magnitude, expected);
    mpz_abs(magnitude, magnitude);
    char *hex = mpz_get_str(NULL, 16, magnitude);
    require(hex != NULL);
    printf("INSERT INTO constant_seed_expected VALUES(%u,%zu,'%s',%ld,%u) "
           "ON CONFLICT(id) DO UPDATE SET bits=excluded.bits,significand=excluded.significand,"
           "scale=excluded.scale,negative=excluded.negative;\n",
           identity, bits, hex, (long)scale, !!mpfr_signbit(expected));
    free(hex);
    mpz_clear(magnitude);
    mpfr_clears(expected, confirmed, (mpfr_ptr)0);
}

/* Verify the complete original inventory and emit expectations without warming candidate caches. */
int main(void)
{
    puts("-- Independent complete-bit cold constant and exponential expectations.");
    puts("CREATE TABLE IF NOT EXISTS constant_seed_expected (id INTEGER PRIMARY KEY "
         "REFERENCES constant_seed_case(id),bits INTEGER NOT NULL,significand TEXT NOT NULL,"
         "scale INTEGER NOT NULL,negative INTEGER NOT NULL);");
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,operation,numerator,exponent "
                              "FROM constant_seed_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK);
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture(rows);
        ++count;
    }
    require(status == SQLITE_DONE && count == 362 && sqlite3_finalize(rows) == SQLITE_OK &&
            sqlite3_close(database) == SQLITE_OK);
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
