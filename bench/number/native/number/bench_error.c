/**
 * @file bench_error.c
 * @brief Independent owning real error-function comparisons against Number and direct MPFR.
 *
 * Captured inputs and final requested precision match across the candidate, Number and direct MPFR.
 * Two wider references verify candidate rounding before measurement. Reused MPFR output is retained
 * separately from complete owning lifetimes. All rotating CPU/wall samples remain in the output.
 */
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t input;
    legacy_number_t established;
    size_t precision;
    bool complement, round_number;
    mpfr_t source, output;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "Error candidate benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static void reference(mpfr_ptr output, const fixture_t *fixture)
{
    if (fixture->complement)
        mpfr_erfc(output, fixture->source, MPFR_RNDN);
    else
        mpfr_erf(output, fixture->source, MPFR_RNDN);
}

static legacy_number_t established(const fixture_t *fixture)
{
    legacy_number_t result = fixture->complement ? legacy_num_erfc(fixture->established) : legacy_num_erf(fixture->established);
    if (fixture->round_number)
        require(!legacy_num_set_prec_bits(&result, fixture->precision), "Number final precision");
    return result;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number_t result = (fixture->complement ? num_erfc(fixture->input) : num_erf(fixture->input));
            require(num_is_valid(result), "native owning result");
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = established(fixture);
            require(legacy_num_is_finite(result), "Number owning result");
            legacy_num_destroy(&result);
        } else if (engine == 2) {
            mpfr_t result;
            mpfr_init2(result, fixture->precision);
            reference(result, fixture);
            mpfr_clear(result);
        } else
            reference(fixture->output, fixture);
    }
}

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10), .complement = strtoul(argv[2], NULL, 10) != 0};
    unsigned input = strtoul(argv[3], NULL, 10);
    if (input > 4 || num_set_default_prec_bits(fixture.precision) || legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpfr_init2(fixture.source, fixture.precision);
    mpfr_init2(fixture.output, fixture.precision);
    if (input == 1) {
        mpfr_set_ui(fixture.source, 17, MPFR_RNDN);
        mpfr_div_ui(fixture.source, fixture.source, 43, MPFR_RNDN);
    } else {
        const double values[] = {.375, 0, 8, 16, 1e-100};
        mpfr_set_d(fixture.source, values[input], MPFR_RNDN);
    }
    fixture.input = test_num_from_mpfr(fixture.source);
    fixture.established = bench_number_from_mpfr(fixture.source, fixture.precision);
    mpfr_t expected, confirmed, actual, wide;
    mpfr_inits2(fixture.precision, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_init2(wide, fixture.precision + 256);
    reference(wide, &fixture);
    mpfr_set(expected, wide, MPFR_RNDN);
    mpfr_set_prec(wide, fixture.precision + 512);
    reference(wide, &fixture);
    mpfr_set(confirmed, wide, MPFR_RNDN);
    require(mpfr_equal_p(expected, confirmed), "two wider reference roundings");
    require(test_num_to_mpfr(fixture.input, actual) && mpfr_equal_p(actual, fixture.source), "native source capture");
    mpc_t old_input;
    mpc_init2(old_input, fixture.precision);
    require(bench_number_to_mpc(fixture.established, old_input) &&
            mpfr_equal_p(mpc_realref(old_input), fixture.source) && mpfr_zero_p(mpc_imagref(old_input)),
            "Number source capture");
    mpc_clear(old_input);
    number_t result = (fixture.complement ? num_erfc(fixture.input) : num_erf(fixture.input));
    require(num_is_valid(result) && test_num_to_mpfr(result, actual) && mpfr_equal_p(actual, expected),
            "native final rounding");
    require(num_get_effective_prec_bits(result) == fixture.precision, "native final precision");
    num_destroy(&result);
    legacy_number_t previous = established(&fixture);
    fixture.round_number = legacy_num_get_effective_prec_bits(previous) != fixture.precision;
    legacy_num_destroy(&previous);
    previous = established(&fixture);
    require(legacy_num_get_effective_prec_bits(previous) == fixture.precision, "Number final precision");
    legacy_num_destroy(&previous);
    const char *name = fixture.complement ? "erfc" : "erf";
    printf("# input,real,%s,%zu,%u\n", name, fixture.precision, input);
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    bench_measurements_t observations;
    require(bench_measure(measure, &fixture, 15, duration ? strtod(duration, NULL) * .001 : .01, &observations),
            "owning measurements");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
            printf("sample,real,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", name, fixture.precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double cpu[BENCH_MEASURE_ENGINES];
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
        cpu[engine] = bench_measure_median(observations.cpu[engine]);
    printf("median,real,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", name, fixture.precision,
           cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
    num_destroy(&fixture.input);
    legacy_num_destroy(&fixture.established);
    mpfr_clears(fixture.source, fixture.output, expected, confirmed, actual, wide, (mpfr_ptr)0);
    mpfr_free_cache();
    return 0;
}
