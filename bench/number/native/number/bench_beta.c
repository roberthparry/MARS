/**
 * @file bench_beta.c
 * @brief Owning beta-family timings against identical captured Number and MPFR inputs.
 *
 * Two wider references verify native results before measurement. Candidate and reference operations
 * create and release their complete result lifetimes inside timing; reused MPFR output is a separate
 * diagnostic. Every calibrated rotating CPU/wall observation remains available for outlier review.
 * Both Number and requested-precision MPFR-composition results have separate accuracy flags;
 * validation-only runs emit those flags without collecting timings.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "string-t.h"
#include "number-t.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#include "test_numeric_reference.h"

typedef struct {
    number_t a, b;
    legacy_number_t established_a, established_b;
    mpfr_t left, right, output;
    size_t precision;
    bool convert_reference;
    bool logarithmic;
} fixture_t;

static volatile uintptr_t sink;

static legacy_number_t established_evaluate(fixture_t *fixture)
{
    legacy_number_t result = fixture->logarithmic ? legacy_num_logbeta(fixture->established_a, fixture->established_b) :
                                           legacy_num_beta(fixture->established_a, fixture->established_b);
    if (fixture->convert_reference) {
        double rounded = legacy_num_to_double(result);
        legacy_num_destroy(&result);
        result = legacy_num_create_from_double(rounded);
    }
    return result;
}

static void reference_evaluate(mpfr_ptr output, mpfr_srcptr a, mpfr_srcptr b, bool logarithmic)
{
    mpfr_beta(output, a, b, MPFR_RNDN);
    if (logarithmic)
        mpfr_log(output, output, MPFR_RNDN);
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine == 0) {
            number_t result = fixture->logarithmic ? num_logbeta(fixture->a, fixture->b) :
                                                    num_beta(fixture->a, fixture->b);
            if (!num_is_valid(result))
                abort();
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = established_evaluate(fixture);
            if (!legacy_num_is_finite(result))
                abort();
            legacy_num_destroy(&result);
        } else if (engine == 2) {
            mpfr_t result;
            mpfr_init2(result, fixture->precision);
            reference_evaluate(result, fixture->left, fixture->right, fixture->logarithmic);
            mpfr_clear(result);
        } else
            reference_evaluate(fixture->output, fixture->left, fixture->right, fixture->logarithmic);
    }
}

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4)
        return 2;
    size_t precision = strtoul(argv[1], NULL, 10), selected = strtoul(argv[2], NULL, 10);
    static const long inputs[][4] = {
        {1, 8, 3, 8}, {1, 2, 1, 2}, {17, 43, 103, 43}, {5, 4, 11, 4},
        {-1, 8, 1, 2}, {-5, 4, 3, 4}, {65, 4, 41, 8}, {513, 4, 5, 4}
    };
    if (selected >= sizeof(inputs) / sizeof(*inputs) || precision < 53 || precision > 16384 ||
        num_set_default_prec_bits(precision) || legacy_num_set_default_prec_bits(precision))
        return 2;
    fixture_t fixture = {.precision = precision, .logarithmic = argc == 4 && strtoul(argv[3], NULL, 10) != 0};
    const char *name = fixture.logarithmic ? "logbeta" : "beta";
    if (fixture.logarithmic && inputs[selected][0] <= 0)
        return 2;
    mpfr_inits2(precision, fixture.left, fixture.right, fixture.output, (mpfr_ptr)0);
    mpfr_set_si(fixture.left, inputs[selected][0], MPFR_RNDN);
    mpfr_div_ui(fixture.left, fixture.left, inputs[selected][1], MPFR_RNDN);
    mpfr_set_si(fixture.right, inputs[selected][2], MPFR_RNDN);
    mpfr_div_ui(fixture.right, fixture.right, inputs[selected][3], MPFR_RNDN);
    bool dense = getenv("NUMBER_BENCH_DENSE") != NULL;
    if (dense) {
        mpfr_t offset;
        mpfr_init2(offset, precision);
        mpfr_set_ui(offset, 17, MPFR_RNDN);
        mpfr_div_ui(offset, offset, 43, MPFR_RNDN);
        mpfr_add(fixture.left, fixture.left, offset, MPFR_RNDN);
        mpfr_add(fixture.right, fixture.right, offset, MPFR_RNDN);
        mpfr_clear(offset);
    }
    fixture.a = test_num_from_mpfr(fixture.left);
    fixture.b = test_num_from_mpfr(fixture.right);
    fixture.established_a = bench_number_from_mpfr(fixture.left, precision);
    fixture.established_b = bench_number_from_mpfr(fixture.right, precision);
    mpfr_t expected, confirm, left, right;
    mpfr_inits2(precision + 256, expected, confirm, left, right, (mpfr_ptr)0);
    mpfr_set(left, fixture.left, MPFR_RNDN);
    mpfr_set(right, fixture.right, MPFR_RNDN);
    reference_evaluate(expected, left, right, fixture.logarithmic);
    mpfr_prec_round(expected, precision, MPFR_RNDN);
    mpfr_set_prec(left, precision + 512);
    mpfr_set_prec(right, precision + 512);
    mpfr_set_prec(confirm, precision + 512);
    mpfr_set(left, fixture.left, MPFR_RNDN);
    mpfr_set(right, fixture.right, MPFR_RNDN);
    reference_evaluate(confirm, left, right, fixture.logarithmic);
    mpfr_prec_round(confirm, precision, MPFR_RNDN);
    number_t result = fixture.logarithmic ? num_logbeta(fixture.a, fixture.b) : num_beta(fixture.a, fixture.b);
    if (!num_is_valid(result) || !test_num_to_mpfr(result, fixture.output) ||
        !mpfr_equal_p(expected, confirm) || !mpfr_equal_p(expected, fixture.output)) {
        fprintf(stderr, "%s native/reference mismatch p=%zu input=%zu dense=%u errno=%d\n",
                name, precision, selected, dense, errno);
        abort();
    }
    num_destroy(&result);
    legacy_number_t established_result = established_evaluate(&fixture);
    bool established_available = legacy_num_is_finite(established_result);
    size_t returned = legacy_num_get_effective_prec_bits(established_result);
    legacy_num_destroy(&established_result);
    fixture.convert_reference = established_available && returned != precision;
    if (fixture.convert_reference && precision != 53)
        abort();
    bool legacy_number_matches = false;
    if (established_available) {
        established_result = established_evaluate(&fixture);
        if (!legacy_num_is_finite(established_result) || legacy_num_get_effective_prec_bits(established_result) != precision)
            abort();
        legacy_number_t diagnostic = legacy_num_clone(established_result);
        if (legacy_num_set_prec_bits(&diagnostic, precision + 64))
            abort();
        string_t *text = legacy_num_to_string(diagnostic);
        if (!text || mpfr_set_str(fixture.output, string_c_str(text), 10, MPFR_RNDN))
            abort();
        legacy_number_matches = mpfr_equal_p(expected, fixture.output);
        string_free(text);
        legacy_num_destroy(&diagnostic);
        legacy_num_destroy(&established_result);
    }
    reference_evaluate(fixture.output, fixture.left, fixture.right, fixture.logarithmic);
    bool mpfr_matches = mpfr_equal_p(expected, fixture.output);
    printf("# input,real,%s,%zu,%zu\n", name, precision, selected);
    printf("# source_kind,%s\n", dense ? "full-width" : "captured-dyadic");
    printf("# legacy_number_returned_precision,%zu\n", returned);
    printf("# legacy_number_rounding_matches_reference,%s\n", legacy_number_matches ? "yes" : "no");
    printf("# mpfr_rounding_matches_reference,%s\n", mpfr_matches ? "yes" : "no");
    if (!established_available) {
        printf("# engine_unavailable,real,%s,%zu,1\n", name, precision);
        printf("# legacy_number_failure,non-finite-result\n");
    }
    printf("# legacy_number_final_rounding,%s\n", fixture.convert_reference ? "included-binary64-conversion" : "unnecessary");
    if (getenv("NUMBER_BENCH_VALIDATE_ONLY"))
        goto finish;
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) * .001 : .01;
    bench_measurements_t observations;
    if (!bench_measure(run, &fixture, established_available ? 15 : 13, minimum, &observations))
        abort();
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
            if (observations.repetitions[engine])
                printf("sample,real,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", name, precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double cpu[BENCH_MEASURE_ENGINES];
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
        cpu[engine] = bench_measure_median(observations.cpu[engine]);
    printf("median,real,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", name, precision,
           cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
finish:
    num_destroy(&fixture.a);
    num_destroy(&fixture.b);
    legacy_num_destroy(&fixture.established_a);
    legacy_num_destroy(&fixture.established_b);
    mpfr_clears(expected, confirm, left, right, fixture.left, fixture.right, fixture.output, (mpfr_ptr)0);
    mpfr_free_cache();
    return 0;
}
