/**
 * @file generate_binary64.c
 * @brief Optional independent finite conversion boundaries, named snapshots and exact source captures.
 *
 * The retained source-neighbour grid is reconstructed through MPFR at each original precision.
 * SQL contains every complete source significand and its independently rounded binary64 encoding.
 * Original catalogue encodings are verified separately, preserving decimal captures and exact ratios.
 * The five ordered pi generations retain growth and return to a smaller budget. This utility never
 * calls Number2 or writes catalogue storage, and ordinary conversion tests need no reference library.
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
        fprintf(stderr, "Binary64 reference failed at identity %u\n", identity);
        exit(1);
    }
}

static uint64_t encoding(double value)
{
    uint64_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static void verify_catalogue(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,precision,real,shift,expected FROM binary64_case ORDER BY id",
                              -1, &rows, NULL) == SQLITE_OK);
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        identity = (unsigned)sqlite3_column_int(rows, 0);
        size_t precision = (size_t)sqlite3_column_int64(rows, 1);
        const char *text = (const char *)sqlite3_column_text(rows, 2);
        long shift = (long)sqlite3_column_int64(rows, 3);
        const char *encoded = (const char *)sqlite3_column_text(rows, 4);
        char *end;
        require(identity && precision && text && encoded);
        uint64_t expected = strtoull(encoded, &end, 16);
        require(!*end && strlen(encoded) == 16);
        for (unsigned trial = 0; trial < 2; ++trial) {
            mpfr_t source, captured;
            mpfr_init2(source, precision + (trial ? 512 : 256));
            mpfr_init2(captured, precision);
            if (strpbrk(text, ".eE")) {
                require(!mpfr_set_str(captured, text, 10, MPFR_RNDN));
                mpfr_set(source, captured, MPFR_RNDN);
            } else {
                mpq_t ratio;
                mpq_init(ratio);
                require(!mpq_set_str(ratio, text, 10));
                mpq_canonicalize(ratio);
                mpfr_set_q(source, ratio, MPFR_RNDN);
                mpq_clear(ratio);
            }
            mpfr_mul_2si(source, source, shift, MPFR_RNDN);
            require(encoding(mpfr_get_d(source, MPFR_RNDN)) == expected);
            mpfr_clears(source, captured, (mpfr_ptr)0);
        }
        ++count;
    }
    require(status == SQLITE_DONE && count == 38 && sqlite3_finalize(rows) == SQLITE_OK &&
            sqlite3_close(database) == SQLITE_OK);
    fprintf(stderr, "PASS optional binary64 catalogue references: %u checks\n", count * 2);
}

static void emit_source(mpfr_srcptr value, int exponent, unsigned variant)
{
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_exp_t scale = mpfr_get_z_2exp(magnitude, value);
    mpz_abs(magnitude, magnitude);
    char *hex = mpz_get_str(NULL, 16, magnitude);
    require(hex != NULL);
    printf("INSERT INTO binary64_source_expected VALUES(%u,%ld,%d,%u,'%s',%ld,%u,'%016" PRIx64 "') "
           "ON CONFLICT(id) DO UPDATE SET precision=excluded.precision,exponent=excluded.exponent,"
           "variant=excluded.variant,significand=excluded.significand,scale=excluded.scale,"
           "negative=excluded.negative,expected=excluded.expected;\n",
           identity, (long)mpfr_get_prec(value), exponent, variant, hex, (long)scale,
           !!mpfr_signbit(value), encoding(mpfr_get_d(value, MPFR_RNDN)));
    free(hex);
    mpz_clear(magnitude);
}

/* Preserve the complete original neighbour stream and ordered named-precision generations. */
int main(void)
{
    verify_catalogue();
    puts("-- Independent original binary64 source-neighbour and named-snapshot expectations.");
    puts("CREATE TABLE IF NOT EXISTS binary64_source_expected (id INTEGER PRIMARY KEY,precision INTEGER NOT NULL,"
         "exponent INTEGER NOT NULL,variant INTEGER NOT NULL,significand TEXT NOT NULL,scale INTEGER NOT NULL,"
         "negative INTEGER NOT NULL,expected TEXT NOT NULL);");
    static const unsigned precisions[] = {2, 7, 53, 64, 106, 128, 256, 1024, 6656};
    static const int exponents[] = {-100000, -1076, -1075, -1074, -1023, -1022, -1, 0, 1, 1023, 1024, 100000};
    identity = 0;
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        mpfr_t source;
        mpfr_init2(source, precisions[p]);
        for (unsigned e = 0; e < sizeof(exponents) / sizeof(*exponents); ++e) {
            for (unsigned variant = 0; variant < 6; ++variant) {
                mpfr_set_ui_2exp(source, 1, exponents[e], MPFR_RNDN);
                if (variant % 3 == 1)
                    mpfr_nextabove(source);
                if (variant % 3 == 2)
                    mpfr_nextbelow(source);
                if (variant >= 3)
                    mpfr_neg(source, source, MPFR_RNDN);
                ++identity;
                emit_source(source, exponents[e], variant);
            }
        }
        mpfr_clear(source);
    }
    puts("CREATE TABLE IF NOT EXISTS binary64_named_expected (id INTEGER PRIMARY KEY,"
         "precision INTEGER NOT NULL,expected TEXT NOT NULL);");
    static const unsigned named_precisions[] = {53, 128, 512, 6656, 53};
    for (unsigned i = 0; i < sizeof(named_precisions) / sizeof(*named_precisions); ++i) {
        mpfr_t value;
        mpfr_init2(value, named_precisions[i]);
        mpfr_const_pi(value, MPFR_RNDN);
        printf("INSERT INTO binary64_named_expected VALUES(%u,%u,'%016" PRIx64 "') "
               "ON CONFLICT(id) DO UPDATE SET precision=excluded.precision,expected=excluded.expected;\n",
               i + 1, named_precisions[i], encoding(mpfr_get_d(value, MPFR_RNDN)));
        mpfr_clear(value);
    }
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
