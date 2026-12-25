/**
 * @file bench_elementary.c
 * @brief Public elementary-function lifetime benchmarks against Number, MPFR and MPC.
 *
 * All engines receive identical precision and finite binary inputs. Public API timings include creating
 * and destroying each result. Direct reference timings separately cover allocating and reused outputs;
 * the latter remains an additional stricter comparison. Nine rotating CPU/wall samples retain every
 * observation. Preserved short dyadic inputs are supplemented by off-grid binary64 coordinates and
 * optional full-width captured dyadics, covering general evaluation beyond cached anchors and sparse products.
 * Accuracy is verified by the
 * preceding mathematical suites, outside timing intervals. Every implemented real elementary family
 * is timed. Complex cases require either MPC or an established Number counterpart. Missing direct
 * MPFR/MPC and established Number APIs are reported explicitly and contribute no samples or ratios.
 * The six reciprocal inverse families additionally time independently validated MPFR/MPC compositions,
 * with principal complex continuation for real inputs outside the real domain. Reference work uses the
 * smallest tested guard budget reproducing its independently rounded answer; source setup and accuracy
 * checks remain outside timing. Public owning and reused-reference lifetimes are reported separately.
 * Complex reciprocal forwards share that guarded composition support; their real counterparts retain
 * direct native MPFR comparisons. Legacy value or physical-precision mismatches remain explicit
 * diagnostics and never contribute an accepted Number speed ratio.
 * Optional operation and precision arguments select deeper checks without removing the default grid.
 * Input variants five and six independently round rational coordinates to full-width dyadics. They
 * select forward circular/hyperbolic families and separated complex inverse families. A domain
 * mask prevents a dense real fixture outside an inverse's real domain from entering an MPFR column.
 * Dense complex variants require a direct MPC entry; real reciprocal families also use native MPFR.
 * Plain real zeta is measured separately from paired value/slope and inverse work, against the
 * direct MPFR value-only call with both fresh and reused result storage.
 * NUMBER_BENCH_REFERENCES=number selects a separately labelled Number-only timing screen while
 * retaining the same direct native accuracy check. The default still times every available engine.
 * NUMBER_BENCH_NEGATE_INPUT=1 negates both captured coordinates before validation and timing;
 * choose a function/domain combination admitting those operands. Exponentials accept dense inputs.
 */
#include <stdio.h>
#include <gmp.h>
#include <math.h>
#include <mpc.h>
#include <mpfr.h>
#include <stdlib.h>
#include <string.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_REFERENCE_INTERNAL_ACCESS
#include "bench_inverse_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    const char *name;
    number_t (*current)(number_t);
    legacy_number_t (*established)(legacy_number_t);
    int (*real)(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t);
    int (*complex)(mpc_ptr, mpc_srcptr, mpc_rnd_t);
    bench_inverse_kind_t inverse;
    unsigned dense_domains;
    unsigned domains;
} operation_t;

static const operation_t operations[] = {
    {"exp",   num_exp,   legacy_num_exp,   mpfr_exp,   mpc_exp, BENCH_INVERSE_NONE, 3, 0},
    {"log",   num_log,   legacy_num_log,   mpfr_log,   mpc_log, BENCH_INVERSE_NONE, false, 0},
    {"log10", num_log10, legacy_num_log10, mpfr_log10, mpc_log10, BENCH_INVERSE_NONE, false, 0},
    {"sin",   num_sin,   legacy_num_sin,   mpfr_sin,   mpc_sin, BENCH_INVERSE_NONE, 3, 0},
    {"cos",   num_cos,   legacy_num_cos,   mpfr_cos,   mpc_cos, BENCH_INVERSE_NONE, 3, 0},
    {"tan",   num_tan,   legacy_num_tan,   mpfr_tan,   mpc_tan, BENCH_INVERSE_NONE, 3, 0},
    {"asin",  num_asin,  legacy_num_asin,  mpfr_asin,  mpc_asin, BENCH_INVERSE_NONE, 2, 0},
    {"acos",  num_acos,  legacy_num_acos,  mpfr_acos,  mpc_acos, BENCH_INVERSE_NONE, 2, 0},
    {"atan",  num_atan,  legacy_num_atan,  mpfr_atan,  mpc_atan, BENCH_INVERSE_NONE, 3, 0},
    {"sinh",  num_sinh,  legacy_num_sinh,  mpfr_sinh,  mpc_sinh, BENCH_INVERSE_NONE, 3, 0},
    {"cosh",  num_cosh,  legacy_num_cosh,  mpfr_cosh,  mpc_cosh, BENCH_INVERSE_NONE, 3, 0},
    {"tanh",  num_tanh,  legacy_num_tanh,  mpfr_tanh,  mpc_tanh, BENCH_INVERSE_NONE, 3, 0},
    {"asinh", num_asinh, legacy_num_asinh, mpfr_asinh, mpc_asinh, BENCH_INVERSE_NONE, 2, 0},
    {"acosh", num_acosh, legacy_num_acosh, mpfr_acosh, mpc_acosh, BENCH_INVERSE_NONE, false, 0},
    {"atanh", num_atanh, legacy_num_atanh, mpfr_atanh, mpc_atanh, BENCH_INVERSE_NONE, 2, 0},
    {"sqrt",  num_sqrt,  legacy_num_sqrt,  mpfr_sqrt,  mpc_sqrt, BENCH_INVERSE_NONE, 3, 0},
    {"expm1",  num_expm1,  NULL,        mpfr_expm1, NULL, BENCH_INVERSE_NONE, 1, 0},
    {"exp2",   num_exp2,   NULL,        mpfr_exp2,  NULL, BENCH_INVERSE_NONE, false, 0},
    {"exp10",  num_exp10,  NULL,        mpfr_exp10, NULL, BENCH_INVERSE_NONE, false, 0},
    {"log1p",  num_log1p,  NULL,        mpfr_log1p, NULL, BENCH_INVERSE_NONE, false, 0},
    {"log2",   num_log2,   NULL,        mpfr_log2,  NULL, BENCH_INVERSE_NONE, false, 0},
    {"sec",    num_sec,    legacy_num_sec,     mpfr_sec,   NULL, BENCH_INVERSE_SEC, 1, 0},
    {"cosec",  num_cosec,  legacy_num_cosec,   mpfr_csc,   NULL, BENCH_INVERSE_COSEC, 1, 0},
    {"cot",    num_cot,    legacy_num_cot,     mpfr_cot,   NULL, BENCH_INVERSE_COT, 1, 0},
    {"sech",   num_sech,   legacy_num_sech,    mpfr_sech,  NULL, BENCH_INVERSE_SECH, 1, 0},
    {"cosech", num_cosech, legacy_num_cosech,  mpfr_csch,  NULL, BENCH_INVERSE_COSECH, 1, 0},
    {"coth",   num_coth,   legacy_num_coth,    mpfr_coth,  NULL, BENCH_INVERSE_COTH, 1, 0},
    {"cubrt",  num_cubrt,  legacy_num_cubrt,   mpfr_cbrt,  NULL, BENCH_INVERSE_NONE, false, 0},
    {"asec",    num_asec,    legacy_num_asec,    NULL, NULL, BENCH_INVERSE_ASEC, false, 0},
    {"acosec",  num_acosec,  legacy_num_acosec,  NULL, NULL, BENCH_INVERSE_ACOSEC, false, 0},
    {"acot",    num_acot,    legacy_num_acot,    NULL, NULL, BENCH_INVERSE_ACOT, false, 0},
    {"asech",   num_asech,   legacy_num_asech,   NULL, NULL, BENCH_INVERSE_ASECH, false, 0},
    {"acosech", num_acosech, legacy_num_acosech, NULL, NULL, BENCH_INVERSE_ACOSECH, false, 0},
    {"acoth",   num_acoth,   legacy_num_acoth,   NULL, NULL, BENCH_INVERSE_ACOTH, false, 0},
    {"step", num_step, legacy_num_step, NULL, NULL, BENCH_INVERSE_NONE, false, 1},
    {"rect", num_rect, legacy_num_rect, NULL, NULL, BENCH_INVERSE_NONE, false, 1},
    {"tri",  num_tri,  legacy_num_tri,  NULL, NULL, BENCH_INVERSE_NONE, false, 1},
    {"circ", num_circ, legacy_num_circ, NULL, NULL, BENCH_INVERSE_NONE, false, 1},
    {"zeta", num_zeta, legacy_num_zeta, mpfr_zeta, NULL, BENCH_INVERSE_NONE, 1, 1},
};

typedef struct {
    const operation_t *op;
    size_t bits;
    bool complex;
    number_t current;
    legacy_number_t established;
    mpfr_t real_input, real_output;
    mpc_t complex_input, complex_output;
    bench_inverse_t *inverse;
} fixture_t;

static volatile uintptr_t sink;
static double minimum = .005;
static unsigned input_case;
static bool valid_real_domain;
static bool legacy_number_only;
static bool negate_input;

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *f = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine == 0) {
            number_t result = f->op->current(f->current);
            if (!num_is_valid(result))
                abort();
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = f->op->established(f->established);
            if (!legacy_num_is_finite(result))
                abort();
            legacy_num_destroy(&result);
        } else if (f->inverse) {
            bench_inverse_run(f->inverse, engine == 2);
        } else if (f->complex) {
            if (engine == 2) {
                mpc_t result;
                mpc_init2(result, f->bits);
                f->op->complex(result, f->complex_input, MPC_RNDNN);
                mpc_clear(result);
            } else
                f->op->complex(f->complex_output, f->complex_input, MPC_RNDNN);
        } else {
            if (engine == 2) {
                mpfr_t result;
                mpfr_init2(result, f->bits);
                f->op->real(result, f->real_input, MPFR_RNDN);
                mpfr_clear(result);
            } else
                f->op->real(f->real_output, f->real_input, MPFR_RNDN);
        }
    }
}

/* Decimal export is outside timing and checked against a reference selected independently of Number. */
/* Observe the actual stored result, rather than asking a named constant for additional digits. */
static char *captured_text(number_t value)
{
    size_t bits = num_get_effective_prec_bits(value);
    if (!bits || !num_is_real(value))
        return NULL;
    mpfr_t point;
    mpfr_init2(point, bits);
    char *formatted = NULL, *result = NULL;
    int digits = (int)(bits * .3010299956639812) + 5;
    if (test_num_snapshot_to_mpfr(value, point) && mpfr_asprintf(&formatted, "%.*Rg", digits, point) >= 0) {
        size_t size = strlen(formatted) + 1;
        result = malloc(size);
        if (result)
            memcpy(result, formatted, size);
    }
    if (formatted)
        mpfr_free_str(formatted);
    mpfr_clear(point);
    return result;
}

static bool matches_reference(bench_inverse_t *reference, number_t value)
{
    number_t r = num_real_part(value), i = num_imag_part(value);
    char *real = captured_text(r), *imaginary = captured_text(i);
    bool ok = bench_inverse_matches(reference, real, imaginary);
    num_destroy(&r);
    num_destroy(&i);
    free(real);
    free(imaginary);
    return ok;
}

/* Native references also validate the complete rounded answer before any timing is recorded. */
static bool matches_native(fixture_t *fixture)
{
    number_t value = fixture->op->current(fixture->current);
    number_t r = num_real_part(value), i = num_imag_part(value);
    mpc_t imported;
    mpc_init2(imported, fixture->bits);
    bool ok = test_num_snapshot_to_mpfr(r, mpc_realref(imported)) &&
              test_num_snapshot_to_mpfr(i, mpc_imagref(imported));
    if (ok && fixture->complex) {
        fixture->op->complex(fixture->complex_output, fixture->complex_input, MPC_RNDNN);
        ok = mpfr_equal_p(mpc_realref(imported), mpc_realref(fixture->complex_output)) &&
             mpfr_equal_p(mpc_imagref(imported), mpc_imagref(fixture->complex_output));
    } else if (ok) {
        fixture->op->real(fixture->real_output, fixture->real_input, MPFR_RNDN);
        ok = mpfr_equal_p(mpc_realref(imported), fixture->real_output) &&
             mpfr_zero_p(mpc_imagref(imported));
    }
    mpc_clear(imported);
    num_destroy(&value);
    num_destroy(&r);
    num_destroy(&i);
    return ok;
}

/* A faster result counts only when both owning APIs retain the same coordinate precision and value. */
static bool matching_outputs(const fixture_t *fixture)
{
    number_t value = fixture->op->current(fixture->current);
    number_t current[] = {num_real_part(value), num_imag_part(value)};
    legacy_number_t previous = {0}, old[2] = {0};
    if (fixture->op->established) {
        previous = fixture->op->established(fixture->established);
        old[0] = legacy_num_real_part(previous);
        old[1] = legacy_num_imag_part(previous);
    }
    bool comparable = fixture->op->established && legacy_num_is_finite(previous);
    mpfr_t expected, observed;
    mpfr_init2(expected, fixture->bits);
    mpfr_init2(observed, fixture->bits);
    for (unsigned component = 0; component < 2; ++component) {
        size_t current_bits = num_get_prec_bits(current[component]), old_bits = legacy_num_get_prec_bits(old[component]);
        bool current_precision = num_is_exact(current[component]) || current_bits == fixture->bits;
        bool old_precision = legacy_num_is_exact(old[component]) || old_bits == fixture->bits;
        printf("# output_precision,%s,%s,%zu,component=%u,native=%zu,archived=%zu\n",
                fixture->complex ? "complex" : "real", fixture->op->name, fixture->bits,
                component, current_bits, old_bits);
        if (!current_precision || !num_is_valid(current[component])) {
            fprintf(stderr, "Candidate result precision mismatch: %s bits=%zu component=%u\n",
                    fixture->op->name, fixture->bits, component);
            abort();
        }
        if (comparable) {
            comparable = old_precision && test_num_snapshot_to_mpfr(current[component], expected) &&
                         bench_number_to_mpfr(old[component], observed) && mpfr_equal_p(expected, observed) &&
                         (!mpfr_zero_p(expected) || mpfr_signbit(expected) == mpfr_signbit(observed));
        }
        num_destroy(current + component);
        legacy_num_destroy(old + component);
    }
    mpfr_clear(expected);
    mpfr_clear(observed);
    num_destroy(&value);
    legacy_num_destroy(&previous);
    return comparable;
}

/* Independently rounded rational coordinates expose dense mantissas instead of padded binary64 input. */
static void dense_input(fixture_t *fixture)
{
    long numerator = input_case == 5 ? 17 : 103, imaginary = input_case == 5 ? -23 : -149;
    mpfr_set_si(fixture->real_input, numerator, MPFR_RNDN);
    mpfr_div_ui(fixture->real_input, fixture->real_input, 43, MPFR_RNDN);
    mpfr_set(mpc_realref(fixture->complex_input), fixture->real_input, MPFR_RNDN);
    mpfr_set_si(mpc_imagref(fixture->complex_input), imaginary, MPFR_RNDN);
    mpfr_div_ui(mpc_imagref(fixture->complex_input), mpc_imagref(fixture->complex_input), 47, MPFR_RNDN);
    int digits = (int)(fixture->bits * .3010299956639812) + 4;
    char *real = NULL, *imag = NULL;
    if (mpfr_asprintf(&real, "%.*Rg", digits, fixture->real_input) < 0 ||
        mpfr_asprintf(&imag, "%.*Rg", digits, mpc_imagref(fixture->complex_input)) < 0)
        abort();
    number_t r = num_create_from_string(real), i = num_create_from_string(imag);
    fixture->current = fixture->complex ? num_create_from_parts(r, i) : num_clone(r);
    size_t capacity = strlen(real) + strlen(imag) + 3;
    char *literal = malloc(capacity);
    if (!literal)
        abort();
    snprintf(literal, capacity, fixture->complex ? "%s%si" : "%s", real, imag);
    fixture->established = legacy_num_create_from_string(literal);
    free(literal);
    mpfr_free_str(real);
    mpfr_free_str(imag);
    num_destroy(&r);
    num_destroy(&i);
}

/* Inspect captured public values outside timing; every engine must receive the same rounded dyadic. */
static bool matching_inputs(const fixture_t *fixture)
{
    number_t components[] = {num_real_part(fixture->current), num_imag_part(fixture->current)};
    legacy_number_t established[] = {legacy_num_real_part(fixture->established), legacy_num_imag_part(fixture->established)};
    mpfr_t actual;
    mpfr_init2(actual, fixture->bits);
    bool ok = true;
    for (unsigned index = 0; index < 2; ++index) {
        mpfr_srcptr expected = index ? mpc_imagref(fixture->complex_input) : fixture->real_input;
        bool zero = index && !fixture->complex;
        ok = ok && test_num_snapshot_to_mpfr(components[index], actual) &&
             (zero ? mpfr_zero_p(actual) : mpfr_equal_p(actual, expected));
        ok = ok && bench_number_to_mpfr(established[index], actual) &&
             (zero ? mpfr_zero_p(actual) : mpfr_equal_p(actual, expected));
        num_destroy(components + index);
        legacy_num_destroy(established + index);
    }
    mpfr_clear(actual);
    return ok;
}

static void measure(const operation_t *op, size_t bits, bool complex)
{
    if (num_set_default_prec_bits(bits) || legacy_num_set_default_prec_bits(bits) ||
        num_get_default_prec_bits() != bits || legacy_num_get_default_prec_bits() != bits)
        abort();
    static const double ordinary[] = {.125, .375, .8125, .3141592653589793, .5};
    static const double acosh_input[] = {1.25, 1.375, 1.8125, 1.3141592653589793, 1.5};
    static const double imaginary[] = {.25, -.75, .015625, -.2718281828459045, .5};
    unsigned short_case = input_case < 5 ? input_case : 0;
    double real = op->real == mpfr_acosh ? acosh_input[short_case] : ordinary[short_case];
    if (!complex && valid_real_domain &&
        (op->inverse == BENCH_INVERSE_ASEC || op->inverse == BENCH_INVERSE_ACOSEC ||
         op->inverse == BENCH_INVERSE_ACOTH))
        real = acosh_input[short_case];
    double imag = imaginary[short_case];
    fixture_t f = {.op = op, .bits = bits, .complex = complex};
    bool composed = op->inverse != BENCH_INVERSE_NONE && (complex || !op->real);
    bool direct_available = composed || (complex ? op->complex != NULL : op->real != NULL);
    mpfr_inits2(bits, f.real_input, f.real_output, (mpfr_ptr)0);
    mpc_init2(f.complex_input, bits);
    mpc_init2(f.complex_output, bits);
    mpfr_set_d(f.real_input, real, MPFR_RNDN);
    mpc_set_d_d(f.complex_input, real, imag, MPC_RNDNN);
    if (input_case >= 5) {
        dense_input(&f);
        real = mpfr_get_d(f.real_input, MPFR_RNDN);
        imag = mpfr_get_d(mpc_imagref(f.complex_input), MPFR_RNDN);
    } else {
        f.current = complex ? num_create_from_cdouble(__builtin_complex(real, imag)) : num_create_from_double(real);
        if (num_set_prec_bits(&f.current, bits))
            abort();
        char literal[256];
        if (complex)
            snprintf(literal, sizeof(literal), "%.60f%+.60fi", real, imag);
        else
            snprintf(literal, sizeof(literal), "%.60f", real);
        /* These bounded fixture doubles terminate within 60 decimal places. Preserve the exact binary input
         * while text construction selects the chosen budget; a short round-trip decimal differs at p>53. */
        f.established = legacy_num_create_from_string(literal);
        if (legacy_num_set_prec_bits(&f.established, bits) != 0)
            abort();
        legacy_number_t binary = complex ? legacy_num_create_from_cdouble(__builtin_complex(real, imag)) :
                                    legacy_num_create_from_double(real);
        if (!legacy_num_eq(f.established, binary))
            abort();
        legacy_num_destroy(&binary);
    }
    if (negate_input) {
        number_t current = num_neg(f.current);
        legacy_number_t established = legacy_num_neg(f.established);
        num_destroy(&f.current); legacy_num_destroy(&f.established);
        f.current = current; f.established = established;
        mpfr_neg(f.real_input, f.real_input, MPFR_RNDN);
        mpc_neg(f.complex_input, f.complex_input, MPC_RNDNN);
        real = -real; imag = -imag;
    }
    if (!matching_inputs(&f)) {
        fprintf(stderr, "Input mismatch: %s %s bits=%zu variant=%u\n", complex ? "complex" : "real",
                op->name, bits, input_case);
        abort();
    }
    printf("# input_precision,%s,%s,%zu,native=%zu,archived=%zu\n", complex ? "complex" : "real", op->name,
           bits, num_get_effective_prec_bits(f.current), legacy_num_get_effective_prec_bits(f.established));
    printf("# input_value,%s,%s,%zu,real=%a,imaginary=%a\n", complex ? "complex" : "real", op->name,
           bits, real, complex ? imag : 0.0);
    if (input_case >= 5)
        printf("# source_precision,%s,%s,%zu,full-width-dyadic-rounded-once\n",
               complex ? "complex" : "real", op->name, bits);
    if (num_get_effective_prec_bits(f.current) != bits || legacy_num_get_effective_prec_bits(f.established) != bits)
        abort();
    if (!num_is_valid(f.current) || !legacy_num_is_finite(f.established))
        abort();
    if (composed) {
        f.inverse = bench_inverse_new(op->inverse, bits, real, imag, complex);
        number_t answer = op->current(f.current);
        if (!f.inverse || !num_is_valid(answer) || !matches_reference(f.inverse, answer)) {
            fprintf(stderr, "Reference mismatch: %s %s bits=%zu input=(%a,%a)\n",
                    complex ? "complex" : "real", op->name, bits, real, complex ? imag : 0.0);
            abort();
        }
        num_destroy(&answer);
        printf("# reference_kind,%s,%s,%zu,%s-composition\n", complex ? "complex" : "real", op->name, bits,
               bench_inverse_complex(f.inverse) ? "MPC" : "MPFR");
        printf("# reference_guard,%s,%s,%zu,%zu\n", complex ? "complex" : "real", op->name, bits,
               bench_inverse_guard(f.inverse));
    } else if (direct_available) {
        if (!matches_native(&f)) {
            fprintf(stderr, "Native reference mismatch: %s %s bits=%zu input=(%a,%a)\n",
                    complex ? "complex" : "real", op->name, bits, real, complex ? imag : 0.0);
            abort();
        }
        printf("# reference_kind,%s,%s,%zu,%s-native\n", complex ? "complex" : "real", op->name,
               bits, complex ? "MPC" : "MPFR");
    }
    bool established_available = matching_outputs(&f);
    if (op->established && !established_available)
        printf("# reference_diagnostic,%s,%s,%zu,Number-output-value-or-physical-precision-mismatch\n",
                complex ? "complex" : "real", op->name, bits);
    if (!established_available)
        printf("# engine_unavailable,%s,%s,%zu,1\n", complex ? "complex" : "real", op->name, bits);
    if (!direct_available || legacy_number_only) {
        printf("# engine_unavailable,%s,%s,%zu,2\n", complex ? "complex" : "real", op->name, bits);
        printf("# engine_unavailable,%s,%s,%zu,3\n", complex ? "complex" : "real", op->name, bits);
    }
    unsigned enabled = 1u | (established_available ? 2u : 0u) | (direct_available && !legacy_number_only ? 12u : 0u);
    bench_measurements_t observations;
    if (!bench_measure(run, &f, enabled, minimum, &observations))
        abort();
    double cpu[BENCH_MEASURE_ENGINES], wall[BENCH_MEASURE_ENGINES];
    unsigned cpu_flags[BENCH_MEASURE_ENGINES] = {0}, wall_flags[BENCH_MEASURE_ENGINES] = {0};
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine) {
        cpu[engine] = wall[engine] = NAN;
        if ((enabled & (1u << engine)) &&
            (!bench_measure_audit(observations.cpu[engine], cpu + engine, cpu_flags + engine) ||
             !bench_measure_audit(observations.wall[engine], wall + engine, wall_flags + engine)))
            abort();
    }
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample) {
        for (unsigned index = 0; index < BENCH_MEASURE_ENGINES; ++index) {
            unsigned engine = (sample + index) % BENCH_MEASURE_ENGINES;
            if (enabled & (1u << engine))
                printf("sample,%s,%s,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", complex ? "complex" : "real", op->name,
                       bits, engine, sample, observations.repetitions[engine], observations.cpu[engine][sample],
                       observations.wall[engine][sample], !!(cpu_flags[engine] & (1u << sample)),
                       !!(wall_flags[engine] & (1u << sample)));
        }
    }
    printf("median,%s,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", complex ? "complex" : "real",
           op->name, bits, cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
    printf("median_wall,%s,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", complex ? "complex" : "real",
           op->name, bits, wall[0], wall[1], wall[2], wall[3], wall[0] / wall[1], wall[0] / wall[2], wall[0] / wall[3]);
    fflush(stdout);
    num_destroy(&f.current);
    legacy_num_destroy(&f.established);
    mpfr_clears(f.real_input, f.real_output, (mpfr_ptr)0);
    mpc_clear(f.complex_input);
    mpc_clear(f.complex_output);
    bench_inverse_free(f.inverse);
}

int main(int argc, char **argv)
{
    const size_t precisions[] = {53, 106, 256};
    size_t chosen_operation = SIZE_MAX, chosen_precision = 0;
    if (argc > 3)
        return 2;
    if (argc > 1 && strcmp(argv[1], "all")) {
        char *end;
        unsigned long parsed = strtoul(argv[1], &end, 10);
        if (!*argv[1] || *end || parsed >= sizeof(operations) / sizeof(*operations))
            return 2;
        chosen_operation = parsed;
    }
    if (argc > 2) {
        char *end;
        unsigned long parsed = strtoul(argv[2], &end, 10);
        if (!*argv[2] || *end || num_set_default_prec_bits(parsed))
            return 2;
        chosen_precision = parsed;
    }
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    const char *variant = getenv("NUMBER_BENCH_INPUT_CASE");
    const char *valid_real = getenv("NUMBER_BENCH_VALID_REAL");
    const char *domain_selection = getenv("NUMBER_BENCH_DOMAIN");
    const char *reference_selection = getenv("NUMBER_BENCH_REFERENCES");
    const char *negative = getenv("NUMBER_BENCH_NEGATE_INPUT");
    if (negative) {
        if (!strcmp(negative, "1")) negate_input = true;
        else if (strcmp(negative, "0")) return 2;
    }
    if (reference_selection) {
        if (!strcmp(reference_selection, "number")) legacy_number_only = true;
        else if (strcmp(reference_selection, "all")) return 2;
    }
    unsigned domains = 3;
    if (domain_selection) {
        if (!strcmp(domain_selection, "real"))
            domains = 1;
        else if (!strcmp(domain_selection, "complex"))
            domains = 2;
        else
            return 2;
    }
    if (valid_real) {
        if (strcmp(valid_real, "0") && strcmp(valid_real, "1"))
            return 2;
        valid_real_domain = !strcmp(valid_real, "1");
    }
    if (variant) {
        char *end;
        unsigned long parsed = strtoul(variant, &end, 10);
        if (!*variant || *end || parsed >= 7)
            return 2;
        input_case = (unsigned)parsed;
    }
    if (input_case >= 5 && chosen_operation != SIZE_MAX && !(operations[chosen_operation].dense_domains & domains))
        return 2;
    if (input_case >= 5 && domains == 2 && chosen_operation != SIZE_MAX && !operations[chosen_operation].complex)
        return 2;
    if (chosen_operation != SIZE_MAX && operations[chosen_operation].domains &&
        !(operations[chosen_operation].domains & domains))
        return 2;
    if (duration)
        minimum = strtod(duration, NULL) / 1000.0;
    if (minimum <= 0 || minimum > 1)
        return 2;
    puts("# engines: 0 native Number owning, 1 archived Number owning, 2 reference owning, 3 reference reused");
    printf("# timing_reference_selection,%s,independent-native-accuracy-retained\n", legacy_number_only ? "number" : "all");
    printf("# input_direction,%s\n", negate_input ? "negative" : "positive");
    puts("# median: domain,function,bits,number_cpu,legacy_number_cpu,direct_owned_cpu,direct_reused_cpu,"
         "vs_number,vs_owned_reference,vs_reused_reference; acceptance <=1.01");
    for (unsigned domain = 0; domain < 2; ++domain) {
        if (!(domains & (1u << domain)))
            continue;
        for (size_t op = 0; op < sizeof(operations) / sizeof(*operations); ++op) {
            if (operations[op].domains && !(operations[op].domains & (1u << domain)))
                continue;
            if (input_case >= 5 && !(operations[op].dense_domains & (1u << domain)))
                continue;
            if (input_case >= 5 && domain && !operations[op].complex)
                continue;
            if (domain && !operations[op].complex && !operations[op].established)
                continue;
            if (chosen_operation != SIZE_MAX && op != chosen_operation)
                continue;
            if (chosen_precision)
                measure(operations + op, chosen_precision, domain != 0);
            else
                for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p)
                    measure(operations + op, precisions[p], domain != 0);
        }
    }
    return 0;
}
