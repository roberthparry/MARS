/**
 * @file generate_display_native.c
 * @brief Persist established mathematical presentation categories for native regression tests.
 *
 * This optional reference utility reads every original presentation fixture and records
 * whole, real and imaginary categories at each retained precision. Only this generator
 * links the established Number implementation; ordinary tests consume immutable SQL
 * expectations and call the candidate public API without a reference numerical library.
 */
#include <sqlite3.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"

static number_t (*const operations[])(number_t) = {
    [0]  = num_exp,
    [1]  = num_log,
    [2]  = num_log10,
    [3]  = num_sin,
    [4]  = num_cos,
    [5]  = num_tan,
    [6]  = num_asin,
    [7]  = num_acos,
    [8]  = num_atan,
    [9]  = num_sinh,
    [10] = num_cosh,
    [11] = num_tanh,
    [12] = num_asinh,
    [13] = num_acosh,
    [14] = num_atanh,
    [15] = num_sqrt,
    [16] = num_cubrt,
    [17] = num_gamma,
    [18] = num_lgamma,
    [19] = num_erf,
    [20] = num_erfc,
    [21] = num_floor,
    [22] = num_ceil,
    [23] = num_round,
    [24] = num_sinc,
    [25] = num_normal_cdf,
    [26] = num_step,
    [27] = num_rect,
    [28] = num_tri,
};

static void require(bool condition)
{
    if (!condition) {
        fputs("Mathematical presentation fixture generation failed\n", stderr);
        exit(1);
    }
}

/* Preserve the original fixture identities, operation mapping and selected precision budgets. */
int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK);
    require(sqlite3_prepare_v2(database, "SELECT id,operation,input FROM display_math_case ORDER BY id",
                             -1, &rows, NULL) == SQLITE_OK);
    puts("-- Established presentation expectations; ordinary tests require no numerical reference library.");
    puts("CREATE TABLE IF NOT EXISTS display_math_expected ("
         "id INTEGER NOT NULL REFERENCES display_math_case(id), bits INTEGER NOT NULL,"
         "whole INTEGER NOT NULL, real INTEGER NOT NULL, imaginary INTEGER NOT NULL, PRIMARY KEY(id,bits));");
    static const size_t precisions[] = {53, 128, 512};
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
        unsigned operation = (unsigned)sqlite3_column_int(rows, 1);
        const char *literal = (const char *)sqlite3_column_text(rows, 2);
        require(identity && literal && operation < sizeof(operations) / sizeof(*operations));
        for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            require(!num_set_default_prec_bits(precisions[p]));
            number_t input = !strcmp(literal, "pi") ? num_clone(NUM_PI) : !strcmp(literal, "pi/2") ?
                num_clone(NUM_PI_2) : num_create_from_string(literal);
            number_t result = operations[operation](input);
            printf("INSERT INTO display_math_expected VALUES(%u,%zu,%u,%u,%u) "
                   "ON CONFLICT(id,bits) DO UPDATE SET whole=excluded.whole,real=excluded.real,"
                   "imaginary=excluded.imaginary;\n", identity, precisions[p], num_display_kind(result),
                   num_component_display(result, false), num_component_display(result, true));
            num_destroy(&result);
            num_destroy(&input);
        }
        ++count;
    }
    require(status == SQLITE_DONE && count == 40);
    require(sqlite3_finalize(rows) == SQLITE_OK && sqlite3_close(database) == SQLITE_OK);
    return fflush(stdout) == EOF || ferror(stdout);
}
