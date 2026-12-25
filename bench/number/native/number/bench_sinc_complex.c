/**
 * @file bench_sinc_complex.c
 * @brief Measure owning Cartesian sinc against Number and allocating MPC after independent accuracy checks.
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
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t source;
    legacy_number_t previous;
    size_t precision;
    bool round_previous;
    mpc_t original;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL complex sinc benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static legacy_number_t established(const fixture_t *fixture)
{
    legacy_number_t value = legacy_num_sinc(fixture->previous);
    if (fixture->round_previous)
        require(!legacy_num_set_prec_bits(&value, fixture->precision), "established final component precision");
    return value;
}

static void reference(mpc_ptr output, mpc_srcptr input, unsigned extra)
{
    size_t working = mpc_get_prec(output) + extra;
    mpc_t angle, value;
    mpfr_t pi;
    mpc_init2(angle, working);
    mpc_init2(value, working);
    mpfr_init2(pi, working);
    mpfr_const_pi(pi, MPFR_RNDN);
    mpc_mul_fr(angle, input, pi, MPC_RNDNN);
    mpc_sin(value, angle, MPC_RNDNN);
    mpc_div(output, value, angle, MPC_RNDNN);
    mpfr_clear(pi);
    mpc_clear(value);
    mpc_clear(angle);
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t n = 0; n < repetitions; ++n) {
        if (!engine) {
            number_t value = num_sinc(fixture->source);
            require(num_is_valid(value), "native owning result");
            sink ^= value.storage[0];
            num_destroy(&value);
        } else if (engine == 1) {
            legacy_number_t value = established(fixture);
            require(legacy_num_is_finite(value), "established owning result");
            legacy_num_destroy(&value);
        } else {
            mpc_t value;
            mpc_init2(value, fixture->precision);
            reference(value, fixture->original, 64);
            require(mpfr_number_p(mpc_realref(value)) && mpfr_number_p(mpc_imagref(value)),
                    "finite allocating MPC composition");
            sink ^= (uintptr_t)mpc_get_prec(value);
            mpc_clear(value);
        }
    }
}


int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const double inputs[][2] = {{.125, .25}, {.25, .125}, {.5, .25},
        {1.25, .25}, {-.5, .125}, {-.75, -.25}};
    if (selected >= sizeof(inputs) / sizeof(*inputs) || num_set_default_prec_bits(fixture.precision) ||
        legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpc_t input, expected, confirmed, actual;
    mpc_init2(input, fixture.precision);
    mpc_init2(fixture.original, fixture.precision);
    mpc_init2(expected, fixture.precision);
    mpc_init2(confirmed, fixture.precision);
    mpc_init2(actual, fixture.precision);
    mpfr_set_d(mpc_realref(input), inputs[selected][0], MPFR_RNDN);
    mpfr_set_d(mpc_imagref(input), inputs[selected][1], MPFR_RNDN);
    mpc_set(fixture.original, input, MPC_RNDNN);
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
    number_t value = num_sinc(fixture.source);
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
    printf("# input,complex,sinc,%zu,%u\n# established_correct,%u\n", fixture.precision, selected, correct);
    reference(actual, input, 64);
    require(!mpc_cmp(actual, expected), "timed MPC composition final rounding");
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    bench_measurements_t observations;
    require(bench_measure(measure, &fixture, 7, duration ? strtod(duration, NULL) * .001 : .1, &observations),
            "owning rotating observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 3; ++engine)
            printf("sample,complex,sinc,%zu,%u,%u,%zu,%.12g,%.12g\n", fixture.precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native = bench_measure_median(observations.cpu[0]), old_time = bench_measure_median(observations.cpu[1]);
    double mpc_time = bench_measure_median(observations.cpu[2]);
    printf("median,complex,sinc,%zu,%.12g,%.12g,%.12g,%.6f,%.6f\n",
            fixture.precision, native, old_time, mpc_time, native / old_time, native / mpc_time);
    num_destroy(&fixture.source);
    legacy_num_destroy(&fixture.previous);
    mpc_clear(actual);
    mpc_clear(confirmed);
    mpc_clear(expected);
    mpc_clear(input);
    mpc_clear(fixture.original);
    mpfr_free_cache();
    return 0;
}
