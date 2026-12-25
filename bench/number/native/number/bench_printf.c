/**
 * @file bench_printf.c
 * @brief Complete owning native output timings against original-input Number and MPFR formatting.
 *
 * Persistent literal cases first establish expected output. Reference sources retain every original bit;
 * unequal reference output is an explicit diagnostic rather than a win. Each timed iteration includes
 * formatting and release. Independent CPU/wall outlier flags and all raw samples remain in the output.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    number_t source;
    legacy_number_t reference;
    mpfr_t floating;
    char *format;
    char independent_format[80];
    volatile size_t bytes;
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL printf benchmark: %s\n", message); exit(1); }
}

static number_t literal(const char *source)
{
    number_t result = {0};
    if (*source == '@') num_constant_value(source + 1, &result);
    else result = num_create_from_string(source);
    require(num_is_valid(result), "original input literal");
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine < 2) {
            string_t *text = engine ? legacy_num_sprintf_text(fixture->format, fixture->reference) :
                                     num_sprintf_text(fixture->format, fixture->source);
            require(text != NULL, "owning output");
            fixture->bytes += string_byte_length(text);
            string_free(text);
        } else {
            char *text = NULL;
            int bytes = mpfr_asprintf(&text, fixture->independent_format, fixture->floating);
            require(bytes >= 0 && text, "owning MPFR output");
            fixture->bytes += (size_t)bytes;
            mpfr_free_str(text);
        }
    }
}

/* Compare only output-equivalent original sources, including complete returned-text lifetimes. */
int main(int argc, char **argv)
{
    require(argc == 2, "usage: bench_printf CASE_ID");
    unsigned id = (unsigned)strtoul(argv[1], NULL, 10);
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "existing fixture database");
    require(sqlite3_prepare_v2(database, "SELECT bits,real,imaginary,format,expected FROM printf_case WHERE id=?1",
                             -1, &query, NULL) == SQLITE_OK && sqlite3_bind_int(query, 1, (int)id) == SQLITE_OK &&
            sqlite3_step(query) == SQLITE_ROW, "persistent original output fixture");
    size_t bits = (size_t)sqlite3_column_int(query, 0);
    require(!num_set_default_prec_bits(bits) && !legacy_num_set_default_prec_bits(bits), "matching defaults");
    const char *source = (const char *)sqlite3_column_text(query, 1);
    bool named = *source == '@', cartesian = sqlite3_column_type(query, 2) != SQLITE_NULL;
    fixture_t fixture = {.format = strdup((const char *)sqlite3_column_text(query, 3))};
    number_t real = literal(source), imaginary = {0};
    if (cartesian) {
        imaginary = literal((const char *)sqlite3_column_text(query, 2));
        fixture.source = num_create_from_parts(real, imaginary);
    } else fixture.source = num_clone(real);
    mpfr_init2(fixture.floating, named ? 4096 : bits);
    string_t *native = num_sprintf_text(fixture.format, fixture.source);
    require(native && !strcmp(string_c_str(native), (const char *)sqlite3_column_text(query, 4)),
            "persistent expected bytes before timing");
    bool source_equal = named && !cartesian ? legacy_num_constant_value(source + 1, &fixture.reference) :
                        bench_number_try_from_number(fixture.source, bits, cartesian, &fixture.reference);
    string_t *reference = source_equal ? legacy_num_sprintf_text(fixture.format, fixture.reference) : NULL;
    bool reference_equal = reference && !strcmp(string_c_str(native), string_c_str(reference));
    bool independent = !named && !cartesian && !num_is_exact(fixture.source) && fixture.format[0] == '%' &&
                       fixture.format[1] == '.' && strlen(fixture.format) < 70;
    if (independent) {
        if (named) mpfr_const_pi(fixture.floating, MPFR_RNDN);
        else require(test_num_real_to_mpfr(fixture.source, fixture.floating), "stored source MPFR capture");
        size_t length = strlen(fixture.format);
        memcpy(fixture.independent_format, fixture.format, length - 1);
        strcpy(fixture.independent_format + length - 1,
               fixture.format[length - 1] == 'N' ? "RNE" : "RNg");
        char *expected = NULL;
        require(mpfr_asprintf(&expected, fixture.independent_format, fixture.floating) >= 0 &&
                !strcmp(expected, string_c_str(native)), "independent equivalent output before timing");
        mpfr_free_str(expected);
    }
    printf("# fixture,%u,bits,%zu,source_equal,%u,legacy_number_output_equal,%u,mpfr_output_equal,%u\n", id, bits,
           source_equal, reference_equal, independent);
    if (reference && !reference_equal)
        printf("# diagnostic,legacy_number_output,native=[%s],reference=[%s]\n", string_c_str(native), string_c_str(reference));
    string_free(native); string_free(reference);
    sqlite3_finalize(query); sqlite3_close(database);
    bench_measurements_t observations;
    require(bench_measure(run, &fixture, 1u | (reference_equal ? 2u : 0u) | (independent ? 4u : 0u), .02,
                          &observations), "complete owning sequential measurements");
    double cpu[3] = {0}, wall[3] = {0};
    for (unsigned engine = 0; engine < 3; ++engine) {
        if (engine == 1 && !reference_equal) continue;
        if (engine == 2 && !independent) continue;
        unsigned cpu_flags, wall_flags;
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) &&
                bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags), "audit retained observations");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", id, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                   (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
    }
    for (unsigned engine = 1; engine < 3; ++engine)
        if (cpu[engine]) printf("ratio,%u,%u,%.9g,%.9g,%.12g,%.12g\n", id, engine,
                               cpu[0] / cpu[engine], wall[0] / wall[engine], cpu[0], cpu[engine]);
    num_destroy(&real); num_destroy(&imaginary); num_destroy(&fixture.source); legacy_num_destroy(&fixture.reference);
    mpfr_clear(fixture.floating); mpfr_free_cache(); free(fixture.format);
    return 0;
}
