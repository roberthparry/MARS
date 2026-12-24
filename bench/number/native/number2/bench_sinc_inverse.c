/**
 * @file bench_sinc_inverse.c
 * @brief Owning public native inverse-sinc comparisons against Number after independent accuracy checks.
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
#define MARS_NUMBER2_INVSINC_REFERENCE_ACCESS
#include "invsinc_reference.h"

typedef struct {
    number2_t current;
    number_t previous;
    size_t precision;
    unsigned family;
} fixture_t;

static number2_t (*const current_functions[])(number2_t) = {num2_invsinc};
static number_t (*const previous_functions[])(number_t) = {num_invsinc};
static const char *const names[] = {"invsinc"};
static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL inverse-sinc benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static bool capture(number2_t source, mpfr_ptr output)
{
    if (!num2_is_exact(source))
        return test_num2_to_mpfr(source, output);
    mpq_t fraction;
    mpq_init(fraction);
    bool ok = test_num2_to_q(source, fraction);
    if (ok)
        mpfr_set_q(output, fraction, MPFR_RNDN);
    mpq_clear(fraction);
    return ok;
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
    (void)family;
    return invsinc_reference(output, source, working + 64, 64);
}

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10), .family = strtoul(argv[2], NULL, 10)};
    unsigned selected = strtoul(argv[3], NULL, 10);
    static const double inputs[][8] = {
        {.001, .125, .375, .5, .625, .875, .99, 0x1.fffffffffffffp-1}
    };
    if (fixture.family != 0 || selected >= 18 || num2_set_default_prec_bits(fixture.precision) ||
        num_set_default_prec_bits(fixture.precision))
        return 2;
    mpfr_t source, expected, confirmed, actual;
    mpfr_inits2(fixture.precision, source, expected, confirmed, actual, (mpfr_ptr)0);
    if (selected < 8)
        mpfr_set_d(source, inputs[fixture.family][selected], MPFR_RNDN);
    else if (selected >= 16)
        mpfr_set_ui(source, selected == 17, MPFR_RNDN);
    else {
        gmp_randstate_t random;
        gmp_randinit_default(random);
        gmp_randseed_ui(random, 0x9c741u + selected);
        mpfr_urandomb(source, random);
        mpfr_div_2ui(source, source, 1, MPFR_RNDN);
        mpfr_add_d(source, source, .25, MPFR_RNDN);
        gmp_randclear(random);
    }
    fixture.current = test_num2_from_mpfr(source);
    fixture.previous = bench_number_from_mpfr(source, fixture.precision);
    require(num2_is_valid(fixture.current) && test_num2_to_mpfr(fixture.current, actual) &&
            mpfr_equal_p(source, actual) && bench_number_to_mpfr(fixture.previous, actual) &&
            mpfr_equal_p(source, actual), "identical original stored target bits");
    require(reference(expected, source, fixture.family, 2 * fixture.precision + 512) &&
            reference(confirmed, source, fixture.family, 2 * fixture.precision + 1024) &&
            mpfr_equal_p(expected, confirmed), "two independently widened roots");
    number2_t result = current_functions[fixture.family](fixture.current);
    require(num2_is_valid(result) && capture(result, actual) && mpfr_equal_p(expected, actual) &&
            (num2_is_exact(result) || num2_get_prec_bits(result) == fixture.precision),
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
