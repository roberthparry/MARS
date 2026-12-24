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

#include "number-t.h"
#include "number2-t.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_DILOG_REFERENCE_ACCESS
#include "dilog_reference.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    numc_t *current;
    number_t previous;
    size_t precision;
    number2_t public_source;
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

static number_t previous(const fixture_t *fixture)
{
    number_t value = num_diloginv(fixture->previous);
    if (num_get_effective_prec_bits(value) != fixture->precision) {
        number_t rounded = num_const_prec(value, fixture->precision);
        num_destroy(&value);
        value = rounded;
    }
    return value;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t index = 0; index < repetitions; ++index) {
        if (!engine) {
            number2_t value = fixture->frontend ? num2_diloginv(fixture->public_source) :
                num2_complex_publish(numc_dilog_inverse(fixture->current, fixture->precision));
            require(num2_is_valid(value), "native owning inverse");
            sink ^= value.storage[0];
            num2_destroy(&value);
        } else {
            number_t value = previous(fixture);
            require(num_is_finite(value), "finite established owning inverse");
            num_destroy(&value);
        }
    }
}

/* Validate original coordinates and independent expected output before calibrated owning measurements. */
int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    fixture.frontend = getenv("NUMBER2_DILOGINV_PUBLIC") != NULL;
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
        num2_set_default_prec_bits(fixture.precision) || num_set_default_prec_bits(fixture.precision))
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
    number2_t real = test_num2_from_mpfr(mpc_realref(source));
    number2_t imaginary = test_num2_from_mpfr(mpc_imagref(source));
    numr_t parts[2] = {num2_real_borrow(real), num2_real_borrow(imaginary)};
    fixture.current = numc_create(parts, parts + 1);
    fixture.public_source = num2_create_from_parts(real, imaginary);
    fixture.previous = bench_number_from_mpc(source, fixture.precision);
    require(fixture.current && num2_is_valid(fixture.public_source) &&
            num2_get_effective_prec_bits(fixture.public_source) == fixture.precision &&
            test_num2_real_to_mpfr(real, mpc_realref(actual)) &&
            test_num2_real_to_mpfr(imaginary, mpc_imagref(actual)) && !mpc_cmp(source, actual) &&
            bench_number_to_mpc(fixture.previous, actual) && !mpc_cmp(source, actual),
            "identical stored Cartesian input bits");
    require(test_dilog_complex_inverse_reference(real, imaginary, fixture.precision + 192,
                                                mpc_realref(expected), mpc_imagref(expected)) &&
            test_dilog_complex_inverse_reference(real, imaginary, fixture.precision + 288,
                                                mpc_realref(confirmed), mpc_imagref(confirmed)) &&
            !mpc_cmp(expected, confirmed), "two independent root enclosures");
    number2_t native = fixture.frontend ? num2_diloginv(fixture.public_source) :
        num2_complex_publish(numc_dilog_inverse(fixture.current, fixture.precision));
    require(num2_is_valid(native) && num2_get_effective_prec_bits(native) == fixture.precision,
            "native owning result and precision");
    number2_t native_parts[2] = {num2_real_part(native), num2_imag_part(native)};
    require(test_num2_real_to_mpfr(native_parts[0], mpc_realref(actual)) &&
            test_num2_real_to_mpfr(native_parts[1], mpc_imagref(actual)) && !mpc_cmp(actual, expected),
            "native nearest-even coordinates");
    num2_destroy(native_parts);
    num2_destroy(native_parts + 1);
    num2_destroy(&native);
    number_t established = previous(&fixture);
    bool correct = num_is_finite(established) && num_get_effective_prec_bits(established) == fixture.precision &&
            bench_number_to_mpc(established, actual) && !mpc_cmp(actual, expected);
    num_destroy(&established);
    printf("# input,complex,dilog_inverse,%zu,%u\n# established_correct,%u\n# public_api,%u\n",
            fixture.precision, selected, correct, fixture.frontend);
    fflush(stdout);
    bench_measurements_t observations;
    const char *duration = getenv("NUMBER2_BENCH_MIN_MS");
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
    num2_destroy(&real);
    num2_destroy(&imaginary);
    num2_destroy(&fixture.public_source);
    numc_free(fixture.current);
    num_destroy(&fixture.previous);
    mpc_clear(source);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
    mpfr_free_cache();
    return 0;
}
