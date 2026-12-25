/**
 * @file bench_lerch.c
 * @brief Original-input owning Lerch timings separating repeated-input and source-varying work.
 *
 * Waited accuracy children evaluate independent widened references. Only equal original sources,
 * final results and physical precision qualify for speed ratios. Source-varying batches alternate
 * two complete fixtures on every repetition, preventing a repeated-answer cache from replacing the work.
 * CPU and wall observations retain their independent outlier flags. No allocation interception is used.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sqlite3.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#include "lerch_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    unsigned id;
    size_t bits;
    number_t native[3];
    legacy_number_t reference[3];
    bool cartesian, source_equal, value_equal, precision_equal;
} point_t;

typedef struct {
    point_t points[2];
    unsigned count;
    volatile double sink;
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL owning Lerch: %s errno=%d\n", message, errno); exit(1); }
}

static bool expected(point_t *point, mpfr_t result[2])
{
    int descriptors[2];
    if (pipe(descriptors)) return false;
    pid_t child = fork();
    if (child < 0) { close(descriptors[0]); close(descriptors[1]); return false; }
    if (!child) {
        close(descriptors[0]);
        FILE *stream = fdopen(descriptors[1], "w");
        if (!stream) _Exit(1);
        mpfr_t wider[2];
        mpfr_inits2(point->bits, wider[0], wider[1], (mpfr_ptr)0);
        bool ok = test_lerch_reference(point->native, point->bits + 512, result[0], result[1]) &&
                  test_lerch_reference(point->native, point->bits + 1024, wider[0], wider[1]) &&
                  mpfr_equal_p(result[0], wider[0]) && mpfr_equal_p(result[1], wider[1]);
        fprintf(stream, "%u\n", ok);
        for (unsigned c = 0; ok && c < 2; ++c)
            ok = mpfr_out_str(stream, 16, 0, result[c], MPFR_RNDN) && fputc('\n', stream) != EOF;
        if (fclose(stream)) ok = false;
        mpfr_clears(wider[0], wider[1], (mpfr_ptr)0); _Exit(ok ? 0 : 1);
    }
    close(descriptors[1]);
    FILE *stream = fdopen(descriptors[0], "r");
    unsigned accepted;
    bool ok = stream && fscanf(stream, "%u", &accepted) == 1 && accepted == 1;
    for (unsigned c = 0; ok && c < 2; ++c) ok = mpfr_inp_str(result[c], stream, 16, MPFR_RNDN) > 0;
    if (stream) fclose(stream); else close(descriptors[0]);
    int status;
    pid_t waited;
    do { waited = waitpid(child, &status, 0); } while (waited < 0 && errno == EINTR);
    return ok && waited == child && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static number_t operand(sqlite3_stmt *query, unsigned column)
{
    const char *text = (const char *)sqlite3_column_text(query, column);
    number_t value = !strcmp(text, "@pi") ? num_clone(NUM_PI) : num_create_from_string(text);
    if (sqlite3_column_type(query, column + 1) != SQLITE_NULL) {
        number_t imaginary = num_create_from_string((const char *)sqlite3_column_text(query, column + 1));
        number_t pair = num_create_from_parts(value, imaginary);
        num_destroy(&value); num_destroy(&imaginary); value = pair;
    }
    return value;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t n = 0; n < repetitions; ++n) {
        for (unsigned k = 0; k < fixture->count; ++k) {
            point_t *point = fixture->points + k;
            if (engine) {
                legacy_number_t result = legacy_num_lerch_phi(point->reference[0], point->reference[1], point->reference[2]);
                require(legacy_num_is_finite(result), "finite established owning result");
                fixture->sink += (double)legacy_num_get_prec_bits(result); legacy_num_destroy(&result);
            } else {
                number_t result = num_lerch_phi(point->native[0], point->native[1], point->native[2]);
                require(num_is_valid(result), "finite native owning result");
                fixture->sink += (double)num_get_prec_bits(result); num_destroy(&result);
            }
        }
    }
}

static void load(point_t *point, unsigned id)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT bits,z_real,z_imag,s_real,s_imag,a_real,a_imag,error_kind "
                              "FROM lerch_case WHERE id=?1", -1, &query, NULL) == SQLITE_OK &&
            sqlite3_bind_int(query, 1, id) == SQLITE_OK && sqlite3_step(query) == SQLITE_ROW,
            "persistent original fixture");
    point->id = id; point->bits = (size_t)sqlite3_column_int(query, 0);
    require(!sqlite3_column_int(query, 7) && !num_set_default_prec_bits(point->bits) &&
            !legacy_num_set_default_prec_bits(point->bits), "valid-domain fixture and source defaults");
    for (unsigned k = 0; k < 3; ++k) {
        point->native[k] = operand(query, 1 + 2 * k);
        require(num_is_valid(point->native[k]), "complete original native operand");
        point->cartesian = point->cartesian || sqlite3_column_type(query, 2 + 2 * k) != SQLITE_NULL;
    }
    sqlite3_finalize(query); sqlite3_close(database);
}

static void validate(point_t *point)
{
    mpfr_t reference[2], actual, previous;
    mpfr_inits2(point->bits, reference[0], reference[1], actual, previous, (mpfr_ptr)0);
    require(expected(point, reference), "two cache-isolated independently widened reference roundings");
    point->source_equal = true;
    for (unsigned k = 0; k < 3; ++k) {
        const char *name = num_constant_name(point->native[k]);
        if (name && !strcmp(name, "π")) point->reference[k] = legacy_num_clone(LEGACY_NUM_PI);
        else point->source_equal = point->source_equal &&
            bench_number_try_from_number(point->native[k], point->bits, point->cartesian, point->reference + k);
    }
    number_t native = num_lerch_phi(point->native[0], point->native[1], point->native[2]);
    require(num_is_valid(native), "native result");
    legacy_number_t value = point->source_equal ?
        legacy_num_lerch_phi(point->reference[0], point->reference[1], point->reference[2]) : LEGACY_NUM_NAN;
    point->value_equal = point->source_equal && legacy_num_is_finite(value);
    point->precision_equal = point->value_equal;
    for (unsigned c = 0; c < 2; ++c) {
        number_t component = c ? num_imag_part(native) : num_real_part(native);
        require(test_num_real_to_mpfr(component, actual) && mpfr_equal_p(actual, reference[c]),
                "independent final native rounding");
        if (point->value_equal) {
            legacy_number_t old = c ? legacy_num_imag_part(value) : legacy_num_real_part(value);
            point->value_equal = bench_number_to_mpfr(old, previous) && mpfr_equal_p(previous, reference[c]);
            if (!c || point->cartesian || !mpfr_zero_p(reference[c]))
                point->precision_equal = point->precision_equal &&
                    bench_result_precision_equal(component, old, point->bits);
            printf("# component,%u,%u,native_bits,%zu,legacy_number_bits,%zu\n", point->id, c,
                   num_get_prec_bits(component), legacy_num_get_prec_bits(old));
            legacy_num_destroy(&old);
        }
        num_destroy(&component);
    }
    point->precision_equal = point->precision_equal && point->value_equal;
    printf("# fixture,%u,bits,%zu,source_equal,%u,value_equal,%u,precision_equal,%u\n", point->id, point->bits,
           point->source_equal, point->value_equal, point->precision_equal);
    num_destroy(&native); legacy_num_destroy(&value);
    mpfr_clears(reference[0], reference[1], actual, previous, (mpfr_ptr)0);
}

/* Qualify each original point before timing complete public result lifetimes. */
int main(int argc, char **argv)
{
    bool varying = argc == 4 && !strcmp(argv[1], "--varying");
    require(argc == 2 || varying, "usage: bench_lerch CASE_ID or bench_lerch --varying FIRST_ID SECOND_ID");
    fixture_t fixture = {.count = varying ? 2 : 1};
    bool eligible = true;
    for (unsigned k = 0; k < fixture.count; ++k) {
        load(fixture.points + k, (unsigned)strtoul(argv[varying ? 2 + k : 1], NULL, 10));
        if (k) require(fixture.points[k].bits == fixture.points[0].bits, "same precision for alternating sources");
        validate(fixture.points + k);
        eligible = eligible && fixture.points[k].precision_equal;
    }
    puts("# reference_budgets,512,1024,cache_isolated,1");
    printf("# input_pattern,%s,operations_per_repetition,%u\n", varying ? "alternating_two_sources" :
           "repeated_input", fixture.count);
    bench_measurements_t samples;
    require(bench_measure(run, &fixture, 1u | (eligible ? 2u : 0u), .02, &samples), "owning rotating observations");
    double cpu[2] = {0}, wall[2] = {0};
    for (unsigned engine = 0; engine < (eligible ? 2u : 1u); ++engine) {
        unsigned cpu_flags, wall_flags;
        require(bench_measure_audit(samples.cpu[engine], cpu + engine, &cpu_flags) &&
                bench_measure_audit(samples.wall[engine], wall + engine, &wall_flags), "independent clock flags");
        for (unsigned j = 0; j < BENCH_MEASURE_SAMPLES; ++j)
            printf("sample,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", fixture.points[0].id, engine, j,
                   samples.repetitions[engine], samples.cpu[engine][j] / fixture.count,
                   samples.wall[engine][j] / fixture.count, (cpu_flags >> j) & 1u, (wall_flags >> j) & 1u);
    }
    if (eligible) printf("ratio,%u,%u,%.9g,%.9g,%.12g,%.12g\n", fixture.points[0].id, fixture.count,
                          cpu[0] / cpu[1], wall[0] / wall[1], cpu[0] / fixture.count, cpu[1] / fixture.count);
    for (unsigned k = 0; k < fixture.count; ++k) {
        for (unsigned j = 0; j < 3; ++j) {
            num_destroy(fixture.points[k].native + j); legacy_num_destroy(fixture.points[k].reference + j);
        }
    }
    return 0;
}
