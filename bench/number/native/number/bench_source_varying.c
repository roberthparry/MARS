/**
 * @file bench_source_varying.c
 * @brief Source-varying, complete-lifetime exponential and zeta timing with independent references.
 *
 * Sixteen exact dyadic arguments are captured outside timing at the same physical precision. Each
 * measured repetition visits the complete argument set, avoiding repeated-final-argument measurements
 * while allowing source-independent constants to remain warm. This is not a
 * process-cold measurement. Two wider established evaluations must agree after target rounding;
 * direct MPFR checks every exponential input and zeta inputs through1024 bits. No reference setup is timed.
 */
#include <errno.h>
#include <math.h>
#include <mpfr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

enum { INPUT_COUNT = 16 };

typedef struct {
    const char *name;
    number_t (*current)(number_t);
    legacy_number_t (*established)(legacy_number_t);
    int (*native)(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t);
    size_t native_limit;
    size_t precision_limit;
} operation_t;

static const operation_t operations[] = {
    {"exp",   num_exp,   legacy_num_exp,   mpfr_exp,   32768, 32768},
    {"zeta",  num_zeta,  legacy_num_zeta,  mpfr_zeta,   1024,  6656},
};
static const operation_t *operation;
static bool negate_input;

typedef struct {
    number_t current[INPUT_COUNT];
    legacy_number_t established[INPUT_COUNT];
} fixture_t;

static volatile uintptr_t sink;

static bool current_to_mpfr(number_t value, mpfr_ptr output)
{
    char *text = num_to_c_string(value);
    bool ok = text && !mpfr_set_str(output, text, 10, MPFR_RNDN);
    free(text);
    return ok;
}

static char *decimal(mpfr_srcptr input, size_t bits)
{
    char *text = NULL;
    if (mpfr_asprintf(&text, "%.*Re", (int)(bits * .3010299956639812) + 16, input) < 0)
        abort();
    return text;
}

static legacy_number_t captured_number(mpfr_srcptr input, size_t bits)
{
    char *text = decimal(input, bits);
    if (legacy_num_set_default_prec_bits(bits))
        abort();
    legacy_number_t value = legacy_num_create_from_string(text);
    mpfr_free_str(text);
    if (!legacy_num_is_finite(value) || legacy_num_set_prec_bits(&value, bits) || legacy_num_get_effective_prec_bits(value) != bits)
        abort();
    return value;
}

static bool reference(mpfr_srcptr input, size_t bits, mpfr_ptr output)
{
    mpfr_t wide[2], rounded[2];
    bool ok = true;
    for (unsigned i = 0; i < 2; ++i) {
        size_t guard = bits + 256 * (i + 1);
        mpfr_init2(wide[i], guard);
        mpfr_init2(rounded[i], bits);
        mpfr_set(wide[i], input, MPFR_RNDN);
        legacy_number_t source = captured_number(wide[i], guard), result = operation->established(source);
        ok = ok && legacy_num_is_finite(result) && bench_number_to_mpfr(result, wide[i]);
        mpfr_set(rounded[i], wide[i], MPFR_RNDN);
        legacy_num_destroy(&source);
        legacy_num_destroy(&result);
    }
    ok = ok && mpfr_equal_p(rounded[0], rounded[1]);
    if (ok && bits <= operation->native_limit) {
        operation->native(output, input, MPFR_RNDN);
        ok = mpfr_equal_p(output, rounded[0]);
    }
    if (ok)
        mpfr_set(output, rounded[0], MPFR_RNDN);
    for (unsigned i = 0; i < 2; ++i) {
        mpfr_clear(wide[i]);
        mpfr_clear(rounded[i]);
    }
    return ok;
}

static bool prepare(fixture_t *fixture, size_t bits, bool dense)
{
    mpfr_t expected, observed, source;
    mpfr_inits2(bits, expected, observed, source, (mpfr_ptr)0);
    bool ok = true;
    for (unsigned i = 0; i < INPUT_COUNT && ok; ++i) {
        double input = (128.0 + i) / 1024.0;
        if (dense) {
            mpfr_set_ui(source, 103 * 1024 + i * 43, MPFR_RNDN);
            mpfr_div_ui(source, source, 43 * 1024, MPFR_RNDN);
        } else
            mpfr_set_d(source, input, MPFR_RNDN);
        if (negate_input) {
            input = -input;
            mpfr_neg(source, source, MPFR_RNDN);
        }
        if (num_set_default_prec_bits(bits))
            abort();
        if (dense) {
            char *text = decimal(source, bits);
            fixture->current[i] = num_create_from_string(text);
            mpfr_free_str(text);
        } else
            fixture->current[i] = num_create_from_double(input);
        fixture->established[i] = captured_number(source, bits);
        ok = num_get_effective_prec_bits(fixture->current[i]) == bits &&
             current_to_mpfr(fixture->current[i], observed) && mpfr_equal_p(source, observed) &&
             bench_number_to_mpfr(fixture->established[i], observed) && mpfr_equal_p(source, observed) &&
             reference(source, bits, expected);
        if (legacy_num_set_default_prec_bits(bits))
            abort();
        number_t current = operation->current(fixture->current[i]);
        legacy_number_t established = operation->established(fixture->established[i]);
        ok = ok && num_is_valid(current) && num_get_effective_prec_bits(current) == bits &&
             current_to_mpfr(current, observed) && mpfr_equal_p(expected, observed) &&
             legacy_num_is_finite(established) && legacy_num_get_effective_prec_bits(established) == bits &&
             bench_number_to_mpfr(established, observed) && mpfr_equal_p(expected, observed);
        num_destroy(&current);
        legacy_num_destroy(&established);
        printf("# accuracy,%zu,%u,%a,%s\n", bits, i, mpfr_get_d(source, MPFR_RNDN), ok ? "pass" : "FAIL");
        fflush(stdout);
    }
    mpfr_clears(expected, observed, source, (mpfr_ptr)0);
    return ok;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t repeat = 0; repeat < repetitions; ++repeat) {
        for (unsigned i = 0; i < INPUT_COUNT; ++i) {
            if (!engine) {
                number_t result = operation->current(fixture->current[i]);
                if (!num_is_valid(result))
                    abort();
                sink ^= result.storage[0];
                num_destroy(&result);
            } else {
                legacy_number_t result = operation->established(fixture->established[i]);
                if (!legacy_num_is_finite(result))
                    abort();
                legacy_num_destroy(&result);
            }
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 3 && (argc != 4 || strcmp(argv[3], "--dense")))
        return 2;
    char *end = NULL;
    errno = 0;
    unsigned long selected = strtoul(argv[1], &end, 10);
    if (errno || !*argv[1] || !end || *end || selected >= sizeof(operations) / sizeof(*operations)) return 2;
    operation = operations + selected;
    unsigned long bits = strtoul(argv[2], &end, 10);
    if (errno || !*argv[2] || !end || *end || bits < 53 || bits > operation->precision_limit)
        return 2;
    const char *negative = getenv("NUMBER_BENCH_NEGATE_INPUT");
    if (negative) {
        if (!strcmp(negative, "1")) negate_input = true;
        else if (strcmp(negative, "0")) return 2;
    }
    fixture_t fixture = {0};
    printf("# source_kind,%s\n", argc == 4 ? "full-width-dyadic" : "short-dyadic");
    printf("# input_direction,%s\n", negate_input ? "negative" : "positive");
    puts("# established_source_storage,MPFR-at-matched-physical-precision");
    bool ok = prepare(&fixture, bits, argc == 4);
    bench_measurements_t observations;
    if (ok)
        ok = bench_measure(run, &fixture, 3, .05, &observations);
    double cpu[2] = {NAN, NAN}, wall[2] = {NAN, NAN};
    unsigned cpu_flags[2] = {0}, wall_flags[2] = {0};
    for (unsigned engine = 0; engine < 2 && ok; ++engine) {
        ok = bench_measure_audit(observations.cpu[engine], cpu + engine, cpu_flags + engine) &&
             bench_measure_audit(observations.wall[engine], wall + engine, wall_flags + engine);
    }
    if (ok) {
        puts("# source-varying-warm-constants,16-arguments-per-complete-cycle");
        printf("# reference,widened-Number-agreement;direct-MPFR-through-%zu-bits\n", operation->native_limit);
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample) {
            for (unsigned engine = 0; engine < 2; ++engine) {
                printf("sample,real,%s,%lu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", operation->name, bits, engine, sample,
                       observations.repetitions[engine] * INPUT_COUNT,
                       observations.cpu[engine][sample] / INPUT_COUNT,
                       observations.wall[engine][sample] / INPUT_COUNT,
                       !!(cpu_flags[engine] & (1u << sample)), !!(wall_flags[engine] & (1u << sample)));
            }
        }
        printf("# engine_unavailable,real,%s,%lu,2\n", operation->name, bits);
        printf("# engine_unavailable,real,%s,%lu,3\n", operation->name, bits);
        printf("median,real,%s,%lu,%.12g,%.12g,nan,nan,%.6f,nan,nan\n", operation->name, bits,
               cpu[0] / INPUT_COUNT, cpu[1] / INPUT_COUNT, cpu[0] / cpu[1]);
        printf("median_wall,real,%s,%lu,%.12g,%.12g,nan,nan,%.6f,nan,nan\n", operation->name, bits,
               wall[0] / INPUT_COUNT, wall[1] / INPUT_COUNT, wall[0] / wall[1]);
    }
    for (unsigned i = 0; i < INPUT_COUNT; ++i) {
        num_destroy(fixture.current + i);
        legacy_num_destroy(fixture.established + i);
    }
    return ok ? 0 : 1;
}
