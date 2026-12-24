/**
 * @file generate_inline_floating.c
 * @brief Optional independent complete-bit expectations for retained floating-value operations.
 *
 * Original decimal coordinates are captured at their recorded MPFR precision, then every retained
 * arithmetic and rounding operation is independently evaluated. SQL records complete signed dyadic
 * answers, their physical budgets, binary exponents and correctly rounded binary64 interchange bits.
 * Native ordinary tests read these expectations without MPFR. This utility writes SQL to stdout;
 * it never invokes Number2, changes fixture storage or runs as part of a build or launch.
 */
#include <gmp.h>
#include <inttypes.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned identity;

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "Floating fixture generation failed at identity %u\n", identity);
        exit(1);
    }
}

static void emit(unsigned operation, mpfr_srcptr value)
{
    require(mpfr_number_p(value));
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_exp_t scale = mpfr_zero_p(value) ? 0 : mpfr_get_z_2exp(magnitude, value);
    mpfr_exp_t exponent = mpfr_zero_p(value) ? 0 : mpfr_get_exp(value) - 1;
    bool negative = mpfr_signbit(value) != 0;
    mpz_abs(magnitude, magnitude);
    char *hex = mpz_get_str(NULL, 16, magnitude);
    require(hex != NULL);
    double rounded = mpfr_get_d(value, MPFR_RNDN);
    uint64_t bits;
    memcpy(&bits, &rounded, sizeof(bits));
    printf("INSERT INTO inline_float_expected VALUES(%u,%u,%ld,'%s',%ld,%u,%ld,'%016" PRIx64 "') "
           "ON CONFLICT(id,operation) DO UPDATE SET precision=excluded.precision,"
           "significand=excluded.significand,scale=excluded.scale,negative=excluded.negative,"
           "exponent=excluded.exponent,rounded_binary64=excluded.rounded_binary64;\n",
           identity, operation, (long)mpfr_get_prec(value), hex, (long)scale, negative, (long)exponent, bits);
    free(hex);
    mpz_clear(magnitude);
}

static void fixture(const char *text, size_t precision)
{
    mpfr_t input, result;
    mpfr_inits2(precision, input, result, (mpfr_ptr)0);
    require(!mpfr_set_str(input, text, 10, MPFR_RNDN));
    emit(0, input);
    mpfr_neg(result, input, MPFR_RNDN);
    emit(1, result);
    mpfr_abs(result, input, MPFR_RNDN);
    emit(2, result);
    mpfr_add(result, input, input, MPFR_RNDN);
    emit(3, result);
    mpfr_sub(result, input, input, MPFR_RNDN);
    emit(4, result);
    mpfr_mul(result, input, input, MPFR_RNDN);
    emit(5, result);
    if (!mpfr_zero_p(input)) {
        mpfr_div(result, input, input, MPFR_RNDN);
        emit(6, result);
    }
    mpfr_floor(result, input);
    emit(7, result);
    mpfr_ceil(result, input);
    emit(8, result);
    mpfr_round(result, input);
    emit(9, result);
    mpfr_set_prec(result, precision + 17);
    mpfr_set(result, input, MPFR_RNDN);
    emit(10, result);
    mpfr_clears(input, result, (mpfr_ptr)0);
}

/* Preserve every original coordinate and precision without creating or modifying catalogue storage. */
int main(void)
{
    puts("-- Independent complete-bit floating arithmetic, rounding and interchange expectations.");
    puts("CREATE TABLE IF NOT EXISTS inline_float_expected ("
         "id INTEGER NOT NULL REFERENCES inline_float_case(id),operation INTEGER NOT NULL,"
         "precision INTEGER NOT NULL,significand TEXT NOT NULL,scale INTEGER NOT NULL,negative INTEGER NOT NULL,"
         "exponent INTEGER NOT NULL,rounded_binary64 TEXT NOT NULL,PRIMARY KEY(id,operation));");
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,source,precision FROM inline_float_case ORDER BY id",
                              -1, &rows, NULL) == SQLITE_OK);
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        identity = (unsigned)sqlite3_column_int(rows, 0);
        const char *text = (const char *)sqlite3_column_text(rows, 1);
        size_t precision = (size_t)sqlite3_column_int64(rows, 2);
        require(identity && text && precision);
        fixture(text, precision);
        ++count;
    }
    require(status == SQLITE_DONE && count == 18 && sqlite3_finalize(rows) == SQLITE_OK &&
            sqlite3_close(database) == SQLITE_OK);
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
