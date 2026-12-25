/**
 * @file bench_sinc.c
 * @brief Owning normalised-sinc comparisons against Number and a guarded MPFR composition.
 *
 * All engines receive identical stored source bits and final precision. Two widened sinpi/pi
 * references verify the implementation before timing. Nine rotating CPU/wall samples retain full
 * result lifetimes, and established rounding disagreements are recorded independently.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t current;
    legacy_number_t previous;
    mpfr_t original;
    size_t precision;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL sinc benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static bool capture(number_t source, mpfr_ptr output)
{
    if (!num_is_exact(source))
        return test_num_to_mpfr(source, output);
    mpq_t exact;
    mpq_init(exact);
    bool ok = test_num_to_q(source, exact);
    if (ok)
        mpfr_set_q(output, exact, MPFR_RNDN);
    mpq_clear(exact);
    return ok;
}

static void reference(mpfr_ptr output, mpfr_srcptr source, size_t working)
{
    if (mpfr_zero_p(source)) {
        mpfr_set_ui(output, 1, MPFR_RNDN);
        return;
    }
    mpfr_t x, sine, denominator;
    mpfr_inits2(working, x, sine, denominator, (mpfr_ptr)0);
    mpfr_set(x, source, MPFR_RNDN);
    mpfr_sinpi(sine, x, MPFR_RNDN);
    mpfr_const_pi(denominator, MPFR_RNDN);
    mpfr_mul(denominator, denominator, x, MPFR_RNDN);
    mpfr_div(output, sine, denominator, MPFR_RNDN);
    mpfr_clears(x, sine, denominator, (mpfr_ptr)0);
}

static legacy_number_t previous(const fixture_t *fixture)
{
    legacy_number_t result = legacy_num_sinc(fixture->previous);
    if (legacy_num_get_effective_prec_bits(result) != fixture->precision)
        require(!legacy_num_set_prec_bits(&result, fixture->precision), "Number final precision");
    return result;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t index = 0; index < repetitions; ++index) {
        if (!engine) {
            number_t result = num_sinc(fixture->current);
            require(num_is_valid(result), "native owning sinc");
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = previous(fixture);
            require(legacy_num_is_finite(result), "finite Number sinc");
            legacy_num_destroy(&result);
        } else {
            mpfr_t result;
            mpfr_init2(result, fixture->precision);
            reference(result, fixture->original, fixture->precision + 64);
            require(mpfr_number_p(result), "finite allocating MPFR composition");
            sink ^= (uintptr_t)mpfr_get_prec(result);
            mpfr_clear(result);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const double inputs[] = {1e-100, .125, .25, .375, .5, .75, 1.25, 7.875, 0, 1};
    if (selected >= sizeof(inputs) / sizeof(*inputs) || num_set_default_prec_bits(fixture.precision) ||
        legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpfr_t expected, confirmed, actual;
    mpfr_init2(fixture.original, fixture.precision);
    mpfr_inits2(fixture.precision, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_set_d(fixture.original, inputs[selected], MPFR_RNDN);
    fixture.current = test_num_from_mpfr(fixture.original);
    fixture.previous = bench_number_from_mpfr(fixture.original, fixture.precision);
    require(num_is_valid(fixture.current) && test_num_to_mpfr(fixture.current, actual) &&
            mpfr_equal_p(actual, fixture.original) && bench_number_to_mpfr(fixture.previous, actual) &&
            mpfr_equal_p(actual, fixture.original), "identical stored source bits");
    reference(expected, fixture.original, 2 * fixture.precision + 512);
    reference(confirmed, fixture.original, 2 * fixture.precision + 1024);
    require(mpfr_equal_p(expected, confirmed), "two independently widened final roundings");
    number_t candidate = num_sinc(fixture.current);
    require(num_is_valid(candidate) && capture(candidate, actual) && mpfr_equal_p(actual, expected) &&
            (num_is_exact(candidate) || num_get_prec_bits(candidate) == fixture.precision),
            "native rounding and precision before timing");
    num_destroy(&candidate);
    legacy_number_t established = previous(&fixture);
    require(legacy_num_is_finite(established) && bench_number_to_mpfr(established, actual), "Number capture");
    bool correct = mpfr_equal_p(actual, expected);
    legacy_num_destroy(&established);
    reference(actual, fixture.original, fixture.precision + 64);
    require(mpfr_equal_p(actual, expected), "guarded timed MPFR composition rounding");
    printf("# input,real,sinc,%zu,%u\n# established_correct,%u\n", fixture.precision, selected, correct);
    bench_measurements_t observations;
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    require(bench_measure(measure, &fixture, 7, duration ? strtod(duration, NULL) * .001 : .02, &observations),
            "rotating owning observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 3; ++engine)
            printf("sample,real,sinc,%zu,%u,%u,%zu,%.12g,%.12g\n", fixture.precision,
                    engine, sample, observations.repetitions[engine], observations.cpu[engine][sample],
                    observations.wall[engine][sample]);
    double current = bench_measure_median(observations.cpu[0]);
    double old = bench_measure_median(observations.cpu[1]);
    double mpfr = bench_measure_median(observations.cpu[2]);
    printf("median,real,sinc,%zu,%.12g,%.12g,%.12g,%.6f,%.6f\n",
            fixture.precision, current, old, mpfr, current / old, current / mpfr);
    num_destroy(&fixture.current);
    legacy_num_destroy(&fixture.previous);
    mpfr_clears(fixture.original, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_free_cache();
    return 0;
}
