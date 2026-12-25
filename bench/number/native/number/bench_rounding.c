/**
 * @file bench_rounding.c
 * @brief Precision-checked owning integer-rounding comparisons against MPFR and established Number.
 *
 * Sources are captured once outside timing, including dense significands and wide separate exponents.
 * Scalar references use native MPFR operations; Cartesian references apply the same operation to both
 * coordinates. Complete result allocation and destruction are included in the owning column. Reused
 * destinations remain a separate diagnostic. Every CPU/wall observation and outlier flag is retained.
 * Value, class, signed zero and physical precision are checked before timing. Non-finite legacy paths
 * are omitted rather than executing heterogeneous older backend contracts as equivalent references.
 */
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>
#include <stdlib.h>
#include <string.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#include "test_numeric_reference.h"

typedef struct {
    const char *name;
    number_t (*current)(number_t);
    legacy_number_t (*previous)(legacy_number_t);
    int (*reference)(mpfr_ptr, mpfr_srcptr);
} operation_t;

static const operation_t operations[] = {
    [0] = {"floor", num_floor, legacy_num_floor, mpfr_floor},
    [1] = {"ceil",  num_ceil,  legacy_num_ceil,  mpfr_ceil},
    [2] = {"round", num_round, legacy_num_round, mpfr_round},
};

typedef struct {
    long numerator[2];
    unsigned denominator[2];
    int shift[2];
    unsigned classification[2];
} recipe_t;

static const recipe_t recipes[] = {
    [0] = {{ 7, -1}, {4, 4}, {   0,     0}, {0, 0}},
    [1] = {{-7,  1}, {4, 4}, {   0,     0}, {0, 0}},
    [2] = {{ 1, -1}, {2, 2}, {   0,     0}, {0, 0}},
    [3] = {{ 0,  0}, {1, 1}, {   0,     0}, {0, 0}},
    [4] = {{ 7, -2}, {3, 7}, {   0,     0}, {0, 0}},
    [5] = {{ 1, -1}, {1, 1}, {2000, -2000}, {0, 0}},
    [6] = {{ 1, -2}, {3, 7}, {2000,  1990}, {0, 0}},
    [7] = {{ 0,  3}, {1, 4}, {   0,     0}, {1, 0}},
    [8] = {{ 0, -3}, {1, 4}, {   0,     0}, {2, 0}},
    [9] = {{ 0,  0}, {1, 1}, {   0,     0}, {3, 1}},
};

typedef struct {
    const operation_t *operation;
    size_t bits;
    bool cartesian;
    number_t current;
    legacy_number_t previous;
    mpfr_t input[2], output[2];
} fixture_t;

static volatile uintptr_t sink;

static void reference_input(mpfr_ptr value, const recipe_t *recipe, unsigned part, unsigned identity)
{
    unsigned classification = recipe->classification[part];
    if (classification == 1) mpfr_set_nan(value);
    else if (classification) mpfr_set_inf(value, classification == 3 ? -1 : 1);
    else {
        mpfr_set_si(value, recipe->numerator[part], MPFR_RNDN);
        mpfr_div_ui(value, value, recipe->denominator[part], MPFR_RNDN);
        mpfr_mul_2si(value, value, recipe->shift[part], MPFR_RNDN);
        if (identity == 3 && !part) mpfr_set_zero(value, -1);
    }
}

static bool matching_component(number_t value, mpfr_srcptr expected, size_t bits)
{
    if (!num_is_valid(value) || num_get_prec_bits(value) != bits) return false;
    if (mpfr_nan_p(expected)) return num_is_nan(value);
    if (mpfr_inf_p(expected))
        return num_is_inf(value) && !!signbit(num_to_double(value)) == !!mpfr_signbit(expected);
    mpfr_t actual;
    mpfr_init2(actual, bits);
    bool ok = test_num_real_to_mpfr(value, actual) && mpfr_equal_p(actual, expected) &&
              !!signbit(num_to_double(value)) == !!mpfr_signbit(expected);
    mpfr_clear(actual);
    return ok;
}

static bool verify(fixture_t *fixture, bool legacy)
{
    number_t answer = fixture->operation->current(fixture->current);
    legacy_number_t old = legacy ? fixture->operation->previous(fixture->previous) : (legacy_number_t){0};
    bool equivalent = legacy;
    mpfr_t imported;
    mpfr_init2(imported, fixture->bits);
    for (unsigned part = 0; part < (fixture->cartesian ? 2u : 1u); ++part) {
        fixture->operation->reference(fixture->output[part], fixture->input[part]);
        number_t value = part ? num_imag_part(answer) : num_real_part(answer);
        if (!matching_component(value, fixture->output[part], fixture->bits)) {
            fprintf(stderr, "Candidate rounding mismatch: %s bits=%zu component=%u errno=%d\n",
                    fixture->operation->name, fixture->bits, part, errno);
            abort();
        }
        if (legacy) {
            legacy_number_t previous = part ? legacy_num_imag_part(old) : legacy_num_real_part(old);
            equivalent = equivalent && legacy_num_get_prec_bits(previous) == fixture->bits &&
                bench_number_to_mpfr(previous, imported) && mpfr_equal_p(imported, fixture->output[part]) &&
                !!mpfr_signbit(imported) == !!mpfr_signbit(fixture->output[part]);
            legacy_num_destroy(&previous);
        }
        num_destroy(&value);
    }
    mpfr_clear(imported);
    num_destroy(&answer);
    legacy_num_destroy(&old);
    return equivalent;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t iteration = 0; iteration < repetitions; ++iteration) {
        if (!engine) {
            number_t value = fixture->operation->current(fixture->current);
            if (!num_is_valid(value)) abort();
            sink ^= value.storage[0];
            num_destroy(&value);
        } else if (engine == 1) {
            legacy_number_t value = fixture->operation->previous(fixture->previous);
            legacy_num_destroy(&value);
        } else {
            mpfr_t owned[2];
            for (unsigned part = 0; part < (fixture->cartesian ? 2u : 1u); ++part) {
                if (engine == 2) mpfr_init2(owned[part], fixture->bits);
                fixture->operation->reference(engine == 2 ? owned[part] : fixture->output[part], fixture->input[part]);
            }
            if (engine == 2)
                for (unsigned part = 0; part < (fixture->cartesian ? 2u : 1u); ++part) mpfr_clear(owned[part]);
        }
    }
}

static void measure(unsigned operation, unsigned identity, size_t bits, bool cartesian, double minimum)
{
    if (num_set_default_prec_bits(bits) || legacy_num_set_default_prec_bits(bits)) abort();
    fixture_t fixture = {.operation = operations + operation, .bits = bits, .cartesian = cartesian};
    number_t components[2] = {0};
    bool legacy = true;
    for (unsigned part = 0; part < 2; ++part) {
        mpfr_init2(fixture.input[part], bits); mpfr_init2(fixture.output[part], bits);
        reference_input(fixture.input[part], recipes + identity, part, identity);
        bool finite = mpfr_number_p(fixture.input[part]);
        components[part] = finite ? test_num_from_mpfr(fixture.input[part]) :
                                    num_create_from_double(mpfr_get_d(fixture.input[part], MPFR_RNDN));
        if (part == 0 || cartesian) legacy &= finite;
    }
    fixture.current = cartesian ? num_create_from_parts(components[0], components[1]) : num_clone(components[0]);
    if (legacy) {
        if (cartesian) {
            mpc_t input;
            mpc_init2(input, bits);
            mpc_set_fr_fr(input, fixture.input[0], fixture.input[1], MPC_RNDNN);
            fixture.previous = bench_number_from_mpc(input, bits);
            mpc_clear(input);
        } else fixture.previous = bench_number_from_mpfr(fixture.input[0], bits);
    }
    bool equivalent = verify(&fixture, legacy);
    const char *domain = cartesian ? "complex" : "real", *name = operations[operation].name;
    printf("# source,%s,%s,%zu,case=%u,reference=%s\n", domain, name, bits, identity,
            cartesian ? "MPFR-coordinate-composition" : "MPFR-native");
    if (!equivalent) printf("# engine_unavailable,%s,%s,%zu,1,non-finite-or-legacy-output-mismatch\n", domain, name, bits);
    bench_measurements_t measurements;
    if (!bench_measure(run, &fixture, equivalent ? 15 : 13, minimum, &measurements)) abort();
    double cpu[4], wall[4];
    unsigned cpu_flags[4] = {0}, wall_flags[4] = {0};
    for (unsigned engine = 0; engine < 4; ++engine) {
        cpu[engine] = wall[engine] = NAN;
        if (engine == 1 && !equivalent) continue;
        if (!bench_measure_audit(measurements.cpu[engine], cpu + engine, cpu_flags + engine) ||
            !bench_measure_audit(measurements.wall[engine], wall + engine, wall_flags + engine)) abort();
    }
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned position = 0; position < 4; ++position) {
            unsigned engine = (sample + position) % 4;
            if (engine == 1 && !equivalent) continue;
            printf("sample,%s,%s,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", domain, name, bits, engine, sample,
                    measurements.repetitions[engine], measurements.cpu[engine][sample], measurements.wall[engine][sample],
                    !!(cpu_flags[engine] & (1u << sample)), !!(wall_flags[engine] & (1u << sample)));
        }
    printf("median,%s,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", domain, name, bits,
            cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
    printf("median_wall,%s,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", domain, name, bits,
            wall[0], wall[1], wall[2], wall[3], wall[0] / wall[1], wall[0] / wall[2], wall[0] / wall[3]);
    num_destroy(components); num_destroy(components + 1); num_destroy(&fixture.current); legacy_num_destroy(&fixture.previous);
    for (unsigned part = 0; part < 2; ++part) { mpfr_clear(fixture.input[part]); mpfr_clear(fixture.output[part]); }
}

int main(int argc, char **argv)
{
    if (argc != 4) return 2;
    unsigned operation = (unsigned)strtoul(argv[1], NULL, 10), identity = (unsigned)strtoul(argv[2], NULL, 10);
    size_t bits = (size_t)strtoull(argv[3], NULL, 10);
    if (operation >= 3 || identity >= sizeof(recipes) / sizeof(*recipes) || num_set_default_prec_bits(bits)) return 2;
    const char *duration = getenv("NUMBER_BENCH_MIN_MS"), *domain = getenv("NUMBER_BENCH_DOMAIN");
    double minimum = duration ? strtod(duration, NULL) / 1000 : .01;
    if (!isfinite(minimum) || minimum <= 0 || minimum > 1) return 2;
    if (domain && strcmp(domain, "real") && strcmp(domain, "complex")) return 2;
    if (!domain || !strcmp(domain, "real")) measure(operation, identity, bits, false, minimum);
    if (!domain || !strcmp(domain, "complex")) measure(operation, identity, bits, true, minimum);
    return 0;
}
