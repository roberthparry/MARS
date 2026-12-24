/**
 * @file verify_division_fixtures.c
 * @brief Optional independent verification of native exact division-midpoint fixture construction.
 *
 * GMP expands the original algebra independently and verifies every constructed numerator bit,
 * binary scale and analytic quotient. Both the full seeded stream and its original isolated-case
 * stream are retained. A small boundary grid additionally checks carry and canonicalisation edges.
 * No candidate numerical operation or timing is run; ordinary tests never build or invoke this tool.
 */
#include <errno.h>
#include <gmp.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "division_fixture.h"

static uint64_t state;
static size_t checked;

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "Independent division fixture failure after %zu checked cases, errno=%d\n", checked, errno);
        exit(1);
    }
}

static uint64_t next_word(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static void verify(const uint64_t *divisor, size_t count, size_t precision)
{
    mpz_t d, q, n, expected, actual;
    mpz_inits(d, q, n, expected, actual, (mpz_ptr)0);
    mpz_import(d, count, -1, sizeof(*divisor), 0, 0, divisor);
    for (unsigned dense = 0; dense < 2; ++dense)
        for (unsigned odd = 0; odd < 2; ++odd) {
            mpz_set_ui(q, 1);
            mpz_mul_2exp(q, q, dense ? precision : precision - 1);
            if (dense)
                mpz_sub_ui(q, q, odd ? 1 : 2);
            else
                mpz_add_ui(q, q, odd);
            for (int offset = -1; offset <= 1; ++offset) {
                test_division_fixture_t fixture = {0};
                require(test_division_fixture_make(divisor, count, precision, dense, odd, offset, &fixture));
                mpz_mul_2exp(n, q, 1);
                mpz_add_ui(n, n, 1);
                mpz_mul(n, n, d);
                if (offset < 0)
                    mpz_sub_ui(n, n, 1);
                else if (offset > 0)
                    mpz_add_ui(n, n, 1);
                mpz_import(actual, fixture.source_count, -1, sizeof(uint64_t), 0, 0, fixture.source_words);
                require(mpz_sizeinbase(actual, 2) == fixture.source_bits && mpz_odd_p(actual));
                mpz_mul_2exp(actual, actual, (mp_bitcnt_t)fixture.source_scale);
                require(!mpz_cmp(actual, n));
                mpz_set(expected, q);
                if (offset > 0 || (!offset && odd))
                    mpz_add_ui(expected, expected, 1);
                mpz_import(actual, fixture.expected_count, -1, sizeof(uint64_t), 0, 0, fixture.expected_words);
                require(!mpz_cmp(actual, expected));
                test_division_fixture_clear(&fixture);
                require(!fixture.source_words && !fixture.expected_words && !fixture.source_count && !fixture.source_bits);
                ++checked;
            }
        }
    mpz_clears(d, q, n, expected, actual, (mpz_ptr)0);
}

/* Verify all original normal/isolated streams and small carry boundaries without collecting timings. */
int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT p.bits,w.words FROM wide_division_words w "
                    "CROSS JOIN wide_division_precision p ORDER BY w.id*100+p.id", -1, &rows, NULL) == SQLITE_OK);
    uint64_t divisor[2048];
    for (unsigned isolated = 0; isolated < 2; ++isolated) {
        state = UINT64_C(0xa1bf03de8732594c);
        unsigned count = 0;
        int status;
        while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
            size_t precision = (size_t)sqlite3_column_int64(rows, 0), words = (size_t)sqlite3_column_int64(rows, 1);
            require(words && words <= 2048);
            if (isolated)
                state = UINT64_C(0xa1bf03de8732594c);
            for (size_t i = 0; i < words; ++i)
                divisor[i] = next_word();
            divisor[0] |= 1;
            divisor[words - 1] |= UINT64_C(1) << 63;
            verify(divisor, words, precision);
            ++count;
        }
        require(status == SQLITE_DONE && count == 66 && sqlite3_reset(rows) == SQLITE_OK);
    }
    const uint64_t small[] = {1, 3, UINT64_MAX};
    for (size_t precision = 2; precision <= 70; ++precision)
        for (unsigned i = 0; i < sizeof(small) / sizeof(*small); ++i)
            verify(small + i, 1, precision);
    require(sqlite3_finalize(rows) == SQLITE_OK && sqlite3_close(database) == SQLITE_OK && checked == 4068);
    printf("PASS independent native division fixtures: %zu exact sources and analytic answers\n", checked);
    return 0;
}
