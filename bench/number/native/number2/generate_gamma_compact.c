/**
 * @file generate_gamma_compact.c
 * @brief Persist independent complete-bit inputs and answers for the retained finite Gamma suite.
 *
 * This optional reference utility reads the existing exact rational catalogue.
 * Independently widened MPFR evaluations must agree after the sole final rounding.
 * Rounded source captures retain their original precision, while exact sources use
 * the independent calling budget. Ordinary tests consume these rows without a
 * numerical reference library. The utility writes SQL to stdout and never updates storage.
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
        fprintf(stderr, "Finite Gamma fixture generation failed at case %u\n", identity);
        exit(1);
    }
}

static void print_value(mpfr_srcptr value)
{
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_exp_t scale = mpfr_zero_p(value) ? 0 : mpfr_get_z_2exp(magnitude, value);
    bool negative = mpfr_signbit(value) != 0;
    mpz_abs(magnitude, magnitude);
    char *hex = mpz_get_str(NULL, 16, magnitude);
    require(hex != NULL);
    printf(",'%s',%ld,%u", hex, (long)scale, negative);
    free(hex);
    mpz_clear(magnitude);
}

static void emit_case(mpq_srcptr fraction, size_t precision, unsigned stored)
{
    static int (*const functions[])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {mpfr_gamma, mpfr_lngamma};
    size_t requested = precision + (stored ? 0 : 17);
    mpfr_t captured, first, wider, work, expected, confirmed;
    mpfr_init2(captured, precision);
    mpfr_init2(first, precision + 256);
    mpfr_init2(wider, precision + 512);
    mpfr_init2(work, precision + 512);
    mpfr_inits2(requested, expected, confirmed, (mpfr_ptr)0);
    mpfr_set_q(captured, fraction, MPFR_RNDN);
    if (stored) {
        mpfr_set(first, captured, MPFR_RNDN);
        mpfr_set(wider, captured, MPFR_RNDN);
    } else {
        mpfr_set_q(first, fraction, MPFR_RNDN);
        mpfr_set_q(wider, fraction, MPFR_RNDN);
    }
    for (unsigned operation = 0; operation < sizeof(functions) / sizeof(*functions); ++operation) {
        /* Evaluate at the independent work budgets before each final requested-budget capture. */
        mpfr_set_prec(work, mpfr_get_prec(first));
        functions[operation](work, first, MPFR_RNDN);
        mpfr_set(expected, work, MPFR_RNDN);
        mpfr_set_prec(work, mpfr_get_prec(wider));
        functions[operation](work, wider, MPFR_RNDN);
        mpfr_set(confirmed, work, MPFR_RNDN);
        require(mpfr_number_p(expected) && mpfr_equal_p(expected, confirmed) &&
                mpfr_signbit(expected) == mpfr_signbit(confirmed));
        printf("INSERT INTO gamma_compact_expected VALUES(%u,%zu,%u,%u,%zu",
               identity, precision, stored, operation, requested);
        if (stored)
            print_value(captured);
        else
            fputs(",NULL,NULL,NULL", stdout);
        print_value(expected);
        puts(") ON CONFLICT(id,bits,stored,operation) DO UPDATE SET requested=excluded.requested,"
             "source_significand=excluded.source_significand,source_scale=excluded.source_scale,"
             "source_negative=excluded.source_negative,significand=excluded.significand,"
             "scale=excluded.scale,negative=excluded.negative;");
    }
    mpfr_clears(captured, first, wider, work, expected, confirmed, (mpfr_ptr)0);
}

/* Preserve every original input identity and precision; building never invokes this generator. */
int main(void)
{
    static const size_t budgets[] = {1, 2, 7, 31, 53, 64, 79, 89, 90, 106, 107, 128, 160, 192, 256};
    puts("-- Finite Gamma expectations independently agreed at two wider MPFR budgets.");
    puts("CREATE TABLE IF NOT EXISTS gamma_compact_expected ("
         "id INTEGER NOT NULL REFERENCES gamma_compact_case(id),bits INTEGER NOT NULL,stored INTEGER NOT NULL,"
         "operation INTEGER NOT NULL,requested INTEGER NOT NULL,source_significand TEXT,source_scale INTEGER,"
         "source_negative INTEGER,significand TEXT NOT NULL,scale INTEGER NOT NULL,negative INTEGER NOT NULL,"
         "PRIMARY KEY(id,bits,stored,operation));");
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,source_text FROM gamma_compact_case ORDER BY id",
                              -1, &rows, NULL) == SQLITE_OK);
    unsigned count = 0;
    int status;
    mpq_t fraction;
    mpq_init(fraction);
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        identity = (unsigned)sqlite3_column_int(rows, 0);
        const char *text = (const char *)sqlite3_column_text(rows, 1);
        require(identity && text && !mpq_set_str(fraction, text, 10));
        mpq_canonicalize(fraction);
        require(mpq_sgn(fraction) > 0);
        for (size_t p = 0; p < sizeof(budgets) / sizeof(*budgets); ++p) {
            emit_case(fraction, budgets[p], 0);
            emit_case(fraction, budgets[p], 1);
        }
        ++count;
    }
    require(status == SQLITE_DONE && count == 29 && sqlite3_finalize(rows) == SQLITE_OK &&
            sqlite3_close(database) == SQLITE_OK);
    mpq_clear(fraction);
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
