/**
 * @file bench_bessel.c
 * @brief Original-input owning cylinder timings against Number and eligible direct MPFR J/Y calls.
 *
 * Independent widened references qualify candidate and established outputs before timing. Number2
 * and Number release every returned owner inside their batches; direct MPFR has separately reported
 * reused and owning destinations. Original source identity and precision are verified outside timing.
 */
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number-t.h"
#include "number2-t.h"
#include "test_numeric_reference.h"
#include "bessel_reference.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER2_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    bessel_fixture_t input;
    number_t order;
    number_t argument;
    mpfr_t x;
    mpfr_t output;
    long index;
    int (*evaluate_mpfr)(mpfr_ptr, long, mpfr_srcptr, mpfr_rnd_t);
    bool mpfr_eligible;
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL Bessel benchmark: %s\n", message); abort(); }
}

static bool capture(number2_t value, mpc_ptr output)
{
    number2_t real = num2_real_part(value), imaginary = num2_imag_part(value);
    bool ok = test_num2_real_to_mpfr(real, mpc_realref(output)) &&
              test_num2_real_to_mpfr(imaginary, mpc_imagref(output));
    num2_destroy(&real); num2_destroy(&imaginary);
    return ok;
}

static number2_t evaluate(const bessel_fixture_t *fixture)
{
    static number2_t (*const functions[])(const number2_t, const number2_t) = {
        [0] = num2_bessel_J,
        [1] = num2_bessel_I,
        [2] = num2_struve_H,
        [3] = num2_struve_L,
        [4] = num2_bessel_Y,
        [5] = num2_bessel_K,
    };
    return functions[fixture->family](fixture->order, fixture->argument);
}

static number_t established(const fixture_t *fixture)
{
    static number_t (*const functions[])(const number_t, const number_t) = {
        [0] = num_bessel_J,
        [1] = num_bessel_I,
        [2] = num_struve_H,
        [3] = num_struve_L,
        [4] = num_bessel_Y,
        [5] = num_bessel_K,
    };
    return functions[fixture->input.family](fixture->order, fixture->argument);
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine == 0) {
            number2_t result = evaluate(&fixture->input);
            num2_destroy(&result);
        } else if (engine == 1) {
            number_t result = established(fixture);
            num_destroy(&result);
        } else if (engine == 2) {
            fixture->evaluate_mpfr(fixture->output, fixture->index, fixture->x, MPFR_RNDN);
        } else {
            mpfr_t result;
            mpfr_init2(result, fixture->input.precision);
            fixture->evaluate_mpfr(result, fixture->index, fixture->x, MPFR_RNDN);
            mpfr_clear(result);
        }
    }
}

/* Validate independent result rounding, then retain every rotating CPU/wall observation and its flags. */
int main(int argc, char **argv)
{
    require(argc == 2, "usage: bench_bessel CASE_ID");
    fixture_t fixture = {0};
    unsigned id = (unsigned)strtoul(argv[1], NULL, 10);
    require(test_bessel_fixture_load(id, &fixture.input) && !fixture.input.domain_error, "persistent admissible input");
    fixture.evaluate_mpfr = fixture.input.family == 4 ? mpfr_yn : mpfr_jn;
    size_t precision = fixture.input.precision;
    mpc_t expected, wider, actual;
    mpc_init2(expected, precision); mpc_init2(wider, precision); mpc_init2(actual, precision);
    bool (*reference_function)(number2_t, number2_t, bool, size_t, mpc_ptr) =
        fixture.input.family >= 4 ? test_bessel_second_reference :
        fixture.input.struve ? test_struve_reference : test_bessel_reference;
    require(reference_function(fixture.input.order, fixture.input.argument, fixture.input.modified, 256, expected) &&
            reference_function(fixture.input.order, fixture.input.argument, fixture.input.modified, 512, wider) &&
            !mpc_cmp(expected, wider), "independently widened final rounding");
    number2_t candidate = evaluate(&fixture.input);
    require(num2_is_valid(candidate) && capture(candidate, actual) && !mpc_cmp(expected, actual), "native answer");
    size_t native_precision = num2_get_prec_bits(candidate);
    number2_t imaginary_order = num2_imag_part(fixture.input.order);
    number2_t imaginary_argument = num2_imag_part(fixture.input.argument);
    bool source_compatible = bench_number_try_from_num2(fixture.input.order, precision,
                                                       fixture.input.order_cartesian, &fixture.order) &&
                             bench_number_try_from_num2(fixture.input.argument, precision,
                                                       fixture.input.argument_cartesian, &fixture.argument);
    number_t reference = source_compatible ? established(&fixture) : (number_t){0};
    size_t reference_precision = num_get_prec_bits(reference);
    bool precision_equal = bench_result_precision_equal(candidate, reference, precision);
    bool compatible = source_compatible && num_is_finite(reference) &&
                      bench_number_to_mpc(reference, actual) && !mpc_cmp(expected, actual);
    num2_destroy(&candidate); num_destroy(&reference);
    number2_t real_order = num2_real_part(fixture.input.order), real_argument = num2_real_part(fixture.input.argument);
    fixture.mpfr_eligible = (fixture.input.family == 0 || fixture.input.family == 4) && num2_is_zero(imaginary_order) &&
                            num2_is_zero(imaginary_argument) && num2_to_long(real_order, &fixture.index);
    if (fixture.input.family == 4 && num2_sign(real_argument) <= 0) fixture.mpfr_eligible = false;
    mpfr_init2(fixture.x, precision); mpfr_init2(fixture.output, precision);
    if (fixture.mpfr_eligible) {
        mpfr_t upper;
        mpfr_init2(upper, precision);
        require(test_num2_real_enclose_mpfr(real_argument, fixture.x, upper), "complete MPFR argument capture");
        fixture.mpfr_eligible = !mpfr_cmp(fixture.x, upper);
        mpfr_clear(upper);
        if (fixture.mpfr_eligible) {
            fixture.evaluate_mpfr(fixture.output, fixture.index, fixture.x, MPFR_RNDN);
            require(!mpfr_cmp(fixture.output, mpc_realref(expected)) && mpfr_zero_p(mpc_imagref(expected)),
                    "identical direct MPFR J/Y result");
        }
    }
    num2_destroy(&real_order); num2_destroy(&real_argument);
    num2_destroy(&imaginary_order); num2_destroy(&imaginary_argument);
    static const char *names[] = {
        [0] = "bessel_J",
        [1] = "bessel_I",
        [2] = "struve_H",
        [3] = "struve_L",
        [4] = "bessel_Y",
        [5] = "bessel_K",
    };
    const char *name = names[fixture.input.family];
    printf("# input,%s,%zu,%u\n# reference_source_equivalent,%u\n# reference_equivalent,%u\n"
           "# native_result_precision,%zu\n# reference_result_precision,%zu\n# result_precision_equivalent,%u\n",
           name, precision, id, source_compatible, compatible, native_precision, reference_precision, precision_equal);
    unsigned enabled = 1u | (compatible ? 2u : 0u) | (fixture.mpfr_eligible ? 12u : 0u);
    bench_measurements_t observations;
    require(bench_measure(run, &fixture, enabled, .05, &observations), "sequential complete-lifetime timings");
    double cpu[4] = {0}, wall[4] = {0};
    for (unsigned engine = 0; engine < 4; ++engine) {
        if (!(enabled & (1u << engine))) continue;
        unsigned cf, wf;
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cf) &&
                bench_measure_audit(observations.wall[engine], wall + engine, &wf), "immutable per-clock audit");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,%s,%zu,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", name, precision, id, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                   (cf >> sample) & 1u, (wf >> sample) & 1u);
    }
    bool failed = false;
    static const char *labels[] = {
        [0] = NULL,
        [1] = "comparison",
        [2] = "comparison_mpfr_reused",
        [3] = "comparison_mpfr_owning",
    };
    for (unsigned engine = 1; engine < 4; ++engine) {
        if (!(enabled & (1u << engine))) continue;
        if (engine == 1) {
            printf("comparison_api,%s,%zu,%u,%.12g,%.12g,%.6f\n", name, precision, id,
                   cpu[0], cpu[engine], cpu[0] / cpu[engine]);
            printf("comparison_api_wall,%s,%zu,%u,%.12g,%.12g,%.6f\n", name, precision, id,
                   wall[0], wall[engine], wall[0] / wall[engine]);
            failed |= cpu[0] > 1.01 * cpu[engine];
            if (!precision_equal) continue;
        }
        printf("%s,%s,%zu,%u,%.12g,%.12g,%.6f\n", labels[engine], name, precision, id,
               cpu[0], cpu[engine], cpu[0] / cpu[engine]);
        printf("%s_wall,%s,%zu,%u,%.12g,%.12g,%.6f\n", labels[engine], name, precision, id,
               wall[0], wall[engine], wall[0] / wall[engine]);
        failed |= cpu[0] > 1.01 * cpu[engine];
    }
    num2_destroy(&fixture.input.order); num2_destroy(&fixture.input.argument);
    num_destroy(&fixture.order); num_destroy(&fixture.argument);
    mpc_clear(expected); mpc_clear(wider); mpc_clear(actual);
    mpfr_clear(fixture.x); mpfr_clear(fixture.output); mpfr_free_cache();
    return failed;
}
