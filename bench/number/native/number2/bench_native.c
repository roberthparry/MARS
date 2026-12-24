/**
 * @file bench_native.c
 * @brief Compare exact number2 arithmetic with primitive 16/32/64/128-bit signed and unsigned batches.
 *
 * Fixtures remain inside each primitive's range: no signed overflow, unsigned wrap,
 * zero divisor or minimum/-1 division is timed. Separate native batch translation
 * units prevent dead-code elimination without volatile operands. Four measured
 * routes distinguish actual native arithmetic, reusable numz dispatch and the full
 * public owning API, alongside GMP's complete fresh-result lifetime. GMP imports
 * occur before timing; its timed route initialises a fresh result and releases
 * the preceding result on every operation, including both outputs for division.
 * All results and inputs are checked outside timed regions.
 * Nine rotated samples retain CPU/wall times, iteration counts and scheduling events;
 * every slower-than-native result remains visible. This is a batch-throughput screen,
 * not a latency or overflow-promotion claim. The native cases and fixtures remain unchanged.
 */
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_BENCH_NATIVE_INTERNAL_ACCESS
#include "bench_native_internal.h"

enum { ITEM_COUNT = 256, SAMPLE_COUNT = 9, ENGINE_COUNT = 4 };

typedef void (*batch_t)(const void *, const void *, void *, void *, size_t);

typedef struct {
    const char *name;
    unsigned bits;
    bool signed_value;
    size_t bytes;
    void (*put)(void *, size_t, unsigned __int128);
    unsigned __int128 (*get)(const void *, size_t);
    batch_t native[4];
} type_t;

typedef struct {
    const char *name;
    number2_t (*own)(number2_t, number2_t);
    bool (*reuse)(const number2_t *, const number2_t *, number2_t *);
    void (*gmp)(mpz_ptr, mpz_srcptr, mpz_srcptr);
} operation_t;

static void put_u16(void *data, size_t i, unsigned __int128 value)
{
    ((uint16_t *)data)[i] = (uint16_t)value;
}

static unsigned __int128 get_u16(const void *data, size_t i)
{
    return (unsigned __int128)((const uint16_t *)data)[i];
}

static void put_i16(void *data, size_t i, unsigned __int128 value)
{
    ((int16_t *)data)[i] = (int16_t)value;
}

static unsigned __int128 get_i16(const void *data, size_t i)
{
    return (unsigned __int128)((const int16_t *)data)[i];
}

static void put_u32(void *data, size_t i, unsigned __int128 value)
{
    ((uint32_t *)data)[i] = (uint32_t)value;
}

static unsigned __int128 get_u32(const void *data, size_t i)
{
    return (unsigned __int128)((const uint32_t *)data)[i];
}

static void put_i32(void *data, size_t i, unsigned __int128 value)
{
    ((int32_t *)data)[i] = (int32_t)value;
}

static unsigned __int128 get_i32(const void *data, size_t i)
{
    return (unsigned __int128)((const int32_t *)data)[i];
}

static void put_u64(void *data, size_t i, unsigned __int128 value)
{
    ((uint64_t *)data)[i] = (uint64_t)value;
}

static unsigned __int128 get_u64(const void *data, size_t i)
{
    return (unsigned __int128)((const uint64_t *)data)[i];
}

static void put_i64(void *data, size_t i, unsigned __int128 value)
{
    ((int64_t *)data)[i] = (int64_t)value;
}

static unsigned __int128 get_i64(const void *data, size_t i)
{
    return (unsigned __int128)((const int64_t *)data)[i];
}

static void put_u128(void *data, size_t i, unsigned __int128 value)
{
    ((unsigned __int128 *)data)[i] = (unsigned __int128)value;
}

static unsigned __int128 get_u128(const void *data, size_t i)
{
    return (unsigned __int128)((const unsigned __int128 *)data)[i];
}

static void put_i128(void *data, size_t i, unsigned __int128 value)
{
    ((__int128 *)data)[i] = (__int128)value;
}

static unsigned __int128 get_i128(const void *data, size_t i)
{
    return (unsigned __int128)((const __int128 *)data)[i];
}


static const type_t types[] = {
    {"uint16_t", 16, false, sizeof(uint16_t), put_u16, get_u16,
     {native_u16_add, native_u16_sub, native_u16_mul, native_u16_divmod}},
    {"int16_t", 16, true, sizeof(int16_t), put_i16, get_i16,
     {native_i16_add, native_i16_sub, native_i16_mul, native_i16_divmod}},
    {"uint32_t", 32, false, sizeof(uint32_t), put_u32, get_u32,
     {native_u32_add, native_u32_sub, native_u32_mul, native_u32_divmod}},
    {"int32_t", 32, true, sizeof(int32_t), put_i32, get_i32,
     {native_i32_add, native_i32_sub, native_i32_mul, native_i32_divmod}},
    {"uint64_t", 64, false, sizeof(uint64_t), put_u64, get_u64,
     {native_u64_add, native_u64_sub, native_u64_mul, native_u64_divmod}},
    {"int64_t", 64, true, sizeof(int64_t), put_i64, get_i64,
     {native_i64_add, native_i64_sub, native_i64_mul, native_i64_divmod}},
    {"unsigned __int128", 128, false, sizeof(unsigned __int128), put_u128, get_u128,
     {native_u128_add, native_u128_sub, native_u128_mul, native_u128_divmod}},
    {"__int128", 128, true, sizeof(__int128), put_i128, get_i128,
     {native_i128_add, native_i128_sub, native_i128_mul, native_i128_divmod}},
};

static const operation_t operations[] = {
    {"add", num2_add, num2_add_into, mpz_add},
    {"sub", num2_sub, num2_sub_into, mpz_sub},
    {"mul", num2_mul, num2_mul_into, mpz_mul},
    {"divmod", NULL, NULL, NULL},
};

typedef struct {
    const type_t *type;
    size_t operation;
    void *a, *b, *q, *r;
    number2_t left[ITEM_COUNT], right[ITEM_COUNT], quotient[ITEM_COUNT], remainder[ITEM_COUNT];
    mpz_t ga[ITEM_COUNT], gb[ITEM_COUNT], gq[ITEM_COUNT], gr[ITEM_COUNT];
} fixture_t;

static void require(bool condition)
{
    if (!condition) {
        fputs("Native comparison failed a correctness or allocation check\n", stderr);
        exit(1);
    }
}

static double seconds(clockid_t clock)
{
    struct timespec time;
    require(clock_gettime(clock, &time) == 0);
    return (double)time.tv_sec + time.tv_nsec * 1e-9;
}

static uint64_t random_word(uint64_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 7;
    *state ^= *state << 17;
    return *state;
}

static unsigned __int128 random_magnitude(uint64_t *state, unsigned bits)
{
    unsigned __int128 value = (unsigned __int128)random_word(state) << 64;
    value |= random_word(state);
    return bits == 128 ? value : value & (((unsigned __int128)1 << bits) - 1);
}

static bool negative(const type_t *type, unsigned __int128 bits)
{
    return type->signed_value && ((bits >> (type->bits - 1)) & 1);
}

static number2_t from_native(const type_t *type, unsigned __int128 bits)
{
    bool sign = negative(type, bits);
    unsigned __int128 magnitude = sign ? 0 - bits : bits;
    uint64_t words[] = {(uint64_t)magnitude, (uint64_t)(magnitude >> 64)};
    number2_t value = num2_new();
    require(num2_is_valid(value) && num2_set_words(&value, words, 2, sign));
    return value;
}

static void equal_native(const type_t *type, unsigned __int128 bits, const number2_t *number)
{
    bool sign = negative(type, bits);
    unsigned __int128 magnitude = sign ? 0 - bits : bits;
    require(num2_sign(*number) == (magnitude ? sign ? -1 : 1 : 0));
    require(num2_word(number, 0) == (uint64_t)magnitude);
    require(num2_word(number, 1) == (uint64_t)(magnitude >> 64));
    require(num2_word_count(number) <= 2);
}

static void import_native(const type_t *type, unsigned __int128 bits, mpz_ptr number)
{
    bool sign = negative(type, bits);
    unsigned __int128 magnitude = sign ? 0 - bits : bits;
    uint64_t words[] = {(uint64_t)magnitude, (uint64_t)(magnitude >> 64)};
    mpz_init(number);
    mpz_import(number, 2, -1, sizeof(*words), 0, 0, words);
    if (sign)
        mpz_neg(number, number);
}

static void equal_gmp(const type_t *type, unsigned __int128 bits, mpz_srcptr number)
{
    bool sign = negative(type, bits);
    unsigned __int128 magnitude = sign ? 0 - bits : bits;
    require(mpz_sgn(number) == (magnitude ? sign ? -1 : 1 : 0) && mpz_sizeinbase(number, 2) <= 128);
    uint64_t words[2] = {0};
    size_t count;
    mpz_export(words, &count, -1, sizeof(*words), 0, 0, number);
    require(count <= 2 && words[0] == (uint64_t)magnitude && words[1] == (uint64_t)(magnitude >> 64));
}

static void boundary_operands(const type_t *type, size_t operation, size_t index,
                              unsigned __int128 *left, unsigned __int128 *right)
{
    unsigned __int128 maximum = type->bits == 128 ? ~(unsigned __int128)0 :
                                ((unsigned __int128)1 << type->bits) - 1;
    if (!type->signed_value) {
        const unsigned __int128 a[4][5] = {
            {maximum, maximum - 1, 1, 0, maximum / 2},
            {maximum, maximum, maximum, 1, 0},
            {maximum, 0, 1, maximum / 2, 3},
            {maximum, maximum, maximum, 0, maximum},
        };
        const unsigned __int128 b[4][5] = {
            {0, 1, maximum - 1, 0, maximum / 2},
            {maximum, 1, 0, 0, 0},
            {1, maximum, maximum, 2, maximum / 3},
            {1, maximum, 2, maximum, 3},
        };
        *left = a[operation][index];
        *right = b[operation][index];
        return;
    }
    maximum >>= 1;
    unsigned __int128 minimum = 0 - (maximum + 1), minus_one = ~(unsigned __int128)0;
    const unsigned __int128 a[4][5] = {
        {minimum, minimum, maximum, maximum, minimum},
        {minimum, minimum, maximum, maximum, minus_one},
        {minimum, maximum, minimum, minus_one, maximum / 2},
        {minimum, minimum, maximum, minimum, 0},
    };
    const unsigned __int128 b[4][5] = {
        {0, 1, 0, minus_one, maximum},
        {0, minus_one, 0, 1, maximum},
        {1, minus_one, 0, maximum, 2},
        {1, 2, minus_one, minimum, minus_one},
    };
    *left = a[operation][index];
    *right = b[operation][index];
}

static void prepare(fixture_t *f, const type_t *type, size_t operation)
{
    memset(f, 0, sizeof(*f));
    f->type = type;
    f->operation = operation;
    f->a = malloc(ITEM_COUNT * type->bytes);
    f->b = malloc(ITEM_COUNT * type->bytes);
    f->q = malloc(ITEM_COUNT * type->bytes);
    f->r = malloc(ITEM_COUNT * type->bytes);
    require(f->a && f->b && f->q && f->r);
    uint64_t state = UINT64_C(0x1764da2901ce72) + type->bits + type->signed_value;
    for (size_t i = 0; i < ITEM_COUNT; ++i) {
        unsigned bits = operation == 2 ? type->bits / 2 - type->signed_value :
                        operation == 3 ? type->bits - type->signed_value :
                        type->bits - 1 - type->signed_value;
        unsigned __int128 a = random_magnitude(&state, bits);
        unsigned __int128 b = random_magnitude(&state, operation == 3 ? type->bits / 2 : bits);
        if (operation == 1 && !type->signed_value && a < b) {
            unsigned __int128 swap = a;
            a = b;
            b = swap;
        }
        if (operation == 3 && !b)
            b = 1;
        if (type->signed_value) {
            if (i & 1)
                a = 0 - a;
            if (i & 2)
                b = 0 - b;
        }
        if (i < 5)
            boundary_operands(type, operation, i, &a, &b);
        type->put(f->a, i, a);
        type->put(f->b, i, b);
        f->left[i] = from_native(type, type->get(f->a, i));
        f->right[i] = from_native(type, type->get(f->b, i));
        f->quotient[i] = num2_new();
        f->remainder[i] = num2_new();
        require(num2_is_valid(f->quotient[i]) && num2_is_valid(f->remainder[i]));
        import_native(type, type->get(f->a, i), f->ga[i]);
        import_native(type, type->get(f->b, i), f->gb[i]);
        mpz_inits(f->gq[i], f->gr[i], NULL);
    }
}

static void release(fixture_t *f)
{
    for (size_t i = 0; i < ITEM_COUNT; ++i) {
        num2_destroy(&f->left[i]);
        num2_destroy(&f->right[i]);
        num2_destroy(&f->quotient[i]);
        num2_destroy(&f->remainder[i]);
        mpz_clears(f->ga[i], f->gb[i], f->gq[i], f->gr[i], NULL);
    }
    free(f->a);
    free(f->b);
    free(f->q);
    free(f->r);
}

static void run_native(fixture_t *f, size_t rounds)
{
    batch_t batch = f->type->native[f->operation];
    for (size_t round = 0; round < rounds; ++round)
        batch(f->a, f->b, f->q, f->r, ITEM_COUNT);
}

static void run_reused(fixture_t *f, size_t rounds)
{
    if (f->operation == 3) {
        for (size_t round = 0; round < rounds; ++round)
            for (size_t i = 0; i < ITEM_COUNT; ++i)
                require(num2_divmod_into(&f->left[i], &f->right[i], &f->quotient[i], &f->remainder[i]));
        return;
    }
    bool (*operation)(const number2_t *, const number2_t *, number2_t *) = operations[f->operation].reuse;
    for (size_t round = 0; round < rounds; ++round)
        for (size_t i = 0; i < ITEM_COUNT; ++i)
            require(operation(&f->left[i], &f->right[i], &f->quotient[i]));
}

static void run_owned(fixture_t *f, size_t rounds)
{
    if (f->operation == 3) {
        for (size_t round = 0; round < rounds; ++round)
            for (size_t i = 0; i < ITEM_COUNT; ++i)
                require(num2_divmod(f->left[i], f->right[i], &f->quotient[i], &f->remainder[i]) == 0);
        return;
    }
    number2_t (*operation)(number2_t, number2_t) = operations[f->operation].own;
    for (size_t round = 0; round < rounds; ++round) {
        for (size_t i = 0; i < ITEM_COUNT; ++i) {
            number2_t next = operation(f->left[i], f->right[i]);
            require(num2_is_valid(next));
            num2_destroy(&f->quotient[i]);
            f->quotient[i] = next;
        }
    }
}

static void verify(fixture_t *f)
{
    for (size_t i = 0; i < ITEM_COUNT; ++i) {
        equal_native(f->type, f->type->get(f->q, i), &f->quotient[i]);
        if (f->operation == 3)
            equal_native(f->type, f->type->get(f->r, i), &f->remainder[i]);
        equal_native(f->type, f->type->get(f->a, i), &f->left[i]);
        equal_native(f->type, f->type->get(f->b, i), &f->right[i]);
        equal_gmp(f->type, f->type->get(f->q, i), f->gq[i]);
        if (f->operation == 3)
            equal_gmp(f->type, f->type->get(f->r, i), f->gr[i]);
        equal_gmp(f->type, f->type->get(f->a, i), f->ga[i]);
        equal_gmp(f->type, f->type->get(f->b, i), f->gb[i]);
    }
}

static void run_gmp_owned(fixture_t *f, size_t rounds)
{
    if (f->operation == 3) {
        for (size_t round = 0; round < rounds; ++round) {
            for (size_t i = 0; i < ITEM_COUNT; ++i) {
                mpz_t q, r;
                mpz_inits(q, r, NULL);
                mpz_tdiv_qr(q, r, f->ga[i], f->gb[i]);
                mpz_swap(q, f->gq[i]);
                mpz_swap(r, f->gr[i]);
                mpz_clears(q, r, NULL);
            }
        }
        return;
    }
    void (*operation)(mpz_ptr, mpz_srcptr, mpz_srcptr) = operations[f->operation].gmp;
    for (size_t round = 0; round < rounds; ++round) {
        for (size_t i = 0; i < ITEM_COUNT; ++i) {
            mpz_t next;
            mpz_init(next);
            operation(next, f->ga[i], f->gb[i]);
            mpz_swap(next, f->gq[i]);
            mpz_clear(next);
        }
    }
}

static int compare(const void *a, const void *b)
{
    double left = *(const double *)a, right = *(const double *)b;
    return (left > right) - (left < right);
}

static void benchmark(const type_t *type, size_t operation)
{
    fixture_t f;
    prepare(&f, type, operation);
    void (*const run[])(fixture_t *, size_t) = {run_native, run_reused, run_owned, run_gmp_owned};
    const char *const names[] = {"native", "reused", "owned", "gmp_owned"};
    size_t rounds[ENGINE_COUNT] = {1, 1, 1, 1};
    double cpu[ENGINE_COUNT][SAMPLE_COUNT], wall[ENGINE_COUNT][SAMPLE_COUNT];
    run_native(&f, 1);
    run_gmp_owned(&f, 1);
    for (size_t engine = 1; engine < ENGINE_COUNT; ++engine) {
        run[engine](&f, 1);
        verify(&f);
    }
    for (size_t engine = 0; engine < ENGINE_COUNT; ++engine) {
        while (rounds[engine] < (size_t)1 << 24) {
            double start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            run[engine](&f, rounds[engine]);
            if (seconds(CLOCK_PROCESS_CPUTIME_ID) - start >= .003)
                break;
            rounds[engine] *= 2;
        }
    }
    for (size_t sample = 0; sample < SAMPLE_COUNT; ++sample) {
        for (size_t position = 0; position < ENGINE_COUNT; ++position) {
            size_t engine = (position + sample) % ENGINE_COUNT;
            struct rusage before, after;
            require(getrusage(RUSAGE_SELF, &before) == 0);
            double wall_start = seconds(CLOCK_MONOTONIC), cpu_start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            run[engine](&f, rounds[engine]);
            double elapsed_cpu = seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu_start;
            double elapsed_wall = seconds(CLOCK_MONOTONIC) - wall_start;
            require(getrusage(RUSAGE_SELF, &after) == 0);
            verify(&f);
            double count = (double)rounds[engine] * ITEM_COUNT;
            cpu[engine][sample] = elapsed_cpu / count;
            wall[engine][sample] = elapsed_wall / count;
            printf("sample\t%s\t%s\t%s\t%zu\t%zu\t%.12g\t%.12g\t%ld\t%ld\n",
                   type->name, operations[operation].name, names[engine], sample, rounds[engine],
                   cpu[engine][sample], wall[engine][sample],
                   after.ru_nvcsw - before.ru_nvcsw, after.ru_nivcsw - before.ru_nivcsw);
        }
    }
    for (size_t engine = 0; engine < ENGINE_COUNT; ++engine) {
        qsort(cpu[engine], SAMPLE_COUNT, sizeof(double), compare);
        qsort(wall[engine], SAMPLE_COUNT, sizeof(double), compare);
    }
    for (size_t engine = 0; engine < ENGINE_COUNT; ++engine)
        printf("median\t%s\t%s\t%s\t%.12g\t%.12g\t%.9g\t%.9g\n",
               type->name, operations[operation].name, names[engine],
               cpu[engine][SAMPLE_COUNT / 2], wall[engine][SAMPLE_COUNT / 2],
               cpu[engine][SAMPLE_COUNT / 2] / cpu[0][SAMPLE_COUNT / 2],
               wall[engine][SAMPLE_COUNT / 2] / wall[0][SAMPLE_COUNT / 2]);
    printf("owning/gmp\t%s\t%s\t%.9g\t%.9g\n", type->name, operations[operation].name,
           cpu[2][SAMPLE_COUNT / 2] / cpu[3][SAMPLE_COUNT / 2],
           wall[2][SAMPLE_COUNT / 2] / wall[3][SAMPLE_COUNT / 2]);
    release(&f);
}

/* Measure every requested primitive type without hiding the numerical facade or ownership cost. */
int main(void)
{
    bool scoped = getenv("NUMBER2_BENCH_SCOPE") != NULL;
    num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
    require(!scoped || scope);
    for (size_t type = 0; type < sizeof(types) / sizeof(*types); ++type)
        for (size_t operation = 0; operation < sizeof(operations) / sizeof(*operations); ++operation)
            benchmark(&types[type], operation);
    num2_scope_leave(&scope);
    return 0;
}
