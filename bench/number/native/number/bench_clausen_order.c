/**
 * @file bench_clausen_order.c
 * @brief Complete owning original-source public real and Cartesian Clausen timings.
 *
 * Original persistent sources and two independent reference budgets are checked before sequential
 * sampling. A waited child computes both independent high-precision references; only their agreed
 * rounded dyadic points return to the parent. Reference coefficient-cache growth therefore cannot
 * change either timed engine. Physical precision and signed-zero mismatches remain diagnostics.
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
#include "clausen_order_reference.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    number_t source;
    legacy_number_t reference;
    size_t precision;
    unsigned long order;
    bool cartesian;
    volatile double sink;
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL public Clausen timing: %s\n", message); exit(1); }
}

static number_t evaluate(fixture_t *fixture)
{
    return num_clausen(fixture->order, fixture->source);
}

/* The parent waits for reference work and never times or imports the child's coefficient caches. */
static bool reference_points(fixture_t *fixture, const char *literal, mpfr_t expected[2])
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
        mpfr_inits2((mpfr_prec_t)fixture->precision, wider[0], wider[1], (mpfr_ptr)0);
        bool ok;
        if (fixture->cartesian)
            ok = test_clausen_order_complex_reference(expected[0], expected[1], fixture->source, literal,
                                                       fixture->order, 512) &&
                 test_clausen_order_complex_reference(wider[0], wider[1], fixture->source, literal,
                                                       fixture->order, 1024);
        else
            ok = test_clausen_order_reference(expected[0], fixture->source, literal, fixture->order, 512) &&
                 test_clausen_order_reference(wider[0], fixture->source, literal, fixture->order, 1024);
        for (unsigned c = 0; ok && c <= (unsigned)fixture->cartesian; ++c)
            ok = mpfr_equal_p(expected[c], wider[c]) && (!mpfr_zero_p(expected[c]) ||
                 mpfr_signbit(expected[c]) == mpfr_signbit(wider[c]));
        fprintf(stream, "%u\n", ok);
        for (unsigned c = 0; ok && c <= (unsigned)fixture->cartesian; ++c)
            ok = mpfr_out_str(stream, 16, 0, expected[c], MPFR_RNDN) > 0 && fputc('\n', stream) != EOF;
        if (fclose(stream)) ok = false;
        mpfr_clears(wider[0], wider[1], (mpfr_ptr)0);
        _Exit(ok ? 0 : 1);
    }
    close(descriptors[1]);
    FILE *stream = fdopen(descriptors[0], "r");
    unsigned accepted = 0;
    bool ok = stream && fscanf(stream, "%u", &accepted) == 1 && accepted == 1;
    for (unsigned c = 0; ok && c <= (unsigned)fixture->cartesian; ++c)
        ok = mpfr_inp_str(expected[c], stream, 16, MPFR_RNDN) > 0;
    if (stream) fclose(stream); else close(descriptors[0]);
    int status;
    pid_t waited;
    do { waited = waitpid(child, &status, 0); } while (waited < 0 && errno == EINTR);
    return ok && waited == child && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine) {
            legacy_number_t result = legacy_num_clausen(fixture->order, fixture->reference);
            require(legacy_num_is_finite(result), "finite established result");
            fixture->sink += legacy_num_to_double(result); legacy_num_destroy(&result);
        } else {
            number_t result = evaluate(fixture);
            require(num_is_valid(result), "complete native result");
            fixture->sink += num_to_double(result); num_destroy(&result);
        }
    }
}

/* Keep source, correctness and actual result-budget qualification outside every timed batch. */
int main(int argc, char **argv)
{
    require(argc == 2 || argc == 3, "usage: bench_clausen_order CASE_ID [complex]");
    require(argc != 3 || !strcmp(argv[2], "complex"), "the optional domain must be complex");
    unsigned id = (unsigned)strtoul(argv[1], NULL, 10);
    bool cartesian = argc == 3;
    static const char *const sql[] = {
        "SELECT bits,orders,real,NULL,0 FROM clausen_order_case WHERE id=?1",
        "SELECT bits,orders,real,imaginary,domain_error FROM clausen_order_complex_case WHERE id=?1"
    };
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, sql[cartesian], -1,
                              &query, NULL) == SQLITE_OK && sqlite3_bind_int(query, 1, (int)id) == SQLITE_OK &&
            sqlite3_step(query) == SQLITE_ROW, "persistent original fixture");
    fixture_t fixture = {.precision = (size_t)sqlite3_column_int(query, 0),
                         .order = (unsigned long)sqlite3_column_int(query, 1), .cartesian = cartesian};
    require(!sqlite3_column_int(query, 4), "valid-domain timing fixture");
    const char *source = (const char *)sqlite3_column_text(query, 2);
    bool named = *source == '@';
    require(!num_set_default_prec_bits(fixture.precision) && !legacy_num_set_default_prec_bits(fixture.precision),
            "matching source defaults");
    if (named) require(num_constant_value(source + 1, &fixture.source), "named source");
    else fixture.source = num_create_from_string(source);
    if (cartesian) {
        number_t imaginary = num_create_from_string((const char *)sqlite3_column_text(query, 3));
        number_t complex = num_create_from_parts(fixture.source, imaginary);
        num_destroy(&fixture.source); num_destroy(&imaginary); fixture.source = complex;
    }
    require(num_is_valid(fixture.source), "native original source");
    number_t native = evaluate(&fixture);
    mpfr_t actual, expected[2], established;
    mpfr_inits2((mpfr_prec_t)fixture.precision, actual, expected[0], expected[1], established,
                (mpfr_ptr)0);
    require(reference_points(&fixture, source, expected), "two agreed independent references with isolated caches");
    for (unsigned c = 0; c <= (unsigned)cartesian; ++c) {
        number_t component = cartesian ? (c ? num_imag_part(native) : num_real_part(native)) : num_clone(native);
        require(test_num_to_mpfr(component, actual) &&
                mpfr_equal_p(actual, expected[c]) && (!mpfr_zero_p(actual) ||
                mpfr_signbit(actual) == mpfr_signbit(expected[c])), "independent final rounding before timing");
        num_destroy(&component);
    }
    bool source_equal = named ? !cartesian && legacy_num_constant_value(source + 1, &fixture.reference) :
                        bench_number_try_from_number(fixture.source, fixture.precision, cartesian, &fixture.reference);
    legacy_number_t reference = source_equal ? legacy_num_clausen(fixture.order, fixture.reference) : (legacy_number_t){0};
    bool value_equal = source_equal && legacy_num_is_finite(reference), precision_equal = value_equal;
    if (value_equal) for (unsigned c = 0; c <= (unsigned)cartesian; ++c) {
        number_t component = cartesian ? (c ? num_imag_part(native) : num_real_part(native)) : num_clone(native);
        legacy_number_t previous = cartesian ? (c ? legacy_num_imag_part(reference) : legacy_num_real_part(reference)) : legacy_num_clone(reference);
        value_equal = value_equal && bench_number_to_mpfr(previous, established) && mpfr_equal_p(established, expected[c]);
        value_equal = value_equal && (!mpfr_zero_p(established) || mpfr_signbit(established) == mpfr_signbit(expected[c]));
        precision_equal = precision_equal && bench_result_precision_equal(component, previous, fixture.precision);
        printf("# component,%u,%u,native_bits,%zu,legacy_number_bits,%zu\n", id, c,
               num_get_prec_bits(component), legacy_num_get_prec_bits(previous));
        num_destroy(&component); legacy_num_destroy(&previous);
    }
    precision_equal = precision_equal && value_equal;
    printf("# fixture,%u,bits,%zu,order,%lu,source_equal,%u,value_equal,%u,precision_equal,%u\n",
           id, fixture.precision, fixture.order, source_equal, value_equal, precision_equal);
    puts("# reference_budgets,512,1024,cache_isolated,1");
    num_destroy(&native); legacy_num_destroy(&reference);
    sqlite3_finalize(query); sqlite3_close(database);
    bench_measurements_t observations;
    require(bench_measure(run, &fixture, 1u | (precision_equal ? 2u : 0u), .02, &observations), "owning samples");
    double cpu[2] = {0}, wall[2] = {0};
    for (unsigned engine = 0; engine < (precision_equal ? 2u : 1u); ++engine) {
        unsigned cpu_flags, wall_flags;
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) &&
                bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags), "separate clock flags");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", id, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                   (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
    }
    if (precision_equal)
        printf("ratio,%u,1,%.9g,%.9g,%.12g,%.12g\n", id, cpu[0] / cpu[1], wall[0] / wall[1], cpu[0], cpu[1]);
    num_destroy(&fixture.source); legacy_num_destroy(&fixture.reference);
    mpfr_clears(actual, expected[0], expected[1], established, (mpfr_ptr)0);
    return 0;
}
