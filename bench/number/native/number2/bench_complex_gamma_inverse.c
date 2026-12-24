/**
 * @file bench_complex_gamma_inverse.c
 * @brief Physically matched owning native-versus-Number complex Gamma inverse measurements.
 *
 * Both engines receive identical stored targets, create each result and release it inside timing.
 * Independent widened Number roots qualify final rounding outside timing. Nine rotating CPU/wall
 * samples retain raw observations and outlier flags. Warm coefficients are shared intermediate data;
 * numerical inverse answers are recomputed. No direct MPFR/MPC inverse entry exists for these families.
 */
#include <errno.h>
#include <math.h>
#include <mpc.h>
#include <stdio.h>
#include <stdlib.h>

#include "number-t.h"
#include "number2-t.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "number_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

static const struct {
    const char *name;
    number2_t (*function)(number2_t);
    number_t (*reference)(number_t);
} operations[] = {
    [0] = {"gammainv",     num2_gammainv,     num_gammainv},
    [1] = {"lgammainv",    num2_lgammainv,    num_lgammainv},
    [2] = {"factorialinv", num2_factorialinv, num_factorialinv},
    [3] = {"gammainv_m1", num2_gammainv_m1, num_gammainv_m1},
    [4] = {"lgammainv_m1", num2_lgammainv_m1, num_lgammainv_m1},
    [5] = {"digammainv", num2_digammainv, num_digammainv},
    [6] = {"trigammainv", num2_trigammainv, num_trigammainv},
    [7] = {"tetragammainv", num2_tetragammainv, num_tetragammainv},
};

typedef struct {
    number2_t source;
    number_t reference;
    unsigned operation;
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL complex Gamma inverse benchmark: %s (errno=%d)\n", message, errno); exit(1); }
}

static bool exported(number2_t source, mpc_ptr output)
{
    number2_t a = num2_real_part(source), b = num2_imag_part(source);
    bool ok = test_num2_real_to_mpfr(a, mpc_realref(output)) && test_num2_real_to_mpfr(b, mpc_imagref(output));
    num2_destroy(&a); num2_destroy(&b);
    return ok;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number2_t value = operations[fixture->operation].function(fixture->source);
            require(num2_is_valid(value), "native owning result"); num2_destroy(&value);
        } else {
            number_t value = operations[fixture->operation].reference(fixture->reference);
            require(num_is_finite(value), "Number owning result"); num_destroy(&value);
        }
    }
}

/* Validate complete physical sources and independently rounded roots before collecting observations. */
int main(int argc, char **argv)
{
    if (argc != 5) return 2;
    size_t bits = strtoul(argv[1], NULL, 10);
    unsigned operation = (unsigned)strtoul(argv[2], NULL, 10);
    if (!bits || operation >= sizeof operations / sizeof *operations || num2_set_default_prec_bits(bits)) return 2;
    mpc_t input, actual, expected, confirmed, wide;
    mpc_init2(input, bits); mpc_init2(actual, bits); mpc_init2(expected, bits); mpc_init2(confirmed, bits);
    mpc_init2(wide, bits + 288);
    require(!mpfr_set_str(mpc_realref(input), argv[3], 10, MPFR_RNDN) &&
            !mpfr_set_str(mpc_imagref(input), argv[4], 10, MPFR_RNDN), "source capture");
    number2_t a = test_num2_from_mpfr(mpc_realref(input)), b = test_num2_from_mpfr(mpc_imagref(input));
    fixture_t fixture = {.source = num2_create_from_parts(a, b), .reference = bench_number_from_mpc(input, bits),
        .operation = operation};
    if (getenv("NUMBER2_BENCH_NUMBER_MPC")) {
        number_t captured = num_as_complex_prec(num_clone(fixture.reference), bits);
        num_destroy(&fixture.reference); fixture.reference = captured;
        puts("# reference_storage,Number-explicit-MPC");
    }
    num2_destroy(&a); num2_destroy(&b);
    require(exported(fixture.source, actual) && !mpc_cmp(actual, input) &&
            bench_number_to_mpc(fixture.reference, actual) && !mpc_cmp(actual, input) &&
            num2_get_prec_bits(fixture.source) == bits && num_get_prec_bits(fixture.reference) == bits,
            "identical physical source budgets and coordinates");
    number2_t native = operations[operation].function(fixture.source);
    number_t previous = operations[operation].reference(fixture.reference);
    require(num2_is_valid(native) && num2_get_prec_bits(native) == bits && exported(native, actual),
            "physical native result precision");
    mpc_set(wide, input, MPC_RNDNN);
    number_t wider_source = bench_number_from_mpc(wide, bits + 288);
    number_t wider = operations[operation].reference(wider_source);
    require(num_is_finite(wider) && bench_number_to_mpc(wider, expected), "independent wider inverse");
    num_destroy(&wider); num_destroy(&wider_source);
    mpc_set_prec(wide, bits + 160); mpc_set(wide, input, MPC_RNDNN);
    wider_source = bench_number_from_mpc(wide, bits + 160); wider = operations[operation].reference(wider_source);
    require(num_is_finite(wider) && bench_number_to_mpc(wider, confirmed) && !mpc_cmp(expected, confirmed) &&
            !mpc_cmp(actual, expected), "independently widened final inverse roundings");
    bool comparable = num_is_finite(previous) && num_get_prec_bits(previous) == bits &&
        bench_number_to_mpc(previous, confirmed) && !mpc_cmp(confirmed, expected);
    printf("# family,%s\n# target,%s,%s\n", operations[operation].name, argv[3], argv[4]);
    printf("# physical_precisions,%zu,%zu,%zu,%zu\n", num2_get_prec_bits(fixture.source),
        num_get_prec_bits(fixture.reference), num2_get_prec_bits(native), num_get_prec_bits(previous));
    num2_destroy(&native); num_destroy(&previous); num_destroy(&wider); num_destroy(&wider_source);
    require(!num_set_default_prec_bits(bits), "restore timing reference default");
    int status = 0;
    if (!comparable) {
        puts("# reference_diagnostic,Number-result-value-or-physical-precision-mismatch");
        status = 3;
        goto finish;
    }
    if (getenv("NUMBER2_BENCH_VALIDATE_ONLY")) goto finish;
    bench_measurements_t observations;
    const char *minimum = getenv("NUMBER2_BENCH_MIN_MS");
    require(bench_measure(run, &fixture, 3u, minimum ? strtod(minimum, NULL) * .001 : .1, &observations),
            "rotating complete-result lifetimes");
    double cpu[2], wall[2];
    unsigned cpu_flags[2], wall_flags[2];
    for (unsigned engine = 0; engine < 2; ++engine)
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, cpu_flags + engine) &&
                bench_measure_audit(observations.wall[engine], wall + engine, wall_flags + engine), "retained medians");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 2; ++engine)
            printf("sample,%zu,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", bits, operation, engine, sample,
                observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                (cpu_flags[engine] >> sample) & 1u, (wall_flags[engine] >> sample) & 1u);
    printf("summary,%zu,%u,%.12g,%.12g,%.6f,%.12g,%.12g,%.6f\n", bits, operation,
        cpu[0], cpu[1], cpu[0] / cpu[1], wall[0], wall[1], wall[0] / wall[1]);
    status = cpu[0] > 1.01 * cpu[1];
finish:
    num2_destroy(&fixture.source); num_destroy(&fixture.reference);
    mpc_clear(input); mpc_clear(actual); mpc_clear(expected); mpc_clear(confirmed); mpc_clear(wide);
    return status;
}
