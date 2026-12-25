/**
 * @file generate_printf_fixtures.c
 * @brief Optional independent printf-rounding and exact typography expectation generation.
 *
 * MPFR captures each ordinary decimal source at its original precision, then supplies correctly
 * rounded general and scientific output. Two wider pi budgets must agree for named sources.
 * The established Number API supplies exact fraction typography. No Number function is called:
 * this reference-only utility reads the existing catalogue and emits SQL for explicit synchronisation.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpfr.h>
#include <sqlite3.h>

#include "string-t.h"
#include "legacy_number-t.h"

static bool rounding(sqlite3 *database)
{
    sqlite3_stmt *rows = NULL;
    if (sqlite3_prepare_v2(database, "SELECT id,bits,literal FROM printf_oracle_case ORDER BY id",
            -1, &rows, NULL) != SQLITE_OK)
        return false;
    puts("CREATE TABLE IF NOT EXISTS printf_reference_expected ("
            "id INTEGER NOT NULL REFERENCES printf_oracle_case(id),digits INTEGER NOT NULL,"
            "scientific INTEGER NOT NULL,expected TEXT NOT NULL,PRIMARY KEY(id,digits,scientific));");
    const int digits[] = {0, 1, 2, 6, 17, 38, 90, 310};
    unsigned count = 0;
    bool ok = true;
    int status = SQLITE_ERROR;
    while (ok && (status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
        size_t bits = (size_t)sqlite3_column_int64(rows, 1);
        const char *source = (const char *)sqlite3_column_text(rows, 2);
        bool named = source && !strcmp(source, "@π");
        mpfr_t point, wider;
        mpfr_init2(point, named ? 4096 : (mpfr_prec_t)bits);
        mpfr_init2(wider, named ? 8192 : (mpfr_prec_t)bits);
        if (named) {
            mpfr_const_pi(point, MPFR_RNDN);
            mpfr_const_pi(wider, MPFR_RNDN);
        } else {
            ok = source && mpfr_set_str(point, source, 10, MPFR_RNDN) == 0;
            mpfr_set(wider, point, MPFR_RNDN);
        }
        for (unsigned i = 0; ok && i < sizeof(digits) / sizeof(*digits); ++i) {
            for (unsigned scientific = 0; ok && scientific < 2; ++scientific) {
                char *expected = NULL, *confirmed = NULL;
                const char *format = scientific ? "%.*RNE" : "%.*RNg";
                ok = mpfr_asprintf(&expected, format, digits[i], point) >= 0 &&
                        mpfr_asprintf(&confirmed, format, digits[i], wider) >= 0 && !strcmp(expected, confirmed);
                if (ok) {
                    char *sql = sqlite3_mprintf("INSERT INTO printf_reference_expected VALUES(%u,%d,%u,%Q);",
                            identity, digits[i], scientific, expected);
                    ok = sql && puts(sql) >= 0;
                    sqlite3_free(sql);
                    ++count;
                }
                mpfr_free_str(expected);
                mpfr_free_str(confirmed);
            }
        }
        mpfr_clear(point);
        mpfr_clear(wider);
    }
    int finalised = sqlite3_finalize(rows);
    return ok && status == SQLITE_DONE && count == 368 && finalised == SQLITE_OK;
}

static bool typography(sqlite3 *database)
{
    sqlite3_stmt *rows = NULL;
    if (legacy_num_set_default_prec_bits(2048) || sqlite3_prepare_v2(database,
            "SELECT id,literal FROM printf_typography_case ORDER BY id", -1, &rows, NULL) != SQLITE_OK)
        return false;
    puts("CREATE TABLE IF NOT EXISTS printf_typography_expected ("
            "id INTEGER PRIMARY KEY REFERENCES printf_typography_case(id),expected TEXT NOT NULL);");
    unsigned count = 0;
    bool ok = true;
    int status = SQLITE_ERROR;
    while (ok && (status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
        const char *source = (const char *)sqlite3_column_text(rows, 1);
        legacy_number_t value = legacy_num_create_from_string(source);
        string_t *text = legacy_num_is_finite(value) && legacy_num_is_exact(value) ? legacy_num_to_string(value) : NULL;
        char *sql = text ? sqlite3_mprintf("INSERT INTO printf_typography_expected VALUES(%u,%Q);",
                identity, string_c_str(text)) : NULL;
        ok = sql && puts(sql) >= 0;
        sqlite3_free(sql);
        string_free(text);
        legacy_num_destroy(&value);
        ++count;
    }
    int finalised = sqlite3_finalize(rows);
    return ok && status == SQLITE_DONE && count == 22 && finalised == SQLITE_OK;
}

/* Generate optional reference data without constructing or observing a candidate result. */
int main(void)
{
    sqlite3 *database = NULL;
    bool ok = sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK;
    puts("-- Independently rounded original printf sources and established exact typography.");
    if (ok)
        ok = rounding(database) && typography(database);
    int closed = sqlite3_close(database);
    mpfr_free_cache();
    if (!ok || closed != SQLITE_OK)
        return 1;
    fputs("PASS 368 independent decimal roundings and 22 exact typography expectations\n", stderr);
    return 0;
}
