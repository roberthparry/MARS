/**
 * @file bench_dilog.c
 * @brief Complete private dilogarithm result lifetimes against Number and owning MPFR.
 *
 * Identical stored dyadics and output precision feed each implementation. Directed widened MPFR
 * endpoints verify native values before nine rotating CPU/wall samples. Incorrect Number results
 * remain diagnostic; direct MPFR comparisons retain the required accuracy and owning lifetime.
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
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t current;
    legacy_number_t previous;
    mpfr_t reference;
    size_t precision;
    bool projection;
    bool project_number;
    bool use_public;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL private dilog benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static number_t current(const fixture_t *fixture)
{
    if (fixture->use_public)
        return num_dilog(fixture->current);
    numr_t original = num_real_borrow(fixture->current);
    return num_float_publish(fixture->projection ? numf_dilog_real(&original, fixture->precision) :
                                                 numf_dilog_germ(&original, fixture->precision));
}

static legacy_number_t previous(const fixture_t *fixture)
{
    legacy_number_t value = legacy_num_dilog(fixture->previous);
    if (fixture->project_number) {
        legacy_number_t real = legacy_num_real_part(value);
        legacy_num_destroy(&value);
        value = real;
    }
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
            number_t result = current(fixture);
            require(num_is_valid(result), "native owning dilogarithm");
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = previous(fixture);
            require(legacy_num_is_finite(result), "finite Number dilogarithm");
            legacy_num_destroy(&result);
        } else {
            mpfr_t result;
            mpfr_init2(result, fixture->precision);
            mpfr_li2(result, fixture->reference, MPFR_RNDN);
            sink ^= (uintptr_t)mpfr_get_exp(result);
            mpfr_clear(result);
        }
    }
}

static bool reference(mpfr_ptr output, mpfr_srcptr source, size_t working)
{
    mpfr_t lower, upper, other;
    mpfr_inits2(working, lower, upper, (mpfr_ptr)0);
    mpfr_init2(other, mpfr_get_prec(output));
    mpfr_li2(lower, source, MPFR_RNDD);
    mpfr_li2(upper, source, MPFR_RNDU);
    mpfr_set(output, lower, MPFR_RNDN);
    mpfr_set(other, upper, MPFR_RNDN);
    bool valid = mpfr_equal_p(output, other);
    mpfr_clears(lower, upper, other, (mpfr_ptr)0);
    return valid;
}

/* Preserve accuracy evidence and every raw owning observation before reporting ratios. */
int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10), .projection = getenv("NUMBER_DILOG_REAL") != NULL};
    fixture.use_public = getenv("NUMBER_DILOG_PUBLIC") != NULL;
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const struct {
        double value;
        mpfr_exp_t exponent;
    } arguments[] = {
        {-.5, 0},
        {-.125, 0},
        {-.015625, 0},
        {.015625, 0},
        {.03125, 0},
        {.125, 0},
        {.375, 0},
        {.5, 0},
        {1, -200},
        {-1, -200},
        {1, -1000000},
        {-1, -1000000},
        {.0078125, 0},
        {-.01, 0},
        {.0012345678901234567, 0},
        {1e-30, 0},
        {-.75, 0},
        {-1, 0},
        {.75, 0},
        {.999, 0},
        {1, 0},
        {-2, 0},
        {-10, 0},
        {-1000, 0},
        {1.5, 0},
        {2, 0},
        {10, 0},
        {1000, 0},
        {13, 0}
    };
    if (selected >= sizeof(arguments) / sizeof(*arguments) ||
        num_set_default_prec_bits(fixture.precision) || legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpfr_t source, expected, confirmed, actual;
    mpfr_inits2(fixture.precision, source, expected, confirmed, actual, fixture.reference, (mpfr_ptr)0);
    mpfr_set_d(source, arguments[selected].value, MPFR_RNDN);
    mpfr_mul_2si(source, source, arguments[selected].exponent, MPFR_RNDN);
    if (selected == 28) {
        mpfr_t point, value, slope, correction;
        mpfr_inits2(2 * fixture.precision + 256, point, value, slope, correction, (mpfr_ptr)0);
        mpfr_set_ui(point, 13, MPFR_RNDN);
        for (unsigned iteration = 0; iteration < 16; ++iteration) {
            mpfr_li2(value, point, MPFR_RNDN);
            mpfr_sub_ui(slope, point, 1, MPFR_RNDN);
            mpfr_log(slope, slope, MPFR_RNDN);
            mpfr_neg(slope, slope, MPFR_RNDN);
            mpfr_div(slope, slope, point, MPFR_RNDN);
            mpfr_div(correction, value, slope, MPFR_RNDN);
            mpfr_sub(point, point, correction, MPFR_RNDN);
        }
        mpfr_set(source, point, MPFR_RNDN);
        mpfr_clears(point, value, slope, correction, (mpfr_ptr)0);
    }
    fixture.project_number = fixture.projection && mpfr_cmp_ui(source, 1) > 0;
    mpfr_set(fixture.reference, source, MPFR_RNDN);
    fixture.current = test_num_from_mpfr(source);
    fixture.previous = bench_number_from_mpfr(source, fixture.precision);
    require(num_is_valid(fixture.current) && test_num_real_to_mpfr(fixture.current, actual) &&
            mpfr_equal_p(source, actual) && bench_number_to_mpfr(fixture.previous, actual) &&
            mpfr_equal_p(source, actual), "identical original stored input bits");
    require(reference(expected, source, 2 * fixture.precision + 512) &&
            reference(confirmed, source, 2 * fixture.precision + 1024) &&
            mpfr_equal_p(expected, confirmed), "two widened directed reference enclosures");
    mpfr_li2(actual, source, MPFR_RNDN);
    require(mpfr_equal_p(expected, actual), "direct MPFR owning result matches the reference");
    number_t result = current(&fixture);
    require(num_is_valid(result) && test_num_real_to_mpfr(result, actual) &&
            mpfr_equal_p(expected, actual) && num_get_prec_bits(result) == fixture.precision,
            "candidate rounding and precision before timing");
    num_destroy(&result);
    legacy_number_t established = previous(&fixture);
    require(legacy_num_get_effective_prec_bits(established) == fixture.precision,
            "Number final precision and exponent range");
    require(legacy_num_is_finite(established) && bench_number_to_mpfr(established, actual), "Number capture");
    bool correct = mpfr_equal_p(actual, expected);
    legacy_num_destroy(&established);
    const char *operation = fixture.projection ? "dilog_projection" : "dilog";
    printf("# input,real,%s,%zu,%u\n# established_correct,%u\n# legacy_number_real_projection,%u\n",
            operation, fixture.precision, selected, correct, fixture.project_number);
    printf("# public_api,%u\n", fixture.use_public);
    bench_measurements_t observations;
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    require(bench_measure(measure, &fixture, 7, duration ? strtod(duration, NULL) * .001 : .02, &observations),
            "rotating owning observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 3; ++engine)
            printf("sample,real,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", operation, fixture.precision, engine, sample,
                    observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native = bench_measure_median(observations.cpu[0]);
    double number = bench_measure_median(observations.cpu[1]);
    double mpfr = bench_measure_median(observations.cpu[2]);
    printf("median,real,%s,%zu,%.12g,%.12g,%.12g,%.6f,%.6f\n",
            operation, fixture.precision, native, number, mpfr, native / number, native / mpfr);
    num_destroy(&fixture.current);
    legacy_num_destroy(&fixture.previous);
    mpfr_clears(source, expected, confirmed, actual, fixture.reference, (mpfr_ptr)0);
    mpfr_free_cache();
    return 0;
}
