/**
 * @file bench_numf.c
 * @brief Paired complete-lifetime timings for finite binary-floating construction and basic arithmetic.
 *
 * Inputs are exact integer words times a binary exponent. Independent reference rounding is checked
 * before and after nine rotating CPU/wall samples. The owning comparison constructs and releases each
 * result; a third engine separately measures ordinary MPFR destination reuse. The latter has a different
 * lifetime contract and is labelled as a diagnostic, never a like-for-like owning result. Source integers
 * are prepared outside timing. Raw scheduling observations and all samples are retained. This measures
 * private numf by default; NUMBER2_BENCH_API=public separately times the complete owning number2 API.
 * Arithmetic and binary64-input modes retain the same exact inputs and independently checked outputs.
 * Public binary64-input cases also match the reference operands' precision metadata to the public owners;
 * the optional precision argument selects each result budget rather than always selecting 106 bits.
 * Three selectable operand
 * sets preserve the historical fixture and add independent high digits; their input-case identifier is
 * recorded with the raw samples. No source preparation is included in any engine's timed result lifetime.
 */
#include <gmp.h>
#include <float.h>
#include <math.h>
#include <mpfr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

#include "number2-t.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "bench_reference.h"

static volatile size_t checksum;
static double minimum = .025;
static size_t wanted_precision, measured_cases;
static unsigned input_case;
static bool public_api;
static size_t passing_gates[2];

typedef struct {
    const uint64_t *words;
    size_t count;
    mpz_srcptr source;
    int64_t scale;
    size_t precision;
    numf_operation_t operation;
    bool square_root;
    numf_t *left;
    numf_t *right;
    number2_t public_left;
    number2_t public_right;
    mpfr_t reference_left;
    mpfr_t reference_right;
} workload_t;

static int (*const reference_operations[NUMF_OPERATION_COUNT])(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t) = {
    mpfr_add, mpfr_sub, mpfr_mul, mpfr_div
};

static const char *const names[NUMF_OPERATION_COUNT] = {"add", "subtract", "multiply", "divide"};

static number2_t (*const public_operations[NUMF_OPERATION_COUNT])(number2_t, number2_t) = {
    num2_add, num2_sub, num2_mul, num2_div
};

static void require(bool ok)
{
    if (!ok) {
        fputs("Finite floating benchmark correctness/allocation failure\n", stderr);
        exit(1);
    }
}

static double seconds(clockid_t clock)
{
    struct timespec value;
    require(!clock_gettime(clock, &value));
    return value.tv_sec + value.tv_nsec * 1e-9;
}

static int compare(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static void run(unsigned engine, const workload_t *input, size_t repeats)
{
    mpfr_t reused;
    if (engine == 2)
        mpfr_init2(reused, input->precision);
    for (size_t i = 0; i < repeats; ++i) {
        if (!engine && public_api) {
            number2_t value = public_operations[input->operation](input->public_left, input->public_right);
            require(num2_is_valid(value));
            checksum ^= value.storage[0];
            num2_destroy(&value);
        } else if (!engine) {
            numf_t *value = input->square_root ? numf_sqrt(input->left, input->precision) :
                input->operation == NUMF_OPERATION_COUNT ?
                numf_from_words(input->words, input->count, input->scale, false, input->precision) :
                numf_binary(input->left, input->right, input->operation, input->precision);
            require(value != NULL);
            checksum += numf_precision(value);
            numf_free(value);
        } else {
            mpfr_t owned;
            if (engine == 1)
                mpfr_init2(owned, input->precision);
            mpfr_ptr value = engine == 1 ? owned : reused;
            if (input->square_root)
                mpfr_sqrt(value, input->reference_left, MPFR_RNDN);
            else if (input->operation == NUMF_OPERATION_COUNT)
                mpfr_set_z_2exp(value, input->source, input->scale, MPFR_RNDN);
            else
                reference_operations[input->operation](value, input->reference_left, input->reference_right, MPFR_RNDN);
            checksum += mpfr_get_prec(value);
            if (engine == 1)
                mpfr_clear(value);
        }
    }
    if (engine == 2)
        mpfr_clear(reused);
}

static void verify(const workload_t *input)
{
    numf_t *value = input->square_root ? numf_sqrt(input->left, input->precision) :
        input->operation == NUMF_OPERATION_COUNT ?
        numf_from_words(input->words, input->count, input->scale, false, input->precision) :
        numf_binary(input->left, input->right, input->operation, input->precision);
    numf_view_t view;
    require(value && numf_borrow(value, &view));
    number2_t public_value = {0};
    if (public_api) {
        public_value = public_operations[input->operation](input->public_left, input->public_right);
        require(num2_is_valid(public_value));
        numr_t real = num2_real_borrow(public_value);
        require(numr_borrow_float(&real, &view) && view.precision == input->precision);
    }
    mpz_t integer;
    mpz_init(integer);
    mpz_import(integer, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
    mpfr_t actual, expected;
    mpfr_init2(actual, input->precision);
    mpfr_init2(expected, input->precision);
    mpfr_set_z_2exp(actual, integer, view.scale, MPFR_RNDN);
    if (view.negative)
        mpfr_neg(actual, actual, MPFR_RNDN);
    if (input->square_root)
        mpfr_sqrt(expected, input->reference_left, MPFR_RNDN);
    else if (input->operation == NUMF_OPERATION_COUNT)
        mpfr_set_z_2exp(expected, input->source, input->scale, MPFR_RNDN);
    else
        reference_operations[input->operation](expected, input->reference_left, input->reference_right, MPFR_RNDN);
    require(mpfr_equal_p(actual, expected));
    mpfr_clears(actual, expected, (mpfr_ptr)0);
    mpz_clear(integer);
    numf_free(value);
    num2_destroy(&public_value);
}

static void reference_from_owner(mpfr_ptr result, const numf_t *value)
{
    numf_view_t view;
    require(numf_borrow(value, &view));
    mpz_t integer;
    mpz_init(integer);
    mpz_import(integer, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
    if (view.negative)
        mpz_neg(integer, integer);
    mpfr_set_z_2exp(result, integer, view.scale, MPFR_RNDN);
    mpz_clear(integer);
}

static void measure(size_t precision, int64_t scale, numf_operation_t operation, bool quick, bool square_root)
{
    if (wanted_precision && precision != wanted_precision)
        return;
    ++measured_cases;
    size_t count = (precision + 32 + 63) / 64;
    uint64_t *words = malloc(count * sizeof(*words));
    require(words != NULL);
    for (size_t i = 0; i < count; ++i)
        words[i] = UINT64_C(0x9e3779b97f4a7c15) * (i + 1) ^ UINT64_C(0x16ab891c750dfe31);
    words[count - 1] |= UINT64_C(1) << 63;
    mpz_t source;
    mpz_init(source);
    mpz_import(source, count, -1, sizeof(uint64_t), 0, 0, words);
    workload_t input = {.words = words, .count = count, .source = source, .scale = scale,
                         .precision = precision, .operation = operation, .square_root = square_root};
    size_t input_precision = quick && !public_api ? 53 : precision;
    mpfr_inits2(input_precision, input.reference_left, input.reference_right, (mpfr_ptr)0);
    static const uint64_t quick_words[3][2] = {
        {UINT64_C(0x1371982acef701), UINT64_C(0x1a362773da1be5)},
        {UINT64_C(0x1f9a653d25b379), UINT64_C(0x103d9c48ebf3a7)},
        {UINT64_C(0x14b8f21dce6975), UINT64_C(0x1e37b4c5a902df)},
    };
    const uint64_t quick_left = quick_words[input_case][0], quick_right = quick_words[input_case][1];
    if (operation != NUMF_OPERATION_COUNT || square_root) {
        input.left = quick ? numf_from_words(&quick_left, 1, -51, false, 53) :
                             numf_from_words(words, count, -(int64_t)precision, false, precision);
        words[0] ^= UINT64_C(0x192a19005bca5871);
        if (input_case)
            words[count - 1] ^= input_case == 1 ? UINT64_C(0x3195e724c1a67bd3) : UINT64_C(0x5a6d01872cf34b95);
        if (input_case == 2 && count > 1)
            words[count / 2] ^= UINT64_C(0x0dc49eb7285a13f6);
        input.right = quick ? numf_from_words(&quick_right, 1, -52, false, 53) :
                              numf_from_words(words, count, 1 - (int64_t)precision, false, precision);
        require(input.left && input.right);
        reference_from_owner(input.reference_left, input.left);
        reference_from_owner(input.reference_right, input.right);
    }
    if (public_api) {
        input.public_left = num2_float_publish(numf_with_precision(input.left, precision));
        input.public_right = num2_float_publish(numf_with_precision(input.right, precision));
        require(num2_is_valid(input.public_left) && num2_is_valid(input.public_right));
    }
    const char *name = square_root ? "sqrt" : operation != NUMF_OPERATION_COUNT ? names[operation] :
                         scale ? "construct_wide_exponent" : "construct_ordinary";
    char label[64];
    snprintf(label, sizeof(label), "%s%s", name, quick ? "_binary64_inputs" : "");
    verify(&input);
    size_t repeats[3] = {1, 1, 1};
    for (unsigned engine = 0; engine < 3; ++engine) {
        for (;;) {
            double start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            run(engine, &input, repeats[engine]);
            if (seconds(CLOCK_PROCESS_CPUTIME_ID) - start >= minimum)
                break;
            repeats[engine] *= 2;
        }
    }
    double cpu[3][9], wall[3][9];
    for (unsigned sample = 0; sample < 9; ++sample) {
        for (unsigned order = 0; order < 3; ++order) {
            unsigned engine = (sample + order) % 3;
            struct rusage before, after;
            require(!getrusage(RUSAGE_SELF, &before));
            double wc = seconds(CLOCK_MONOTONIC), cc = seconds(CLOCK_PROCESS_CPUTIME_ID);
            run(engine, &input, repeats[engine]);
            cpu[engine][sample] = (seconds(CLOCK_PROCESS_CPUTIME_ID) - cc) / repeats[engine];
            wall[engine][sample] = (seconds(CLOCK_MONOTONIC) - wc) / repeats[engine];
            require(!getrusage(RUSAGE_SELF, &after));
            printf("sample\t%s\t%zu\t%u\t%u\t%zu\t%.12g\t%.12g\t%ld\t%ld\n",
                   label, precision, engine, sample, repeats[engine],
                   cpu[engine][sample], wall[engine][sample], after.ru_nvcsw - before.ru_nvcsw,
                   after.ru_nivcsw - before.ru_nivcsw);
        }
    }
    for (unsigned engine = 0; engine < 3; ++engine) {
        qsort(cpu[engine], 9, sizeof(double), compare);
        qsort(wall[engine], 9, sizeof(double), compare);
    }
    printf("median\t%s\t%zu\t%.12g\t%.12g\t%.12g\t%.12g\t%.9g\t%.9g\t%.12g\t%.12g\t%.9g\t%.9g\n",
           label, precision, cpu[0][4], cpu[1][4], wall[0][4], wall[1][4],
           cpu[0][4] / cpu[1][4], wall[0][4] / wall[1][4], cpu[2][4], wall[2][4],
           cpu[0][4] / cpu[2][4], wall[0][4] / wall[2][4]);
    fflush(stdout);
    bool owning_pass = bench_reference_pass(cpu[0][4], cpu[1][4]);
    bool reused_pass = bench_reference_pass(cpu[0][4], cpu[2][4]);
    passing_gates[0] += owning_pass;
    passing_gates[1] += reused_pass;
    printf("time_gate\t%s\t%zu\t%.9g\t%.9g\t%s\t%s\n", label, precision,
           cpu[0][4] / cpu[1][4], cpu[0][4] / cpu[2][4], owning_pass ? "PASS" : "MISS", reused_pass ? "PASS" : "MISS");
    verify(&input);
    numf_free(input.left);
    numf_free(input.right);
    num2_destroy(&input.public_left);
    num2_destroy(&input.public_right);
    mpfr_clears(input.reference_left, input.reference_right, (mpfr_ptr)0);
    mpz_clear(source);
    free(words);
}

int main(int argc, char **argv)
{
    const char *api = getenv("NUMBER2_BENCH_API");
    if (api) {
        require(!strcmp(api, "public") || !strcmp(api, "private"));
        public_api = !strcmp(api, "public");
        require(!public_api || (argc >= 2 && (!strcmp(argv[1], "arithmetic") || !strcmp(argv[1], "qfloat"))));
    }
    const char *variant = getenv("NUMBER2_BENCH_INPUT_CASE");
    if (variant) {
        char *end;
        unsigned long parsed = strtoul(variant, &end, 10);
        require(*variant && !*end && parsed < 3);
        input_case = (unsigned)parsed;
    }
    require(bench_reference_pass(100.0, 100.0) && bench_reference_pass(101.0, 100.0));
    require(!bench_reference_pass(101.0001, 100.0) && !bench_reference_pass(0.0, 100.0));
    require(!bench_reference_pass(1.0, 0.0) && !bench_reference_pass(-1.0, 100.0));
    require(!bench_reference_pass(INFINITY, INFINITY) && !bench_reference_pass(NAN, 1.0));
    require(!bench_reference_pass(DBL_MAX, DBL_MAX / 2.0) && bench_reference_pass(DBL_MIN, DBL_MIN));
    const char *duration = getenv("NUMBER2_BENCH_MIN_MS");
    if (duration) {
        char *end;
        unsigned long milliseconds = strtoul(duration, &end, 10);
        require(*duration && !*end && milliseconds && milliseconds <= 1000);
        minimum = milliseconds / 1000.0;
    }
    const size_t precisions[] = {16, 53, 64, 96, 106, 107, 128, 256, 512, 1024, 4096, 6656};
    printf("# nine rotating samples; reference %s; calibration %.0f ms\n", mpfr_get_version(), minimum * 1000);
    printf("# input_case %u; historical digits=0, independent high digits=1/2\n", input_case);
    printf("# engine0=%s owning, engine1=MPFR owning, engine2=MPFR reused destination (different contract)\n",
           public_api ? "public number2" : "private numf");
    puts("# time_gate: CPU ratio <= 1.01; fields case bits owning_ratio reused_ratio owning_gate reused_gate");
    puts("# median fields: case bits numf_cpu mpfr_cpu numf_wall mpfr_wall owning_cpu_ratio owning_wall_ratio "
         "mpfr_reused_cpu mpfr_reused_wall reused_cpu_ratio reused_wall_ratio");
    require(argc <= 3 && (argc == 1 || !strcmp(argv[1], "arithmetic") ||
                          !strcmp(argv[1], "qfloat") || !strcmp(argv[1], "sqrt")));
    if (argc == 3) {
        char *end;
        wanted_precision = strtoul(argv[2], &end, 10);
        require(*argv[2] && !*end && num2_precision_valid(wanted_precision));
    }
    size_t precision_count = wanted_precision ? 1 : sizeof(precisions) / sizeof(*precisions);
    if (argc == 1) {
        for (unsigned shape = 0; shape < 2; ++shape)
            for (size_t i = 0; i < precision_count; ++i)
                measure(wanted_precision ? wanted_precision : precisions[i], shape ? 10000 : 0,
                        NUMF_OPERATION_COUNT, false, false);
    } else if (!strcmp(argv[1], "sqrt")) {
        for (size_t i = 0; i < precision_count; ++i)
            measure(wanted_precision ? wanted_precision : precisions[i], 0, NUMF_OPERATION_COUNT, false, true);
    } else {
        bool quick = !strcmp(argv[1], "qfloat");
        for (numf_operation_t operation = NUMF_ADD; operation < NUMF_OPERATION_COUNT; ++operation) {
            if (quick)
                measure(wanted_precision ? wanted_precision : 106, 0, operation, true, false);
            else
                for (size_t i = 0; i < precision_count; ++i)
                    measure(wanted_precision ? wanted_precision : precisions[i], 0, operation, false, false);
        }
    }
    require(measured_cases != 0);
    fprintf(stderr, "Reference time limit <=1.01x: owning %zu/%zu; reused %zu/%zu\n",
            passing_gates[0], measured_cases, passing_gates[1], measured_cases);
    fprintf(stderr, "Consumed floating checksum: %zu\n", checksum);
    return 0;
}
