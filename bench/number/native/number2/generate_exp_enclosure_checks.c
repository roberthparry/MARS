/**
 * @file generate_exp_enclosure_checks.c
 * @brief Optional independent original-source and complete real exponential boundary expectations.
 *
 * Exact rationals and binary offsets remain exact; decimal literals and their floating additions are
 * captured at the original physical budget. Named constants are independently regenerated at each
 * wider reference precision. Direct exponential and expm1 evaluations must agree after sole final
 * target rounding. SQL records complete ordinary source ratios, signed zero and physical source
 * budgets as well as every result bit. This utility never calls Number2 or changes fixture storage.
 */
#include <gmp.h>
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
        fprintf(stderr, "Real exponential reference failed at identity %u\n", identity);
        exit(1);
    }
}

static void capture(mpq_ptr exact, mpfr_ptr captured, sqlite3_stmt *row, bool floating)
{
    const char *text = (const char *)sqlite3_column_text(row, 3);
    require(text != NULL);
    if (floating)
        require(!mpfr_set_str(captured, text, 10, MPFR_RNDN) && mpfr_number_p(captured));
    else {
        require(!mpq_set_str(exact, text, 10));
        mpq_canonicalize(exact);
    }
    if (sqlite3_column_type(row, 5) != SQLITE_NULL) {
        int exponent = sqlite3_column_int(row, 5);
        bool negative = sqlite3_column_int(row, 6) != 0;
        mpq_t offset;
        mpq_init(offset);
        mpq_set_ui(offset, 1, 1);
        if (exponent < 0)
            mpq_div_2exp(offset, offset, (unsigned)-exponent);
        else
            mpq_mul_2exp(offset, offset, (unsigned)exponent);
        if (floating) {
            mpfr_t finite_offset;
            mpfr_init2(finite_offset, mpfr_get_prec(captured));
            mpfr_set_q(finite_offset, offset, MPFR_RNDN);
            if (negative)
                mpfr_sub(captured, captured, finite_offset, MPFR_RNDN);
            else
                mpfr_add(captured, captured, finite_offset, MPFR_RNDN);
            mpfr_clear(finite_offset);
        } else if (negative)
            mpq_sub(exact, exact, offset);
        else
            mpq_add(exact, exact, offset);
        mpq_clear(offset);
    }
    if (floating)
        mpfr_get_q(exact, captured);
}

static void fixture(sqlite3_stmt *row)
{
    identity = (unsigned)sqlite3_column_int(row, 0);
    size_t precision = (size_t)sqlite3_column_int64(row, 1);
    unsigned operation = (unsigned)sqlite3_column_int(row, 2);
    unsigned kind = (unsigned)sqlite3_column_int(row, 4);
    const char *text = (const char *)sqlite3_column_text(row, 3);
    bool floating = !kind && text && strpbrk(text, ".eE") != NULL;
    require(identity && precision && operation <= 1 && kind <= 3);
    mpq_t exact;
    mpq_init(exact);
    mpfr_t captured, expected, confirmed;
    mpfr_inits2(precision, captured, expected, confirmed, (mpfr_ptr)0);
    if (!kind)
        capture(exact, captured, row, floating);
    bool negative_zero = floating && mpfr_zero_p(captured) && mpfr_signbit(captured);
    for (unsigned trial = 0; trial < 2; ++trial) {
        mpfr_t input, work;
        mpfr_inits2(precision + (trial ? 512 : 256), input, work, (mpfr_ptr)0);
        if (kind == 1)
            mpfr_const_pi(input, MPFR_RNDN);
        else if (kind == 2) {
            mpfr_set_ui(input, 1, MPFR_RNDN);
            mpfr_exp(input, input, MPFR_RNDN);
        } else if (kind == 3)
            mpfr_const_log2(input, MPFR_RNDN);
        else {
            mpfr_set_q(input, exact, MPFR_RNDN);
            if (!mpq_sgn(exact))
                mpfr_set_zero(input, negative_zero ? -1 : 1);
        }
        (operation ? mpfr_expm1 : mpfr_exp)(work, input, MPFR_RNDN);
        mpfr_set(trial ? confirmed : expected, work, MPFR_RNDN);
        mpfr_clears(input, work, (mpfr_ptr)0);
    }
    require(mpfr_number_p(expected) && mpfr_equal_p(expected, confirmed) &&
            mpfr_signbit(expected) == mpfr_signbit(confirmed));
    printf("INSERT INTO exp_enclosure_expected VALUES(%u,%zu,%zu", identity, precision, kind || floating ? precision : 0);
    if (kind)
        fputs(",NULL,NULL,NULL", stdout);
    else {
        char *top = mpz_get_str(NULL, 10, mpq_numref(exact));
        char *bottom = mpz_get_str(NULL, 10, mpq_denref(exact));
        require(top && bottom);
        printf(",'%s','%s',%u", top, bottom, negative_zero);
        free(top);
        free(bottom);
    }
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_exp_t scale = mpfr_zero_p(expected) ? 0 : mpfr_get_z_2exp(magnitude, expected);
    mpz_abs(magnitude, magnitude);
    char *hex = mpz_get_str(NULL, 16, magnitude);
    require(hex != NULL);
    printf(",'%s',%ld,%u) ON CONFLICT(id) DO UPDATE SET bits=excluded.bits,source_bits=excluded.source_bits,"
           "source_numerator=excluded.source_numerator,source_denominator=excluded.source_denominator,"
           "source_negative_zero=excluded.source_negative_zero,significand=excluded.significand,"
           "scale=excluded.scale,negative=excluded.negative;\n", hex, (long)scale, !!mpfr_signbit(expected));
    free(hex);
    mpz_clear(magnitude);
    mpq_clear(exact);
    mpfr_clears(captured, expected, confirmed, (mpfr_ptr)0);
}

/* Preserve all original scalar, named and binary-offset identities and independently certify their expected rounding. */
int main(void)
{
    puts("-- Original-source real exponential answers agreed at two independent wider MPFR budgets.");
    puts("CREATE TABLE IF NOT EXISTS exp_enclosure_expected (id INTEGER PRIMARY KEY REFERENCES exp_enclosure_case(id),"
         "bits INTEGER NOT NULL,source_bits INTEGER NOT NULL,source_numerator TEXT,source_denominator TEXT,"
         "source_negative_zero INTEGER,significand TEXT NOT NULL,scale INTEGER NOT NULL,negative INTEGER NOT NULL);");
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,operation,source,source_kind,binary_offset,offset_negative "
                              "FROM exp_enclosure_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK);
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture(rows);
        ++count;
    }
    require(status == SQLITE_DONE && count == 2036 && sqlite3_finalize(rows) == SQLITE_OK &&
            sqlite3_close(database) == SQLITE_OK);
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
