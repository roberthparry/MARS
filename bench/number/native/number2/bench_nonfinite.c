/**
 * @file bench_nonfinite.c
 * @brief Owning non-finite elementary comparisons with independently matched reference components.
 *
 * Scalar and real-axis Cartesian sources retain the same physical precision in every engine. Real-domain
 * continuations select MPC explicitly; ordinary real limits select MPFR. Component classifications,
 * complete finite significands, signs and physical precision are checked outside timing. Every raw CPU
 * and wall observation and its independent outlier flag survives. No reference engine supplies a result
 * to Number2 and no allocation interception or memory-analysis runtime is used.
 * NUMBER2_BENCH_MIN_MS selects a calibration floor from1 through1000 milliseconds; the default is5.
 */
#include <errno.h>
#include <gmp.h>
#include <math.h>
#include <mpc.h>
#include <mpfr.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    const char *name;
    number2_t (*candidate)(number2_t);
    int (*real)(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t);
    int (*cartesian)(mpc_ptr, mpc_srcptr, mpc_rnd_t);
    bool negative_continuation;
    bool infinite_continuation;
} operation_t;

static const operation_t operations[] = {
    {"exp", num2_exp, mpfr_exp, mpc_exp, false, false},
    {"log", num2_log, mpfr_log, mpc_log, true, false},
    {"sin", num2_sin, mpfr_sin, mpc_sin, false, false},
    {"asin", num2_asin, mpfr_asin, mpc_asin, false, true},
    {"sqrt", num2_sqrt, mpfr_sqrt, mpc_sqrt, true, false}
};

typedef struct {
    const operation_t *operation;
    number2_t input;
    size_t precision;
    bool cartesian;
    mpfr_t real, real_result;
    mpc_t complex, complex_result;
} fixture_t;

static volatile uintptr_t sink;

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t repetition = 0; repetition < repetitions; ++repetition) {
        if (!engine) {
            number2_t answer = fixture->operation->candidate(fixture->input);
            if (!num2_is_valid(answer)) abort();
            sink ^= answer.storage[0];
            num2_destroy(&answer);
        } else if (fixture->cartesian) {
            if (engine == 2) {
                mpc_t answer;
                mpc_init2(answer, fixture->precision);
                fixture->operation->cartesian(answer, fixture->complex, MPC_RNDNN);
                mpc_clear(answer);
            } else fixture->operation->cartesian(fixture->complex_result, fixture->complex, MPC_RNDNN);
        } else {
            if (engine == 2) {
                mpfr_t answer;
                mpfr_init2(answer, fixture->precision);
                fixture->operation->real(answer, fixture->real, MPFR_RNDN);
                mpfr_clear(answer);
            } else fixture->operation->real(fixture->real_result, fixture->real, MPFR_RNDN);
        }
    }
}

static bool matches_component(number2_t component, mpfr_srcptr expected, size_t precision)
{
    if (!num2_is_valid(component) || num2_is_nan(component) != !!mpfr_nan_p(expected) ||
        num2_is_inf(component) != !!mpfr_inf_p(expected)) return false;
    if (!num2_is_exact(component) && num2_get_prec_bits(component) != precision) return false;
    if (mpfr_nan_p(expected)) return true;
    if (mpfr_inf_p(expected) || mpfr_zero_p(expected))
        return !!signbit(num2_to_double(component)) == !!mpfr_signbit(expected);
    mpq_t exact;
    mpfr_t observed;
    mpq_init(exact); mpfr_init2(observed, precision);
    bool ok = test_num2_to_q(component, exact);
    if (ok) {
        mpfr_set_q(observed, exact, MPFR_RNDN);
        ok = mpfr_equal_p(observed, expected);
    }
    mpq_clear(exact); mpfr_clear(observed);
    return ok;
}

static bool matches(fixture_t *fixture)
{
    number2_t answer = fixture->operation->candidate(fixture->input);
    if (!num2_is_valid(answer)) return false;
    if (fixture->cartesian)
        fixture->operation->cartesian(fixture->complex_result, fixture->complex, MPC_RNDNN);
    else {
        fixture->operation->real(fixture->real_result, fixture->real, MPFR_RNDN);
        mpfr_set(mpc_realref(fixture->complex_result), fixture->real_result, MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(fixture->complex_result), 1);
    }
    number2_t real = num2_real_part(answer), imaginary = num2_imag_part(answer);
    bool ok = matches_component(real, mpc_realref(fixture->complex_result), fixture->precision) &&
              matches_component(imaginary, mpc_imagref(fixture->complex_result), fixture->precision);
    num2_destroy(&real); num2_destroy(&imaginary); num2_destroy(&answer);
    return ok;
}

/* Case identity directly indexes operation, representation and non-finite source without a catalogue scan. */
int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    unsigned identity = (unsigned)strtoul(argv[1], NULL, 10);
    size_t precision = (size_t)strtoull(argv[2], NULL, 10);
    unsigned operation = identity / 6, shape = identity % 6 / 3, source = identity % 3;
    if (operation >= sizeof(operations) / sizeof(*operations) || precision > 8192 ||
        num2_set_default_prec_bits(precision)) return 2;
    double minimum = .005;
    const char *duration = getenv("NUMBER2_BENCH_MIN_MS");
    if (duration) {
        char *end;
        double milliseconds = strtod(duration, &end);
        if (!*duration || *end || !isfinite(milliseconds) || milliseconds < 1 || milliseconds > 1000)
            return 2;
        minimum = milliseconds / 1000;
    }
    static const double inputs[] = {NAN, INFINITY, -INFINITY};
    double value = inputs[source];
    const operation_t *selected = operations + operation;
    bool continuation = (selected->negative_continuation && value < 0) ||
                        (selected->infinite_continuation && isinf(value));
    fixture_t fixture = {.operation = selected, .precision = precision, .cartesian = shape || continuation};
    fixture.input = shape ? num2_create_from_qcomplex((qcomplex_t){{value, 0}, {0, 0}}) :
                            num2_create_from_double(value);
    mpfr_init2(fixture.real, precision); mpfr_init2(fixture.real_result, precision);
    mpc_init2(fixture.complex, precision); mpc_init2(fixture.complex_result, precision);
    mpfr_set_d(fixture.real, value, MPFR_RNDN);
    mpc_set_d_d(fixture.complex, value, 0, MPC_RNDNN);
    bool matched = num2_get_prec_bits(fixture.input) == precision && matches(&fixture);
    printf("# matched,%u,%s,%zu,source=%u,shape=%u,reference=%s,matched=%u\n", identity, selected->name,
           precision, source, shape, fixture.cartesian ? "MPC" : "MPFR", matched);
    if (!matched) return 1;
    bench_measurements_t observations;
    if (!bench_measure(run, &fixture, 13, minimum, &observations)) return 1;
    double cpu[BENCH_MEASURE_ENGINES] = {0}, wall[BENCH_MEASURE_ENGINES] = {0};
    unsigned cpu_flags[BENCH_MEASURE_ENGINES] = {0}, wall_flags[BENCH_MEASURE_ENGINES] = {0};
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine) {
        if (engine == 1) continue;
        if (!bench_measure_audit(observations.cpu[engine], cpu + engine, cpu_flags + engine) ||
            !bench_measure_audit(observations.wall[engine], wall + engine, wall_flags + engine)) return 1;
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,%u,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", identity, precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                   !!(cpu_flags[engine] & (1u << sample)), !!(wall_flags[engine] & (1u << sample)));
    }
    printf("ratio,%u,%zu,%.9g,%.9g,%.9g,%.9g\n", identity, precision,
           cpu[0] / cpu[2], wall[0] / wall[2], cpu[0] / cpu[3], wall[0] / wall[3]);
    num2_destroy(&fixture.input);
    mpfr_clear(fixture.real); mpfr_clear(fixture.real_result);
    mpc_clear(fixture.complex); mpc_clear(fixture.complex_result);
    return 0;
}
