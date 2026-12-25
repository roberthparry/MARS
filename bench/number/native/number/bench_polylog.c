/**
 * @file bench_polylog.c
 * @brief Owning order-one polylogarithm benchmarks with independent MPFR/MPC composition checks.
 *
 * Every engine receives the same full-width dyadic input and requested precision. Number and Number
 * include complete result lifetimes. References separately include or reuse result and work storage;
 * their smallest tested guard budget is selected against two independent wider answers before timing.
 * Raw rotating CPU/wall observations are retained. No reference operation enters the numerical archive.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "string-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    size_t bits, guard;
    bool inverse, complex;
    number_t source;
    legacy_number_t established;
    mpc_t input, expected, output, work;
} fixture_t;

static volatile uintptr_t sink;
static number_t (*const candidates[])(number_t) = {num_polylog1, num_polylog1inv};
static legacy_number_t (*const established[])(legacy_number_t) = {legacy_num_polylog1, legacy_num_polylog1inv};

static void reference_real(fixture_t *f, mpfr_ptr output, mpfr_ptr work)
{
    mpfr_neg(work, mpc_realref(f->input), MPFR_RNDN);
    if (f->inverse)
        mpfr_expm1(work, work, MPFR_RNDN);
    else
        mpfr_log1p(work, work, MPFR_RNDN);
    mpfr_neg(work, work, MPFR_RNDN);
    if (output != work)
        mpfr_set(output, work, MPFR_RNDN);
}

static void reference(fixture_t *f, mpc_ptr output, mpc_ptr work)
{
    if (f->complex) {
        mpc_neg(work, f->input, MPC_RNDNN);
        if (f->inverse) {
            mpc_exp(work, work, MPC_RNDNN);
            mpc_sub_ui(work, work, 1, MPC_RNDNN);
        } else {
            mpc_add_ui(work, work, 1, MPC_RNDNN);
            mpc_log(work, work, MPC_RNDNN);
        }
        mpc_neg(work, work, MPC_RNDNN);
        if (output != work)
            mpc_set(output, work, MPC_RNDNN);
    } else {
        reference_real(f, mpc_realref(output), mpc_realref(work));
        mpfr_set_zero(mpc_imagref(output), 1);
    }
}

static bool same(mpc_srcptr a, mpc_srcptr b)
{
    return mpc_cmp(a, b) == 0 &&
           mpfr_signbit(mpc_realref(a)) == mpfr_signbit(mpc_realref(b)) &&
           mpfr_signbit(mpc_imagref(a)) == mpfr_signbit(mpc_imagref(b));
}

static void prepare_reference(fixture_t *f)
{
    mpc_set_prec(f->work, f->bits + 128);
    reference(f, f->expected, f->work);
    mpc_set_prec(f->work, f->bits + 256);
    reference(f, f->output, f->work);
    if (!same(f->output, f->expected))
        abort();
    for (f->guard = 0; f->guard <= 2048; f->guard = f->guard ? f->guard * 2 : 4) {
        mpc_set_prec(f->work, f->bits + f->guard);
        reference(f, f->output, f->work);
        if (same(f->output, f->expected))
            return;
    }
    abort();
}

static bool import_number(mpc_ptr destination, number_t value)
{
    number_t r = num_real_part(value), i = num_imag_part(value);
    char *real = num_to_c_string(r), *imaginary = num_to_c_string(i);
    bool ok = real && imaginary && !mpfr_set_str(mpc_realref(destination), real, 10, MPFR_RNDN) &&
              !mpfr_set_str(mpc_imagref(destination), imaginary, 10, MPFR_RNDN);
    free(real);
    free(imaginary);
    num_destroy(&r);
    num_destroy(&i);
    return ok;
}

static void validate_candidate(fixture_t *f)
{
    number_t value = candidates[f->inverse](f->source);
    bool ok = num_is_valid(value) && num_get_effective_prec_bits(value) == f->bits &&
              import_number(f->output, value) && same(f->output, f->expected);
    num_destroy(&value);
    if (!ok) {
        fprintf(stderr, "polylog benchmark accuracy failure: inverse=%d complex=%d bits=%zu\n",
                f->inverse, f->complex, f->bits);
        abort();
    }
}

/* Widen only an export clone, retaining the exact stored dyadic while providing round-trip text. */
static bool matching_inputs(fixture_t *f)
{
    legacy_number_t components[] = {legacy_num_real_part(f->established), legacy_num_imag_part(f->established)};
    bool ok = import_number(f->output, f->source) && same(f->output, f->input);
    for (unsigned coordinate = 0; coordinate < 2; ++coordinate) {
        legacy_number_t snapshot = legacy_num_clone(components[coordinate]);
        ok = !legacy_num_set_prec_bits(&snapshot, f->bits + 32) && ok;
        string_t *text = legacy_num_to_string(snapshot);
        mpfr_ptr actual = coordinate ? mpc_imagref(f->output) : mpc_realref(f->output);
        mpfr_srcptr expected = coordinate ? mpc_imagref(f->input) : mpc_realref(f->input);
        ok = text && !mpfr_set_str(actual, string_c_str(text), 10, MPFR_RNDN) &&
             mpfr_equal_p(actual, expected) && ok;
        string_free(text);
        legacy_num_destroy(&snapshot);
        legacy_num_destroy(components + coordinate);
    }
    return ok;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *f = context;
    for (size_t n = 0; n < repetitions; ++n) {
        if (engine == 0) {
            number_t value = candidates[f->inverse](f->source);
            if (!num_is_valid(value))
                abort();
            sink ^= value.storage[0];
            num_destroy(&value);
        } else if (engine == 1) {
            legacy_number_t value = established[f->inverse](f->established);
            if (!legacy_num_is_finite(value))
                abort();
            legacy_num_destroy(&value);
        } else if (engine == 2) {
            if (f->complex) {
                mpc_t result, work;
                mpc_init2(result, f->bits);
                if (f->guard)
                    mpc_init2(work, f->bits + f->guard);
                reference(f, result, f->guard ? work : result);
                mpc_clear(result);
                if (f->guard)
                    mpc_clear(work);
            } else {
                mpfr_t result, work;
                mpfr_init2(result, f->bits);
                if (f->guard)
                    mpfr_init2(work, f->bits + f->guard);
                reference_real(f, result, f->guard ? work : result);
                mpfr_clear(result);
                if (f->guard)
                    mpfr_clear(work);
            }
        } else
            reference(f, f->output, f->guard ? f->work : f->output);
    }
}

static void measure(size_t bits, bool inverse, bool complex, unsigned variant, double minimum)
{
    if (num_set_default_prec_bits(bits) || legacy_num_set_default_prec_bits(bits))
        abort();
    fixture_t f = {.bits = bits, .inverse = inverse, .complex = complex};
    mpc_init2(f.input, bits);
    mpc_init2(f.expected, bits);
    mpc_init2(f.output, bits);
    mpc_init2(f.work, bits);
    mpfr_set_si(mpc_realref(f.input), variant ? -23 : 17, MPFR_RNDN);
    mpfr_div_ui(mpc_realref(f.input), mpc_realref(f.input), 43, MPFR_RNDN);
    mpfr_set_si(mpc_imagref(f.input), complex ? (variant ? -97 : 11) : 0, MPFR_RNDN);
    if (complex)
        mpfr_div_ui(mpc_imagref(f.input), mpc_imagref(f.input), 47, MPFR_RNDN);
    number_t real = test_num_from_mpfr(mpc_realref(f.input));
    number_t imaginary = test_num_from_mpfr(mpc_imagref(f.input));
    f.source = complex ? num_create_from_parts(real, imaginary) : num_clone(real);
    num_destroy(&real);
    num_destroy(&imaginary);
    char *literal = NULL;
    int digits = (int)(bits * .3010299956639812) + 5;
    if ((complex ? mpfr_asprintf(&literal, "%.*Rg%+.*Rgi", digits, mpc_realref(f.input),
                                 digits, mpc_imagref(f.input)) :
                   mpfr_asprintf(&literal, "%.*Rg", digits, mpc_realref(f.input))) < 0)
        abort();
    f.established = legacy_num_create_from_string(literal);
    mpfr_free_str(literal);
    if (!legacy_num_is_finite(f.established) || legacy_num_get_effective_prec_bits(f.established) != bits)
        abort();
    if (!matching_inputs(&f))
        abort();
    prepare_reference(&f);
    validate_candidate(&f);
    const char *name = inverse ? "polylog1inv" : "polylog1", *domain = complex ? "complex" : "real";
    printf("# input_precision,%s,%s,%zu,number=%zu,number=%zu\n", domain, name, bits,
            num_get_effective_prec_bits(f.source), legacy_num_get_effective_prec_bits(f.established));
    printf("# reference_kind,%s,%s,%zu,%s-composition\n", domain, name, bits, complex ? "MPC" : "MPFR");
    printf("# reference_guard,%s,%s,%zu,%zu\n", domain, name, bits, f.guard);
    printf("# variant,%u\n", variant);
    bench_measurements_t samples;
    if (!bench_measure(run, &f, 15, minimum, &samples))
        abort();
    for (unsigned n = 0; n < BENCH_MEASURE_SAMPLES; ++n)
        for (unsigned k = 0; k < BENCH_MEASURE_ENGINES; ++k) {
            unsigned engine = (n + k) % BENCH_MEASURE_ENGINES;
            printf("sample,%s,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", domain, name, bits, engine, n,
                    samples.repetitions[engine], samples.cpu[engine][n], samples.wall[engine][n]);
        }
    double times[BENCH_MEASURE_ENGINES];
    for (unsigned k = 0; k < BENCH_MEASURE_ENGINES; ++k)
        times[k] = bench_measure_median(samples.cpu[k]);
    printf("median,%s,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", domain, name, bits,
            times[0], times[1], times[2], times[3], times[0] / times[1], times[0] / times[2], times[0] / times[3]);
    fflush(stdout);
    num_destroy(&f.source);
    legacy_num_destroy(&f.established);
    mpc_clear(f.input);
    mpc_clear(f.expected);
    mpc_clear(f.output);
    mpc_clear(f.work);
}

int main(int argc, char **argv)
{
    size_t bits = 256;
    unsigned variant = 0;
    const char *duration = getenv("NUMBER_BENCH_SECONDS");
    double minimum = duration ? strtod(duration, NULL) : .005;
    if (argc > 3 || minimum <= 0 || minimum > 1)
        return 2;
    if (argc > 1) {
        char *end;
        bits = strtoul(argv[1], &end, 10);
        if (!*argv[1] || *end || bits < 2 || bits > 32768)
            return 2;
    }
    if (argc > 2) {
        char *end;
        variant = strtoul(argv[2], &end, 10);
        if (!*argv[2] || *end || variant > 1)
            return 2;
    }
    for (unsigned op = 0; op < 2; ++op)
        for (unsigned domain = 0; domain < 2; ++domain)
            measure(bits, op, domain, variant, minimum);
    return 0;
}
