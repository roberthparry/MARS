/**
 * @file bench_lambert_complex.c
 * @brief Owning public principal and selected complex Lambert timings against Number.
 *
 * Both engines receive identical stored Cartesian bits and final component precision. Native roots are
 * checked against two independently widened contraction or directed phase enclosures before timing. Legacy disagreements
 * remain diagnostic. Nine rotating CPU/wall samples include complete result publication and release;
 * no reference implementation supplies native seeds or digits. Unbounded continuation remains unfinished.
 */
#include <complex.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_LAMBERT_COMPLEX_REFERENCE_ACCESS
#include "lambert_complex_reference.h"
#define MARS_NUMBER_LAMBERT_BRANCH_REFERENCE_ACCESS
#include "lambert_branch_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t source;
    number_t current_label;
    legacy_number_t previous;
    legacy_number_t label;
    size_t precision;
    bool round_previous;
    bool selected_branch;
    int branch;
    char operation[24];
    number_t (*current_unary)(number_t);
    legacy_number_t (*previous_unary)(legacy_number_t);
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL complex Lambert benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static number_t current(const fixture_t *fixture)
{
    if (fixture->current_unary)
        return fixture->current_unary(fixture->source);
    if (fixture->selected_branch) {
        return num_lambert_Wn(fixture->current_label, fixture->source);
    }
    return num_lambert_W0(fixture->source);
}

static legacy_number_t established(const fixture_t *fixture)
{
    legacy_number_t value = fixture->previous_unary ? fixture->previous_unary(fixture->previous) :
        fixture->selected_branch ? legacy_num_lambert_Wn(fixture->label, fixture->previous) :
                                   legacy_num_lambert_W0(fixture->previous);
    if (fixture->round_previous) {
        legacy_number_t rounded = legacy_num_const_prec(value, fixture->precision);
        legacy_num_destroy(&value);
        value = rounded;
        require(legacy_num_is_finite(value) && legacy_num_get_effective_prec_bits(value) == fixture->precision,
                "Number final precision and exponent range");
    }
    return value;
}

static bool capture(number_t source, mpc_ptr output)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    bool ok = num_is_valid(real) && num_is_valid(imaginary) &&
        test_num_to_mpfr(real, mpc_realref(output)) && test_num_to_mpfr(imaginary, mpc_imagref(output));
    num_destroy(&real);
    num_destroy(&imaginary);
    return ok;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number_t value = current(fixture);
            require(num_is_valid(value), "native owning germ result");
            sink ^= value.storage[0];
            num_destroy(&value);
        } else {
            legacy_number_t value = established(fixture);
            require(legacy_num_is_finite(value), "finite Number root");
            legacy_num_destroy(&value);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    fixture.selected_branch = argc == 4;
    long requested = argc == 4 ? strtol(argv[3], NULL, 10) : 0;
    if (requested < INT_MIN || requested > INT_MAX)
        return 2;
    fixture.branch = (int)requested;
    const char *route = getenv("NUMBER_LAMBERT_BENCH_UNARY");
    unsigned unary_index = route ? strtoul(route, NULL, 10) : 0;
    static const struct {
        number_t (*current)(number_t);
        legacy_number_t (*previous)(legacy_number_t);
        int branch;
    } unary[] = {
        [0] = {NULL,              NULL,            0},
        [1] = {num_lambert_W0,   legacy_num_lambert_W0,   0},
        [2] = {num_lambert_Wm1,  legacy_num_lambert_Wm1, -1},
        [3] = {num_productlog,   legacy_num_productlog,   0},
    };
    if (unary_index >= sizeof(unary) / sizeof(*unary) ||
        (unary_index && fixture.branch != unary[unary_index].branch))
        return 2;
    fixture.current_unary = unary[unary_index].current;
    fixture.previous_unary = unary[unary_index].previous;
    if (unary_index == 3)
        snprintf(fixture.operation, sizeof(fixture.operation), "productlog");
    else
        snprintf(fixture.operation, sizeof(fixture.operation), "W%d", fixture.branch);
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const double coordinates[][2] = {
        {.125, .125}, {.125, -.0625}, {-.125, .125}, {-.125, -.125},
        {.03125, .0625}, {-.0625, .03125}, {-.125, -.001}, {.001, .125}
    };
    static const double branch_coordinates[][2] = {
        {.125, .125}, {-.125, .125}, {.125, -.125}, {-.125, -.125},
        {1, 1}, {-1, 1}, {1, -1}, {-1, -1}, {4, 2}, {-4, 2}, {16, .03125}, {-.375, .03125},
        {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {-1, -0.0}, {-.125, 0}, {-.125, -0.0}
    };
    const double (*selected_coordinates)[2] = fixture.selected_branch ? branch_coordinates : coordinates;
    size_t count = fixture.selected_branch ? sizeof(branch_coordinates) / sizeof(*branch_coordinates) :
                                            sizeof(coordinates) / sizeof(*coordinates);
    if (selected >= count ||
        num_set_default_prec_bits(fixture.precision) || legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpc_t input, expected, confirmed, actual;
    mpc_init2(input, fixture.precision);
    mpc_init2(expected, fixture.precision);
    mpc_init2(confirmed, fixture.precision);
    mpc_init2(actual, fixture.precision);
    mpfr_set_d(mpc_realref(input), selected_coordinates[selected][0], MPFR_RNDN);
    mpfr_set_d(mpc_imagref(input), selected_coordinates[selected][1], MPFR_RNDN);
    number_t real = test_num_from_mpfr(mpc_realref(input)), imaginary = test_num_from_mpfr(mpc_imagref(input));
    fixture.source = num_create_from_parts(real, imaginary);
    fixture.current_label = num_create_from_long(fixture.branch);
    fixture.previous = bench_number_from_mpc(input, fixture.precision);
    fixture.label = legacy_num_create_from_long(fixture.branch);
    require(num_is_valid(fixture.source) && capture(fixture.source, actual) && mpc_cmp(input, actual) == 0 &&
            bench_number_to_mpc(fixture.previous, actual) && mpc_cmp(input, actual) == 0,
            "identical original stored component bits");
    num_destroy(&real);
    num_destroy(&imaginary);
    bool reference = fixture.selected_branch ?
        lambert_branch_reference(expected, input, fixture.branch, 2 * fixture.precision + 512) &&
        lambert_branch_reference(confirmed, input, fixture.branch, 2 * fixture.precision + 1024) :
        lambert_complex_reference(expected, input, 2 * fixture.precision + 512) &&
        lambert_complex_reference(confirmed, input, 2 * fixture.precision + 1024);
    require(reference && mpc_cmp(expected, confirmed) == 0, "two independently widened root enclosures");
    number_t candidate = current(&fixture);
    require(num_is_valid(candidate) && capture(candidate, actual) && mpc_cmp(actual, expected) == 0 &&
            num_get_prec_bits(candidate) == fixture.precision, "native independently verified component rounding");
    num_destroy(&candidate);
    legacy_number_t previous = established(&fixture);
    bool available = legacy_num_is_finite(previous);
    fixture.round_previous = available && legacy_num_get_effective_prec_bits(previous) != fixture.precision;
    legacy_num_destroy(&previous);
    bool correct = false;
    if (available) {
        previous = established(&fixture);
        require(legacy_num_is_finite(previous) && legacy_num_get_effective_prec_bits(previous) == fixture.precision &&
                bench_number_to_mpc(previous, actual), "Number final precision and capture");
        correct = mpc_cmp(expected, actual) == 0;
        legacy_num_destroy(&previous);
    }
    printf("# input,complex,%s,%zu,%u\n# established_correct,%u\n",
           fixture.operation, fixture.precision, selected, correct);
    mpfr_printf("# independent_reference_decimal_12,%.12Rf,%.12Rf\n", mpc_realref(expected), mpc_imagref(expected));
    if (available) {
        bench_measurements_t observations;
        const char *duration = getenv("NUMBER_BENCH_MIN_MS");
        require(bench_measure(measure, &fixture, 3, duration ? strtod(duration, NULL) * .001 : .02,
                                &observations), "rotating complete owning measurements");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            for (unsigned engine = 0; engine < 2; ++engine)
                printf("sample,complex,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", fixture.operation,
                       fixture.precision, engine, sample,
                       observations.repetitions[engine], observations.cpu[engine][sample],
                       observations.wall[engine][sample]);
        double first = bench_measure_median(observations.cpu[0]), second = bench_measure_median(observations.cpu[1]);
        printf("median,complex,%s,%zu,%.12g,%.12g,%.6f\n",
               fixture.operation, fixture.precision, first, second, first / second);
    } else
        puts("# unavailable,Number returned non-finite for this bounded finite germ");
    num_destroy(&fixture.source);
    num_destroy(&fixture.current_label);
    legacy_num_destroy(&fixture.previous);
    legacy_num_destroy(&fixture.label);
    mpc_clear(input);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
    mpfr_free_cache();
    return 0;
}
