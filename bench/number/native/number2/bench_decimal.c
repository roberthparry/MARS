/**
 * @file bench_decimal.c
 * @brief Complete owning decimal-scaling timings against accuracy- and policy-matched Number calls.
 *
 * Independent widened references qualify final coordinates before measurement. Every returned owner
 * is destroyed inside its timed batch. Exact-result or growing-source policy mismatches remain visible
 * diagnostics rather than speed claims. There is no direct decimal-scaling MPFR/MPC API comparator.
 */
#include <complex.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#include "number2-t.h"
#include "decimal_reference.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER2_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    test_decimal_fixture_t input;
    number_t reference;
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL decimal benchmark: %s\n", message); abort(); }
}

/* Special coordinates are imported independently; complex arithmetic could contaminate the other part. */
static bool previous_capture(number_t source, mpc_ptr output)
{
    for (unsigned part = 0; part < 2; ++part) {
        number_t coordinate = part ? num_imag_part(source) : num_real_part(source);
        mpfr_ptr target = part ? mpc_imagref(output) : mpc_realref(output);
        bool ok = true;
        if (num_is_nan(coordinate)) mpfr_set_nan(target);
        else if (num_is_inf(coordinate)) mpfr_set_inf(target, signbit(num_to_double(coordinate)) ? -1 : 1);
        else ok = bench_number_to_mpfr(coordinate, target);
        num_destroy(&coordinate);
        if (!ok) return false;
    }
    return true;
}

/* Legacy short constructors can retain a classified pair with lossless binary64 finite coordinates.
 * Exact non-dyadic partners stay accuracy-only because that transport cannot preserve their source. */
static bool classified_original(const test_decimal_fixture_t *input, number_t *reference)
{
    number2_t parts[] = {num2_real_part(input->source), num2_imag_part(input->source)};
    double words[2];
    bool ok = true;
    for (unsigned part = 0; part < 2; ++part) {
        words[part] = num2_to_double(parts[part]);
        if (num2_is_finite(parts[part])) {
            number2_t exact = num2_create_from_double(words[part]);
            ok = ok && isfinite(words[part]) && num2_eq(parts[part], exact);
            num2_destroy(&exact);
        }
    }
    num2_destroy(parts); num2_destroy(parts + 1);
    if (ok) {
        number_t source;
        if (input->cartesian)
            source = input->precision == 53 ? num_create_from_cdouble(CMPLX(words[0], words[1])) :
                num_create_from_qcomplex((qcomplex_t){{words[0], 0}, {words[1], 0}});
        else source = input->precision == 106 ? num_create_from_qfloat((qfloat_t){words[0], 0}) :
                                               num_create_from_double(words[0]);
        if (input->precision == 53 || input->precision == 106) *reference = source;
        else {
            *reference = num_const_prec(source, input->precision);
            num_destroy(&source);
        }
        mpc_t expected, actual;
        mpc_init2(expected, input->precision); mpc_init2(actual, input->precision);
        ok = test_decimal_capture(input->source, expected) && previous_capture(*reference, actual) &&
             test_decimal_match(actual, expected) && num_get_prec_bits(*reference) == input->precision;
        mpc_clear(expected); mpc_clear(actual);
        if (!ok) num_destroy(reference);
    }
    return ok;
}

static bool original_reference(const test_decimal_fixture_t *input, number_t *reference)
{
    const char *name = num2_constant_name(input->source);
    require(!num_set_default_prec_bits(input->precision), "reference default precision");
    if (input->exponent == INT_MIN) {
        puts("# reference_disabled,legacy-MPFR-decimal-scaling-negates-INT_MIN-in-signed-int");
        return false;
    }
    if (!num2_is_finite(input->source)) return classified_original(input, reference);
    if (!input->cartesian && name && (!strcmp(name, "π") || !strcmp(name, "e")))
        return num_constant_value(name, reference);
    return bench_number_try_from_num2(input->source, input->precision, input->cartesian, reference);
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number2_t answer = num2_mul_pow10(fixture->input.source, fixture->input.exponent);
            num2_destroy(&answer);
        } else {
            number_t answer = num_mul_pow10(fixture->reference, fixture->input.exponent);
            num_destroy(&answer);
        }
    }
}

/* Compare immutable original-input calls, including each complete result lifetime. */
int main(int argc, char **argv)
{
    require(argc == 2, "usage: bench_decimal CASE_ID");
    fixture_t fixture = {0};
    unsigned id = (unsigned)strtoul(argv[1], NULL, 10);
    require(test_decimal_fixture_load(id, &fixture.input), "persistent original decimal source");
    size_t precision = fixture.input.precision;
    mpc_t expected, wider, actual;
    mpc_init2(expected, precision); mpc_init2(wider, precision); mpc_init2(actual, precision);
    require(test_decimal_reference(fixture.input.source, fixture.input.exponent, 384, expected) &&
            test_decimal_reference(fixture.input.source, fixture.input.exponent, 768, wider) &&
            test_decimal_match(expected, wider),
            "independent reference rounding before candidate timing");
    number2_t candidate = num2_mul_pow10(fixture.input.source, fixture.input.exponent);
    require(num2_is_valid(candidate) && test_decimal_capture(candidate, actual) && test_decimal_match(actual, expected),
            "native rounding matches before timing");
    bool exact = num2_is_exact(candidate);
    size_t native_precision = num2_get_prec_bits(candidate);
    bool equivalent = original_reference(&fixture.input, &fixture.reference);
    number_t reference = equivalent ? num_mul_pow10(fixture.reference, fixture.input.exponent) : (number_t){0};
    bool reference_valid = num_is_finite(reference) || num_is_nan(reference) || num_is_inf(reference);
    bool exact_policy = equivalent && reference_valid && num_is_exact(reference) == exact;
    size_t reference_precision = num_get_prec_bits(reference);
    bool precision_equal = num2_is_finite(candidate) ? bench_result_precision_equal(candidate, reference, precision) :
        native_precision == precision && reference_precision == precision;
    bool compatible = equivalent && exact_policy && reference_valid && previous_capture(reference, actual) &&
                      test_decimal_match(actual, expected);
    num2_destroy(&candidate); num_destroy(&reference);
    printf("# input,mul_pow10,%zu,%u\n# reference_source_equivalent,%u\n# reference_exact_policy_equivalent,%u\n"
           "# reference_equivalent,%u\n# native_result_precision,%zu\n# reference_result_precision,%zu\n"
           "# result_precision_equivalent,%u\n", precision, id, equivalent, exact_policy, compatible,
           native_precision, reference_precision, precision_equal);
    bool failed = false;
    if (getenv("NUMBER2_BENCH_VALIDATE_ONLY")) {
        puts("# validate_only,1");
        goto finish;
    }
    const char *duration = getenv("NUMBER2_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) / 1000 : .05;
    require(isfinite(minimum) && minimum > 0 && minimum <= 1, "valid observation duration");
    bench_measurements_t observations;
    require(bench_measure(run, &fixture, 1u | (compatible ? 2u : 0u), minimum, &observations),
            "sequential complete-result lifetimes");
    double cpu[2], wall[2];
    for (unsigned engine = 0; engine < (compatible ? 2u : 1u); ++engine) {
        unsigned cf, wf;
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cf) &&
                bench_measure_audit(observations.wall[engine], wall + engine, &wf), "immutable clock flags");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,mul_pow10,%zu,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", precision, id, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                   (cf >> sample) & 1u, (wf >> sample) & 1u);
    }
    failed = compatible && cpu[0] > 1.01 * cpu[1];
    if (compatible) {
        printf("comparison_api,mul_pow10,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, cpu[0], cpu[1], cpu[0] / cpu[1]);
        printf("comparison_api_wall,mul_pow10,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, wall[0], wall[1], wall[0] / wall[1]);
        if (precision_equal) {
            printf("comparison,mul_pow10,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, cpu[0], cpu[1], cpu[0] / cpu[1]);
            printf("comparison_wall,mul_pow10,%zu,%u,%.12g,%.12g,%.6f\n", precision, id, wall[0], wall[1], wall[0] / wall[1]);
        }
    }
finish:
    num_destroy(&fixture.reference); num2_destroy(&fixture.input.source);
    mpc_clear(expected); mpc_clear(wider); mpc_clear(actual); mpfr_free_cache();
    return failed;
}
