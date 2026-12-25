/**
 * @file bench_paired.c
 * @brief Complete owning sine/cosine and sinh/cosh pair comparisons at identical precision.
 *
 * All engines produce two answers per operation. MPFR and MPC combined calls are used where supplied;
 * the complex hyperbolic reference uses MPC's separate sinh/cosh calls because no combined API exists.
 * Source capture and independent answer checks stay outside timing. Every engine retains the common
 * nine rotating CPU/wall samples, including complete allocation and release for owning comparisons.
 */
#include <stdio.h>
#include <gmp.h>
#include <math.h>
#include <mpc.h>
#include <mpfr.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    size_t precision;
    bool complex_value, hyperbolic;
    number_t current;
    legacy_number_t established;
    mpfr_t real, real_outputs[2];
    mpc_t point, complex_outputs[2];
} fixture_t;

static volatile uintptr_t sink;

typedef struct { double cpu, wall; } first_timing_t;

static void real_reference(mpfr_ptr sine, mpfr_ptr cosine, const fixture_t *f)
{
    if (f->hyperbolic)
        mpfr_sinh_cosh(sine, cosine, f->real, MPFR_RNDN);
    else
        mpfr_sin_cos(sine, cosine, f->real, MPFR_RNDN);
}

static void complex_reference(mpc_ptr sine, mpc_ptr cosine, const fixture_t *f)
{
    if (f->hyperbolic) {
        mpc_sinh(sine, f->point, MPC_RNDNN);
        mpc_cosh(cosine, f->point, MPC_RNDNN);
    } else
        mpc_sin_cos(sine, cosine, f->point, MPC_RNDNN, MPC_RNDNN);
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *f = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine == 0) {
            number_t outputs[2] = {0};
            int status = f->hyperbolic ? num_sinhcosh(f->current, outputs, outputs + 1) :
                                         num_sincos(f->current, outputs, outputs + 1);
            if (status || !num_is_valid(outputs[0]) || !num_is_valid(outputs[1]))
                abort();
            sink ^= outputs[0].storage[0] ^ outputs[1].storage[0];
            num_destroy(outputs);
            num_destroy(outputs + 1);
        } else if (engine == 1) {
            legacy_number_t outputs[2];
            int status = f->hyperbolic ? legacy_num_sinhcosh(f->established, outputs, outputs + 1) :
                                         legacy_num_sincos(f->established, outputs, outputs + 1);
            if (status || !legacy_num_is_finite(outputs[0]) || !legacy_num_is_finite(outputs[1]))
                abort();
            legacy_num_destroy(outputs);
            legacy_num_destroy(outputs + 1);
        } else if (f->complex_value) {
            if (engine == 2) {
                mpc_t outputs[2];
                mpc_init2(outputs[0], f->precision);
                mpc_init2(outputs[1], f->precision);
                complex_reference(outputs[0], outputs[1], f);
                mpc_clear(outputs[0]);
                mpc_clear(outputs[1]);
            } else
                complex_reference(f->complex_outputs[0], f->complex_outputs[1], f);
        } else if (engine == 2) {
            mpfr_t outputs[2];
            mpfr_inits2(f->precision, outputs[0], outputs[1], (mpfr_ptr)0);
            real_reference(outputs[0], outputs[1], f);
            mpfr_clears(outputs[0], outputs[1], (mpfr_ptr)0);
        } else
            real_reference(f->real_outputs[0], f->real_outputs[1], f);
    }
}

/* First owning calls retain their complete allocation/release cost separately from repeated samples.
 * Earlier fixtures in this process may already have populated shared mathematical generations. */
static first_timing_t first_owning_call(fixture_t *fixture, unsigned engine)
{
    struct timespec cpu[2], wall[2];
    if (clock_gettime(CLOCK_MONOTONIC, wall) || clock_gettime(CLOCK_THREAD_CPUTIME_ID, cpu))
        abort();
    run(fixture, engine, 1);
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, cpu + 1) || clock_gettime(CLOCK_MONOTONIC, wall + 1))
        abort();
    return (first_timing_t){cpu[1].tv_sec - cpu[0].tv_sec + (cpu[1].tv_nsec - cpu[0].tv_nsec) * 1e-9,
                              wall[1].tv_sec - wall[0].tv_sec + (wall[1].tv_nsec - wall[0].tv_nsec) * 1e-9};
}

static bool equal_component(number_t value, mpfr_srcptr expected, size_t precision)
{
    char *text = num_to_c_string(value);
    mpfr_t actual;
    mpfr_init2(actual, precision);
    bool ok = text && !mpfr_set_str(actual, text, 10, MPFR_RNDN) && mpfr_equal_p(actual, expected) &&
              mpfr_signbit(actual) == mpfr_signbit(expected);
    free(text);
    mpfr_clear(actual);
    return ok;
}

static bool matches(fixture_t *f)
{
    number_t outputs[2] = {0};
    int status = f->hyperbolic ? num_sinhcosh(f->current, outputs, outputs + 1) :
                                 num_sincos(f->current, outputs, outputs + 1);
    bool ok = !status;
    if (f->complex_value)
        complex_reference(f->complex_outputs[0], f->complex_outputs[1], f);
    else
        real_reference(f->real_outputs[0], f->real_outputs[1], f);
    for (unsigned i = 0; i < 2; ++i) {
        if (ok && f->complex_value) {
            number_t r = num_real_part(outputs[i]), im = num_imag_part(outputs[i]);
            ok = equal_component(r, mpc_realref(f->complex_outputs[i]), f->precision) &&
                 equal_component(im, mpc_imagref(f->complex_outputs[i]), f->precision);
            num_destroy(&r);
            num_destroy(&im);
        } else if (ok)
            ok = equal_component(outputs[i], f->real_outputs[i], f->precision);
        num_destroy(outputs + i);
    }
    return ok;
}

/* An absent established dispatch row is not a numerical result or a valid speed comparison. */
static bool established_available(fixture_t *f)
{
    legacy_number_t outputs[2] = {legacy_num_new(), legacy_num_new()};
    int status = f->hyperbolic ? legacy_num_sinhcosh(f->established, outputs, outputs + 1) :
                                 legacy_num_sincos(f->established, outputs, outputs + 1);
    bool ok = !status && legacy_num_is_finite(outputs[0]) && legacy_num_is_finite(outputs[1]);
    legacy_num_destroy(outputs);
    legacy_num_destroy(outputs + 1);
    return ok;
}

/* A rational source is rounded once before timing; all four engines then receive that same exact dyadic. */
static number_t dense_operand(long numerator, long denominator)
{
    number_t n = num_create_from_long(numerator), d = num_create_from_long(denominator);
    number_t ratio = num_div(n, d), one = num_create_from_double(1.0), value = num_mul(ratio, one);
    num_destroy(&n);
    num_destroy(&d);
    num_destroy(&ratio);
    num_destroy(&one);
    return value;
}

static void measure(bool hyperbolic, bool complex_value, size_t bits, unsigned variant, double minimum)
{
    const double real_inputs[] = {.125, .8125, 2, .3141592653589793};
    const double imaginary_inputs[] = {.25, -.75, -3, -.2718281828459045};
    double real = variant < 4 ? real_inputs[variant] : variant == 4 ? 17.0 / 43 : 103.0 / 43;
    double imaginary = !complex_value ? 0 : variant < 4 ? imaginary_inputs[variant] : variant == 4 ? -23.0 / 47 : -149.0 / 47;
    if (num_set_default_prec_bits(bits) || legacy_num_set_default_prec_bits(bits))
        abort();
    fixture_t f = {.precision = bits, .complex_value = complex_value, .hyperbolic = hyperbolic};
    mpfr_inits2(bits, f.real, f.real_outputs[0], f.real_outputs[1], (mpfr_ptr)0);
    mpc_init2(f.point, bits);
    mpc_init2(f.complex_outputs[0], bits);
    mpc_init2(f.complex_outputs[1], bits);
    if (variant >= 4) {
        number_t r = dense_operand(variant == 4 ? 17 : 103, 43);
        number_t im = dense_operand(variant == 4 ? -23 : -149, 47);
        char *r_text = num_to_c_string(r), *im_text = num_to_c_string(im);
        size_t capacity = r_text && im_text ? strlen(r_text) + strlen(im_text) + 4 : 0;
        char *literal = capacity ? malloc(capacity) : NULL;
        if (!literal || mpfr_set_str(f.real, r_text, 10, MPFR_RNDN) ||
            mpfr_set_str(mpc_imagref(f.point), im_text, 10, MPFR_RNDN))
            abort();
        mpfr_set(mpc_realref(f.point), f.real, MPFR_RNDN);
        snprintf(literal, capacity, complex_value ? "%s%si" : "%s", r_text, im_text);
        f.established = legacy_num_create_from_string(literal);
        f.current = complex_value ? num_create_from_parts(r, im) : num_clone(r);
        free(literal);
        free(r_text);
        free(im_text);
        num_destroy(&r);
        num_destroy(&im);
    } else {
        f.current = complex_value ? num_create_from_cdouble(__builtin_complex(real, imaginary)) :
                                    num_create_from_double(real);
        char literal[256];
        if (complex_value)
            snprintf(literal, sizeof(literal), "%.60f%+.60fi", real, imaginary);
        else
            snprintf(literal, sizeof(literal), "%.60f", real);
        f.established = legacy_num_create_from_string(literal);
        mpfr_set_d(f.real, real, MPFR_RNDN);
        mpc_set_d_d(f.point, real, imaginary, MPC_RNDNN);
    }
    if (legacy_num_set_prec_bits(&f.established, bits))
        abort();
    const char *domain = complex_value ? "complex" : "real", *name = hyperbolic ? "sinhcosh" : "sincos";
    first_timing_t first_number = first_owning_call(&f, 0), first_reference = first_owning_call(&f, 2);
    if (!matches(&f)) {
        fprintf(stderr, "Paired benchmark mismatch: %s/%s/%zu input=%u\n", domain, name, bits, variant);
        abort();
    }
    printf("# input,%s,%s,%zu,%u,%a,%a\n", domain, name, bits, variant, real, imaginary);
    if (variant >= 4)
        printf("# source_precision,%s,%s,%zu,full-width-dyadic-rounded-once\n", domain, name, bits);
    printf("# first_owned_call,%s,%s,%zu,0,%.12g,%.12g\n", domain, name, bits,
           first_number.cpu, first_number.wall);
    printf("# first_owned_call,%s,%s,%zu,2,%.12g,%.12g\n", domain, name, bits,
           first_reference.cpu, first_reference.wall);
    printf("# reference_kind,%s,%s,%zu,%s-%s\n", domain, name, bits, complex_value ? "MPC" : "MPFR",
           complex_value && hyperbolic ? "paired-calls" : "combined-call");
    bool available = established_available(&f);
    if (!available)
        printf("# engine_unavailable,%s,%s,%zu,1\n", domain, name, bits);
    bench_measurements_t observations;
    unsigned enabled = available ? 15 : 13;
    if (!bench_measure(run, &f, enabled, minimum, &observations))
        abort();
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample) {
        for (unsigned offset = 0; offset < BENCH_MEASURE_ENGINES; ++offset) {
            unsigned engine = (sample + offset) % BENCH_MEASURE_ENGINES;
            if (!(enabled & (1u << engine)))
                continue;
            printf("sample,%s,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", domain, name, bits, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample],
                   observations.wall[engine][sample]);
        }
    }
    double cpu[BENCH_MEASURE_ENGINES];
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
        cpu[engine] = bench_measure_median(observations.cpu[engine]);
    printf("median,%s,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", domain, name, bits,
           cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
    fflush(stdout);
    num_destroy(&f.current);
    legacy_num_destroy(&f.established);
    mpfr_clears(f.real, f.real_outputs[0], f.real_outputs[1], (mpfr_ptr)0);
    mpc_clear(f.point);
    mpc_clear(f.complex_outputs[0]);
    mpc_clear(f.complex_outputs[1]);
}

int main(int argc, char **argv)
{
    if (argc > 4)
        return 2;
    size_t operation = 2, precision = 256, variant = 3;
    size_t *arguments[] = {&operation, &precision, &variant};
    for (int i = 1; i < argc; ++i) {
        char *end;
        unsigned long value = strtoul(argv[i], &end, 10);
        if (!*argv[i] || *end)
            return 2;
        *arguments[i - 1] = value;
    }
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) * .001 : .005;
    if (operation > 2 || variant >= 6 || !isfinite(minimum) || minimum <= 0 || minimum > 1 ||
        num_set_default_prec_bits(precision))
        return 2;
    for (unsigned family = 0; family < 2; ++family)
        if (operation == 2 || operation == family)
            for (unsigned domain = 0; domain < 2; ++domain)
                measure(family != 0, domain != 0, precision, variant, minimum);
    mpfr_free_cache();
    return 0;
}
