/**
 * @file bench_polygamma_complex.c
 * @brief Owning complex Gamma-derivative comparisons with independent input and accuracy admission.
 *
 * Persistent original Cartesian fixtures or explicitly stored dyadics are identical in both engines.
 * Two widened references qualify native results before timing. Public Number and guarded Number
 * evaluations have distinct physical-precision and accuracy flags; inaccurate alternatives remain
 * diagnostics. Every result and guarded temporary is created and destroyed inside timed observations.
 * Independent CPU and wall outlier flags remain recorded without changing earlier baselines.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <sqlite3.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#include "polygamma_complex_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t source;
    legacy_number_t established;
    unsigned order;
    size_t precision;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL complex polygamma benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static bool capture(number_t source, mpc_ptr output)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    bool ok = test_num_snapshot_to_mpfr(real, mpc_realref(output)) &&
              test_num_snapshot_to_mpfr(imaginary, mpc_imagref(output));
    num_destroy(&real); num_destroy(&imaginary);
    return ok;
}

static number_t argument(const char *real_text, const char *imaginary_text, size_t precision, bool dyadic)
{
    number_t real = num_create_from_string(real_text), imaginary = num_create_from_string(imaginary_text);
    if (dyadic && num_is_valid(real) && num_is_valid(imaginary)) {
        mpfr_t coordinate;
        mpfr_init2(coordinate, precision);
        number_t *parts[] = {&real, &imaginary};
        for (unsigned part = 0; part < 2; ++part) {
            require(test_num_snapshot_to_mpfr(*parts[part], coordinate), "independent stored source capture");
            num_destroy(parts[part]);
            *parts[part] = test_num_from_mpfr(coordinate);
        }
        mpfr_clear(coordinate);
    }
    number_t result = num_is_valid(real) && num_is_valid(imaginary) ?
        num_create_from_parts(real, imaginary) : (number_t){0};
    num_destroy(&real); num_destroy(&imaginary);
    return result;
}

static legacy_number_t established(const fixture_t *fixture, unsigned engine)
{
    legacy_number_t source = engine == 1 ? fixture->established :
        legacy_num_const_prec(fixture->established, fixture->precision + 96);
    legacy_number_t result = legacy_num_polygamma(fixture->order, source);
    if (engine != 1) legacy_num_destroy(&source);
    if (engine != 1 && legacy_num_is_finite(result) && legacy_num_get_effective_prec_bits(result) != fixture->precision) {
        legacy_number_t rounded = legacy_num_const_prec(result, fixture->precision);
        legacy_num_destroy(&result); result = rounded;
    }
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t iteration = 0; iteration < repetitions; ++iteration) {
        if (!engine) {
            number_t result = num_polygamma(fixture->order, fixture->source);
            require(num_is_valid(result), "candidate timed owner");
            sink ^= result.storage[0];
            num_destroy(&result);
        } else {
            legacy_number_t result = established(fixture, engine);
            require(legacy_num_is_finite(result), "established timed owner");
            legacy_num_destroy(&result);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 4) return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    unsigned selected = (unsigned)strtoul(argv[2], NULL, 10);
    bool dyadic = atoi(argv[3]) != 0;
    if (fixture.precision < 53 || fixture.precision > 6656 ||
        num_set_default_prec_bits(fixture.precision) || legacy_num_set_default_prec_bits(fixture.precision)) return 2;
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    const char *path = getenv("NUMBER_COMPLEX_POLYGAMMA_DATABASE");
    require(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(database, "SELECT * FROM complex_polygamma_case WHERE id=?1 AND domain=0",
                          -1, &row, NULL) == SQLITE_OK &&
        sqlite3_bind_int(row, 1, (int)selected) == SQLITE_OK && sqlite3_step(row) == SQLITE_ROW,
        "selected persistent finite fixture");
    fixture.order = (unsigned)sqlite3_column_int(row, 1);
    fixture.source = argument((const char *)sqlite3_column_text(row, 2),
                              (const char *)sqlite3_column_text(row, 3), fixture.precision, dyadic);
    require(num_is_valid(fixture.source), "original finite Cartesian input");
    sqlite3_finalize(row); sqlite3_close(database);
    bool source_matched = bench_number_try_from_number(fixture.source, fixture.precision, true,
                                                     &fixture.established);
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, fixture.precision); mpc_init2(confirmed, fixture.precision);
    mpc_init2(actual, fixture.precision);
    require(test_polygamma_complex_reference(fixture.source, fixture.order, 160, expected) &&
        test_polygamma_complex_reference(fixture.source, fixture.order, 256, confirmed) &&
        !mpc_cmp(expected, confirmed), "independently widened reference agreement");
    number_t result = num_polygamma(fixture.order, fixture.source);
    require(num_is_valid(result) && capture(result, actual) && !mpc_cmp(expected, actual),
            "candidate independently rounded components");
    char operation[40];
    snprintf(operation, sizeof(operation), "polygamma_%u", fixture.order);
    printf("# input,%s,%zu,%u,%s\n# established_sources_equal,%u\n", operation, fixture.precision,
           selected, dyadic ? "stored-dyadic" : "original", source_matched);
    unsigned enabled = 1;
    for (unsigned engine = 1; engine < 3; ++engine) {
        bool exported = false, policy = false, matched = false;
        size_t physical = 0;
        if (source_matched) {
            legacy_number_t previous = established(&fixture, engine);
            exported = legacy_num_is_finite(previous) && bench_number_to_mpc(previous, actual);
            physical = legacy_num_is_finite(previous) ? legacy_num_get_prec_bits(previous) : 0;
            policy = bench_result_precision_equal(result, previous, fixture.precision);
            matched = exported && policy && !mpc_cmp(expected, actual);
            legacy_num_destroy(&previous);
        }
        printf("# engine,%u,%s,exported,%u,precision,%zu,policy,%u,correct,%u\n", engine,
               engine == 1 ? "Number-public-polygamma" : "Number-guarded-polygamma",
               exported, physical, policy, matched);
        if (matched) enabled |= 1u << engine;
        else if (exported) mpfr_printf("# engine_mismatch,%u,%Ra,%Ra\n", engine,
                                        mpc_realref(actual), mpc_imagref(actual));
    }
    num_destroy(&result);
    fflush(stdout);
    if (!getenv("NUMBER_BENCH_VALIDATE_ONLY")) {
        const char *minimum = getenv("NUMBER_BENCH_MIN_MS");
        bench_measurements_t observations;
        require(bench_measure(run, &fixture, enabled, minimum ? strtod(minimum, NULL) * .001 : .05,
                              &observations), "complete owning observations");
        double cpu[3] = {0}, wall[3] = {0};
        for (unsigned engine = 0; engine < 3; ++engine) {
            if (!((enabled >> engine) & 1)) continue;
            unsigned cpu_flags, wall_flags;
            require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) &&
                bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags),
                "immutable CPU and wall audits");
            for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
                printf("sample,%s,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", operation, fixture.precision,
                       engine, sample, observations.repetitions[engine], observations.cpu[engine][sample],
                       observations.wall[engine][sample], (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
            printf("median,%s,%zu,%u,%.12g,%.12g,%.6f\n", operation, fixture.precision, engine,
                   cpu[engine], wall[engine], cpu[0] / cpu[engine]);
        }
    }
    num_destroy(&fixture.source); legacy_num_destroy(&fixture.established);
    mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
    mpfr_free_cache();
    return 0;
}
