/**
 * @file bench_normal_cdf.c
 * @brief Measure complete owning Gaussian cumulative calls after independent final-rounding checks.
 *
 * Number and Number receive identical stored input bits at the same precision. Two wider MPFR
 * complementary evaluations verify candidate rounding before measurement; Number correctness is recorded
 * separately. Every rotating CPU/wall sample includes result construction and destruction. No reference
 * digits supply the candidate, and no claim of complete family parity follows from an isolated cohort.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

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
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL cumulative benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static legacy_number_t established(const fixture_t *fixture)
{
    legacy_number_t result = legacy_num_normal_cdf(fixture->previous);
    if (fixture->round_previous)
        require(!legacy_num_set_prec_bits(&result, fixture->precision), "established final precision");
    return result;
}

static void reference(mpfr_ptr output, mpfr_srcptr source, unsigned extra)
{
    mpfr_t root, argument;
    mpfr_inits2(mpfr_get_prec(output) + extra, root, argument, (mpfr_ptr)0);
    mpfr_sqrt_ui(root, 2, MPFR_RNDN);
    mpfr_div(argument, source, root, MPFR_RNDN);
    mpfr_neg(argument, argument, MPFR_RNDN);
    mpfr_erfc(argument, argument, MPFR_RNDN);
    mpfr_div_2ui(argument, argument, 1, MPFR_RNDN);
    mpfr_set(output, argument, MPFR_RNDN);
    mpfr_clears(root, argument, (mpfr_ptr)0);
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t n = 0; n < repetitions; ++n) {
        if (!engine) {
            number_t value = num_normal_cdf(fixture->source);
            require(num_is_valid(value), "native owning cumulative result");
            sink ^= value.storage[0];
            num_destroy(&value);
        } else {
            legacy_number_t value = established(fixture);
            require(legacy_num_is_finite(value), "established owning cumulative result");
            legacy_num_destroy(&value);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const char *const inputs[] = {".375", ".5", "1", "-1", "-8", "8", "1e-30"};
    if (selected > 7 || num_set_default_prec_bits(fixture.precision) ||
        legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpfr_t input, expected, confirmed, actual;
    mpfr_inits2(fixture.precision, input, expected, confirmed, actual, (mpfr_ptr)0);
    if (selected < 7)
        require(!mpfr_set_str(input, inputs[selected], 10, MPFR_RNDN), "parse source fixture");
    else {
        mpfr_set_ui(input, 17, MPFR_RNDN);
        mpfr_div_ui(input, input, 43, MPFR_RNDN);
    }
    fixture.source = test_num_from_mpfr(input);
    fixture.previous = bench_number_from_mpfr(input, fixture.precision);
    mpc_t old;
    mpc_init2(old, fixture.precision);
    require(test_num_to_mpfr(fixture.source, actual) && mpfr_equal_p(actual, input) &&
            bench_number_to_mpc(fixture.previous, old) && mpfr_equal_p(mpc_realref(old), input) &&
            mpfr_zero_p(mpc_imagref(old)), "identical stored fixture bits");
    reference(expected, input, 512);
    reference(confirmed, input, 1024);
    require(mpfr_equal_p(expected, confirmed), "two independent final reference roundings");
    number_t value = num_normal_cdf(fixture.source);
    require(num_is_valid(value) && test_num_to_mpfr(value, actual) && mpfr_equal_p(actual, expected) &&
            num_get_prec_bits(value) == fixture.precision, "native final rounding and precision");
    num_destroy(&value);
    legacy_number_t previous = established(&fixture);
    fixture.round_previous = legacy_num_get_effective_prec_bits(previous) != fixture.precision;
    legacy_num_destroy(&previous);
    previous = established(&fixture);
    require(legacy_num_is_finite(previous) && legacy_num_get_effective_prec_bits(previous) == fixture.precision &&
            bench_number_to_mpc(previous, old), "established requested final precision");
    bool correct = mpfr_zero_p(mpc_imagref(old)) && mpfr_equal_p(mpc_realref(old), expected);
    legacy_num_destroy(&previous);
    printf("# input,real,normal_cdf,%zu,%u\n# established_correct,%u\n", fixture.precision, selected, correct);
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    bench_measurements_t observations;
    require(bench_measure(measure, &fixture, 3, duration ? strtod(duration, NULL) * .001 : .1, &observations),
            "owning timing observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 2; ++engine)
            printf("sample,real,normal_cdf,%zu,%u,%u,%zu,%.12g,%.12g\n", fixture.precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native = bench_measure_median(observations.cpu[0]), old_time = bench_measure_median(observations.cpu[1]);
    printf("median,real,normal_cdf,%zu,%.12g,%.12g,%.6f\n", fixture.precision, native, old_time, native / old_time);
    num_destroy(&fixture.source);
    legacy_num_destroy(&fixture.previous);
    mpc_clear(old);
    mpfr_clears(input, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_free_cache();
    return 0;
}
