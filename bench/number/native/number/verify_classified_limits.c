/**
 * @file verify_classified_limits.c
 * @brief Optional independent reference verification of the retained Gamma and zeta limit catalogues.
 *
 * MPFR supplies forward non-finite limits. The retained signed leading polygamma
 * asymptotic and positive zeta auxiliary limit cover operations without a direct
 * reference entry point. Every original fixture is checked at all retained budgets,
 * including the union of the two suites' precisions. Ordinary tests do not compile
 * this utility or link its numerical reference libraries. Catalogue storage is read-only.
 */
#include <limits.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned identity;

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "Classified limit reference verification failed at case %u\n", identity);
        exit(1);
    }
}

static void gamma_reference(mpfr_ptr result, mpfr_srcptr source, unsigned operation)
{
    static int (*const forward[])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {
        mpfr_gamma, mpfr_lngamma, mpfr_digamma
    };
    static const unsigned orders[] = {0, 1, 2, 3, 4, 17, 64, UINT_MAX};
    if (operation < sizeof(forward) / sizeof(*forward)) {
        forward[operation](result, source, MPFR_RNDN);
        return;
    }
    if (operation == 3 || operation == 4 || operation >= 13) {
        unsigned order = operation < 5 ? operation - 2 : orders[operation - 13];
        if (!order) {
            mpfr_digamma(result, source, MPFR_RNDN);
            return;
        }
        if (mpfr_inf_p(source) && !mpfr_signbit(source)) {
            mpfr_set_zero(result, order & 1 ? 1 : -1);
            return;
        }
    }
    mpfr_set_nan(result);
}

static void zeta_reference(mpfr_ptr result, mpfr_srcptr source, unsigned operation)
{
    if (!operation)
        mpfr_zeta(result, source, MPFR_RNDN);
    else if (mpfr_inf_p(source) && !mpfr_signbit(source))
        mpfr_set_zero(result, 1);
    else
        mpfr_set_nan(result);
}

/* Verify every original identity without invoking the implementation under test. */
int main(void)
{
    static const struct {
        const char *table;
        unsigned count;
        unsigned operations;
        void (*reference)(mpfr_ptr, mpfr_srcptr, unsigned);
    } families[] = {
        {"gamma_classified_case", 63, 21, gamma_reference},
        {"zeta_classified_case", 6, 2, zeta_reference},
    };
    static const size_t budgets[] = {1, 2, 7, 53, 106, 256, 1024, 6656, 16384, 65536};
    sqlite3 *database = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK);
    unsigned checked = 0;
    for (size_t family = 0; family < sizeof(families) / sizeof(*families); ++family) {
        sqlite3_stmt *rows = NULL;
        char *query = sqlite3_mprintf("SELECT id,operation,source_text,expected_text FROM %s ORDER BY id",
                                     families[family].table);
        require(query && sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK);
        sqlite3_free(query);
        unsigned count = 0;
        int status;
        while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
            identity = (unsigned)sqlite3_column_int(rows, 0);
            unsigned operation = (unsigned)sqlite3_column_int(rows, 1);
            const char *text = (const char *)sqlite3_column_text(rows, 2);
            const char *wanted = (const char *)sqlite3_column_text(rows, 3);
            require(identity && operation < families[family].operations && text && wanted);
            for (size_t p = 0; p < sizeof(budgets) / sizeof(*budgets); ++p) {
                mpfr_t source, expected, independent;
                mpfr_inits2(budgets[p], source, expected, independent, (mpfr_ptr)0);
                require(!mpfr_set_str(source, text, 10, MPFR_RNDN) &&
                        !mpfr_set_str(expected, wanted, 10, MPFR_RNDN));
                families[family].reference(independent, source, operation);
                require((mpfr_nan_p(expected) && mpfr_nan_p(independent)) ||
                        (mpfr_equal_p(expected, independent) && mpfr_signbit(expected) == mpfr_signbit(independent)));
                mpfr_clears(source, expected, independent, (mpfr_ptr)0);
                ++checked;
            }
            ++count;
        }
        require(status == SQLITE_DONE && count == families[family].count && sqlite3_finalize(rows) == SQLITE_OK);
    }
    require(sqlite3_close(database) == SQLITE_OK && checked == 690);
    mpfr_free_cache();
    printf("PASS optional classified references: %u independent fixture-precision checks\n", checked);
    return 0;
}
