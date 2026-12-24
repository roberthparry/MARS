/**
 * @file number2_sequences.c
 * @brief Exact factorials, Fibonacci numbers, binomial coefficients and partition counts.
 *
 * Factorials use balanced products with bounded native batches. Fibonacci uses
 * logarithmically many doubling steps. Euler's pentagonal recurrence supplies
 * partition counts, retaining exact integer values throughout each calculation.
 * Rational binomial upper arguments use integer coefficient products and one final fraction reduction.
 * Real and complex upper arguments share a balanced falling product and guarded source recapture;
 * the lower argument must have an exact integral mathematical value.
 */
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMZ_SEQUENCES_INTERNAL_ACCESS
#include "numz_sequences.h"
#define MARS_NUMZ_PRODUCTS_INTERNAL_ACCESS
#include "numz_products.h"
#define MARS_NUMZ_ROOT_INTERNAL_ACCESS
#include "numz_root.h"

#if !defined(MARS_NUMBER2_OWNED_ENTRY_NATIVE)
/* Form balanced exact products rather than growing one accumulator for every factor. */
number2_t num2_factorial(unsigned long n)
{
    return numz_factorial_owned(n);
}

/* Select the exact two-square integer sequence implementation without exposing its workspace. */
number2_t num2_fibonacci(unsigned long n)
{
    return numz_fibonacci(n);
}
#endif

static number2_t binomial_short_coefficients(number2_t a, number2_t b, unsigned long terms, bool *matched)
{
    number2_integer_view_t numerator, denominator;
    *matched = terms <= 32 && num2_integer_borrow_pair(&a, &b, &numerator, &denominator) &&
               numerator.count <= 1 && denominator.count == 1 &&
               (!numerator.count || numerator.words[0] <= UINT32_MAX) && denominator.words[0] <= UINT32_MAX;
    if (!*matched)
        return (number2_t){0};
    uint64_t factors[32], n[32], d[32];
    size_t scratch_count = numz_binomial_storage_words(1, 32);
    uint64_t scratch[scratch_count];
    int64_t factor = numerator.count ? (int64_t)numerator.words[0] : 0;
    if (numerator.negative)
        factor = -factor;
    bool negative = false;
    for (size_t i = 0; i < terms; ++i) {
        if (!factor)
            return num2_new();
        negative ^= factor < 0;
        factors[i] = factor < 0 ? (uint64_t)-factor : (uint64_t)factor;
        factor -= (int64_t)denominator.words[0];
    }
    size_t nc = numz_factor_product_words(n, factors, terms, scratch);
    for (size_t i = 0; i < terms; ++i)
        factors[i] = denominator.words[0] * (i + 1);
    size_t dc = numz_factor_product_words(d, factors, terms, scratch);
    number2_t top = num2_integer_from_words(n, nc, negative);
    number2_t bottom = num2_is_valid(top) ? num2_integer_from_words(d, dc, false) : (number2_t){0};
    number2_t result = num2_is_valid(top) && num2_is_valid(bottom) ? num2_div(top, bottom) : (number2_t){0};
    num2_destroy(&bottom);
    num2_destroy(&top);
    return result;
}

static number2_t binomial_rational(number2_t n, number2_t k)
{
    if (num2_sign(k) < 0)
        return num2_new();
    if (num2_is_zero(k))
        return num2_create_from_long(1);
    if (num2_is_one(k))
        return num2_clone(n);
    unsigned long terms;
    if (!num2_to_ulong(k, &terms)) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    number2_t a = {0}, b = {0}, power = {0}, factorial = {0}, denominator = {0};
    number2_t numerator = {0}, factor = {0}, result = {0};
    if (!num2_get_fraction_parts(n, &a, &b))
        goto finish;
    bool matched;
    result = binomial_short_coefficients(a, b, terms, &matched);
    if (matched)
        goto finish;
    /* Prove/allocate the denominator bound before any potentially long product loop. */
    power = num2_pow(b, k);
    if (!num2_is_valid(power))
        goto finish;
    factorial = num2_factorial(terms);
    if (!num2_is_valid(factorial))
        goto finish;
    denominator = num2_mul(power, factorial);
    if (!num2_is_valid(denominator))
        goto finish;
    numerator = num2_clone(a);
    factor = num2_clone(a);
    if (!num2_is_valid(numerator) || !num2_is_valid(factor))
        goto finish;
    /* C(a/b,k) = a(a-b)...(a-(k-1)b) / (b^k k!); reduce once at publication. */
    for (unsigned long i = 1; i < terms; ++i) {
        if (!num2_integer_take(&factor, num2_sub(factor, b)) ||
            !num2_integer_take(&numerator, num2_mul(numerator, factor)))
            goto finish;
    }
    result = num2_div(numerator, denominator);
finish:
    num2_destroy(&a);
    num2_destroy(&b);
    num2_destroy(&power);
    num2_destroy(&factorial);
    num2_destroy(&denominator);
    num2_destroy(&numerator);
    num2_destroy(&factor);
    return result;
}

static number2_t falling_product(number2_t n, unsigned long start, unsigned long count)
{
    if (count == 1)
        return num2_add_long(n, -(long)start);
    unsigned long half = count / 2;
    number2_t left = falling_product(n, start, half);
    number2_t right = num2_is_valid(left) ? falling_product(n, start + half, count - half) : (number2_t){0};
    number2_t result = num2_is_valid(left) && num2_is_valid(right) ? num2_mul(left, right) : (number2_t){0};
    num2_destroy(&left);
    num2_destroy(&right);
    return result;
}

static number2_t binomial_product(unsigned long count, number2_t n)
{
    number2_t numerator = falling_product(n, 0, count);
    number2_t denominator = num2_is_valid(numerator) ? num2_factorial(count) : (number2_t){0};
    number2_t result = num2_is_valid(denominator) ? num2_div(numerator, denominator) : (number2_t){0};
    num2_destroy(&numerator);
    num2_destroy(&denominator);
    return result;
}

typedef struct {
    number2_t source, denominator;
    unsigned long count;
    size_t working;
} binomial_request_t;

static numf_t *falling_real(const numf_t *n, unsigned long start, unsigned long count, size_t precision)
{
    if (count == 1)
        return numf_with_long(n, -(long)start, NUMF_ADD, precision);
    unsigned long half = count / 2;
    numf_t *left = falling_real(n, start, half, precision);
    numf_t *right = left ? falling_real(n, start + half, count - half, precision) : NULL;
    numf_t *result = right ? numf_binary(left, right, NUMF_MULTIPLY, precision) : NULL;
    numf_free(left);
    numf_free(right);
    return result;
}

static void *binomial_real_workspace(void *context)
{
    const binomial_request_t *request = context;
    numr_t real = num2_real_borrow(request->source);
    numf_t *owned = NULL;
    const numf_t *input = numr_float_operand(&real, request->working, &owned);
    numf_t *product = input ? falling_real(input, 0, request->count, request->working) : NULL;
    numf_t *result = product ? numf_binary_fraction(product, NUM2_ONE, request->denominator,
                                                   NUMF_MULTIPLY, false, request->working) : NULL;
    numf_free(owned);
    numf_free(product);
    if (result && !numf_escape(&result)) {
        numf_free(result);
        result = NULL;
    }
    return result;
}

static number2_t binomial_work(const void *context, size_t precision)
{
    const binomial_request_t *request = context;
    if (num2_backend_of(&request->source)->kind == NUMBER2_FLOAT) {
        binomial_request_t work = *request;
        work.working = precision;
        return num2_float_publish(numf_workspace_run(binomial_real_workspace, &work));
    }
    number2_t input = num2_const_prec(request->source, precision);
    number2_t numerator = num2_is_valid(input) ? falling_product(input, 0, request->count) : (number2_t){0};
    number2_t result = num2_is_valid(numerator) ? num2_div(numerator, request->denominator) : (number2_t){0};
    num2_destroy(&input);
    num2_destroy(&numerator);
    return result;
}

static number2_t binomial_numerical(number2_t n, number2_t k)
{
    if (num2_sign(k) < 0)
        return num2_clone(NUM2_ZERO);
    if (num2_is_zero(k))
        return num2_clone(NUM2_ONE);
    if (num2_is_one(k))
        return num2_clone(n);
    binomial_request_t request = {.source = n};
    if (!num2_to_ulong(k, &request.count) || request.count > 4096) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    if (num2_is_exact(n))
        return binomial_product(request.count, n);
    size_t precision = num2_get_effective_prec_bits(n);
    bool handled;
    number2_t result = num2_exact_mixed_polynomial(n, request.count, binomial_product, precision, &handled);
    if (handled)
        return result;
    request.denominator = num2_factorial(request.count);
    if (num2_is_valid(request.denominator))
        result = num2_refine_math(&request, precision, binomial_work);
    num2_destroy(&request.denominator);
    return result;
}

/* Stored dyadics such as 3.0 are integral indices; rounded named constants never become indices. */
static number2_t binomial_index(number2_t k)
{
    if (num2_integer_storage(k))
        return num2_clone(k);
    if (!num2_is_real(k)) {
        errno = EINVAL;
        return (number2_t){0};
    }
    number2_t real = num2_real_part(k), numerator = {0}, denominator = {0};
    bool named = num2_is_valid(real) && num2_constant_name(real);
    bool captured = !named && num2_is_valid(real) && num2_get_fraction_parts(real, &numerator, &denominator);
    num2_destroy(&real);
    bool integral = captured && num2_is_one(denominator);
    num2_destroy(&denominator);
    if (!integral) {
        num2_destroy(&numerator);
        if (named || captured)
            errno = EINVAL;
    }
    return numerator;
}

/* Share the family dispatch while retaining the specialised integer product kernel unchanged. */
number2_t num2_binomial(const number2_t n, const number2_t k)
{
    static number2_t (*const methods[NUMBER2_KIND_COUNT])(number2_t, number2_t) = {
        [NUMBER2_INTEGER]  = numz_binomial_owned,
        [NUMBER2_U16]      = numz_binomial_owned,
        [NUMBER2_I16]      = numz_binomial_owned,
        [NUMBER2_U32]      = numz_binomial_owned,
        [NUMBER2_I32]      = numz_binomial_owned,
        [NUMBER2_U64]      = numz_binomial_owned,
        [NUMBER2_I64]      = numz_binomial_owned,
        [NUMBER2_U128]     = numz_binomial_owned,
        [NUMBER2_I128]     = numz_binomial_owned,
        [NUMBER2_RATIONAL] = binomial_rational,
        [NUMBER2_FLOAT]    = binomial_numerical,
        [NUMBER2_COMPLEX]  = binomial_numerical,
    };
    const number2_backend_t *backend = num2_backend_of(&n);
    if (!backend || !num2_is_valid(k)) {
        errno = EINVAL;
        return (number2_t){0};
    }
    if (num2_integer_storage(k))
        return methods[backend->kind](n, k);
    number2_t index = binomial_index(k);
    number2_t result = num2_is_valid(index) ? methods[backend->kind](n, index) : (number2_t){0};
    num2_destroy(&index);
    return result;
}

/* Euler's pentagonal recurrence counts unordered positive summands exactly. */
number2_t num2_partition(const number2_t number)
{
    if (!num2_integer_storage(number))
        return (number2_t){0};
    if (num2_sign(number) < 0)
        return num2_new();
    if (num2_word_count(&number) > 1 || num2_word(&number, 0) >= SIZE_MAX / sizeof(number2_t)) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    return numz_partition((unsigned long)num2_word(&number, 0));
}

/* Adjacent values share native prefixes and every multiword square in the concrete integer implementation. */
int num2_fibonacci_pair(unsigned long n, number2_t *current, number2_t *previous)
{
    return numz_fibonacci_pair(n, current, previous);
}

/* Lucas values share the native prefixes and borrowed doubling frames of Fibonacci. */
int num2_lucas_pair(unsigned long n, number2_t *current, number2_t *previous)
{
    if (!previous) {
        errno = EINVAL;
        return -1;
    }
    return numz_lucas_values(n, current, previous);
}

#if !defined(MARS_NUMBER2_OWNED_ENTRY_NATIVE)
/* Construct just L(n), without an owning predecessor or intermediate arithmetic values. */
number2_t num2_lucas(unsigned long n)
{
    return numz_lucas(n);
}
#endif

/* Only recursive products require the full checked scratch-storage policy. */
static __attribute__((noinline)) number2_t large_packed_product(const uint64_t *factors, size_t count)
{
    size_t work = numz_binomial_storage_words(1, count);
    if (work == SIZE_MAX || count > SIZE_MAX / sizeof(uint64_t) - work) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    uint64_t small[512], *storage = count + work <= 512 ? small : malloc((count + work) * sizeof(*storage));
    if (!storage)
        return (number2_t){0};
    size_t used = numz_factor_product_words(storage, factors, count, storage + count);
    number2_t result = num2_integer_from_words(storage, used, false);
    if (storage != small)
        free(storage);
    return result;
}

/* The leaf kernel needs no workspace for up to three packed factors. */
static number2_t packed_product(const uint64_t *factors, size_t count)
{
    if (count > 3)
        return large_packed_product(factors, count);
    uint64_t words[3];
    size_t used = numz_factor_product_words(words, factors, count, NULL);
    return num2_integer_from_words(words, used, false);
}

/* Pack consecutive native factors once; the shared word tree owns no intermediate numbers. */
number2_t num2_multifactorial(unsigned long n, unsigned long step)
{
    if (!step) {
        errno = EDOM;
        return (number2_t){0};
    }
    if (!n)
        return num2_create_from_long(1);
    if (step == 2 && !(n & 1))
        return numz_even_double_factorial_owned(n);
    unsigned long terms = (n - 1) / step + 1;
    if (terms > SIZE_MAX / sizeof(uint64_t)) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    uint64_t small[128], *factors = terms <= 128 ? small : malloc(terms * sizeof(*factors));
    if (!factors)
        return (number2_t){0};
    uint64_t batch = 1;
    size_t count = 0;
    for (unsigned long factor = (n - 1) % step + 1;; factor += step) {
        uint64_t next;
        if (__builtin_mul_overflow(batch, factor, &next)) {
            factors[count++] = batch;
            batch = factor;
        } else {
            batch = next;
        }
        if (factor == n)
            break;
    }
    factors[count++] = batch;
    number2_t result = packed_product(factors, count);
    if (factors != small)
        free(factors);
    return result;
}

static number2_t prime_product(const uint64_t *sieve, unsigned long n, size_t slots)
{
    size_t capacity = 128;
    if (n > 1024) {
        unsigned width = 64 - (unsigned)__builtin_clzl(n);
        capacity = 1 + (n / 2) / (64 / width);
    }
    if (capacity > SIZE_MAX / sizeof(uint64_t)) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    uint64_t small[128], *factors = capacity <= 128 ? small : malloc(capacity * sizeof(*factors));
    if (!factors)
        return (number2_t){0};
    uint64_t batch = 2;
    uint64_t limit = UINT64_MAX / n;
    size_t count = 0;
    size_t blocks = (slots - 1) / 64 + 1;
    for (size_t block = 0; block < blocks; ++block) {
        uint64_t candidates = ~sieve[block];
        if (block + 1 == blocks && slots % 64)
            candidates &= UINT64_MAX >> (64 - slots % 64);
        while (candidates) {
            unsigned bit = (unsigned)__builtin_ctzll(candidates);
            unsigned long prime = (unsigned long)(block * 128 + 2 * bit + 1);
            if (batch > limit) {
                factors[count++] = batch;
                batch = prime;
            } else {
                batch *= prime;
            }
            candidates &= candidates - 1;
        }
    }
    factors[count++] = batch;
    number2_t result = packed_product(factors, count);
    if (factors != small)
        free(factors);
    return result;
}

/* Composite bits for odd values 1..1023, independently enumerated by trial division.
 * This bounded bootstrap seeds the same sieve for all inputs; larger spans are marked below. */
static const uint64_t prime_sieve_seed[8] = {
    UINT64_C(0x7e92ed659b4b3491),
    UINT64_C(0xde697df279b5b3cd),
    UINT64_C(0x5b769edfa5fbcb36),
    UINT64_C(0xb5d77d2ed679eebb),
    UINT64_C(0xf7cb66decdbdbfcf),
    UINT64_C(0xeb75b77bbddaf9b4),
    UINT64_C(0xf4bf4bf793cfbdfa),
    UINT64_C(0x9afb76d7edaef75f)
};

/* Sieve odd candidates once, pack native products, then multiply through a balanced tree. */
number2_t num2_primorial(unsigned long n)
{
    if (n < 2)
        return num2_create_from_long(1);
    size_t slots = (size_t)(n / 2 + (n & 1)), blocks = (slots - 1) / 64 + 1;
    if (blocks > SIZE_MAX / sizeof(uint64_t)) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    size_t bytes = blocks * sizeof(uint64_t);
    uint64_t small[16], *sieve = blocks <= 16 ? small : malloc(bytes);
    if (!sieve)
        return (number2_t){0};
    size_t seed = blocks < 8 ? blocks : 8;
    memcpy(sieve, prime_sieve_seed, seed * sizeof(*sieve));
    memset(sieve + seed, 0, (blocks - seed) * sizeof(*sieve));
    unsigned long last = blocks <= 8 ? 0 : (unsigned long)numz_isqrt_word(n);
    for (unsigned long p = 3; p <= last; p += 2) {
        if (sieve[(p / 2) / 64] & (UINT64_C(1) << ((p / 2) % 64)))
            continue;
        unsigned long step = 2 * p;
        unsigned long first = p * p;
        if (first < 1024) {
            first = 1024 + (p - 1024 % p) % p;
            if (!(first & 1))
                first += p;
        }
        if (first > n)
            continue;
        for (unsigned long multiple = first;; multiple += step) {
            sieve[(multiple / 2) / 64] |= UINT64_C(1) << ((multiple / 2) % 64);
            if (n - multiple < step)
                break;
        }
    }
    number2_t result = prime_product(sieve, n, slots);
    if (sieve != small)
        free(sieve);
    return result;
}
