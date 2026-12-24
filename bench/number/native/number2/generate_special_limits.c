/**
 * @file generate_special_limits.c
 * @brief Optional independent verification and persisted named controls for Gaussian and integral limits.
 *
 * Every original canonical limit is checked directly through the independent reference table.
 * Inverse error functions of Catalan's constant are independently restarted at two wider budgets;
 * only their final one-bit answers are emitted as SQL. This utility never invokes Number2 and
 * reads the catalogue without changing it. Ordinary native tests need neither it nor MPFR.
 */
#include <gmp.h>
#include <limits.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "special_limits_reference.h"
#define MARS_ERROR_INVERSE_REFERENCE_ACCESS
#include "error_inverse_reference.h"

static unsigned identity;

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "Special-limit reference failed at identity %u\n", identity);
        exit(1);
    }
}

static void verify_limits(void)
{
    static const size_t budgets[] = {1, 2, 7, 53, 106, 128, 256, 6656};
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,family,source,expected FROM special_limit_case ORDER BY id",
                              -1, &rows, NULL) == SQLITE_OK);
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        identity = (unsigned)sqlite3_column_int(rows, 0);
        unsigned family = (unsigned)sqlite3_column_int(rows, 1);
        const char *text = (const char *)sqlite3_column_text(rows, 2);
        const char *wanted = (const char *)sqlite3_column_text(rows, 3);
        test_special_limit_fn operation = test_special_limit_operation(family);
        require(identity && text && wanted && operation);
        for (size_t p = 0; p < sizeof(budgets) / sizeof(*budgets); ++p) {
            mpfr_t source, work, independent, expected;
            mpfr_inits2(budgets[p] + 512, source, work, (mpfr_ptr)0);
            mpfr_inits2(budgets[p], independent, expected, (mpfr_ptr)0);
            require(!mpfr_set_str(source, text, 10, MPFR_RNDN) &&
                    !mpfr_set_str(expected, wanted, 10, MPFR_RNDN) &&
                    operation(work, source, MPFR_RNDN) != INT_MIN);
            mpfr_set(independent, work, MPFR_RNDN);
            require((mpfr_nan_p(expected) && mpfr_nan_p(independent)) ||
                    (mpfr_equal_p(expected, independent) && mpfr_signbit(expected) == mpfr_signbit(independent)));
            mpfr_clears(source, work, independent, expected, (mpfr_ptr)0);
        }
        ++count;
    }
    require(status == SQLITE_DONE && count == 43 && sqlite3_finalize(rows) == SQLITE_OK &&
            sqlite3_close(database) == SQLITE_OK);
    fprintf(stderr, "PASS optional special-limit references: %u fixture-precision checks\n",
            count * (unsigned)(sizeof(budgets) / sizeof(*budgets)));
}

static void emit_named(void)
{
    puts("-- Named inverse-error controls independently restarted with wider MPFR references.");
    puts("CREATE TABLE IF NOT EXISTS special_limit_named_expected (id INTEGER PRIMARY KEY,"
         "family INTEGER NOT NULL,bits INTEGER NOT NULL,significand TEXT NOT NULL,"
         "scale INTEGER NOT NULL,negative INTEGER NOT NULL);");
    for (unsigned family = 2; family <= 3; ++family) {
        identity = family - 1;
        mpfr_t target, wider_target, expected, confirmed;
        mpfr_init2(target, 1024);
        mpfr_init2(wider_target, 2048);
        mpfr_inits2(1, expected, confirmed, (mpfr_ptr)0);
        mpfr_const_catalan(target, MPFR_RNDN);
        mpfr_const_catalan(wider_target, MPFR_RNDN);
        require(error_inverse_reference(expected, target, family == 3, 512) &&
                error_inverse_reference(confirmed, wider_target, family == 3, 1024) &&
                mpfr_number_p(expected) && mpfr_equal_p(expected, confirmed) &&
                mpfr_signbit(expected) == mpfr_signbit(confirmed));
        mpz_t magnitude;
        mpz_init(magnitude);
        mpfr_exp_t scale = mpfr_get_z_2exp(magnitude, expected);
        mpz_abs(magnitude, magnitude);
        char *hex = mpz_get_str(NULL, 16, magnitude);
        require(hex != NULL);
        printf("INSERT INTO special_limit_named_expected VALUES(%u,%u,1,'%s',%ld,%u) "
               "ON CONFLICT(id) DO UPDATE SET family=excluded.family,bits=excluded.bits,"
               "significand=excluded.significand,scale=excluded.scale,negative=excluded.negative;\n",
               identity, family, hex, (long)scale, !!mpfr_signbit(expected));
        free(hex);
        mpz_clear(magnitude);
        mpfr_clears(target, wider_target, expected, confirmed, (mpfr_ptr)0);
    }
}

/* Building never invokes this read-only reference utility or modifies persistent fixtures. */
int main(void)
{
    verify_limits();
    emit_named();
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
