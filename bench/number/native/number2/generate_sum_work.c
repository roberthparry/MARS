/**
 * @file generate_sum_work.c
 * @brief Optional independent original finite captures and singly rounded sum/product expectations.
 *
 * Each original source is rounded only to its recorded input budget. Two independently restarted
 * wide MPFR accumulations then agree after the sole final output rounding, including signed zeros
 * and tiny cancellation residues. Nullable source slots and the bounded-decline fixture remain in
 * the persisted catalogue. This utility writes SQL to stdout, never calls Number2 or changes storage,
 * and is neither built nor run by an ordinary finite-accumulation test target.
 * Scaled fused-product fixtures share the same independent accumulation, including the Cartesian
 * real and imaginary combinations. The --scaled-products option emits only this additional cohort.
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
        fprintf(stderr, "Finite accumulation reference failed at identity %u\n", identity);
        exit(1);
    }
}

static void emit_value(mpfr_srcptr value)
{
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_exp_t scale = mpfr_zero_p(value) ? 0 : mpfr_get_z_2exp(magnitude, value);
    mpz_abs(magnitude, magnitude);
    char *hex = mpz_get_str(NULL, 16, magnitude);
    require(hex && mpfr_number_p(value));
    printf(",'%s',%ld,%u", hex, (long)scale, !!mpfr_signbit(value));
    free(hex);
    mpz_clear(magnitude);
}

static void emit_source(unsigned family, unsigned position, size_t precision, mpfr_srcptr source, bool absent)
{
    printf("INSERT INTO finite_work_source_expected VALUES(%u,%u,%u,%zu", family, identity, position, precision);
    if (absent)
        fputs(",NULL,NULL,NULL", stdout);
    else
        emit_value(source);
    puts(") ON CONFLICT(family,id,position) DO UPDATE SET bits=excluded.bits,significand=excluded.significand,"
         "scale=excluded.scale,negative=excluded.negative;");
}

static void emit_answer(unsigned family, size_t precision, mpfr_t *sources, bool *absent,
                        unsigned count, bool subtract)
{
    mpfr_t expected, confirmed;
    mpfr_inits2(precision, expected, confirmed, (mpfr_ptr)0);
    for (unsigned trial = 0; trial < 2; ++trial) {
        mpfr_t sum, first, second;
        mpfr_inits2(trial ? 262144 : 131072, sum, first, second, (mpfr_ptr)0);
        mpfr_set_zero(sum, 1);
        if (!family) {
            for (unsigned i = 0; i < count; ++i)
                if (!absent[i])
                    mpfr_add(sum, sum, sources[i], MPFR_RNDN);
        } else {
            mpfr_mul(first, sources[0], sources[1], MPFR_RNDN);
            mpfr_mul(second, sources[2], sources[3], MPFR_RNDN);
            if (subtract)
                mpfr_sub(sum, first, second, MPFR_RNDN);
            else
                mpfr_add(sum, first, second, MPFR_RNDN);
        }
        mpfr_set(trial ? confirmed : expected, sum, MPFR_RNDN);
        mpfr_clears(sum, first, second, (mpfr_ptr)0);
    }
    require(mpfr_equal_p(expected, confirmed) && mpfr_signbit(expected) == mpfr_signbit(confirmed));
    printf("INSERT INTO finite_work_expected VALUES(%u,%u,%zu", family, identity, precision);
    emit_value(expected);
    puts(") ON CONFLICT(family,id) DO UPDATE SET bits=excluded.bits,significand=excluded.significand,"
         "scale=excluded.scale,negative=excluded.negative;");
    mpfr_clears(expected, confirmed, (mpfr_ptr)0);
}

static void sums(sqlite3 *database)
{
    sqlite3_stmt *cases = NULL, *values = NULL;
    require(sqlite3_prepare_v2(database, "SELECT id,bits FROM finite_sum_case ORDER BY id", -1, &cases, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT position,value FROM finite_sum_value WHERE case_id=?1 "
                              "ORDER BY position", -1, &values, NULL) == SQLITE_OK);
    unsigned fixtures = 0;
    int status;
    while ((status = sqlite3_step(cases)) == SQLITE_ROW) {
        identity = (unsigned)sqlite3_column_int(cases, 0);
        size_t precision = (size_t)sqlite3_column_int64(cases, 1);
        require(identity && precision && sqlite3_bind_int(values, 1, identity) == SQLITE_OK);
        mpfr_t source[16];
        bool absent[16] = {0};
        unsigned count = 0;
        int next;
        while ((next = sqlite3_step(values)) == SQLITE_ROW) {
            require(count < 16 && (unsigned)sqlite3_column_int(values, 0) == count);
            mpfr_init2(source[count], precision);
            absent[count] = sqlite3_column_type(values, 1) == SQLITE_NULL;
            const char *text = (const char *)sqlite3_column_text(values, 1);
            require(absent[count] || (text && !mpfr_set_str(source[count], text, 10, MPFR_RNDN)));
            emit_source(0, count, precision, source[count], absent[count]);
            ++count;
        }
        require(next == SQLITE_DONE && count && sqlite3_reset(values) == SQLITE_OK);
        emit_answer(0, precision, source, absent, count, false);
        for (unsigned i = 0; i < count; ++i)
            mpfr_clear(source[i]);
        ++fixtures;
    }
    require(status == SQLITE_DONE && fixtures == 8 && sqlite3_finalize(values) == SQLITE_OK &&
            sqlite3_finalize(cases) == SQLITE_OK);
}

static void products(sqlite3 *database)
{
    sqlite3_stmt *rows = NULL;
    require(sqlite3_prepare_v2(database, "SELECT id,bits,a,b,c,d,subtract_second "
                              "FROM finite_product_sum_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK);
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        identity = (unsigned)sqlite3_column_int(rows, 0);
        size_t precision = (size_t)sqlite3_column_int64(rows, 1);
        require(identity && precision);
        mpfr_t source[4];
        bool absent[4] = {0};
        for (unsigned i = 0; i < 4; ++i) {
            mpfr_init2(source[i], precision);
            const char *text = (const char *)sqlite3_column_text(rows, 2 + i);
            require(text && !mpfr_set_str(source[i], text, 10, MPFR_RNDN));
            emit_source(1, i, precision, source[i], false);
        }
        emit_answer(1, precision, source, absent, 4, sqlite3_column_int(rows, 6) != 0);
        for (unsigned i = 0; i < 4; ++i)
            mpfr_clear(source[i]);
        ++count;
    }
    require(status == SQLITE_DONE && count == 9 && sqlite3_finalize(rows) == SQLITE_OK);
}

static void scaled_products(sqlite3 *database)
{
    sqlite3_stmt *rows = NULL;
    require(sqlite3_prepare_v2(database, "SELECT * FROM numf_product_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK);
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        identity = (unsigned)sqlite3_column_int(rows, 0);
        size_t input_bits = (size_t)sqlite3_column_int64(rows, 1), bits = (size_t)sqlite3_column_int64(rows, 2);
        require(identity && input_bits && bits);
        mpfr_t source[4];
        bool absent[4] = {0};
        mpq_t ratio;
        mpq_init(ratio);
        for (unsigned i = 0; i < 4; ++i) {
            mpfr_init2(source[i], input_bits);
            const char *text = (const char *)sqlite3_column_text(rows, 3 + i);
            require(text != NULL);
            if (strchr(text, '/')) {
                require(!mpq_set_str(ratio, text, 10));
                mpq_canonicalize(ratio);
                mpfr_set_q(source[i], ratio, MPFR_RNDN);
            } else
                require(!mpfr_set_str(source[i], text, 10, MPFR_RNDN));
            require(!mpfr_mul_2si(source[i], source[i], (long)sqlite3_column_int64(rows, 7 + i), MPFR_RNDN));
            emit_source(2, i, input_bits, source[i], false);
        }
        emit_answer(2, bits, source, absent, 4, sqlite3_column_int(rows, 11) != 0);
        if (identity == 15 || identity == 16) {
            mpfr_swap(source[1], source[2]);
            emit_answer(3, bits, source, absent, 4, true);
            mpfr_swap(source[1], source[3]);
            emit_answer(4, bits, source, absent, 4, false);
        }
        for (unsigned i = 0; i < 4; ++i)
            mpfr_clear(source[i]);
        mpq_clear(ratio);
        ++count;
    }
    require(status == SQLITE_DONE && count == 16 && sqlite3_finalize(rows) == SQLITE_OK);
}

/* Read the retained input catalogue and emit independently agreed captures and final answers. */
int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--scaled-products")))
        return 2;
    puts("-- Finite source captures and final answers independently agreed at two wide MPFR budgets.");
    puts("CREATE TABLE IF NOT EXISTS finite_work_source_expected (family INTEGER NOT NULL,id INTEGER NOT NULL,"
         "position INTEGER NOT NULL,bits INTEGER NOT NULL,significand TEXT,scale INTEGER,negative INTEGER,"
         "PRIMARY KEY(family,id,position));");
    puts("CREATE TABLE IF NOT EXISTS finite_work_expected (family INTEGER NOT NULL,id INTEGER NOT NULL,"
         "bits INTEGER NOT NULL,significand TEXT NOT NULL,scale INTEGER NOT NULL,negative INTEGER NOT NULL,"
         "PRIMARY KEY(family,id));");
    sqlite3 *database = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK);
    if (argc == 1) {
        sums(database);
        products(database);
    }
    scaled_products(database);
    require(sqlite3_close(database) == SQLITE_OK);
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
