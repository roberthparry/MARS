/**
 * @file bench_circular.c
 * @brief Owning circular-profile comparisons with Number and independent MPFR/MPC compositions.
 *
 * Inputs are captured identically before timing. Two wider evaluations verify each final component;
 * complete public result lifetimes form the acceptance comparison with Number. MPFR/MPC have no
 * direct entries for these profiles, so their compositions and reused output are separate diagnostics.
 * Every raw rotating CPU/wall observation is retained. No reference engine supplies implementation digits.
 */
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpfr.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#include "test_numeric_reference.h"

typedef struct {
    const char *name;
    number_t (*native)(number_t);
    legacy_number_t (*established)(legacy_number_t);
} operation_t;

static const operation_t operations[] = {
    {"versin",         num_versin,         legacy_num_versin},
    {"vercos",         num_vercos,         legacy_num_vercos},
    {"coversin",       num_coversin,       legacy_num_coversin},
    {"covercos",       num_covercos,       legacy_num_covercos},
    {"haversin",       num_haversin,       legacy_num_haversin},
    {"havercos",       num_havercos,       legacy_num_havercos},
    {"hacoversin",     num_hacoversin,     legacy_num_hacoversin},
    {"hacovercos",     num_hacovercos,     legacy_num_hacovercos},
    {"arcversin",      num_arcversin,      legacy_num_arcversin},
    {"arcvercos",      num_arcvercos,      legacy_num_arcvercos},
    {"arccoversin",    num_arccoversin,    legacy_num_arccoversin},
    {"arccovercos",    num_arccovercos,    legacy_num_arccovercos},
    {"archaversin",    num_archaversin,    legacy_num_archaversin},
    {"archavercos",    num_archavercos,    legacy_num_archavercos},
    {"archacoversin",  num_archacoversin,  legacy_num_archacoversin},
    {"archacovercos",  num_archacovercos,  legacy_num_archacovercos}
};

typedef struct {
    number_t source;
    legacy_number_t established;
    size_t precision;
    unsigned operation;
    bool complex, round_established;
    mpc_t input, output;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "Circular benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static void reference_real(mpfr_ptr value, mpfr_srcptr input, unsigned operation)
{
    unsigned profile = operation % 8;
    bool half = profile >= 4, cosine = (profile & 2) == 0, positive = (profile & 1) != 0;
    mpfr_set(value, input, MPFR_RNDN);
    if (operation < 8) {
        if (cosine)
            mpfr_cos(value, value, MPFR_RNDN);
        else
            mpfr_sin(value, value, MPFR_RNDN);
        if (!positive)
            mpfr_neg(value, value, MPFR_RNDN);
        mpfr_add_ui(value, value, 1, MPFR_RNDN);
        if (half)
            mpfr_div_2ui(value, value, 1, MPFR_RNDN);
    } else {
        if (half)
            mpfr_mul_2ui(value, value, 1, MPFR_RNDN);
        if (positive)
            mpfr_sub_ui(value, value, 1, MPFR_RNDN);
        else
            mpfr_ui_sub(value, 1, value, MPFR_RNDN);
        if (cosine)
            mpfr_acos(value, value, MPFR_RNDN);
        else
            mpfr_asin(value, value, MPFR_RNDN);
    }
}

static void reference(mpc_ptr output, mpc_srcptr input, unsigned operation, bool complex)
{
    unsigned profile = operation % 8;
    bool half = profile >= 4, cosine = (profile & 2) == 0, positive = (profile & 1) != 0;
    if (complex) {
        mpc_set(output, input, MPC_RNDNN);
        if (operation < 8) {
            if (cosine)
                mpc_cos(output, output, MPC_RNDNN);
            else
                mpc_sin(output, output, MPC_RNDNN);
            if (!positive)
                mpc_neg(output, output, MPC_RNDNN);
            mpc_add_ui(output, output, 1, MPC_RNDNN);
            if (half)
                mpc_div_2ui(output, output, 1, MPC_RNDNN);
        } else {
            if (half)
                mpc_mul_2ui(output, output, 1, MPC_RNDNN);
            if (!positive)
                mpc_neg(output, output, MPC_RNDNN);
            mpc_add_si(output, output, positive ? -1 : 1, MPC_RNDNN);
            if (cosine)
                mpc_acos(output, output, MPC_RNDNN);
            else
                mpc_asin(output, output, MPC_RNDNN);
        }
    } else {
        reference_real(mpc_realref(output), mpc_realref(input), operation);
        mpfr_set_zero(mpc_imagref(output), 1);
    }
}

static void reference_round(mpc_ptr output, const fixture_t *fixture, size_t working)
{
    mpc_t value;
    mpc_init2(value, working);
    reference(value, fixture->input, fixture->operation, fixture->complex);
    mpc_set(output, value, MPC_RNDNN);
    mpc_clear(value);
}

static legacy_number_t established_evaluate(const fixture_t *fixture)
{
    legacy_number_t result = operations[fixture->operation].established(fixture->established);
    if (fixture->round_established) {
        if (fixture->precision == 53 && !fixture->complex) {
            double value = legacy_num_to_double(result);
            legacy_num_destroy(&result);
            result = legacy_num_create_from_double(value);
        } else
            require(!legacy_num_set_prec_bits(&result, fixture->precision), "Number result precision");
    }
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number_t result = operations[fixture->operation].native(fixture->source);
            require(num_is_valid(result), "native owning result");
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = established_evaluate(fixture);
            require(legacy_num_is_finite(result), "Number owning result");
            legacy_num_destroy(&result);
        } else if (engine == 2) {
            if (fixture->complex) {
                mpc_t value;
                mpc_init2(value, fixture->precision);
                reference(value, fixture->input, fixture->operation, true);
                mpc_clear(value);
            } else {
                mpfr_t value;
                mpfr_init2(value, fixture->precision);
                reference_real(value, mpc_realref(fixture->input), fixture->operation);
                mpfr_clear(value);
            }
        } else
            reference(fixture->output, fixture->input, fixture->operation, fixture->complex);
    }
}

int main(int argc, char **argv)
{
    if (argc != 5)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10), .operation = strtoul(argv[2], NULL, 10),
                         .complex = strtoul(argv[4], NULL, 10) != 0};
    unsigned selected = strtoul(argv[3], NULL, 10);
    if (selected > 1 || fixture.operation >= sizeof(operations) / sizeof(*operations) ||
        num_set_default_prec_bits(fixture.precision) || legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpc_init2(fixture.input, fixture.precision);
    mpc_init2(fixture.output, fixture.precision);
    if (selected) {
        mpfr_set_ui(mpc_realref(fixture.input), 17, MPFR_RNDN);
        mpfr_div_ui(mpc_realref(fixture.input), mpc_realref(fixture.input), 43, MPFR_RNDN);
    } else
        mpfr_set_d(mpc_realref(fixture.input), .375, MPFR_RNDN);
    mpfr_set_d(mpc_imagref(fixture.input), fixture.complex ? .125 : 0, MPFR_RNDN);
    number_t real = test_num_from_mpfr(mpc_realref(fixture.input));
    number_t imaginary = test_num_from_mpfr(mpc_imagref(fixture.input));
    fixture.source = fixture.complex ? num_create_from_parts(real, imaginary) : num_clone(real);
    num_destroy(&real);
    num_destroy(&imaginary);
    fixture.established = fixture.complex ? bench_number_from_mpc(fixture.input, fixture.precision) :
                                          bench_number_from_mpfr(mpc_realref(fixture.input), fixture.precision);
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, fixture.precision);
    mpc_init2(confirmed, fixture.precision);
    mpc_init2(actual, fixture.precision);
    reference_round(expected, &fixture, fixture.precision + 256);
    reference_round(confirmed, &fixture, fixture.precision + 512);
    require(mpc_cmp(expected, confirmed) == 0, "two wider independent roundings");
    number_t answer = operations[fixture.operation].native(fixture.source);
    number_t parts[] = {num_real_part(answer), num_imag_part(answer)};
    mpq_t fraction;
    mpq_init(fraction);
    require(test_num_to_q(parts[0], fraction), "export native real part");
    mpfr_set_q(mpc_realref(actual), fraction, MPFR_RNDN);
    require(test_num_to_q(parts[1], fraction), "export native imaginary part");
    mpfr_set_q(mpc_imagref(actual), fraction, MPFR_RNDN);
    require(mpc_cmp(actual, expected) == 0, "native matches independent rounding");
    require(num_get_effective_prec_bits(answer) == fixture.precision, "native result precision");
    num_destroy(parts);
    num_destroy(parts + 1);
    num_destroy(&answer);
    mpq_clear(fraction);
    legacy_number_t established = established_evaluate(&fixture);
    require(legacy_num_is_finite(established), "Number finite output");
    size_t returned = legacy_num_get_effective_prec_bits(established);
    fixture.round_established = returned != fixture.precision;
    legacy_num_destroy(&established);
    established = established_evaluate(&fixture);
    require(legacy_num_get_effective_prec_bits(established) == fixture.precision, "Number final precision");
    require(bench_number_to_mpc(established, actual), "export Number result");
    bool matches = mpc_cmp(actual, expected) == 0;
    legacy_num_destroy(&established);
    reference(fixture.output, fixture.input, fixture.operation, fixture.complex);
    bool composition_matches = mpc_cmp(fixture.output, expected) == 0;
    const char *kind = fixture.complex ? "complex" : "real";
    const char *name = operations[fixture.operation].name;
    printf("# input,%s,%s,%zu,%u\n", kind, name, fixture.precision, selected);
    printf("# legacy_number_rounding_matches_reference,%s\n", matches ? "yes" : "no");
    printf("# composition_rounding_matches_wider_reference,%s\n", composition_matches ? "yes" : "no");
    printf("# legacy_number_returned_precision,%zu\n", returned);
    printf("# reference_kind,%s,%s,%zu,%s-composition-no-direct-equivalent\n", kind, name,
           fixture.precision, fixture.complex ? "MPC" : "MPFR");
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) * .001 : .01;
    bench_measurements_t observations;
    require(bench_measure(run, &fixture, 15, minimum, &observations), "owning measurements");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
            printf("sample,%s,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", kind, name, fixture.precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double cpu[BENCH_MEASURE_ENGINES];
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
        cpu[engine] = bench_measure_median(observations.cpu[engine]);
    printf("median,%s,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", kind, name, fixture.precision,
           cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
    num_destroy(&fixture.source);
    legacy_num_destroy(&fixture.established);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
    mpc_clear(fixture.input);
    mpc_clear(fixture.output);
    mpfr_free_cache();
    return 0;
}
