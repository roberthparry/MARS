/**
 * @file bench_dilog_inverse.c
 * @brief Complete selected real inverse dilogarithm result lifetimes against the established Number API.
 *
 * Identical stored input bits and final significant precision feed both implementations. Two
 * independently widened rounding-cell references validate every native result before timing.
 * Incorrect established outputs retain native-only diagnostics, never a speed-win ratio.
 * Calibration and nine rotating CPU/wall samples include publication and release of each result.
 * MPFR supplies independent proof work outside timing; it has no direct inverse Li2 operation.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_DILOG_REFERENCE_ACCESS
#include "dilog_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t current;
    legacy_number_t previous;
    size_t precision;
    bool frontend;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL inverse Li2 benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static number_t current(const fixture_t *fixture)
{
    if (fixture->frontend)
        return num_diloginv(fixture->current);
    numr_t original = num_real_borrow(fixture->current);
    return num_float_publish(numf_dilog_inverse(&original, fixture->precision));
}

static legacy_number_t previous(const fixture_t *fixture)
{
    legacy_number_t value = legacy_num_diloginv(fixture->previous);
    if (legacy_num_get_effective_prec_bits(value) != fixture->precision) {
        legacy_number_t rounded = legacy_num_const_prec(value, fixture->precision);
        legacy_num_destroy(&value);
        value = rounded;
    }
    return value;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t index = 0; index < repetitions; ++index) {
        if (!engine) {
            number_t value = current(fixture);
            require(num_is_valid(value), "live native inverse owner");
            sink ^= value.storage[0];
            num_destroy(&value);
        } else {
            legacy_number_t value = previous(fixture);
            require(legacy_num_is_finite(value), "finite established inverse owner");
            legacy_num_destroy(&value);
        }
    }
}

/* Preserve raw accuracy and owning samples without including independent proof work in timings. */
int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    fixture.frontend = getenv("NUMBER_DILOGINV_PUBLIC") != NULL;
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const struct {
        double significand;
        long exponent;
    } arguments[] = {
        {-100, 0}, {-10, 0}, {-2, 0}, {-1, 0}, {-.5, 0}, {.5, 0}, {1, 0}, {1.5, 0}, {1.64, 0},
        {1, -200}, {-1, -200}, {3, -20000}, {-3, -20000}, {1.5, 0}, {1.5, 0}, {-1000, 0}
    };
    if (selected >= sizeof(arguments) / sizeof(*arguments) || (selected >= 13 && fixture.precision < 32) ||
        num_set_default_prec_bits(fixture.precision) || legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpfr_t source, expected, confirmed, actual;
    mpfr_inits2(fixture.precision, source, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_set_d(source, arguments[selected].significand, MPFR_RNDN);
    mpfr_mul_2si(source, source, arguments[selected].exponent, MPFR_RNDN);
    if (selected == 13 || selected == 14) {
        size_t offset = selected == 13 ? fixture.precision / 2 : fixture.precision - 16;
        if (offset > 1024)
            offset = 1024;
        mpfr_t endpoint, distance;
        mpfr_inits2(fixture.precision + 320, endpoint, distance, (mpfr_ptr)0);
        mpfr_const_pi(endpoint, MPFR_RNDN);
        mpfr_sqr(endpoint, endpoint, MPFR_RNDN);
        mpfr_div_ui(endpoint, endpoint, 6, MPFR_RNDN);
        mpfr_set_ui_2exp(distance, 1, -(mpfr_exp_t)offset, MPFR_RNDN);
        mpfr_sub(endpoint, endpoint, distance, MPFR_RNDN);
        mpfr_set(source, endpoint, MPFR_RNDN);
        mpfr_clears(endpoint, distance, (mpfr_ptr)0);
    }
    fixture.current = test_num_from_mpfr(source);
    fixture.previous = bench_number_from_mpfr(source, fixture.precision);
    require(num_is_valid(fixture.current) && test_num_real_to_mpfr(fixture.current, actual) &&
            mpfr_equal_p(source, actual) && bench_number_to_mpfr(fixture.previous, actual) &&
            mpfr_equal_p(source, actual), "identical stored original input bits");
    require(test_dilog_inverse_reference(fixture.current, 192, expected) &&
            test_dilog_inverse_reference(fixture.current, 288, confirmed) && mpfr_equal_p(expected, confirmed),
            "two independently certified root rounding cells");
    number_t native = current(&fixture);
    require(num_is_valid(native) && num_get_effective_prec_bits(native) == fixture.precision &&
            test_num_real_to_mpfr(native, actual) && mpfr_equal_p(expected, actual),
            "native nearest-even root and final precision");
    num_destroy(&native);
    legacy_number_t established = previous(&fixture);
    bool correct = legacy_num_is_finite(established) && legacy_num_get_effective_prec_bits(established) == fixture.precision &&
            bench_number_to_mpfr(established, actual) && mpfr_equal_p(expected, actual);
    legacy_num_destroy(&established);
    printf("# input,real,dilog_inverse,%zu,%u\n# established_correct,%u\n# public_api,%u\n",
            fixture.precision, selected, correct, fixture.frontend);
    bench_measurements_t observations;
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    require(bench_measure(measure, &fixture, correct ? 3 : 1,
                          duration ? strtod(duration, NULL) * .001 : .02, &observations), "owning observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < (correct ? 2u : 1u); ++engine)
            printf("sample,real,dilog_inverse,%zu,%u,%u,%zu,%.12g,%.12g\n", fixture.precision, engine, sample,
                    observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native_time = bench_measure_median(observations.cpu[0]);
    if (correct) {
        double previous_time = bench_measure_median(observations.cpu[1]);
        printf("median,real,dilog_inverse,%zu,%.12g,%.12g,%.6f\n",
                fixture.precision, native_time, previous_time, native_time / previous_time);
    } else
        printf("diagnostic_native_median,real,dilog_inverse,%zu,%.12g\n", fixture.precision, native_time);
    num_destroy(&fixture.current);
    legacy_num_destroy(&fixture.previous);
    mpfr_clears(source, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_free_cache();
    return 0;
}
