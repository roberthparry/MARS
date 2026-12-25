/**
 * @file bench_display.c
 * @brief Matched public presentation-query timing against Number with unchanged original values.
 *
 * Persistent fixtures provide scalar and independent complex components. Both engines construct the
 * same literals at the same default precision. Policy-matched results are checked before sequential
 * rotating CPU/wall measurements; every raw sample and outlier flag is retained. Explicit private
 * override fixtures remain in ordinary tests rather than comparing unequal construction policies.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    number_t candidate;
    legacy_number_t reference;
    unsigned query;
} fixture_t;

static volatile unsigned sink;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL presentation benchmark errno=%d: %s\n", errno, message); exit(1); }
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    if (!engine) {
        if (!fixture->query) {
            for (size_t n = 0; n < repetitions; ++n) sink += num_display_kind(fixture->candidate);
        } else {
            bool imaginary = fixture->query == 2;
            for (size_t n = 0; n < repetitions; ++n)
                sink += num_component_display(fixture->candidate, imaginary);
        }
    } else {
        if (!fixture->query) {
            for (size_t n = 0; n < repetitions; ++n) sink += legacy_num_display_kind(fixture->reference);
        } else {
            bool imaginary = fixture->query == 2;
            for (size_t n = 0; n < repetitions; ++n)
                sink += legacy_num_component_display(fixture->reference, imaginary);
        }
    }
}

int main(int argc, char **argv)
{
    require(argc >= 1 && argc <= 3, "optional persistent case id and minimum calibration seconds");
    unsigned selected = argc >= 2 ? (unsigned)strtoul(argv[1], NULL, 10) : 0;
    double minimum = argc == 3 ? strtod(argv[2], NULL) : .01;
    require(minimum > 0 && minimum <= 1, "positive bounded minimum calibration duration");
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "open persistent database read-only");
    const char *sql = "SELECT * FROM display_policy_case WHERE real_policy=0 AND imaginary_policy=0 "
        "AND parent_policy=0 AND (?1=0 OR id=?1) ORDER BY id";
    require(sqlite3_prepare_v2(database, sql, -1, &rows, NULL) == SQLITE_OK, "read matched source fixtures");
    sqlite3_bind_int(rows, 1, (int)selected);
    static const size_t precisions[] = {53, 128, 512};
    unsigned failures = 0, comparisons = 0;
    while (sqlite3_step(rows) == SQLITE_ROW) {
        unsigned id = (unsigned)sqlite3_column_int(rows, 0);
        const char *r = (const char *)sqlite3_column_text(rows, 2);
        const char *i = (const char *)sqlite3_column_text(rows, 3);
        for (unsigned p = 0; p < 3; ++p) {
            require(!num_set_default_prec_bits(precisions[p]) && !legacy_num_set_default_prec_bits(precisions[p]),
                    "matched selected source precision");
            fixture_t fixture = {0};
            number_t re = !strcmp(r, "@pi") ? num_clone(NUM_PI) : num_create_from_string(r);
            legacy_number_t rr = !strcmp(r, "@pi") ? legacy_num_clone(LEGACY_NUM_PI) : legacy_num_create_from_string(r);
            if (i) {
                number_t im = num_create_from_string(i);
                legacy_number_t ri = legacy_num_create_from_string(i);
                fixture.candidate = num_create_from_parts(re, im);
                legacy_number_t product = legacy_num_mul(LEGACY_NUM_I, ri);
                fixture.reference = legacy_num_add(rr, product);
                legacy_num_destroy(&product);
                num_destroy(&im); legacy_num_destroy(&ri);
            } else {
                fixture.candidate = num_clone(re); fixture.reference = legacy_num_clone(rr);
            }
            num_destroy(&re); legacy_num_destroy(&rr);
            require(num_is_valid(fixture.candidate), "valid candidate");
            for (unsigned q = 0; q < 3; ++q) {
                fixture.query = q;
                unsigned candidate = q ? num_component_display(fixture.candidate, q == 2) :
                                         num_display_kind(fixture.candidate);
                unsigned reference = q ? legacy_num_component_display(fixture.reference, q == 2) :
                                         legacy_num_display_kind(fixture.reference);
                require(candidate == reference, "same presentation result before timing");
                bench_measurements_t observations;
                require(bench_measure(run, &fixture, 3, minimum, &observations), "sequential rotating measurements");
                double cpu[2], wall[2];
                for (unsigned engine = 0; engine < 2; ++engine) {
                    unsigned cf, wf;
                    require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cf) &&
                            bench_measure_audit(observations.wall[engine], wall + engine, &wf), "raw outlier audit");
                    for (unsigned n = 0; n < BENCH_MEASURE_SAMPLES; ++n)
                        printf("sample,%u,%zu,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", id, precisions[p], q,
                               engine, n, observations.repetitions[engine], observations.cpu[engine][n],
                               observations.wall[engine][n], (cf >> n) & 1u, (wf >> n) & 1u);
                }
                printf("comparison,%u,%zu,%u,%.12g,%.12g,%.9g,%.9g\n", id, precisions[p], q,
                       cpu[0], cpu[1], cpu[0] / cpu[1], wall[0] / wall[1]);
                fflush(stdout);
                failures += cpu[0] > 1.01 * cpu[1] || wall[0] > 1.01 * wall[1];
                ++comparisons;
            }
            num_destroy(&fixture.candidate); legacy_num_destroy(&fixture.reference);
        }
    }
    sqlite3_finalize(rows); sqlite3_close(database);
    printf("# complete,%u,%u\n", comparisons, failures);
    return failures != 0;
}
