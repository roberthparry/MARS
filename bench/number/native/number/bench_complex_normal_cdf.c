/**
 * @file bench_complex_normal_cdf.c
 * @brief Measure owning complex Gaussian cumulative calls against established Number at identical precision.
 *
 * Both engines receive the same stored Cartesian bits. Two independently widened entire references
 * establish candidate component rounding before timing; Number disagreements remain separate records.
 * All nine rotating CPU/wall observations include complete result lifetimes. Reference operations
 * belong only to this developer executable and never provide digits to the native implementation.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_COMPLEX_ERROR_FORWARD_REFERENCE_ACCESS
#include "complex_error_forward_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t source;
    legacy_number_t previous;
    size_t precision;
    bool round_previous;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL complex cumulative benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static legacy_number_t established(const fixture_t *fixture)
{
    legacy_number_t value = legacy_num_normal_cdf(fixture->previous);
    if (fixture->round_previous)
        require(!legacy_num_set_prec_bits(&value, fixture->precision), "established final component precision");
    return value;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t n = 0; n < repetitions; ++n) {
        if (!engine) {
            number_t value = num_normal_cdf(fixture->source);
            require(num_is_valid(value), "native owning result");
            sink ^= value.storage[0];
            num_destroy(&value);
        } else {
            legacy_number_t value = established(fixture);
            require(legacy_num_is_finite(value), "established owning result");
            legacy_num_destroy(&value);
        }
    }
}

static void reference(mpc_ptr output, mpc_srcptr input, unsigned extra)
{
    mpfr_prec_t working = mpc_get_prec(output) + extra;
    mpc_t argument, value;
    mpc_init2(argument, working);
    mpc_init2(value, working);
    mpfr_t root;
    mpfr_init2(root, working);
    mpfr_sqrt_ui(root, 2, MPFR_RNDN);
    mpc_div_fr(argument, input, root, MPC_RNDNN);
    mpc_neg(argument, argument, MPC_RNDNN);
    if (mpfr_zero_p(mpc_imagref(input))) {
        mpfr_erfc(mpc_realref(value), mpc_realref(argument), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(value), mpfr_signbit(mpc_imagref(input)) ? -1 : 1);
    } else
        require(complex_error_forward_reference(value, argument, true, extra), "independent entire evaluation");
    mpc_div_2ui(value, value, 1, MPC_RNDNN);
    mpc_set(output, value, MPC_RNDNN);
    mpfr_clear(root);
    mpc_clear(value);
    mpc_clear(argument);
}

int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const double inputs[][2] = {{.25, .5}, {2, 1}, {0, 2}, {.99, 1e-30}, {8, .25}, {1, -0.0}};
    if (selected >= sizeof(inputs) / sizeof(*inputs) || num_set_default_prec_bits(fixture.precision) ||
        legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpc_t input, expected, confirmed, actual;
    mpc_init2(input, fixture.precision);
    mpc_init2(expected, fixture.precision);
    mpc_init2(confirmed, fixture.precision);
    mpc_init2(actual, fixture.precision);
    mpfr_set_d(mpc_realref(input), inputs[selected][0], MPFR_RNDN);
    mpfr_set_d(mpc_imagref(input), inputs[selected][1], MPFR_RNDN);
    number_t r = test_num_from_mpfr(mpc_realref(input)), i = test_num_from_mpfr(mpc_imagref(input));
    fixture.source = num_create_from_parts(r, i);
    fixture.previous = bench_number_from_mpc(input, fixture.precision);
    require(num_is_valid(fixture.source) && test_num_to_mpfr(r, mpc_realref(actual)) &&
            test_num_to_mpfr(i, mpc_imagref(actual)) && !mpc_cmp(actual, input) &&
            bench_number_to_mpc(fixture.previous, actual) && !mpc_cmp(actual, input), "identical source bits");
    num_destroy(&i);
    num_destroy(&r);
    reference(expected, input, 512);
    reference(confirmed, input, 1024);
    require(!mpc_cmp(expected, confirmed), "independently widened final reference rounding");
    number_t value = num_normal_cdf(fixture.source);
    r = num_real_part(value);
    i = num_imag_part(value);
    require(num_is_valid(value) && test_num_to_mpfr(r, mpc_realref(actual)) &&
            test_num_to_mpfr(i, mpc_imagref(actual)) && !mpc_cmp(actual, expected) &&
            num_get_prec_bits(r) == fixture.precision && num_get_prec_bits(i) == fixture.precision,
            "both native components have requested final rounding");
    num_destroy(&i);
    num_destroy(&r);
    num_destroy(&value);
    legacy_number_t previous = established(&fixture);
    require(legacy_num_is_finite(previous), "available established comparison");
    fixture.round_previous = legacy_num_get_effective_prec_bits(previous) != fixture.precision;
    legacy_num_destroy(&previous);
    previous = established(&fixture);
    require(legacy_num_is_finite(previous) && legacy_num_get_effective_prec_bits(previous) == fixture.precision &&
            bench_number_to_mpc(previous, actual), "established requested final precision");
    bool correct = !mpc_cmp(actual, expected);
    legacy_num_destroy(&previous);
    printf("# input,complex,normal_cdf,%zu,%u\n# established_correct,%u\n", fixture.precision, selected, correct);
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    bench_measurements_t observations;
    require(bench_measure(measure, &fixture, 3, duration ? strtod(duration, NULL) * .001 : .1, &observations),
            "owning rotating observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 2; ++engine)
            printf("sample,complex,normal_cdf,%zu,%u,%u,%zu,%.12g,%.12g\n", fixture.precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native = bench_measure_median(observations.cpu[0]), old_time = bench_measure_median(observations.cpu[1]);
    printf("median,complex,normal_cdf,%zu,%.12g,%.12g,%.6f\n", fixture.precision, native, old_time, native / old_time);
    num_destroy(&fixture.source);
    legacy_num_destroy(&fixture.previous);
    mpc_clear(actual);
    mpc_clear(confirmed);
    mpc_clear(expected);
    mpc_clear(input);
    mpfr_free_cache();
    return 0;
}
