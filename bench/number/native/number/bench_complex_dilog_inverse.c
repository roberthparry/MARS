/**
 * @file bench_complex_dilog_inverse.c
 * @brief Accuracy-matched complete owning complex inverse dilogarithm comparisons against Number.
 *
 * Identical stored Cartesian bits and final precision feed both implementations. Two independent
 * widened direct-power root enclosures precede timing. Incorrect established results retain only
 * diagnostic native samples; no inaccurate comparator yields a speed ratio. Publication and release
 * belong to each timed result lifetime. Reference MPC arithmetic never computes a native value.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_COMPLEX_INTERNAL_ACCESS
#include "number_complex_internal.h"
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
    numc_t *current;
    legacy_number_t previous;
    size_t precision;
    number_t public_source;
    bool frontend;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL complex inverse Li2 benchmark: %s errno=%d\n", message, errno);
        abort();
    }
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
            number_t value = fixture->frontend ? num_diloginv(fixture->public_source) :
                num_complex_publish(numc_dilog_inverse(fixture->current, fixture->precision));
            require(num_is_valid(value), "native owning inverse");
            sink ^= value.storage[0];
            num_destroy(&value);
        } else {
            legacy_number_t value = previous(fixture);
            require(legacy_num_is_finite(value), "finite established owning inverse");
            legacy_num_destroy(&value);
        }
    }
}

/* Validate original coordinates and independent expected output before calibrated owning measurements. */
int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    fixture.frontend = getenv("NUMBER_DILOGINV_PUBLIC") != NULL;
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const struct {
        double real;
        double imaginary;
    } arguments[] = {
        {0, .125}, {.125, .125}, {-.125, .125}, {.0625, .03125},
        {-.00390625, .125}, {.125, .000244140625}, {-.125, -.125}, {0, .0009765625},
        {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}
    };
    if (selected >= sizeof(arguments) / sizeof(*arguments) ||
        num_set_default_prec_bits(fixture.precision) || legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpc_t source, expected, confirmed, actual;
    mpc_init2(source, fixture.precision);
    mpc_init2(expected, fixture.precision);
    mpc_init2(confirmed, fixture.precision);
    mpc_init2(actual, fixture.precision);
    mpfr_set_d(mpc_realref(source), arguments[selected].real, MPFR_RNDN);
    mpfr_set_d(mpc_imagref(source), arguments[selected].imaginary, MPFR_RNDN);
    if (selected >= 8) {
        mpfr_set_ui_2exp(mpc_imagref(source), selected & 1 ? 3 : 1, -20000, MPFR_RNDN);
        if (selected >= 12)
            mpfr_set_ui_2exp(mpc_realref(source), selected == 12 ? 3 : 1, -20000, MPFR_RNDN);
        else if (selected >= 10)
            mpfr_set(mpc_realref(source), mpc_imagref(source), MPFR_RNDN);
    }
    number_t real = test_num_from_mpfr(mpc_realref(source));
    number_t imaginary = test_num_from_mpfr(mpc_imagref(source));
    numr_t parts[2] = {num_real_borrow(real), num_real_borrow(imaginary)};
    fixture.current = numc_create(parts, parts + 1);
    fixture.public_source = num_create_from_parts(real, imaginary);
    fixture.previous = bench_number_from_mpc(source, fixture.precision);
    require(fixture.current && num_is_valid(fixture.public_source) &&
            num_get_effective_prec_bits(fixture.public_source) == fixture.precision &&
            test_num_real_to_mpfr(real, mpc_realref(actual)) &&
            test_num_real_to_mpfr(imaginary, mpc_imagref(actual)) && !mpc_cmp(source, actual) &&
            bench_number_to_mpc(fixture.previous, actual) && !mpc_cmp(source, actual),
            "identical stored Cartesian input bits");
    require(test_dilog_complex_inverse_reference(real, imaginary, fixture.precision + 192,
                                                mpc_realref(expected), mpc_imagref(expected)) &&
            test_dilog_complex_inverse_reference(real, imaginary, fixture.precision + 288,
                                                mpc_realref(confirmed), mpc_imagref(confirmed)) &&
            !mpc_cmp(expected, confirmed), "two independent root enclosures");
    number_t native = fixture.frontend ? num_diloginv(fixture.public_source) :
        num_complex_publish(numc_dilog_inverse(fixture.current, fixture.precision));
    require(num_is_valid(native) && num_get_effective_prec_bits(native) == fixture.precision,
            "native owning result and precision");
    number_t native_parts[2] = {num_real_part(native), num_imag_part(native)};
    require(test_num_real_to_mpfr(native_parts[0], mpc_realref(actual)) &&
            test_num_real_to_mpfr(native_parts[1], mpc_imagref(actual)) && !mpc_cmp(actual, expected),
            "native nearest-even coordinates");
    num_destroy(native_parts);
    num_destroy(native_parts + 1);
    num_destroy(&native);
    legacy_number_t established = previous(&fixture);
    bool correct = legacy_num_is_finite(established) && legacy_num_get_effective_prec_bits(established) == fixture.precision &&
            bench_number_to_mpc(established, actual) && !mpc_cmp(actual, expected);
    legacy_num_destroy(&established);
    printf("# input,complex,dilog_inverse,%zu,%u\n# established_correct,%u\n# public_api,%u\n",
            fixture.precision, selected, correct, fixture.frontend);
    fflush(stdout);
    bench_measurements_t observations;
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    require(bench_measure(measure, &fixture, correct ? 3 : 1,
                          duration ? strtod(duration, NULL) * .001 : .02, &observations), "owning observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < (correct ? 2u : 1u); ++engine)
            printf("sample,complex,dilog_inverse,%zu,%u,%u,%zu,%.12g,%.12g\n", fixture.precision, engine, sample,
                    observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native_time = bench_measure_median(observations.cpu[0]);
    if (correct) {
        double established_time = bench_measure_median(observations.cpu[1]);
        printf("median,complex,dilog_inverse,%zu,%.12g,%.12g,%.6f\n",
                fixture.precision, native_time, established_time, native_time / established_time);
    } else
        printf("diagnostic_native_median,complex,dilog_inverse,%zu,%.12g\n", fixture.precision, native_time);
    num_destroy(&real);
    num_destroy(&imaginary);
    num_destroy(&fixture.public_source);
    numc_free(fixture.current);
    legacy_num_destroy(&fixture.previous);
    mpc_clear(source);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
    mpfr_free_cache();
    return 0;
}
