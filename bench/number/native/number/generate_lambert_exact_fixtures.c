/**
 * @file generate_lambert_exact_fixtures.c
 * @brief Optional independent canonicalisation of the original exact Lambert expectations.
 *
 * The established rational literals remain unchanged in the maintained catalogue. GMP parses and
 * reduces both coordinates of each valid original case, emitting complete unsigned hexadecimal
 * magnitudes and a separate numerator sign. No candidate numerical function is called. This explicit
 * reference utility writes SQL to stdout; ordinary tests only read the persisted answers and never
 * generate or update test storage.
 */
#include <gmp.h>
#include <stdbool.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>

/* Reproduce complete canonical answers from the independent original rational literals. */
int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    bool ok = sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,expected_real,expected_imaginary FROM lambert_exact_case "
                    "WHERE valid=1 ORDER BY id", -1, &rows, NULL) == SQLITE_OK;
    puts("-- Canonical magnitudes independently reduced from the original Lambert rational literals.");
    puts("CREATE TABLE IF NOT EXISTS lambert_exact_expected ("
            "id INTEGER NOT NULL REFERENCES lambert_exact_case(id),component INTEGER NOT NULL,"
            "numerator TEXT NOT NULL,denominator TEXT NOT NULL,negative INTEGER NOT NULL,"
            "PRIMARY KEY(id,component));");
    mpq_t value;
    mpq_init(value);
    unsigned count = 0;
    int status = SQLITE_ERROR;
    while (ok && (status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
        for (unsigned component = 0; ok && component < 2; ++component) {
            const char *literal = (const char *)sqlite3_column_text(rows, (int)component + 1);
            ok = literal && !mpq_set_str(value, literal, 10) && mpz_sgn(mpq_denref(value));
            if (!ok)
                break;
            mpq_canonicalize(value);
            bool negative = mpq_sgn(value) < 0;
            mpz_abs(mpq_numref(value), mpq_numref(value));
            char *numerator = mpz_get_str(NULL, 16, mpq_numref(value));
            char *denominator = mpz_get_str(NULL, 16, mpq_denref(value));
            char *sql = numerator && denominator ? sqlite3_mprintf(
                    "INSERT INTO lambert_exact_expected VALUES(%u,%u,%Q,%Q,%u);",
                    identity, component, numerator, denominator, negative) : NULL;
            ok = sql && puts(sql) >= 0;
            sqlite3_free(sql);
            free(numerator);
            free(denominator);
            ++count;
        }
    }
    mpq_clear(value);
    int finalised = sqlite3_finalize(rows), closed = sqlite3_close(database);
    if (!ok || status != SQLITE_DONE || count != 94 || finalised != SQLITE_OK || closed != SQLITE_OK ||
            fflush(stdout) || ferror(stdout)) {
        fputs("Independent Lambert fixture generation failed\n", stderr);
        return 1;
    }
    return 0;
}
