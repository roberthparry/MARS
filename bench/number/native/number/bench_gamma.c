/**
 * @file bench_gamma.c
 * @brief Owning public gamma-family timings against identical-precision Number and real reference calls.
 *
 * Captured dyadic inputs and final result precision match across the native candidate, Number and MPFR.
 * Native work uses propagated rounding enclosures. Coefficient generations are warmed before timing, so
 * these observations do not establish cold-call parity or completion of every gamma-family branch.
 */
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <gmp.h>
#include <mpfr.h>
#include <stdint.h>
#include <stdlib.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#include "test_numeric_reference.h"

typedef struct {
    number_t source;
    size_t precision;
    unsigned operation;
    bool convert_reference;
    legacy_number_t established;
    mpfr_t reference_input, output;
} fixture_t;

static volatile uintptr_t sink;

static number_t (*const native_functions[10])(number_t) = {
    num_gamma, num_lgamma, num_digammainv, num_trigammainv,
    num_gammainv, num_gammainv_m1, num_lgammainv, num_lgammainv_m1, num_tetragammainv, num_factorialinv
};

static legacy_number_t (*const established_functions[10])(legacy_number_t) = {
    legacy_num_gamma, legacy_num_lgamma, legacy_num_digammainv, legacy_num_trigammainv,
    legacy_num_gammainv, legacy_num_gammainv_m1, legacy_num_lgammainv, legacy_num_lgammainv_m1, legacy_num_tetragammainv, legacy_num_factorialinv
};

static bool inverse_reference(mpfr_ptr output, mpfr_srcptr target, unsigned operation, size_t extra)
{
    if (operation == 9)
        return test_factorial_inverse_reference(output, target, extra);
    if (operation < 4 || operation == 8)
        return test_gamma_inverse_reference(output, target, operation == 8 ? 2 : operation - 2, extra);
    return test_gamma_branch_reference(output, target, (operation & 1) != 0, operation >= 6, extra);
}

static legacy_number_t established_evaluate(fixture_t *fixture)
{
    legacy_number_t result = established_functions[fixture->operation](fixture->established);
    if (fixture->convert_reference) {
        double rounded = legacy_num_to_double(result);
        legacy_num_destroy(&result);
        result = legacy_num_create_from_double(rounded);
    }
    return result;
}

/* Decimal import is outside timing; force a variable-precision owner before the final input rounding. */
static legacy_number_t established_source(mpfr_srcptr input, size_t precision)
{
    char *text = NULL;
    int digits = (int)(precision * .3010299956639812) + 16;
    if (mpfr_asprintf(&text, "%.*Rg", digits, input) < 0)
        abort();
    if (legacy_num_set_default_prec_bits(precision < 256 ? 256 : precision))
        abort();
    legacy_number_t value = legacy_num_create_from_string(text);
    mpfr_free_str(text);
    if (legacy_num_set_prec_bits(&value, precision) || legacy_num_set_default_prec_bits(precision) ||
        legacy_num_get_effective_prec_bits(value) != precision || legacy_num_get_prec_bits(value) != precision)
        abort();
    legacy_number_t copy = legacy_num_clone(value);
    if (legacy_num_set_prec_bits(&copy, precision + 32))
        abort();
    string_t *decimal = legacy_num_to_string(copy);
    mpfr_t verify;
    mpfr_init2(verify, precision);
    if (!decimal || mpfr_set_str(verify, string_c_str(decimal), 10, MPFR_RNDN) || !mpfr_equal_p(verify, input))
        abort();
    mpfr_clear(verify);
    string_free(decimal);
    legacy_num_destroy(&copy);
    return value;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine == 0) {
            number_t result = native_functions[fixture->operation](fixture->source);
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
            if (fixture->operation == 1)
                mpfr_lngamma(result, fixture->reference_input, MPFR_RNDN);
            else
                mpfr_gamma(result, fixture->reference_input, MPFR_RNDN);
            mpfr_clear(result);
        } else if (fixture->operation == 1)
            mpfr_lngamma(fixture->output, fixture->reference_input, MPFR_RNDN);
        else
            mpfr_gamma(fixture->output, fixture->reference_input, MPFR_RNDN);
    }
}

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 4)
        return 2;
    size_t precision = strtoul(argv[1], NULL, 10), selected = argc >= 3 ? strtoul(argv[2], NULL, 10) : 0;
    const double inputs[] = {.125, .5, .75, 1.25, 2.25, 5.125, 16.25, 128.25,
                             -.125, -.5, -.75, -1.25, -1.75, -5.125, -16.25, -128.25};
    unsigned operation = argc == 4 ? strtoul(argv[3], NULL, 10) : 1;
    static const char *const names[10] = {
        "gamma", "lgamma", "digammainv", "trigammainv",
        "gammainv", "gammainv_m1", "lgammainv", "lgammainv_m1", "tetragammainv", "factorialinv"
    };
    if (operation >= 10 || selected >= sizeof(inputs) / sizeof(*inputs) ||
        (operation == 3 && inputs[selected] <= 0) || (operation == 8 && inputs[selected] >= 0) || num_set_default_prec_bits(precision) ||
        legacy_num_set_default_prec_bits(precision))
        return 2;
    const char *name = names[operation];
    fixture_t fixture = {.precision = precision, .operation = operation};
    mpfr_inits2(precision, fixture.reference_input, fixture.output, (mpfr_ptr)0);
    mpfr_set_d(fixture.reference_input, inputs[selected], MPFR_RNDN);
    bool dense = getenv("NUMBER_BENCH_DENSE") != NULL;
    if (dense) {
        mpfr_t offset;
        mpfr_init2(offset, precision);
        mpfr_set_ui(offset, 17, MPFR_RNDN);
        mpfr_div_ui(offset, offset, 43, MPFR_RNDN);
        mpfr_add(fixture.reference_input, fixture.reference_input, offset, MPFR_RNDN);
        mpfr_clear(offset);
    }
    fixture.source = test_num_from_mpfr(fixture.reference_input);
    fixture.established = operation < 2 ? established_source(fixture.reference_input, precision) :
                                         bench_number_from_mpfr(fixture.reference_input, precision);
    if (!num_is_valid(fixture.source) || num_get_prec_bits(fixture.source) != precision)
        abort();
    number_t answer = native_functions[operation](fixture.source);
    mpq_t exact;
    mpq_init(exact);
    mpfr_t actual;
    mpfr_init2(actual, precision);
    if (!num_is_valid(answer) || num_get_prec_bits(answer) != precision || !test_num_to_q(answer, exact))
        abort();
    mpfr_set_q(actual, exact, MPFR_RNDN);
    if (operation >= 2) {
        mpfr_t confirm;
        mpfr_init2(confirm, precision);
        bool expected = inverse_reference(fixture.output, fixture.reference_input, operation, 512);
        bool confirmed = inverse_reference(confirm, fixture.reference_input, operation, 768);
        if (!expected || !confirmed ||
            !mpfr_equal_p(confirm, fixture.output))
            abort();
        mpfr_clear(confirm);
    } else if (operation == 1)
        mpfr_lngamma(fixture.output, fixture.reference_input, MPFR_RNDN);
    else
        mpfr_gamma(fixture.output, fixture.reference_input, MPFR_RNDN);
    if (!mpfr_equal_p(actual, fixture.output))
        abort();
    num_destroy(&answer);
    mpq_clear(exact);
    mpfr_clear(actual);
    legacy_number_t established_result = established_evaluate(&fixture);
    size_t returned = legacy_num_get_effective_prec_bits(established_result);
    if (!legacy_num_is_finite(established_result) || (returned != precision && precision != 53))
        abort();
    fixture.convert_reference = returned != precision;
    legacy_num_destroy(&established_result);
    established_result = established_evaluate(&fixture);
    size_t physical = legacy_num_get_prec_bits(established_result);
    legacy_number_t diagnostic = legacy_num_clone(established_result);
    if (!legacy_num_is_finite(established_result) || physical != precision ||
        legacy_num_get_effective_prec_bits(established_result) != precision ||
        legacy_num_set_prec_bits(&diagnostic, precision + 64))
        abort();
    string_t *diagnostic_text = legacy_num_to_string(diagnostic);
    mpfr_t diagnostic_value;
    mpfr_init2(diagnostic_value, precision);
    if (!diagnostic_text || mpfr_set_str(diagnostic_value, string_c_str(diagnostic_text), 10, MPFR_RNDN))
        abort();
    bool legacy_number_matches = mpfr_equal_p(diagnostic_value, fixture.output);
    mpfr_clear(diagnostic_value);
    string_free(diagnostic_text);
    legacy_num_destroy(&diagnostic);
    legacy_num_destroy(&established_result);
    printf("# input,real,%s,%zu,%zu,%a\n", name, precision, selected, inputs[selected]);
    printf("# reference_kind,real,%s,%zu,%s\n", name, precision,
           operation < 2 ? "MPFR-native" : "Number-owning-no-direct-MPFR-entry");
    printf("# legacy_number_backend,%s\n", operation < 2 ? "MPFR-at-requested-precision" : "matched-source-precision");
    printf("# legacy_number_returned_precision,%zu\n", returned);
    printf("# legacy_number_physical_result_precision,%zu\n", physical);
    printf("# legacy_number_physical_source_precision,%zu\n", legacy_num_get_prec_bits(fixture.established));
    printf("# native_physical_source_precision,%zu\n", num_get_prec_bits(fixture.source));
    printf("# legacy_number_rounding_matches_reference,%s\n", legacy_number_matches ? "yes" : "no");
    printf("# legacy_number_final_rounding,%s\n", fixture.convert_reference ? "included-binary64-conversion" : "unnecessary");
    if (operation >= 2) {
        printf("# engine_unavailable,real,%s,%zu,2\n", name, precision);
        printf("# engine_unavailable,real,%s,%zu,3\n", name, precision);
    }
    printf("# source_kind,%s\n", dense ? "full-width" : "short-dyadic");
    if (getenv("NUMBER_BENCH_VALIDATE_ONLY")) {
        num_destroy(&fixture.source);
        legacy_num_destroy(&fixture.established);
        mpfr_clears(fixture.reference_input, fixture.output, (mpfr_ptr)0);
        mpfr_free_cache();
        return 0;
    }
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) * .001 : .01;
    bench_measurements_t observations;
    unsigned engines = operation < 2 ? 15 : 3;
    if (!bench_measure(run, &fixture, engines, minimum, &observations))
        abort();
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
            if (engines & (1u << engine))
                printf("sample,real,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", name, precision, engine, sample,
                       observations.repetitions[engine], observations.cpu[engine][sample],
                       observations.wall[engine][sample]);
    double cpu[BENCH_MEASURE_ENGINES];
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
        cpu[engine] = engines & (1u << engine) ? bench_measure_median(observations.cpu[engine]) : NAN;
    printf("median,real,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", name, precision,
           cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
    num_destroy(&fixture.source);
    legacy_num_destroy(&fixture.established);
    mpfr_clears(fixture.reference_input, fixture.output, (mpfr_ptr)0);
    mpfr_free_cache();
    return 0;
}
