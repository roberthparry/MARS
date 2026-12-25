/**
 * @file bench_sinc_inverse_axes.c
 * @brief Owning inverse-sinc axis comparisons with independent root and signed-zero checks.
 *
 * Both engines receive the same Cartesian source bits and precision. Widened MPFR roots verify
 * real components; the decreasing inverse germ determines the imaginary-zero direction. Every
 * rotating sample includes complete result construction and destruction. References remain outside
 * the numerical archive and never provide candidate digits or iteration data.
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
#define MARS_NUMBER_INVSINC_REFERENCE_ACCESS
#include "invsinc_reference.h"

typedef struct {
    number_t current;
    legacy_number_t previous;
    size_t precision;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL inverse-sinc axis benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static legacy_number_t previous(const fixture_t *fixture)
{
    legacy_number_t value = legacy_num_invsinc(fixture->previous);
    if (legacy_num_get_effective_prec_bits(value) != fixture->precision)
        require(!legacy_num_set_prec_bits(&value, fixture->precision), "Number final precision");
    return value;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t n = 0; n < repetitions; ++n) {
        if (!engine) {
            number_t value = num_invsinc(fixture->current);
            require(num_is_valid(value), "native owning axis root");
            sink ^= value.storage[0];
            num_destroy(&value);
        } else {
            legacy_number_t value = previous(fixture);
            require(legacy_num_is_finite(value), "finite Number axis root");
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
    const double values[] = {0, .125, .5, .875, 1};
    if (selected >= 10 || num_set_default_prec_bits(fixture.precision) ||
        legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    bool negative = selected & 1;
    mpc_t source, actual;
    mpc_init2(source, fixture.precision);
    mpc_init2(actual, fixture.precision);
    mpfr_set_d(mpc_realref(source), values[selected / 2], MPFR_RNDN);
    mpfr_set_zero(mpc_imagref(source), negative ? -1 : 1);
    number_t real = test_num_from_mpfr(mpc_realref(source));
    number_t imaginary = test_num_from_mpfr(mpc_imagref(source));
    fixture.current = num_create_from_parts(real, imaginary);
    fixture.previous = bench_number_from_mpc(source, fixture.precision);
    require(num_is_valid(fixture.current) && bench_number_to_mpc(fixture.previous, actual) &&
            !mpc_cmp(source, actual) && !!mpfr_signbit(mpc_imagref(actual)) == negative,
            "identical original Cartesian target bits");
    num_destroy(&imaginary);
    num_destroy(&real);
    mpfr_t expected, confirmed;
    mpfr_inits2(fixture.precision, expected, confirmed, (mpfr_ptr)0);
    require(invsinc_reference(expected, mpc_realref(source), 2 * fixture.precision + 512, 0) &&
            invsinc_reference(confirmed, mpc_realref(source), 2 * fixture.precision + 1024, 0) &&
            mpfr_equal_p(expected, confirmed), "two widened reference roots");
    number_t value = num_invsinc(fixture.current);
    real = num_real_part(value);
    imaginary = num_imag_part(value);
    require(num_is_valid(value) && test_num_to_mpfr(real, mpc_realref(actual)) &&
            test_num_to_mpfr(imaginary, mpc_imagref(actual)) &&
            mpfr_equal_p(expected, mpc_realref(actual)) && mpfr_zero_p(mpc_imagref(actual)) &&
            !!mpfr_signbit(mpc_imagref(actual)) == !negative &&
            num_get_prec_bits(value) == fixture.precision, "native axis rounding, zero sign and precision");
    num_destroy(&imaginary);
    num_destroy(&real);
    num_destroy(&value);
    legacy_number_t established = previous(&fixture);
    require(legacy_num_is_finite(established) && bench_number_to_mpc(established, actual), "Number axis capture");
    if (!legacy_num_is_exact(established) && legacy_num_get_effective_prec_bits(established) != fixture.precision)
        fprintf(stderr, "Number axis precision observed=%zu requested=%zu selected=%u\n",
                legacy_num_get_effective_prec_bits(established), fixture.precision, selected);
    require(legacy_num_is_exact(established) || legacy_num_get_effective_prec_bits(established) == fixture.precision,
            "Number final context precision");
    bool correct = mpfr_equal_p(expected, mpc_realref(actual)) && mpfr_zero_p(mpc_imagref(actual));
    bool zero_sign = mpfr_zero_p(mpc_imagref(actual)) && !!mpfr_signbit(mpc_imagref(actual)) == !negative;
    legacy_num_destroy(&established);
    printf("# input,axes,invsinc,%zu,%u\n# established_correct,%u\n# established_zero_sign,%u\n",
            fixture.precision, selected, correct, zero_sign);
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    bench_measurements_t observations;
    require(bench_measure(measure, &fixture, 3, duration ? strtod(duration, NULL) * .001 : .04, &observations),
            "owning rotating observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 2; ++engine)
            printf("sample,axes,invsinc,%zu,%u,%u,%zu,%.12g,%.12g\n", fixture.precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native = bench_measure_median(observations.cpu[0]), old = bench_measure_median(observations.cpu[1]);
    printf("median,axes,invsinc,%zu,%.12g,%.12g,%.6f\n", fixture.precision, native, old, native / old);
    num_destroy(&fixture.current);
    legacy_num_destroy(&fixture.previous);
    mpfr_clears(expected, confirmed, (mpfr_ptr)0);
    mpc_clear(actual);
    mpc_clear(source);
    mpfr_free_cache();
    return 0;
}
