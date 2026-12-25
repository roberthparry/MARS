/**
 * @file bench_dms.c
 * @brief Original-source complete owning native DMS timings against the established Number API.
 *
 * Persistent angle fixtures first pass two independent reference budgets. Reference construction
 * preserves source coordinates; unequal output or unsupported named Cartesian policy remains a
 * diagnostic. Raw sequential CPU/wall samples include every result's creation and release.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "dms_reference.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    number_t source;
    legacy_number_t reference;
    bool radians;
    int places;
    volatile size_t bytes;
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL DMS benchmark: %s\n", message); exit(1); }
}

static number_t literal(const char *source)
{
    number_t result = {0};
    if (*source == '@') num_constant_value(source + 1, &result);
    else result = num_create_from_string(source);
    require(num_is_valid(result), "persistent original angle");
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        string_t *text = engine ? legacy_num_to_dms(fixture->reference, fixture->radians, fixture->places) :
                                 num_to_dms(fixture->source, fixture->radians, fixture->places);
        require(text != NULL, "complete owning sexagesimal result");
        fixture->bytes += string_byte_length(text);
        string_free(text);
    }
}

/* Qualify exact output and complete source capture before rotating sequential owning samples. */
int main(int argc, char **argv)
{
    require(argc == 2, "usage: bench_dms CASE_ID");
    unsigned id = (unsigned)strtoul(argv[1], NULL, 10);
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT bits,real,imaginary,radians,places,expected,domain_error "
                              "FROM dms_case WHERE id=?1", -1, &query, NULL) == SQLITE_OK &&
            sqlite3_bind_int(query, 1, (int)id) == SQLITE_OK && sqlite3_step(query) == SQLITE_ROW,
            "existing persistent fixture");
    require(!sqlite3_column_int(query, 6), "benchmark requires a valid-domain fixture");
    size_t bits = (size_t)sqlite3_column_int(query, 0);
    require(!num_set_default_prec_bits(bits) && !legacy_num_set_default_prec_bits(bits), "matching initial defaults");
    const char *source = (const char *)sqlite3_column_text(query, 1);
    bool named = *source == '@', cartesian = sqlite3_column_type(query, 2) != SQLITE_NULL;
    number_t real = literal(source), imaginary = {0};
    fixture_t fixture = {.radians = sqlite3_column_int(query, 3) != 0, .places = sqlite3_column_int(query, 4)};
    if (cartesian) {
        imaginary = literal((const char *)sqlite3_column_text(query, 2));
        fixture.source = num_create_from_parts(real, imaginary);
    } else fixture.source = num_clone(real);
    string_t *native = num_to_dms(fixture.source, fixture.radians, fixture.places);
    string_t *expected = test_dms_reference(fixture.source, named ? source + 1 : NULL, fixture.radians, fixture.places, 512);
    string_t *wider = test_dms_reference(fixture.source, named ? source + 1 : NULL, fixture.radians, fixture.places, 1024);
    require(native && expected && wider && !strcmp(string_c_str(expected), string_c_str(wider)) &&
            !strcmp(string_c_str(native), string_c_str(expected)), "independent output agreement before timing");
    bool source_equal = named ? !cartesian && legacy_num_constant_value(source + 1, &fixture.reference) :
                        bench_number_try_from_number(fixture.source, bits, cartesian, &fixture.reference);
    string_t *reference = source_equal ? legacy_num_to_dms(fixture.reference, fixture.radians, fixture.places) : NULL;
    bool equivalent = reference && !strcmp(string_c_str(native), string_c_str(reference));
    printf("# fixture,%u,bits,%zu,source_equal,%u,legacy_number_output_equal,%u\n", id, bits, source_equal, equivalent);
    if (reference && !equivalent)
        printf("# diagnostic,native=[%s],number=[%s]\n", string_c_str(native), string_c_str(reference));
    string_free(native); string_free(expected); string_free(wider); string_free(reference);
    sqlite3_finalize(query); sqlite3_close(database);
    bench_measurements_t observations;
    require(bench_measure(run, &fixture, 1u | (equivalent ? 2u : 0u), .02, &observations), "complete owning samples");
    double cpu[2] = {0}, wall[2] = {0};
    for (unsigned engine = 0; engine < (equivalent ? 2u : 1u); ++engine) {
        unsigned cpu_flags, wall_flags;
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) &&
                bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags), "preserve clock flags");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", id, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                   (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
    }
    if (equivalent) printf("ratio,%u,1,%.9g,%.9g,%.12g,%.12g\n", id, cpu[0] / cpu[1], wall[0] / wall[1], cpu[0], cpu[1]);
    num_destroy(&real); num_destroy(&imaginary); num_destroy(&fixture.source); legacy_num_destroy(&fixture.reference);
    return 0;
}
