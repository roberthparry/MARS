/**
 * @file bench_zeta_pair.c
 * @brief Original-input owning timings for shared native Riemann-zeta value and derivative.
 *
 * Independently widened real/complex controls qualify both returned values before timing. Actual
 * stored budgets qualify precision-matched Number comparisons separately from API timings. A third
 * engine measures separate native calls as a diagnostic; it is not labelled as an MPFR/MPC control.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "zeta_pair_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    test_zeta_pair_fixture_t input;
    legacy_number_t reference;
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL zeta_pair benchmark: %s\n", message); abort(); }
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine == 1) {
            legacy_number_t slope = {0}, sum = legacy_num_zeta_pair(fixture->reference, &slope);
            legacy_num_destroy(&sum); legacy_num_destroy(&slope);
        } else {
            number_t slope = {0};
            number_t sum = engine ? num_zeta(fixture->input.source) : num_zeta_pair(fixture->input.source, &slope);
            if (engine) slope = num_zetap(fixture->input.source);
            num_destroy(&sum); num_destroy(&slope);
        }
    }
}

/* Verify both results, then include complete result lifetimes in every calibrated observation. */
int main(int argc, char **argv)
{
    require(argc == 2, "usage: bench_zeta_pair CASE_ID");
    unsigned id = (unsigned)strtoul(argv[1], NULL, 10);
    fixture_t fixture = {0};
    require(test_zeta_pair_fixture_load(id, &fixture.input) && !fixture.input.domain_error,
            "persistent original admissible source");
    size_t precision = fixture.input.precision;
    mpc_t expected[2], wider[2], actual[2];
    for (unsigned i = 0; i < 2; ++i) {
        mpc_init2(expected[i], precision); mpc_init2(wider[i], precision); mpc_init2(actual[i], precision);
    }
    require(test_zeta_pair_reference(fixture.input.source, 384, expected[0], expected[1]) &&
            test_zeta_pair_reference(fixture.input.source, 768, wider[0], wider[1]) &&
            !mpc_cmp(expected[0], wider[0]) && !mpc_cmp(expected[1], wider[1]), "independent final reference rounding");
    number_t slope = {0}, sum = num_zeta_pair(fixture.input.source, &slope);
    require(test_zeta_pair_capture(sum, actual[0]) && test_zeta_pair_capture(slope, actual[1]) &&
            !mpc_cmp(expected[0], actual[0]) && !mpc_cmp(expected[1], actual[1]), "both native final roundings");
    const char *name = num_constant_name(fixture.input.source);
    bool equivalent;
    if (name && !strcmp(name, "π")) {
        require(!legacy_num_set_default_prec_bits(precision), "named reference precision");
        fixture.reference = legacy_num_clone(LEGACY_NUM_PI);
        equivalent = legacy_num_is_finite(fixture.reference);
    } else equivalent = bench_number_try_from_number(fixture.input.source, precision,
                                                   fixture.input.cartesian, &fixture.reference);
    legacy_number_t reference_slope = {0};
    legacy_number_t reference_sum = equivalent ? legacy_num_zeta_pair(fixture.reference, &reference_slope) : (legacy_number_t){0};
    bool precision_equal = bench_result_precision_equal(sum, reference_sum, precision) &&
                           bench_result_precision_equal(slope, reference_slope, precision);
    bool compatible = equivalent && legacy_num_is_finite(reference_sum) && legacy_num_is_finite(reference_slope) &&
        bench_number_to_mpc(reference_sum, actual[0]) && bench_number_to_mpc(reference_slope, actual[1]) &&
        !mpc_cmp(expected[0], actual[0]) && !mpc_cmp(expected[1], actual[1]);
    printf("# input,zeta_pair,%zu,%u\n# reference_source_equivalent,%u\n# reference_equivalent,%u\n"
           "# native_result_precision,%zu,%zu\n# reference_result_precision,%zu,%zu\n"
           "# result_precision_equivalent,%u\n", precision, id, equivalent, compatible,
           num_get_prec_bits(sum), num_get_prec_bits(slope), legacy_num_get_prec_bits(reference_sum),
           legacy_num_get_prec_bits(reference_slope), precision_equal);
    num_destroy(&sum); num_destroy(&slope); legacy_num_destroy(&reference_sum); legacy_num_destroy(&reference_slope);
    bench_measurements_t observations;
    unsigned enabled = 5u | (compatible ? 2u : 0u);
    require(bench_measure(run, &fixture, enabled, .05, &observations), "sequential complete-lifetime timings");
    double cpu[3] = {0}, wall[3] = {0};
    for (unsigned engine = 0; engine < 3; ++engine) {
        if (!(enabled & (1u << engine))) continue;
        unsigned cf, wf;
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cf) &&
                bench_measure_audit(observations.wall[engine], wall + engine, &wf), "immutable clock flags");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,zeta_pair,%zu,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", precision, id, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                   (cf >> sample) & 1u, (wf >> sample) & 1u);
    }
    if (compatible) {
        printf("comparison_api,zeta_pair,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, cpu[0], cpu[1], cpu[0] / cpu[1]);
        printf("comparison_api_wall,zeta_pair,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, wall[0], wall[1], wall[0] / wall[1]);
        if (precision_equal) {
            printf("comparison,zeta_pair,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, cpu[0], cpu[1], cpu[0] / cpu[1]);
            printf("comparison_wall,zeta_pair,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, wall[0], wall[1], wall[0] / wall[1]);
        }
    }
    printf("control_separate_native,zeta_pair,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, cpu[0], cpu[2], cpu[0] / cpu[2]);
    for (unsigned i = 0; i < 2; ++i) { mpc_clear(expected[i]); mpc_clear(wider[i]); mpc_clear(actual[i]); }
    num_destroy(&fixture.input.source); legacy_num_destroy(&fixture.reference); mpfr_free_cache();
    return compatible && cpu[0] > 1.01 * cpu[1];
}
