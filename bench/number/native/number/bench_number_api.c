/**
 * @file bench_number_api.c
 * @brief Primary public number_t versus legacy_number_t complete-result-lifetime benchmarks.
 *
 * The current grid covers public exact rational arithmetic with identical input values and configured
 * precision. An independent rational oracle checks both APIs before and after timing, without entering
 * timed intervals. Every sample creates and destroys each result through its public API; no private
 * payload, fixture backend or preallocated result substitutes for either facade. Floating families join
 * this comparison only after their ordinary public number dispatch is implemented.
 */
#include <errno.h>
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

#include "legacy_number-t.h"
#include "number-t.h"

typedef struct {
    const char *name;
    number_t (*current)(number_t, number_t);
    legacy_number_t (*established)(legacy_number_t, legacy_number_t);
    void (*oracle)(mpq_ptr, mpq_srcptr, mpq_srcptr);
} operation_t;

typedef struct {
    number_t current[2];
    legacy_number_t established[2];
    mpq_t source[2];
} inputs_t;

static double minimum = .025;

static void require(bool ok)
{
    if (!ok) {
        fputs("Public number API benchmark failed correctness, input or allocation checks\n", stderr);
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

static number_t current_clone(number_t a, number_t b)
{
    (void)b;
    return num_clone(a);
}

static legacy_number_t established_clone(legacy_number_t a, legacy_number_t b)
{
    (void)b;
    return legacy_num_clone(a);
}

static void oracle_clone(mpq_ptr result, mpq_srcptr a, mpq_srcptr b)
{
    (void)b;
    mpq_set(result, a);
}

static number_t current_inverse(number_t a, number_t b)
{
    (void)b;
    return num_inv(a);
}

static legacy_number_t established_inverse(legacy_number_t a, legacy_number_t b)
{
    (void)b;
    return legacy_num_inv(a);
}

static void oracle_inverse(mpq_ptr result, mpq_srcptr a, mpq_srcptr b)
{
    (void)b;
    mpq_inv(result, a);
}

static const operation_t operations[] = {
    {"rational_add",        num_add,        legacy_num_add,             mpq_add},
    {"rational_subtract",   num_sub,        legacy_num_sub,             mpq_sub},
    {"rational_multiply",   num_mul,        legacy_num_mul,             mpq_mul},
    {"rational_divide",     num_div,        legacy_num_div,             mpq_div},
    {"rational_clone",      current_clone,  established_clone,   oracle_clone},
    {"rational_reciprocal", current_inverse, established_inverse, oracle_inverse},
    /* Historical row names retain comparisons with the archived dispatch entry points. */
    {"compatible_add",      num_add,        legacy_num_add_slow,        mpq_add},
    {"compatible_subtract", num_sub,        legacy_num_sub_slow,        mpq_sub},
    {"compatible_multiply", num_mul,        legacy_num_mul_slow,        mpq_mul},
    {"compatible_divide",   num_div,        legacy_num_div_slow,        mpq_div},
};

static void run(const operation_t *operation, const inputs_t *input, unsigned engine, size_t repeats)
{
    errno = 0;
    if (!engine) {
        for (size_t i = 0; i < repeats; ++i) {
            number_t result = operation->current(input->current[0], input->current[1]);
            num_destroy(&result);
        }
    } else {
        for (size_t i = 0; i < repeats; ++i) {
            legacy_number_t result = operation->established(input->established[0], input->established[1]);
            legacy_num_destroy(&result);
        }
    }
    require(errno != ENOMEM && errno != EOVERFLOW);
}

static void verify(const operation_t *operation, const inputs_t *input)
{
    mpq_t expected, actual;
    mpq_inits(expected, actual, NULL);
    operation->oracle(expected, input->source[0], input->source[1]);
    number_t value = operation->current(input->current[0], input->current[1]);
    require(num_is_valid(value) && num_is_exact(value));
    char *text = num_to_c_string(value), *expected_text = mpq_get_str(NULL, 10, expected);
    require(text && expected_text && !mpq_set_str(actual, text, 10) && !mpq_cmp(actual, expected));
    legacy_number_t wanted = legacy_num_create_from_string(expected_text);
    legacy_number_t established = operation->established(input->established[0], input->established[1]);
    require(legacy_num_is_exact(established) && legacy_num_cmp(established, wanted) == 0);
    num_destroy(&value);
    legacy_num_destroy(&established);
    legacy_num_destroy(&wanted);
    free(text);
    free(expected_text);
    mpq_clears(expected, actual, NULL);
}

static void measure(const operation_t *operation, size_t bits)
{
    inputs_t input;
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1280);
    for (unsigned i = 0; i < 2; ++i) {
        mpq_init(input.source[i]);
        mpz_urandomb(mpq_numref(input.source[i]), random, bits);
        mpz_urandomb(mpq_denref(input.source[i]), random, bits);
        mpz_setbit(mpq_numref(input.source[i]), bits - 1);
        mpz_setbit(mpq_denref(input.source[i]), bits - 1);
        if (i)
            mpq_neg(input.source[i], input.source[i]);
        mpq_canonicalize(input.source[i]);
        char *text = mpq_get_str(NULL, 10, input.source[i]);
        require(text != NULL);
        input.current[i] = num_create_from_string(text);
        input.established[i] = legacy_num_create_from_string(text);
        free(text);
        require(num_is_valid(input.current[i]) && legacy_num_is_exact(input.established[i]));
    }
    verify(operation, &input);
    size_t repeats[2] = {1, 1};
    for (unsigned engine = 0; engine < 2; ++engine) {
        for (;;) {
            double start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            run(operation, &input, engine, repeats[engine]);
            if (seconds(CLOCK_PROCESS_CPUTIME_ID) - start >= minimum)
                break;
            repeats[engine] *= 2;
        }
    }
    double cpu[2][9], wall[2][9];
    for (unsigned sample = 0; sample < 9; ++sample) {
        for (unsigned position = 0; position < 2; ++position) {
            unsigned engine = (sample + position) & 1;
            struct rusage before, after;
            require(!getrusage(RUSAGE_SELF, &before));
            double wc = seconds(CLOCK_MONOTONIC), cc = seconds(CLOCK_PROCESS_CPUTIME_ID);
            run(operation, &input, engine, repeats[engine]);
            cpu[engine][sample] = (seconds(CLOCK_PROCESS_CPUTIME_ID) - cc) / repeats[engine];
            wall[engine][sample] = (seconds(CLOCK_MONOTONIC) - wc) / repeats[engine];
            require(!getrusage(RUSAGE_SELF, &after));
            printf("sample\t%s\t%zu\t%u\t%u\t%zu\t%.12g\t%.12g\t%ld\t%ld\n",
                   operation->name, bits, engine, sample, repeats[engine], cpu[engine][sample], wall[engine][sample],
                   after.ru_nvcsw - before.ru_nvcsw, after.ru_nivcsw - before.ru_nivcsw);
        }
    }
    for (unsigned engine = 0; engine < 2; ++engine) {
        qsort(cpu[engine], 9, sizeof(double), compare);
        qsort(wall[engine], 9, sizeof(double), compare);
    }
    printf("median\t%s\t%zu\t%.12g\t%.12g\t%.12g\t%.12g\t%.9g\t%.9g\n", operation->name, bits,
           cpu[0][4], cpu[1][4], wall[0][4], wall[1][4], cpu[0][4] / cpu[1][4], wall[0][4] / wall[1][4]);
    fflush(stdout);
    verify(operation, &input);
    for (unsigned i = 0; i < 2; ++i) {
        num_destroy(&input.current[i]);
        legacy_num_destroy(&input.established[i]);
        mpq_clear(input.source[i]);
    }
    gmp_randclear(random);
}

int main(int argc, char **argv)
{
    require(argc == 1 || argc == 3);
    require(!num_set_default_prec_bits(16384) && !legacy_num_set_default_prec_bits(16384));
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    if (duration) {
        char *end;
        unsigned long milliseconds = strtoul(duration, &end, 10);
        require(*duration && !*end && milliseconds && milliseconds <= 1000);
        minimum = milliseconds / 1000.0;
    }
    const size_t widths[] = {16, 32, 64, 128, 256, 512, 1024, 4096};
    unsigned measured = 0;
    puts("# primary comparator: engine0=public number_t, engine1=public legacy_number_t; matched 16384-bit default");
    for (size_t op = 0; op < sizeof(operations) / sizeof(*operations); ++op) {
        for (size_t width = 0; width < sizeof(widths) / sizeof(*widths); ++width) {
            if (argc == 3) {
                char *end;
                unsigned long wanted = strtoul(argv[2], &end, 10);
                require(*argv[2] && !*end);
                if (strcmp(argv[1], operations[op].name) || wanted != widths[width])
                    continue;
            }
            measure(operations + op, widths[width]);
            ++measured;
        }
    }
    require(measured != 0);
    return 0;
}
