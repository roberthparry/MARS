/**
 * @file bench_decimal_rounding.c
 * @brief Precision-checked decimal-rounding comparisons with Number and directed MPFR compositions.
 *
 * MPFR has no native decimal-place rounding entry. Directed powers, monotone scaled integer
 * bounds and final nearest-even endpoint agreement provide a matched original-source composition.
 * Full result lifetimes are measured independently of reused-destination diagnostics. Original source
 * capture is outside timing; decimal order selection and working-power construction remain inside it.
 * Exact rational checks qualify each fixed source's order proposal and complete expected answer before
 * timing; the proposal is recomputed inside every operation. Rounded decimal powers are not used to
 * certify their own order boundaries. Inadmissible proposals fail the benchmark rather than count as wins.
 * Every rotated CPU/wall observation and unchanged outlier decision is retained.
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
    long numerator[2];
    unsigned denominator[2];
    int shift[2];
    unsigned classification[2];
} recipe_t;

static const recipe_t recipes[] = {
    [0] = {{ 3, -1}, {20, 4}, {   0,     0}, {0, 0}},
    [1] = {{-7,  1}, { 4, 8}, {   0,     0}, {0, 0}},
    [2] = {{1250, -1250}, {1, 1}, {0,     0}, {0, 0}},
    [3] = {{ 0,  0}, { 1, 1}, {   0,     0}, {0, 0}},
    [4] = {{ 7, -2}, { 3, 7}, {   0,     0}, {0, 0}},
    [5] = {{ 1, -1}, { 1, 1}, {2000, -2000}, {0, 0}},
    [6] = {{ 1, -2}, { 3, 7}, {2000,  1990}, {0, 0}},
    [7] = {{ 0,  3}, { 1, 4}, {   0,     0}, {1, 0}},
    [8] = {{ 0, -3}, { 1, 4}, {   0,     0}, {2, 0}},
    [9] = {{ 0,  0}, { 1, 1}, {   0,     0}, {3, 1}},
    [10] = {{1, -10}, { 1, 1}, {   0,     0}, {0, 0}},
    [11] = {{1000, -10000}, {1, 1}, {0,    0}, {0, 0}},
};

static const int parameters[] = {1, -2, 4, 1, 3, 12, 20, 21, 40, 100, 1000, 2219, 2220, 22, 38, 39};

typedef struct {
    size_t bits;
    int parameter;
    bool significant;
    bool cartesian;
    number_t current;
    legacy_number_t previous;
    mpfr_t input[2], output[2], scratch[2][8];
} fixture_t;

static volatile uintptr_t sink;

static number_t current_result(fixture_t *fixture)
{
    return fixture->significant ? num_rounds(fixture->current, (unsigned)fixture->parameter) :
                                  num_roundn(fixture->current, fixture->parameter);
}

static legacy_number_t previous_result(fixture_t *fixture)
{
    return fixture->significant ? legacy_num_rounds(fixture->previous, (unsigned)fixture->parameter) :
                                  legacy_num_roundn(fixture->previous, fixture->parameter);
}

static int reference_places(const fixture_t *fixture, mpfr_srcptr input)
{
    if (!fixture->significant)
        return fixture->parameter;
    mpfr_exp_t binary;
    double leading = fabs(mpfr_get_d_2exp(&binary, input, MPFR_RNDN));
    long order = (long)floorl(log10l(leading) + binary * 0.301029995663981195213738894724493027L);
    return fixture->parameter - 1 - (int)order;
}

/* Monotone integer endpoint bounds must produce identical final nearest-even binary captures. */
static void reference_result(fixture_t *fixture, unsigned part, mpfr_ptr output, mpfr_t *work)
{
    mpfr_srcptr input = fixture->input[part];
    if (!mpfr_number_p(input) || mpfr_zero_p(input)) {
        mpfr_set(output, input, MPFR_RNDN);
        return;
    }
    int places = reference_places(fixture, input);
    unsigned long magnitude = places < 0 ? 0ul - (unsigned long)places : (unsigned long)places;
    mpfr_ui_pow_ui(work[0], 10, magnitude, MPFR_RNDD);
    mpfr_ui_pow_ui(work[1], 10, magnitude, MPFR_RNDU);
    mpfr_abs(work[2], input, MPFR_RNDN);
    if (places < 0) {
        mpfr_div(work[3], work[2], work[1], MPFR_RNDD);
        mpfr_div(work[4], work[2], work[0], MPFR_RNDU);
    } else {
        mpfr_mul(work[3], work[2], work[0], MPFR_RNDD);
        mpfr_mul(work[4], work[2], work[1], MPFR_RNDU);
    }
    mpfr_round(work[3], work[3]); mpfr_round(work[4], work[4]);
    if (places < 0) {
        mpfr_mul(work[5], work[3], work[0], MPFR_RNDD);
        mpfr_mul(work[6], work[4], work[1], MPFR_RNDU);
    } else {
        mpfr_div(work[5], work[3], work[1], MPFR_RNDD);
        mpfr_div(work[6], work[4], work[0], MPFR_RNDU);
    }
    mpfr_set(output, work[5], MPFR_RNDN);
    mpfr_set(work[7], work[6], MPFR_RNDN);
    if (!mpfr_equal_p(output, work[7])) {
        fprintf(stderr, "Reference final rounding enclosure failed: part=%u parameter=%d bits=%zu\n",
                part, fixture->parameter, fixture->bits);
        abort();
    }
    if (mpfr_signbit(input)) mpfr_neg(output, output, MPFR_RNDN);
}

static bool matches(number_t value, mpfr_srcptr expected, size_t bits)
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
    number_t value = current_result(fixture);
    legacy_number_t old = legacy ? previous_result(fixture) : (legacy_number_t){0};
    bool equivalent = legacy;
    mpfr_t imported;
    mpfr_init2(imported, fixture->bits);
    for (unsigned part = 0; part < (fixture->cartesian ? 2u : 1u); ++part) {
        mpq_t original, exact;
        mpq_inits(original, exact, NULL);
        if (mpfr_number_p(fixture->input[part])) {
            mpfr_get_q(original, fixture->input[part]);
            if (fixture->significant && mpq_sgn(original) &&
                reference_places(fixture, fixture->input[part]) !=
                    fixture->parameter - 1 - test_decimal_rounding_order(original)) {
                fprintf(stderr, "Reference order proposal fails exact qualification: part=%u bits=%zu\n",
                        part, fixture->bits);
                abort();
            }
            test_decimal_rounding_reference(exact, original, fixture->significant, fixture->parameter);
            mpfr_set_q(imported, exact, MPFR_RNDN);
            if (mpfr_zero_p(imported) && mpfr_signbit(fixture->input[part])) mpfr_set_zero(imported, -1);
        }
        reference_result(fixture, part, fixture->output[part], fixture->scratch[part]);
        if (mpfr_number_p(fixture->input[part]) &&
            (!mpfr_equal_p(imported, fixture->output[part]) ||
             !!mpfr_signbit(imported) != !!mpfr_signbit(fixture->output[part]))) {
            fprintf(stderr, "MPFR decimal composition fails the independent exact oracle: part=%u bits=%zu\n", part, fixture->bits);
            abort();
        }
        mpq_clears(original, exact, NULL);
        number_t coordinate = part ? num_imag_part(value) : num_real_part(value);
        if (!matches(coordinate, fixture->output[part], fixture->bits)) {
            fprintf(stderr, "decimal candidate mismatch: significant=%u parameter=%d bits=%zu part=%u errno=%d\n",
                    fixture->significant, fixture->parameter, fixture->bits, part, errno);
            abort();
        }
        if (legacy) {
            legacy_number_t previous = part ? legacy_num_imag_part(old) : legacy_num_real_part(old);
            equivalent = equivalent && legacy_num_get_prec_bits(previous) == fixture->bits &&
                bench_number_to_mpfr(previous, imported) && mpfr_equal_p(imported, fixture->output[part]) &&
                !!mpfr_signbit(imported) == !!mpfr_signbit(fixture->output[part]);
            legacy_num_destroy(&previous);
        }
        num_destroy(&coordinate);
    }
    mpfr_clear(imported); num_destroy(&value); legacy_num_destroy(&old);
    return equivalent;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t iteration = 0; iteration < repetitions; ++iteration) {
        if (!engine) {
            number_t value = current_result(fixture);
            if (!num_is_valid(value)) abort();
            sink ^= value.storage[0];
            num_destroy(&value);
        } else if (engine == 1) {
            legacy_number_t value = previous_result(fixture);
            legacy_num_destroy(&value);
        } else {
            mpfr_t owned[2], work[8];
            for (unsigned part = 0; part < (fixture->cartesian ? 2u : 1u); ++part) {
                bool scratch = mpfr_number_p(fixture->input[part]) && !mpfr_zero_p(fixture->input[part]);
                if (engine == 2) {
                    mpfr_init2(owned[part], fixture->bits);
                    if (scratch)
                        for (unsigned i = 0; i < 8; ++i)
                            mpfr_init2(work[i], i == 7 ? fixture->bits : fixture->bits + 128);
                }
                reference_result(fixture, part, engine == 2 ? owned[part] : fixture->output[part],
                                   engine == 2 ? work : fixture->scratch[part]);
                if (engine == 2 && scratch)
                    for (unsigned i = 0; i < 8; ++i) mpfr_clear(work[i]);
            }
            if (engine == 2)
                for (unsigned part = 0; part < (fixture->cartesian ? 2u : 1u); ++part) mpfr_clear(owned[part]);
        }
    }
}

static void measure(unsigned operation, unsigned identity, size_t bits, bool cartesian, double minimum)
{
    if (num_set_default_prec_bits(bits) || legacy_num_set_default_prec_bits(bits)) abort();
    fixture_t fixture = {.bits = bits, .parameter = parameters[operation], .significant = operation >= 3,
        .cartesian = cartesian};
    number_t components[2] = {0};
    bool legacy = true;
    for (unsigned part = 0; part < 2; ++part) {
        mpfr_init2(fixture.input[part], bits); mpfr_init2(fixture.output[part], bits);
        for (unsigned i = 0; i < 8; ++i)
            mpfr_init2(fixture.scratch[part][i], i == 7 ? bits : bits + 128);
        const recipe_t *recipe = recipes + identity;
        unsigned classification = recipe->classification[part];
        if (classification == 1) mpfr_set_nan(fixture.input[part]);
        else if (classification) mpfr_set_inf(fixture.input[part], classification == 3 ? -1 : 1);
        else {
            mpfr_set_si(fixture.input[part], recipe->numerator[part], MPFR_RNDN);
            mpfr_div_ui(fixture.input[part], fixture.input[part], recipe->denominator[part], MPFR_RNDN);
            mpfr_mul_2si(fixture.input[part], fixture.input[part], recipe->shift[part], MPFR_RNDN);
            if (identity == 3 && !part) mpfr_set_zero(fixture.input[part], -1);
        }
        bool finite = mpfr_number_p(fixture.input[part]);
        components[part] = finite ? test_num_from_mpfr(fixture.input[part]) :
                                    num_create_from_double(mpfr_get_d(fixture.input[part], MPFR_RNDN));
        if (!part || cartesian) legacy &= finite;
    }
    fixture.current = cartesian ? num_create_from_parts(components[0], components[1]) : num_clone(components[0]);
    if (legacy) {
        if (cartesian) {
            mpc_t input;
            mpc_init2(input, bits); mpc_set_fr_fr(input, fixture.input[0], fixture.input[1], MPC_RNDNN);
            fixture.previous = bench_number_from_mpc(input, bits); mpc_clear(input);
        } else fixture.previous = bench_number_from_mpfr(fixture.input[0], bits);
    }
    bool equivalent = verify(&fixture, legacy);
    const char *domain = cartesian ? "complex" : "real", *name = fixture.significant ? "rounds" : "roundn";
    printf("# source,%s,%s,%zu,case=%u,parameter=%d,reference=MPFR-directed-composition-prechecked-order\n",
            domain, name, bits, identity, fixture.parameter);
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
    for (unsigned part = 0; part < 2; ++part) {
        mpfr_clear(fixture.input[part]); mpfr_clear(fixture.output[part]);
        for (unsigned i = 0; i < 8; ++i) mpfr_clear(fixture.scratch[part][i]);
    }
}

int main(int argc, char **argv)
{
    if (argc != 4) return 2;
    unsigned operation = (unsigned)strtoul(argv[1], NULL, 10), identity = (unsigned)strtoul(argv[2], NULL, 10);
    size_t bits = (size_t)strtoull(argv[3], NULL, 10);
    if (operation >= sizeof(parameters) / sizeof(*parameters) || identity >= sizeof(recipes) / sizeof(*recipes) ||
        num_set_default_prec_bits(bits)) return 2;
    const char *duration = getenv("NUMBER_BENCH_MIN_MS"), *domain = getenv("NUMBER_BENCH_DOMAIN");
    double minimum = duration ? strtod(duration, NULL) / 1000 : .01;
    if (!isfinite(minimum) || minimum <= 0 || minimum > 1) return 2;
    if (domain && strcmp(domain, "real") && strcmp(domain, "complex")) return 2;
    if (!domain || !strcmp(domain, "real")) measure(operation, identity, bits, false, minimum);
    if (!domain || !strcmp(domain, "complex")) measure(operation, identity, bits, true, minimum);
    return 0;
}
