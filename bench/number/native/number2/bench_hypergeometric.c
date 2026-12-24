/**
 * @file bench_hypergeometric.c
 * @brief Accuracy-matched owning hypergeometric comparisons against the established Number API.
 *
 * Persistent fixtures become identical stored source coordinates in both engines. Two independently
 * widened references precede timing. Every sample includes result creation, selected-precision
 * rounding and destruction; raw CPU/wall samples and outlier flags remain available. An inaccurate
 * established answer remains a diagnostic and is never treated as a successful speed comparison.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpc.h>

#include "number-t.h"
#include "number2-t.h"
#include "hypergeometric_reference.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    test_pfq_fixture_t source;
    number_t upper[8], lower[8], argument;
    size_t bits;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL pFq benchmark: %s errno=%d\n", message, errno); abort(); }
}

static bool matching_fraction(number_t established, number2_t source)
{
    number2_t n = {0}, d = {0};
    number_t a = {0}, b = {0};
    long numerator, denominator;
    bool ok = num2_get_fraction_parts(source, &n, &d) && num2_to_long(n, &numerator) &&
              num2_to_long(d, &denominator) && num_is_exact(established) &&
              num_get_fraction_parts(established, &a, &b);
    if (ok) {
        number_t expected_n = num_create_from_long(numerator), expected_d = num_create_from_long(denominator);
        ok = num_eq(a, expected_n) && num_eq(b, expected_d);
        num_destroy(&expected_n); num_destroy(&expected_d);
    }
    num2_destroy(&n); num2_destroy(&d); num_destroy(&a); num_destroy(&b);
    return ok;
}

static number_t exact_fraction(number2_t source)
{
    number2_t n = {0}, d = {0};
    long numerator, denominator;
    require(num2_get_fraction_parts(source, &n, &d) && num2_to_long(n, &numerator) &&
            num2_to_long(d, &denominator), "bounded exact fixture fraction");
    size_t requested = num_get_default_prec_bits();
    require(!num_set_default_prec_bits(requested < 256 ? 256 : requested), "exact constructor budget");
    number_t result = denominator == 1 ? num_create_from_long(numerator) :
                                        num_create_from_frac(numerator, denominator);
    require(!num_set_default_prec_bits(requested), "restore requested exact-operation budget");
    num2_destroy(&n); num2_destroy(&d);
    if (!matching_fraction(result, source))
        fprintf(stderr, "exact fraction import n=%ld d=%ld finite=%u exact=%u default=%zu\n",
                numerator, denominator, num_is_finite(result), num_is_exact(result), num_get_default_prec_bits());
    require(matching_fraction(result, source), "identical exact rational source");
    return result;
}

static number_t reference_operand(number2_t source, size_t bits, bool stored)
{
    if (!stored) {
        number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
        number_t re = exact_fraction(real), im = exact_fraction(imaginary), result = {0};
        if (num2_is_zero(imaginary)) { result = re; re = (number_t){0}; }
        else {
            number_t product = num_mul(NUM_I, im);
            result = num_add(re, product);
            num_destroy(&product);
        }
        /* Exact representations can report a backend precision unrelated to the requested default.
         * Match their complete fractions and the requested budget; final output accuracy gates timing. */
        bool matches = false;
        if (num2_is_zero(imaginary)) matches = matching_fraction(result, real);
        else {
            number_t a = num_real_part(result), b = num_imag_part(result);
            matches = matching_fraction(a, real) && matching_fraction(b, imaginary);
            num_destroy(&a); num_destroy(&b);
        }
        require(num_is_exact(result) && num_get_default_prec_bits() == bits && matches,
                "reference retains original exact components and requested default precision");
        num_destroy(&re); num_destroy(&im);
        num2_destroy(&real); num2_destroy(&imaginary);
        return result;
    }
    mpc_t value, confirmed;
    mpc_init2(value, bits); mpc_init2(confirmed, bits);
    require(test_pfq_export(source, value), "export complete stored source");
    number_t result = mpfr_zero_p(mpc_imagref(value)) ? bench_number_from_mpfr(mpc_realref(value), bits) :
                                                    bench_number_from_mpc(value, bits);
    require(num_is_finite(result) && num_get_effective_prec_bits(result) == bits &&
            bench_number_to_mpc(result, confirmed) && !mpc_cmp(value, confirmed),
            "reference receives identical stored coordinates and precision");
    mpc_clear(value); mpc_clear(confirmed);
    return result;
}

static number_t established(const fixture_t *fixture)
{
    number_t result = num_hypergeometric_pFq(fixture->upper, fixture->source.upper_count,
                                            fixture->lower, fixture->source.lower_count, fixture->argument);
    if (num_is_finite(result) && num_get_effective_prec_bits(result) != fixture->bits) {
        number_t rounded = num_const_prec(result, fixture->bits);
        num_destroy(&result);
        result = rounded;
    }
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number2_t result = num2_hypergeometric_pFq(fixture->source.upper, fixture->source.upper_count,
                                                     fixture->source.lower, fixture->source.lower_count,
                                                     fixture->source.argument);
            require(num2_is_valid(result), "candidate timed result");
            sink ^= result.storage[0];
            num2_destroy(&result);
        } else {
            number_t result = established(fixture);
            require(num_is_finite(result), "established timed result");
            num_destroy(&result);
        }
    }
}

/* Validate matching sources and independently rounded answers before retaining every raw timing. */
int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) return 2;
    bool stored = argc == 3 || !strcmp(argv[3], "stored");
    if (argc == 4 && strcmp(argv[3], "stored") && strcmp(argv[3], "exact")) return 2;
    size_t bits = strtoul(argv[1], NULL, 10);
    unsigned id = (unsigned)strtoul(argv[2], NULL, 10);
    if (!bits || bits > 6656 || num2_set_default_prec_bits(bits) || num_set_default_prec_bits(bits)) return 2;
    fixture_t fixture = {.bits = bits};
    require(test_pfq_fixture_load(id, stored, bits, &fixture.source), "load persistent original fixture");
    for (size_t i = 0; i < fixture.source.upper_count; ++i)
        fixture.upper[i] = reference_operand(fixture.source.upper[i], bits, stored);
    for (size_t i = 0; i < fixture.source.lower_count; ++i)
        fixture.lower[i] = reference_operand(fixture.source.lower[i], bits, stored);
    fixture.argument = reference_operand(fixture.source.argument, bits, stored);
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, bits); mpc_init2(confirmed, bits); mpc_init2(actual, bits);
    require(test_pfq_reference(&fixture.source, 192, expected) &&
            test_pfq_reference(&fixture.source, 320, confirmed) && !mpc_cmp(expected, confirmed),
            "independent widened reference agreement");
    number2_t value = num2_hypergeometric_pFq(fixture.source.upper, fixture.source.upper_count,
                                            fixture.source.lower, fixture.source.lower_count, fixture.source.argument);
    require(num2_is_valid(value) && test_pfq_export(value, actual) && !mpc_cmp(actual, expected) &&
            num2_get_effective_prec_bits(value) == bits, "candidate correctness and precision");
    num2_destroy(&value);
    number_t previous = established(&fixture);
    bool correct = num_is_finite(previous) && num_get_effective_prec_bits(previous) == bits &&
                   bench_number_to_mpc(previous, actual) && !mpc_cmp(actual, expected);
    num_destroy(&previous);
    printf("# input,hypergeometric_pFq,%zu,%u\n# stored,%u\n# established_correct,%u\n", bits, id, stored, correct);
    bench_measurements_t observations;
    const char *minimum = getenv("NUMBER2_BENCH_MIN_MS");
    require(bench_measure(run, &fixture, correct ? 3 : 1, minimum ? strtod(minimum, NULL) * .001 : .05,
                           &observations), "sequential balanced samples");
    double cpu[2] = {0}, wall[2] = {0};
    unsigned cpu_flags[2] = {0}, wall_flags[2] = {0};
    for (unsigned engine = 0; engine <= correct; ++engine) {
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, cpu_flags + engine) &&
                bench_measure_audit(observations.wall[engine], wall + engine, wall_flags + engine),
                "immutable outlier audit");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,hypergeometric_pFq,%zu,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", bits, id, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                   (cpu_flags[engine] >> sample) & 1u, (wall_flags[engine] >> sample) & 1u);
    }
    if (correct) {
        printf("comparison,hypergeometric_pFq,%zu,%u,%.12g,%.12g,%.6f\n", bits, id, cpu[0], cpu[1], cpu[0] / cpu[1]);
        printf("comparison_wall,hypergeometric_pFq,%zu,%u,%.12g,%.12g,%.6f\n", bits, id, wall[0], wall[1], wall[0] / wall[1]);
    }
    for (size_t i = 0; i < fixture.source.upper_count; ++i) num_destroy(fixture.upper + i);
    for (size_t i = 0; i < fixture.source.lower_count; ++i) num_destroy(fixture.lower + i);
    num_destroy(&fixture.argument);
    test_pfq_fixture_clear(&fixture.source);
    mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
    mpfr_free_cache();
    return correct && cpu[0] > 1.01 * cpu[1];
}
