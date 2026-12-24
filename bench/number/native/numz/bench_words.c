/**
 * @file bench_words.c
 * @brief Paired word-kernel timings against GMP across four-word boundaries.
 *
 * Reusable buffers and exact input/output aliases exercise complete native kernels,
 * independently of signed-number dispatch. Aliased inputs are restored inside both
 * timed loops. Nine samples alternate engine order and retain raw timings; results
 * and carry/borrow flags are checked after timing. No allocation occurs while timed.
 * The in-place subtraction row times the exact left alias only; its small ABI
 * bridge also restores distinct output during independent post-timing checks.
 */
#include <gmp.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MARS_NUMZ_WORDS_INTERNAL_ACCESS
#include "numz_words.h"

typedef struct {
    const char *name;
    uint64_t (*own)(uint64_t *, const uint64_t *, const uint64_t *, size_t);
    mp_limb_t (*reference)(mp_ptr, mp_srcptr, mp_srcptr, mp_size_t);
    bool inplace_only;
} word_operation_t;

static volatile uint64_t sink;

/* Timed left aliases need no copy; independent correctness checks retain the ordinary four-argument fixture. */
static uint64_t subtract_inplace(uint64_t *output, const uint64_t *left, const uint64_t *right, size_t count)
{
    if (output != left)
        numz_words_copy(output, left, count);
    return numz_words_sub_inplace(output, right, count);
}

static void require(bool ok)
{
    if (!ok) {
        fputs("Word benchmark failed\n", stderr);
        exit(1);
    }
}

static double seconds(void)
{
    struct timespec now;
    require(clock_gettime(CLOCK_MONOTONIC, &now) == 0);
    return (double)now.tv_sec + (double)now.tv_nsec * 1e-9;
}

static int compare_double(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

static double time_own(const word_operation_t *operation, uint64_t *out, const uint64_t *a,
                       const uint64_t *b, size_t words, size_t alias, size_t count)
{
    uint64_t flag = 0;
    double start = seconds();
    for (size_t i = 0; i < count; ++i) {
        if (alias)
            memcpy(out, alias == 1 ? a : b, words * sizeof(*a));
        flag = operation->own(out, alias == 1 ? out : a, alias == 2 ? out : b, words);
    }
    double elapsed = seconds() - start;
    sink ^= out[0] ^ flag;
    return elapsed * 1e9 / (double)count;
}

static double time_reference(const word_operation_t *operation, mp_ptr out, mp_srcptr a,
                             mp_srcptr b, size_t words, size_t alias, size_t count)
{
    mp_limb_t flag = 0;
    double start = seconds();
    for (size_t i = 0; i < count; ++i) {
        if (alias)
            memcpy(out, alias == 1 ? a : b, words * sizeof(*a));
        flag = operation->reference(out, alias == 1 ? out : a, alias == 2 ? out : b, (mp_size_t)words);
    }
    double elapsed = seconds() - start;
    sink ^= out[0] ^ flag;
    return elapsed * 1e9 / (double)count;
}

static void benchmark(const word_operation_t *operation, size_t words, size_t alias)
{
    uint64_t a[128], b[128], own_result[128];
    mp_limb_t reference_a[128], reference_b[128], reference_result[128];
    uint64_t state = 0x817ac35232b;
    for (size_t i = 0; i < words; ++i) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        a[i] = reference_a[i] = state;
        b[i] = reference_b[i] = ~state ^ (state >> 11);
    }
    double own_warm = time_own(operation, own_result, a, b, words, alias, 1000);
    double reference_warm = time_reference(operation, reference_result, reference_a, reference_b,
                                          words, alias, 1000);
    double faster = own_warm < reference_warm ? own_warm : reference_warm;
    require(faster > 0);
    size_t count = (size_t)(5000000.0 / faster) + 1;
    if (count < 2000)
        count = 2000;
    if (count > 5000000)
        count = 5000000;
    double own[9], reference[9];
    for (size_t sample = 0; sample < 9; ++sample) {
        if (sample & 1) {
            reference[sample] = time_reference(operation, reference_result, reference_a, reference_b,
                                               words, alias, count);
            own[sample] = time_own(operation, own_result, a, b, words, alias, count);
        } else {
            own[sample] = time_own(operation, own_result, a, b, words, alias, count);
            reference[sample] = time_reference(operation, reference_result, reference_a, reference_b,
                                               words, alias, count);
        }
        printf("#sample\t%s\t%zu\t%zu\t%zu\t%.6f\t%.6f\t%zu\n", operation->name, words, alias,
               sample, own[sample], reference[sample], count);
    }
    for (size_t i = 0; i < words; ++i)
        require(own_result[i] == reference_result[i]);
    uint64_t own_flag = operation->own(own_result, a, b, words);
    mp_limb_t reference_flag = operation->reference(reference_result, reference_a, reference_b, (mp_size_t)words);
    require(own_flag == reference_flag);
    for (size_t i = 0; i < words; ++i)
        require(own_result[i] == reference_result[i]);
    qsort(own, 9, sizeof(*own), compare_double);
    qsort(reference, 9, sizeof(*reference), compare_double);
    printf("%s\t%zu\t%zu\t%.6f\t%.6f\t%.9f\n", operation->name, words, alias,
           own[4], reference[4], own[4] / reference[4]);
}

int main(int argc, char **argv)
{
    require(argc <= 2);
    require(sizeof(mp_limb_t) == sizeof(uint64_t) && mp_bits_per_limb == 64);
    const word_operation_t operations[] = {
        {"add",         numz_words_add,    mpn_add_n, false},
        {"sub",         numz_words_sub,    mpn_sub_n, false},
        {"sub_inplace", subtract_inplace, mpn_sub_n, true },
    };
    const size_t lengths[] = {1, 2, 3, 4, 5, 6, 7, 8, 15, 16, 17, 31, 32, 33, 63, 64, 65, 128};
    printf("# GMP %s; nine alternating paired samples; ratio = number2 / GMP\n", gmp_version);
    puts("operation\twords\talias\tnumber2_ns\tgmp_ns\tratio");
    bool selected = false;
    /* Three fixed CLI choices are inspected once, outside every timed interval. */
    for (size_t operation = 0; operation < sizeof(operations) / sizeof(*operations); ++operation) {
        if (argc == 2 && strcmp(argv[1], operations[operation].name))
            continue;
        selected = true;
        for (size_t length = 0; length < sizeof(lengths) / sizeof(*lengths); ++length)
            for (size_t alias = 0; alias < 3; ++alias)
                if (!operations[operation].inplace_only || alias == 1)
                    benchmark(&operations[operation], lengths[length], alias);
    }
    require(selected);
    return 0;
}
