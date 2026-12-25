/**
 * @file bench_lommel.c
 * @brief Original-input owning Lommel timings against accuracy-qualified Number results.
 *
 * Independent widened MPC recurrences qualify each result before measurement. Every returned
 * owner is released inside its timed batch; source transport and reference qualification occur outside.
 * MPFR/MPC provide no direct Lommel function, so the established Number API is the timing comparator.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "lommel_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    lommel_fixture_t input;
    legacy_number_t reference[3];
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL Lommel benchmark: %s\n", message); abort(); }
}

/* Preserve named identities, rather than substituting their currently displayed binary prefix. */
static bool original_reference(number_t source, size_t precision, bool cartesian, legacy_number_t *output)
{
    const char *name = num_constant_name(source);
    if (!cartesian && name && (!strcmp(name, "π") || !strcmp(name, "e"))) {
        require(!legacy_num_set_default_prec_bits(precision), "named reference precision");
        return legacy_num_constant_value(name, output);
    }
    return bench_number_try_from_number(source, precision, cartesian, output);
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number_t value = num_lommel_S(fixture->input.source[0], fixture->input.source[1], fixture->input.source[2]);
            num_destroy(&value);
        } else {
            legacy_number_t value = legacy_num_lommel_S(fixture->reference[0], fixture->reference[1], fixture->reference[2]);
            legacy_num_destroy(&value);
        }
    }
}

/* Keep independent final rounding and complete result lifetimes outside and inside timing respectively. */
int main(int argc, char **argv)
{
    require(argc == 2, "usage: bench_lommel CASE_ID");
    fixture_t fixture = {0};
    unsigned id = (unsigned)strtoul(argv[1], NULL, 10);
    require(test_lommel_fixture_load(id, &fixture.input) && !fixture.input.domain_error,
            "persistent admissible original input triple");
    size_t precision = fixture.input.precision;
    mpc_t expected, wider, actual;
    mpc_init2(expected, precision); mpc_init2(wider, precision); mpc_init2(actual, precision);
    require(test_lommel_reference(fixture.input.source, 384, expected) &&
            test_lommel_reference(fixture.input.source, 768, wider) && !mpc_cmp(expected, wider),
            "independently widened reference rounding");
    number_t candidate = num_lommel_S(fixture.input.source[0], fixture.input.source[1], fixture.input.source[2]);
    require(num_is_valid(candidate) && test_lommel_capture(candidate, actual) && !mpc_cmp(expected, actual),
            "native answer matches before timing");
    size_t native_precision = num_get_prec_bits(candidate);
    bool equivalent = true;
    for (unsigned i = 0; i < 3; ++i)
        equivalent = equivalent && original_reference(fixture.input.source[i], precision,
                                                       fixture.input.cartesian[i], fixture.reference + i);
    legacy_number_t reference = equivalent ? legacy_num_lommel_S(fixture.reference[0], fixture.reference[1], fixture.reference[2]) :
                                     (legacy_number_t){0};
    size_t reference_precision = legacy_num_get_prec_bits(reference);
    bool precision_equal = bench_result_precision_equal(candidate, reference, precision);
    bool compatible = equivalent && legacy_num_is_finite(reference) && bench_number_to_mpc(reference, actual) &&
                      !mpc_cmp(expected, actual);
    num_destroy(&candidate); legacy_num_destroy(&reference);
    printf("# input,lommel_S,%zu,%u\n# reference_source_equivalent,%u\n# reference_equivalent,%u\n"
           "# native_result_precision,%zu\n# reference_result_precision,%zu\n# result_precision_equivalent,%u\n",
           precision, id, equivalent, compatible, native_precision, reference_precision, precision_equal);
    bench_measurements_t observations;
    require(bench_measure(run, &fixture, 1u | (compatible ? 2u : 0u), .05, &observations),
            "sequential complete-result lifetimes");
    double cpu[2], wall[2];
    for (unsigned engine = 0; engine < (compatible ? 2u : 1u); ++engine) {
        unsigned cf, wf;
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cf) &&
                bench_measure_audit(observations.wall[engine], wall + engine, &wf), "immutable clock flags");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,lommel_S,%zu,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", precision, id, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                   (cf >> sample) & 1u, (wf >> sample) & 1u);
    }
    bool failed = compatible && cpu[0] > 1.01 * cpu[1];
    if (compatible) {
        printf("comparison_api,lommel_S,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, cpu[0], cpu[1], cpu[0] / cpu[1]);
        printf("comparison_api_wall,lommel_S,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, wall[0], wall[1], wall[0] / wall[1]);
        if (precision_equal) {
            printf("comparison,lommel_S,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, cpu[0], cpu[1], cpu[0] / cpu[1]);
            printf("comparison_wall,lommel_S,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, wall[0], wall[1], wall[0] / wall[1]);
        }
    }
    for (unsigned i = 0; i < 3; ++i) { num_destroy(fixture.input.source + i); legacy_num_destroy(fixture.reference + i); }
    mpc_clear(expected); mpc_clear(wider); mpc_clear(actual); mpfr_free_cache();
    return failed;
}
