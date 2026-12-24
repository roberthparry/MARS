/**
 * @file bench_gamma_derivatives.c
 * @brief Owning real polygamma timings against same-precision Number and available MPFR.
 *
 * Captured dyadic inputs and final precision agree. Number2 and reference measurements include
 * owning construction, evaluation, publication and destruction. Reused MPFR results are reported
 * separately and do not replace owning-operation comparisons.
 */
#include <errno.h>
#include <stdio.h>
#include <gmp.h>
#include <mpfr.h>
#include <stdint.h>
#include <stdlib.h>

#include "number-t.h"
#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#include "test_numeric_reference.h"

typedef struct {
    number2_t source;
    size_t precision;
    unsigned order;
    bool round_reference_result;
    numf_t *input;
    number_t established;
    mpfr_t reference_input, output;
} fixture_t;

static volatile uintptr_t sink;

static number2_t (*const native_functions[])(number2_t) = {
    num2_digamma, num2_trigamma, num2_tetragamma
};

/* Decimal import is outside timing; force a variable-precision owner before the final input rounding. */
static number_t forced_source(mpfr_srcptr input, size_t precision)
{
    char *text = NULL;
    int digits = (int)(precision * .3010299956639812) + 16;
    if (mpfr_asprintf(&text, "%.*Rg", digits, input) < 0)
        abort();
    if (num_set_default_prec_bits(precision < 256 ? 256 : precision))
        abort();
    number_t value = num_create_from_string(text);
    mpfr_free_str(text);
    if (num_set_prec_bits(&value, precision) || num_set_default_prec_bits(precision) ||
        num_get_effective_prec_bits(value) != precision)
        abort();
    number_t copy = num_clone(value);
    if (num_set_prec_bits(&copy, precision + 32))
        abort();
    string_t *decimal = num_to_string(copy);
    mpfr_t verify;
    mpfr_init2(verify, precision);
    if (!decimal || mpfr_set_str(verify, string_c_str(decimal), 10, MPFR_RNDN) || !mpfr_equal_p(verify, input))
        abort();
    mpfr_clear(verify);
    string_free(decimal);
    num_destroy(&copy);
    return value;
}

static number_t (*const established_functions[])(number_t) = {
    num_digamma, num_trigamma, num_tetragamma
};

static number2_t native_evaluate(unsigned order, number2_t source)
{
    return order < 3 ? native_functions[order](source) : num2_polygamma(order, source);
}

static number_t established_evaluate(unsigned order, number_t source)
{
    return order < 3 ? established_functions[order](source) : num_polygamma(order, source);
}

/* Native typed constructors preserve the full captured binary64 or double-double input. */
static number_t established_source(mpfr_srcptr input, size_t precision)
{
    if (precision == 53)
        return num_create_from_double(mpfr_get_d(input, MPFR_RNDN));
    if (precision == 106) {
        double high = mpfr_get_d(input, MPFR_RNDN);
        mpfr_t residual;
        mpfr_init2(residual, precision);
        mpfr_sub_d(residual, input, high, MPFR_RNDN);
        double low = mpfr_get_d(residual, MPFR_RNDN);
        mpfr_clear(residual);
        return num_create_from_qfloat((qfloat_t){high, low});
    }
    return forced_source(input, precision);
}

/* No direct MPFR polygamma entry exists beyond digamma. Two wider Number evaluations
 * establish this diagnostic's rounding reference independently of the native candidate. */
static void wider_reference(mpfr_ptr output, mpfr_srcptr input, unsigned order, size_t precision)
{
    number_t source = forced_source(input, precision);
    number_t value = established_evaluate(order, source);
    string_t *text = num_is_finite(value) ? num_to_string(value) : NULL;
    if (!text || mpfr_set_str(output, string_c_str(text), 10, MPFR_RNDN))
        abort();
    string_free(text);
    num_destroy(&value);
    num_destroy(&source);
}

/* Fixed double-double precision setters deliberately do nothing. Convert the requested 53-bit
 * final result through the public binary64 API instead; include that operation and release in timing. */
static number_t reference_round(const fixture_t *fixture, number_t value)
{
    if (!fixture->round_reference_result)
        return value;
    double rounded = num_to_double(value);
    num_destroy(&value);
    return num_create_from_double(rounded);
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine == 0) {
            number2_t result = native_evaluate(fixture->order, fixture->source);
            if (!num2_is_valid(result))
                abort();
            sink ^= result.storage[0];
            num2_destroy(&result);
        } else if (engine == 1) {
            number_t result = reference_round(fixture,
                established_evaluate(fixture->order, fixture->established));
            if (!num_is_finite(result))
                abort();
            num_destroy(&result);
        } else if (engine == 2) {
            mpfr_t result;
            mpfr_init2(result, fixture->precision);
            mpfr_digamma(result, fixture->reference_input, MPFR_RNDN);
            mpfr_clear(result);
        } else
            mpfr_digamma(fixture->output, fixture->reference_input, MPFR_RNDN);
    }
}

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 4)
        return 2;
    size_t precision = strtoul(argv[1], NULL, 10), selected = argc >= 3 ? strtoul(argv[2], NULL, 10) : 0;
    const double inputs[] = {.125, .5, .75, 1.25, 2.25, 5.125, 16.25, 128.25,
                             -.125, -.5, -.75, -1.25, -1.75, -5.125, -16.25, -128.25};
    unsigned order = argc == 4 ? strtoul(argv[3], NULL, 10) : 0;
    static const char *const names[] = {"digamma", "trigamma", "tetragamma"};
    char general_name[32];
    snprintf(general_name, sizeof(general_name), "polygamma%u", order);
    const char *name = order < 3 ? names[order] : general_name;
    if (selected >= sizeof(inputs) / sizeof(*inputs) || num2_set_default_prec_bits(precision) ||
        num_set_default_prec_bits(precision))
        return 2;
    fixture_t fixture = {.precision = precision, .order = order};
    mpfr_inits2(precision, fixture.reference_input, fixture.output, (mpfr_ptr)0);
    mpfr_set_d(fixture.reference_input, inputs[selected], MPFR_RNDN);
    bool dense = getenv("NUMBER2_BENCH_DENSE") != NULL;
    if (dense) {
        mpfr_t offset;
        mpfr_init2(offset, precision);
        mpfr_set_ui(offset, 17, MPFR_RNDN);
        mpfr_div_ui(offset, offset, 43, MPFR_RNDN);
        mpfr_add(fixture.reference_input, fixture.reference_input, offset, MPFR_RNDN);
        mpfr_clear(offset);
    }
    fixture.source = test_num2_from_mpfr(fixture.reference_input);
    fixture.established = established_source(fixture.reference_input, precision);
    if (num_get_effective_prec_bits(fixture.established) != precision)
        abort();
    number_t verify_owner = num_clone(fixture.established);
    if (num_set_prec_bits(&verify_owner, precision + 128))
        abort();
    string_t *verify_text = num_to_string(verify_owner);
    mpfr_t verified;
    mpfr_init2(verified, precision);
    if (!verify_text || mpfr_set_str(verified, string_c_str(verify_text), 10, MPFR_RNDN) ||
        !mpfr_equal_p(verified, fixture.reference_input))
        abort();
    mpfr_clear(verified);
    string_free(verify_text);
    num_destroy(&verify_owner);
    if (!num2_is_valid(fixture.source) || num2_get_prec_bits(fixture.source) != precision)
        abort();
    numr_t real = num2_real_borrow(fixture.source);
    fixture.input = numr_float_copy(&real, precision);
    number2_t answer = native_evaluate(order, fixture.source);
    mpq_t exact;
    mpq_init(exact);
    mpfr_t actual;
    mpfr_init2(actual, precision);
    if (!num2_is_valid(answer) || !test_num2_to_q(answer, exact))
        abort();
    mpfr_set_q(actual, exact, MPFR_RNDN);
    if (!order) {
        mpfr_digamma(fixture.output, fixture.reference_input, MPFR_RNDN);
    } else {
        mpfr_t first, second;
        mpfr_init2(first, precision + 256);
        mpfr_init2(second, precision + 512);
        wider_reference(first, fixture.reference_input, order, precision + 256);
        wider_reference(second, fixture.reference_input, order, precision + 512);
        mpfr_prec_round(first, precision, MPFR_RNDN);
        mpfr_prec_round(second, precision, MPFR_RNDN);
        if (!mpfr_equal_p(first, second) || num_set_default_prec_bits(precision))
            abort();
        mpfr_set(fixture.output, first, MPFR_RNDN);
        mpfr_clears(first, second, (mpfr_ptr)0);
    }
    if (!mpfr_equal_p(actual, fixture.output))
        abort();
    number_t reference_result = established_evaluate(order, fixture.established);
    size_t returned_precision = num_get_effective_prec_bits(reference_result);
    fixture.round_reference_result = returned_precision != precision;
    if (fixture.round_reference_result && precision != 53)
        abort();
    reference_result = reference_round(&fixture, reference_result);
    if (!num_is_finite(reference_result) ||
        num_get_effective_prec_bits(reference_result) != precision ||
        num_set_prec_bits(&reference_result, precision + 128))
        abort();
    string_t *reference_text = num_to_string(reference_result);
    if (!reference_text || mpfr_set_str(actual, string_c_str(reference_text), 10, MPFR_RNDN))
        abort();
    bool reference_matches = mpfr_equal_p(actual, fixture.output);
    string_free(reference_text);
    num_destroy(&reference_result);
    num2_destroy(&answer);
    mpq_clear(exact);
    mpfr_clear(actual);
    printf("# input,real,%s,%zu,%zu,%a\n", name, precision, selected, inputs[selected]);
    printf("# reference_kind,real,%s,%zu,%s\n", name, precision,
           order ? "Number-two-wider-reference" : "MPFR-native");
    printf("# number_backend,%s\n", precision == 53 ? "Double" : precision == 106 ? "Qfloat" : "MPFR");
    printf("# number_returned_precision,%zu\n", returned_precision);
    printf("# number_final_rounding,%s\n", fixture.round_reference_result ? "included-binary64-conversion" : "unnecessary");
    printf("# number_rounding_matches_reference,%s\n", reference_matches ? "yes" : "no");
    if (order) {
        printf("# engine_unavailable,real,%s,%zu,2\n", name, precision);
        printf("# engine_unavailable,real,%s,%zu,3\n", name, precision);
    }
    printf("# source_kind,%s\n", dense ? "full-width" : "short-dyadic");
    const char *duration = getenv("NUMBER2_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) * .001 : .01;
    bench_measurements_t observations;
    if (!bench_measure(run, &fixture, order ? 3 : 15, minimum, &observations))
        abort();
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
            if (observations.repetitions[engine])
                printf("sample,real,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", name, precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample],
                   observations.wall[engine][sample]);
    double cpu[BENCH_MEASURE_ENGINES];
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
        cpu[engine] = bench_measure_median(observations.cpu[engine]);
    printf("median,real,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", name, precision,
           cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
    numf_free(fixture.input);
    num2_destroy(&fixture.source);
    num_destroy(&fixture.established);
    mpfr_clears(fixture.reference_input, fixture.output, (mpfr_ptr)0);
    mpfr_free_cache();
    return 0;
}
