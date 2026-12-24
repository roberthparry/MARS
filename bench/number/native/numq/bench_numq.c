/**
 * @file bench_numq.c
 * @brief Paired complete-lifetime measurements of exact rational construction and arithmetic.
 *
 * Reduced and unreduced inputs exercise construction, cloning and reciprocals against
 * GMP rational arithmetic. Correctness is checked before and after timing. Nine alternating
 * CPU/wall samples retain every observation and scheduling count. Calibration can be
 * lengthened with NUMBER2_BENCH_MIN_MS without changing the inputs or acceptance threshold.
 * The binomial comparison composes exact reference integer products because the
 * reference library has no direct rational-upper binomial operation.
 */
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

#include "number2-t.h"
#define MARS_NUMBER2_RATIONAL_INTERNAL_ACCESS
#include "number2_rational_internal.h"

typedef struct {
    number2_t numerator;
    number2_t denominator;
    numq_t *canonical;
    number2_t left;
    number2_t right;
    mpz_t reference_numerator;
    mpz_t reference_denominator;
    mpq_t reference_canonical;
    mpq_t reference_right;
} inputs_t;

typedef struct {
    const char *name;
    unsigned common_factor;
    numq_t *(*run)(const inputs_t *inputs);
    void (*reference)(mpq_ptr result, const inputs_t *inputs);
    number2_t (*public_run)(const inputs_t *inputs);
} operation_t;

typedef struct {
    double cpu;
    double wall;
    long voluntary;
    long involuntary;
} timing_t;

static volatile unsigned long checksum;
static double minimum_seconds = .025;

static void require(bool ok)
{
    if (!ok) {
        fputs("Rational benchmark correctness/allocation failure\n", stderr);
        exit(1);
    }
}

static double seconds(clockid_t clock)
{
    struct timespec value;
    require(!clock_gettime(clock, &value));
    return (double)value.tv_sec + (double)value.tv_nsec * 1e-9;
}

static numq_t *construct(const inputs_t *inputs)
{
    return numq_create(inputs->numerator, inputs->denominator);
}

static void reference_construct(mpq_ptr result, const inputs_t *inputs)
{
    mpq_set_num(result, inputs->reference_numerator);
    mpq_set_den(result, inputs->reference_denominator);
    mpq_canonicalize(result);
}

static numq_t *clone(const inputs_t *inputs)
{
    return numq_clone(inputs->canonical);
}

static void reference_clone(mpq_ptr result, const inputs_t *inputs)
{
    mpq_set(result, inputs->reference_canonical);
}

static numq_t *reciprocal(const inputs_t *inputs)
{
    return numq_reciprocal(inputs->canonical);
}

static void reference_reciprocal(mpq_ptr result, const inputs_t *inputs)
{
    mpq_inv(result, inputs->reference_canonical);
}

static number2_t public_add(const inputs_t *inputs)
{
    return num2_add(inputs->left, inputs->right);
}

static void reference_add(mpq_ptr result, const inputs_t *inputs)
{
    mpq_add(result, inputs->reference_canonical, inputs->reference_right);
}

static number2_t public_subtract(const inputs_t *inputs)
{
    return num2_sub(inputs->left, inputs->right);
}

static void reference_subtract(mpq_ptr result, const inputs_t *inputs)
{
    mpq_sub(result, inputs->reference_canonical, inputs->reference_right);
}

static number2_t public_multiply(const inputs_t *inputs)
{
    return num2_mul(inputs->left, inputs->right);
}

static void reference_multiply(mpq_ptr result, const inputs_t *inputs)
{
    mpq_mul(result, inputs->reference_canonical, inputs->reference_right);
}

static number2_t public_divide(const inputs_t *inputs)
{
    return num2_div(inputs->left, inputs->right);
}

static void reference_divide(mpq_ptr result, const inputs_t *inputs)
{
    mpq_div(result, inputs->reference_canonical, inputs->reference_right);
}

static number2_t public_clone(const inputs_t *inputs)
{
    return num2_clone(inputs->left);
}

static number2_t public_reciprocal(const inputs_t *inputs)
{
    return num2_inv(inputs->left);
}

static number2_t public_binomial_8(const inputs_t *inputs)
{
    number2_t k = num2_create_from_long(8), result = num2_binomial(inputs->left, k);
    num2_destroy(&k);
    return result;
}

static void reference_binomial_8(mpq_ptr result, const inputs_t *inputs)
{
    mpz_t factor, factorial;
    mpz_init_set(factor, mpq_numref(inputs->reference_canonical));
    mpz_init(factorial);
    mpz_set(mpq_numref(result), factor);
    for (unsigned j = 1; j < 8; ++j) {
        mpz_sub(factor, factor, mpq_denref(inputs->reference_canonical));
        mpz_mul(mpq_numref(result), mpq_numref(result), factor);
    }
    mpz_pow_ui(mpq_denref(result), mpq_denref(inputs->reference_canonical), 8);
    mpz_fac_ui(factorial, 8);
    mpz_mul(mpq_denref(result), mpq_denref(result), factorial);
    mpq_canonicalize(result);
    mpz_clears(factor, factorial, NULL);
}

static const operation_t operations[] = {
    {.name = "canonicalize_coprime", .run = construct, .reference = reference_construct},
    {.name = "canonicalize_shared", .common_factor = 1, .run = construct, .reference = reference_construct},
    {.name = "canonicalize_wide_gcd", .common_factor = 2, .run = construct, .reference = reference_construct},
    {.name = "clone", .run = clone, .reference = reference_clone},
    {.name = "reciprocal", .run = reciprocal, .reference = reference_reciprocal},
    {.name = "public_add", .reference = reference_add, .public_run = public_add},
    {.name = "public_subtract", .reference = reference_subtract, .public_run = public_subtract},
    {.name = "public_multiply", .reference = reference_multiply, .public_run = public_multiply},
    {.name = "public_divide", .reference = reference_divide, .public_run = public_divide},
    {.name = "public_clone", .reference = reference_clone, .public_run = public_clone},
    {.name = "public_reciprocal", .reference = reference_reciprocal, .public_run = public_reciprocal},
    {.name = "public_binomial_8", .reference = reference_binomial_8, .public_run = public_binomial_8},
};

static timing_t measure(const operation_t *operation, const inputs_t *inputs, unsigned engine, size_t repeats)
{
    struct rusage before, after;
    getrusage(RUSAGE_SELF, &before);
    double wall = seconds(CLOCK_MONOTONIC), cpu = seconds(CLOCK_PROCESS_CPUTIME_ID);
    if (!engine && operation->public_run) {
        for (size_t i = 0; i < repeats; ++i) {
            number2_t result = operation->public_run(inputs);
            require(num2_is_valid(result));
            checksum += (unsigned long)(num2_sign(result) + 2);
            num2_destroy(&result);
        }
    } else if (!engine) {
        for (size_t i = 0; i < repeats; ++i) {
            numq_t *result = operation->run(inputs);
            require(result != NULL);
            checksum += (unsigned long)(numq_sign(result) + 2);
            numq_free(result);
        }
    } else {
        for (size_t i = 0; i < repeats; ++i) {
            mpq_t result;
            mpq_init(result);
            operation->reference(result, inputs);
            checksum += (unsigned long)(mpq_sgn(result) + 2);
            mpq_clear(result);
        }
    }
    cpu = seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu;
    wall = seconds(CLOCK_MONOTONIC) - wall;
    getrusage(RUSAGE_SELF, &after);
    return (timing_t){cpu, wall, after.ru_nvcsw - before.ru_nvcsw, after.ru_nivcsw - before.ru_nivcsw};
}

static int compare_double(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

static void verify(const operation_t *operation, const inputs_t *inputs)
{
    numq_t *actual = operation->run ? operation->run(inputs) : NULL;
    number2_t public_result = operation->public_run ? operation->public_run(inputs) : (number2_t){0};
    require(actual || num2_is_valid(public_result));
    mpq_t expected;
    mpq_init(expected);
    operation->reference(expected, inputs);
    char *a = actual ? numq_to_c_string(actual) : num2_to_c_string(public_result);
    char *b = mpq_get_str(NULL, 10, expected);
    require(a && b && !strcmp(a, b));
    free(a);
    free(b);
    numq_free(actual);
    num2_destroy(&public_result);
    mpq_clear(expected);
}

static void run_case(const operation_t *operation, unsigned bits)
{
    inputs_t inputs;
    mpz_inits(inputs.reference_numerator, inputs.reference_denominator, NULL);
    mpq_init(inputs.reference_canonical);
    mpq_init(inputs.reference_right);
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, bits * 1271u);
    mpz_t common;
    mpz_init(common);
    mpz_urandomb(inputs.reference_numerator, random, bits);
    mpz_setbit(inputs.reference_numerator, bits - 1);
    mpz_urandomb(inputs.reference_denominator, random, bits);
    mpz_setbit(inputs.reference_denominator, bits - 1);
    mpz_gcd(common, inputs.reference_numerator, inputs.reference_denominator);
    mpz_divexact(inputs.reference_numerator, inputs.reference_numerator, common);
    mpz_divexact(inputs.reference_denominator, inputs.reference_denominator, common);
    if (operation->common_factor) {
        mpz_set_ui(common, 17);
        if (operation->common_factor == 2) {
            mpz_set_ui(common, 1);
            mpz_mul_2exp(common, common, bits / 2);
            mpz_add_ui(common, common, 1);
        }
        mpz_mul(inputs.reference_numerator, inputs.reference_numerator, common);
        mpz_mul(inputs.reference_denominator, inputs.reference_denominator, common);
    }
    char *n = mpz_get_str(NULL, 10, inputs.reference_numerator);
    char *d = mpz_get_str(NULL, 10, inputs.reference_denominator);
    require(n && d);
    inputs.numerator = num2_create_from_string(n);
    inputs.denominator = num2_create_from_string(d);
    free(n);
    free(d);
    require(num2_is_valid(inputs.numerator) && num2_is_valid(inputs.denominator));
    inputs.canonical = numq_create(inputs.numerator, inputs.denominator);
    reference_construct(inputs.reference_canonical, &inputs);
    require(inputs.canonical != NULL);
    inputs.left = num2_div(inputs.numerator, inputs.denominator);
    mpz_add_ui(mpq_numref(inputs.reference_right), inputs.reference_denominator, 17);
    mpz_add_ui(mpq_denref(inputs.reference_right), inputs.reference_numerator, 29);
    mpq_canonicalize(inputs.reference_right);
    char *other = mpq_get_str(NULL, 10, inputs.reference_right);
    require(other != NULL);
    inputs.right = num2_create_from_string(other);
    free(other);
    require(num2_is_valid(inputs.left) && num2_is_valid(inputs.right));
    verify(operation, &inputs);
    size_t repeats[2] = {1, 1};
    for (unsigned engine = 0; engine < 2; ++engine) {
        while (measure(operation, &inputs, engine, repeats[engine]).cpu < minimum_seconds) {
            require(repeats[engine] <= SIZE_MAX / 2);
            repeats[engine] *= 2;
        }
    }
    double cpu[2][9], wall[2][9];
    for (unsigned sample = 0; sample < 9; ++sample) {
        for (unsigned pass = 0; pass < 2; ++pass) {
            unsigned engine = (sample + pass) % 2;
            timing_t timing = measure(operation, &inputs, engine, repeats[engine]);
            cpu[engine][sample] = timing.cpu / repeats[engine];
            wall[engine][sample] = timing.wall / repeats[engine];
            printf("sample\t%s\t%u\t%u\t%u\t%zu\t%.12g\t%.12g\t%ld\t%ld\n", operation->name, bits,
                   engine, sample, repeats[engine], cpu[engine][sample], wall[engine][sample],
                   timing.voluntary, timing.involuntary);
        }
    }
    for (unsigned engine = 0; engine < 2; ++engine) {
        qsort(cpu[engine], 9, sizeof(double), compare_double);
        qsort(wall[engine], 9, sizeof(double), compare_double);
    }
    printf("median\t%s\t%u\t%.12g\t%.12g\t%.12g\t%.12g\t%.9g\t%.9g\n", operation->name, bits,
           cpu[0][4], cpu[1][4], wall[0][4], wall[1][4], cpu[0][4] / cpu[1][4], wall[0][4] / wall[1][4]);
    fflush(stdout);
    verify(operation, &inputs);
    numq_free(inputs.canonical);
    num2_destroy(&inputs.left);
    num2_destroy(&inputs.right);
    num2_destroy(&inputs.numerator);
    num2_destroy(&inputs.denominator);
    mpz_clears(inputs.reference_numerator, inputs.reference_denominator, common, NULL);
    mpq_clear(inputs.reference_canonical);
    mpq_clear(inputs.reference_right);
    gmp_randclear(random);
}

int main(int argc, char **argv)
{
    const char *milliseconds = getenv("NUMBER2_BENCH_MIN_MS");
    if (milliseconds) {
        char *end;
        unsigned long duration = strtoul(milliseconds, &end, 10);
        require(*milliseconds && !*end && duration && duration <= 1000);
        minimum_seconds = (double)duration / 1000;
    }
    const unsigned widths[] = {16, 64, 128, 256, 512, 1024};
    unsigned selected = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 10) : 0;
    printf("# GMP %s; nine alternating samples; calibration %.0f ms; complete result lifetimes\n",
           gmp_version, minimum_seconds * 1000);
    for (size_t operation = 0; operation < sizeof(operations) / sizeof(*operations); ++operation) {
        if (argc > 1 && strcmp(argv[1], operations[operation].name))
            continue;
        for (size_t width = 0; width < sizeof(widths) / sizeof(*widths); ++width) {
            if (!selected || selected == widths[width])
                run_case(&operations[operation], widths[width]);
        }
    }
    fprintf(stderr, "Consumed rational checksum: %lu\n", checksum);
    return 0;
}
