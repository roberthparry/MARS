/**
 * @file bench_polynomial.c
 * @brief Owning orthogonal, harmonic and binomial polynomial comparisons at matching finite precision.
 *
 * Both engines receive independently checked, once-rounded dense dyadic coordinates. Exact rational
 * recurrence or forward-sum references validate Number results outside timing. Number's rounded-output agreement is
 * recorded separately: its existing recurrence does not promise a correctly rounded polynomial. No direct
 * MPFR/MPC polynomial entry exists, so those timing engines are explicitly unavailable. Complete result
 * construction and release remain inside every timed public operation, with nine rotating CPU/wall samples.
 */
#include <stdio.h>
#include <gmp.h>
#include <limits.h>
#include <mpfr.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "legacy_number-t.h"
#include "string-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    const char *name;
    number_t (*current)(number_t, number_t);
    legacy_number_t (*established)(legacy_number_t, legacy_number_t);
    void (*reference)(mpq_ptr, mpq_ptr, mpq_srcptr, mpq_srcptr, unsigned, unsigned);
} operation_t;

static number_t binomial_current(number_t order, number_t value)
{
    return num_binomial(value, order);
}

static legacy_number_t binomial_established(legacy_number_t order, legacy_number_t value)
{
    return legacy_num_binomial(value, order);
}

static void binomial_reference(mpq_ptr r, mpq_ptr i, mpq_srcptr x, mpq_srcptr y, unsigned order, unsigned family)
{
    (void)family;
    test_binomial_reference(r, i, x, y, order);
}

static const operation_t operations[] = {
    {"chebyshev_Tn",  num_chebyshev_Tn,     legacy_num_chebyshev_Tn,     test_polynomial_reference},
    {"chebyshev_Un",  num_chebyshev_Un,     legacy_num_chebyshev_Un,     test_polynomial_reference},
    {"hermite_Hn",    num_hermite_Hn,       legacy_num_hermite_Hn,       test_polynomial_reference},
    {"harmonic_poly", num_harmonic_poly,    legacy_num_harmonic_poly,    test_polynomial_reference},
    {"binomial",      binomial_current,     binomial_established, binomial_reference},
};

typedef struct {
    const operation_t *operation;
    number_t degree, argument;
    legacy_number_t old_degree, old_argument;
} fixture_t;

static volatile uintptr_t sink;

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number_t result = fixture->operation->current(fixture->degree, fixture->argument);
            if (!num_is_valid(result))
                abort();
            sink ^= result.storage[0];
            num_destroy(&result);
        } else {
            legacy_number_t result = fixture->operation->established(fixture->old_degree, fixture->old_argument);
            if (!legacy_num_is_finite(result))
                abort();
            legacy_num_destroy(&result);
        }
    }
}

/* Widen only a read-only export clone, preserving the source's stored dyadic before decimal output. */
static bool established_component(mpfr_ptr output, legacy_number_t value, bool imaginary)
{
    legacy_number_t part = imaginary ? legacy_num_imag_part(value) : legacy_num_real_part(value);
    legacy_number_t copy = legacy_num_clone(part);
    bool ok = !legacy_num_set_prec_bits(&copy, mpfr_get_prec(output) + 32);
    string_t *text = ok ? legacy_num_to_string(copy) : NULL;
    ok = text && !mpfr_set_str(output, string_c_str(text), 10, MPFR_RNDN);
    string_free(text);
    legacy_num_destroy(&copy);
    legacy_num_destroy(&part);
    return ok;
}

static void measure(unsigned degree, size_t precision, bool complex)
{
    if (num_set_default_prec_bits(precision) || legacy_num_set_default_prec_bits(precision))
        abort();
    mpfr_t coordinates[2], expected, old_output;
    mpq_t exact[2], reference[2], actual, rounded;
    mpfr_inits2(precision, expected, old_output, (mpfr_ptr)0);
    for (unsigned i = 0; i < 2; ++i) {
        mpfr_init2(coordinates[i], precision);
        mpq_inits(exact[i], reference[i], (mpq_ptr)0);
    }
    mpq_inits(actual, rounded, (mpq_ptr)0);
    mpfr_set_ui(coordinates[0], 17, MPFR_RNDN);
    mpfr_div_ui(coordinates[0], coordinates[0], 43, MPFR_RNDN);
    mpfr_set_si(coordinates[1], complex ? -23 : 0, MPFR_RNDN);
    mpfr_div_ui(coordinates[1], coordinates[1], 47, MPFR_RNDN);
    number_t parts[2];
    for (unsigned i = 0; i < 2; ++i) {
        mpfr_get_q(exact[i], coordinates[i]);
        parts[i] = test_num_from_mpfr(coordinates[i]);
        if (!num_is_valid(parts[i]))
            abort();
    }
    fixture_t fixture = {.degree = num_create_from_long(degree), .old_degree = legacy_num_create_from_long(degree)};
    fixture.argument = complex ? num_create_from_parts(parts[0], parts[1]) : num_clone(parts[0]);
    char *real_text = NULL, *imaginary_text = NULL;
    int digits = (int)(precision * .3010299956639812) + 4;
    if (mpfr_asprintf(&real_text, "%.*Rg", digits, coordinates[0]) < 0 ||
        mpfr_asprintf(&imaginary_text, "%.*Rg", digits, coordinates[1]) < 0)
        abort();
    size_t capacity = strlen(real_text) + strlen(imaginary_text) + 3;
    char *literal = malloc(capacity);
    if (!literal)
        abort();
    snprintf(literal, capacity, complex ? "%s%si" : "%s", real_text, imaginary_text);
    fixture.old_argument = legacy_num_create_from_string(literal);
    if (legacy_num_set_prec_bits(&fixture.old_argument, precision))
        abort();
    if (legacy_num_is_exact(fixture.old_argument) || num_get_effective_prec_bits(fixture.argument) != precision ||
        legacy_num_get_effective_prec_bits(fixture.old_argument) != precision)
        abort();
    free(literal);
    mpfr_free_str(real_text);
    mpfr_free_str(imaginary_text);
    for (unsigned i = 0; i < 2; ++i) {
        if (!test_num_to_q(parts[i], actual) || !mpq_equal(actual, exact[i]) ||
            !established_component(old_output, fixture.old_argument, i) ||
            !mpfr_equal_p(old_output, coordinates[i]))
            abort();
        num_destroy(parts + i);
    }
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) / 1000.0 : .005;
    if (!(minimum > 0 && minimum <= 1))
        abort();
    const char *domain = complex ? "complex" : "real";
    unsigned first = 0, last = sizeof(operations) / sizeof(*operations);
    const char *selection = getenv("NUMBER_BENCH_FAMILY");
    if (selection) {
        char *end;
        unsigned long family = strtoul(selection, &end, 10);
        if (!*selection || *end || family >= last)
            abort();
        first = (unsigned)family;
        last = first + 1;
    }
    for (unsigned family = first; family < last; ++family) {
        fixture.operation = operations + family;
        fixture.operation->reference(reference[0], reference[1], exact[0], exact[1], degree, family);
        number_t result = fixture.operation->current(fixture.degree, fixture.argument);
        legacy_number_t old_result = fixture.operation->established(fixture.old_degree, fixture.old_argument);
        if (!num_is_valid(result) || !legacy_num_is_finite(old_result))
            abort();
        number_t components[] = {num_real_part(result), num_imag_part(result)};
        bool old_agrees = true;
        for (unsigned i = 0; i < 2; ++i) {
            mpfr_set_q(expected, reference[i], MPFR_RNDN);
            mpfr_get_q(rounded, expected);
            if (!test_num_to_q(components[i], actual) || !mpq_equal(actual, rounded)) {
                fprintf(stderr, "Polynomial reference mismatch: %s %s degree=%u bits=%zu component=%u\n",
                        domain, fixture.operation->name, degree, precision, i);
                abort();
            }
            if (!established_component(old_output, old_result, i))
                abort();
            old_agrees = old_agrees && mpfr_equal_p(expected, old_output);
            num_destroy(components + i);
        }
        num_destroy(&result);
        legacy_num_destroy(&old_result);
        printf("# input_precision,%s,%s,%zu,number=%zu,number=%zu\n", domain, fixture.operation->name,
               precision, num_get_effective_prec_bits(fixture.argument), legacy_num_get_effective_prec_bits(fixture.old_argument));
        printf("# polynomial_degree,%s,%s,%zu,%u\n", domain, fixture.operation->name, precision, degree);
        printf("# established_correct_rounding,%s,%s,%zu,%u\n", domain, fixture.operation->name, precision, old_agrees);
        printf("# engine_unavailable,%s,%s,%zu,2\n", domain, fixture.operation->name, precision);
        printf("# engine_unavailable,%s,%s,%zu,3\n", domain, fixture.operation->name, precision);
        bench_measurements_t observations;
        if (!bench_measure(run, &fixture, 3, minimum, &observations))
            abort();
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample) {
            for (unsigned index = 0; index < 2; ++index) {
                unsigned engine = (sample + index) % 2;
                printf("sample,%s,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", domain, fixture.operation->name,
                       precision, engine, sample, observations.repetitions[engine],
                       observations.cpu[engine][sample], observations.wall[engine][sample]);
            }
        }
        double current = bench_measure_median(observations.cpu[0]);
        double established = bench_measure_median(observations.cpu[1]);
        printf("median,%s,%s,%zu,%.12g,%.12g,nan,nan,%.6f,nan,nan\n", domain, fixture.operation->name,
               precision, current, established, current / established);
        fflush(stdout);
    }
    num_destroy(&fixture.degree);
    num_destroy(&fixture.argument);
    legacy_num_destroy(&fixture.old_degree);
    legacy_num_destroy(&fixture.old_argument);
    mpq_clears(actual, rounded, (mpq_ptr)0);
    mpfr_clears(expected, old_output, (mpfr_ptr)0);
    for (unsigned i = 0; i < 2; ++i) {
        mpfr_clear(coordinates[i]);
        mpq_clears(exact[i], reference[i], (mpq_ptr)0);
    }
}

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    char *end;
    unsigned long degree = strtoul(argv[1], &end, 10);
    if (!*argv[1] || *end || degree > 512)
        return 2;
    unsigned long precision = strtoul(argv[2], &end, 10);
    if (!*argv[2] || *end || precision < 53 || precision > 16384)
        return 2;
    unsigned long complex = strtoul(argv[3], &end, 10);
    if (!*argv[3] || *end || complex > 1)
        return 2;
    puts("# engines: 0 Number owning, 1 Number owning, 2/3 unavailable (no direct polynomial API)");
    puts("# median: domain,function,bits,number_cpu,legacy_number_cpu,direct_owned_cpu,direct_reused_cpu,"
         "vs_number,vs_owned_reference,vs_reused_reference; acceptance <=1.01");
    measure((unsigned)degree, precision, complex);
    return 0;
}
