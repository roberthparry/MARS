/**
 * @file bench_expint_inverse.c
 * @brief Owning public native inverse-integral comparisons against Number after independent accuracy checks.
 *
 * Both engines receive identical stored target bits and final precision. Two widened MPFR roots
 * verify the candidate before timing; Number rounding disagreements remain separate observations.
 * Nine rotating CPU/wall samples include construction and destruction of each complete result.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number-t.h"
#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER2_INVEXPINT_REFERENCE_ACCESS
#include "invexpint_reference.h"

typedef struct {
    number2_t current;
    number_t previous;
    size_t precision;
    unsigned family;
} fixture_t;

static number2_t (*const current_functions[])(number2_t) = {
    num2_invEi, num2_invE1, num2_invLi
};
static number_t (*const previous_functions[])(number_t) = {num_invEi, num_invE1, num_invLi};
static const char *const names[] = {"invEi", "invE1", "invLi"};
static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL inverse-integral benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static number_t previous(const fixture_t *fixture)
{
    number_t value = previous_functions[fixture->family](fixture->previous);
    if (num_get_effective_prec_bits(value) != fixture->precision) {
        if (fixture->precision == 53) {
            double rounded = num_to_double(value);
            num_destroy(&value);
            value = num_create_from_double(rounded);
        } else
            require(!num_set_prec_bits(&value, fixture->precision), "Number final precision");
    }
    return value;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t index = 0; index < repetitions; ++index) {
        if (!engine) {
            number2_t result = current_functions[fixture->family](fixture->current);
            require(num2_is_valid(result), "native owning inverse");
            sink ^= result.storage[0];
            num2_destroy(&result);
        } else {
            number_t result = previous(fixture);
            require(num_is_finite(result), "finite Number inverse");
            num_destroy(&result);
        }
    }
}

static bool reference(mpfr_ptr output, mpfr_srcptr source, unsigned family, size_t working)
{
    if (family != 2)
        return invexpint_reference(output, source, family == 1, working);
    mpfr_t root;
    mpfr_init2(root, working);
    bool ok = invexpint_reference(root, source, false, working);
    if (ok)
        mpfr_exp(output, root, MPFR_RNDN);
    mpfr_clear(root);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10), .family = strtoul(argv[2], NULL, 10)};
    unsigned selected = strtoul(argv[3], NULL, 10);
    static const double inputs[][8] = {
        {-100, -10, -1, 0, .5, 2, 10, 100},
        {.000001, .1, .5, 1, 2, 10, 100, 1000},
        {-100, -10, -1, 0, .5, 2, 10, 100}
    };
    if (fixture.family > 2 || selected >= 8 || num2_set_default_prec_bits(fixture.precision) ||
        num_set_default_prec_bits(fixture.precision))
        return 2;
    mpfr_t source, expected, confirmed, actual;
    mpfr_inits2(fixture.precision, source, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_set_d(source, inputs[fixture.family][selected], MPFR_RNDN);
    fixture.current = test_num2_from_mpfr(source);
    fixture.previous = bench_number_from_mpfr(source, fixture.precision);
    require(num2_is_valid(fixture.current) && test_num2_to_mpfr(fixture.current, actual) &&
            mpfr_equal_p(source, actual) && bench_number_to_mpfr(fixture.previous, actual) &&
            mpfr_equal_p(source, actual), "identical original stored target bits");
    require(reference(expected, source, fixture.family, 2 * fixture.precision + 512) &&
            reference(confirmed, source, fixture.family, 2 * fixture.precision + 1024) &&
            mpfr_equal_p(expected, confirmed), "two independently widened roots");
    number2_t result = current_functions[fixture.family](fixture.current);
    require(num2_is_valid(result) && test_num2_to_mpfr(result, actual) &&
            mpfr_equal_p(expected, actual) && num2_get_prec_bits(result) == fixture.precision,
            "candidate rounding before timing");
    num2_destroy(&result);
    number_t established = previous(&fixture);
    require(num_is_finite(established) && bench_number_to_mpfr(established, actual), "Number capture");
    bool correct = mpfr_equal_p(actual, expected);
    num_destroy(&established);
    printf("# input,real,%s,%zu,%u\n# established_correct,%u\n",
            names[fixture.family], fixture.precision, selected, correct);
    bench_measurements_t observations;
    const char *duration = getenv("NUMBER2_BENCH_MIN_MS");
    require(bench_measure(measure, &fixture, 3, duration ? strtod(duration, NULL) * .001 : .02, &observations),
            "rotating owning observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 2; ++engine)
            printf("sample,real,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", names[fixture.family], fixture.precision,
                    engine, sample, observations.repetitions[engine], observations.cpu[engine][sample],
                    observations.wall[engine][sample]);
    double current = bench_measure_median(observations.cpu[0]);
    double old = bench_measure_median(observations.cpu[1]);
    printf("median,real,%s,%zu,%.12g,%.12g,%.6f\n",
            names[fixture.family], fixture.precision, current, old, current / old);
    num2_destroy(&fixture.current);
    num_destroy(&fixture.previous);
    mpfr_clears(source, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_free_cache();
    return 0;
}
