/**
 * @file test_numz_multiply_fft_methods.c
 * @brief Independent field-arithmetic and exact-boundary checks for portable and native transform callbacks.
 *
 * Ordinary modular arithmetic supplies an independent Montgomery reference.
 * Every prime, primitive root, conversion constant and reconstruction factor is
 * verified independently. Byte-misaligned spans, arbitrary vector tails and
 * protected input/output boundaries exercise complete callback contracts.
 * These are ordinary regression fixtures, with no external memory-tool dependency.
 */
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define MARS_NUMZ_MULTIPLY_FFT_INTERNAL_ACCESS
#include "numz_multiply_fft.h"

static size_t checks;
static uint64_t state = UINT64_C(0xdb736fde8291a045);

static void require(bool ok, const char *message)
{
    ++checks;
    if (!ok) {
        fprintf(stderr, "Transform callback failure: %s\n", message);
        exit(1);
    }
}

static uint64_t random_word(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static uint32_t power(uint32_t value, uint32_t exponent, uint32_t modulus)
{
    uint64_t result = 1, factor = value;
    while (exponent) {
        if (exponent & 1)
            result = result * factor % modulus;
        factor = factor * factor % modulus;
        exponent >>= 1;
    }
    return result;
}

static uint32_t reference_product(uint32_t left, uint32_t right, uint32_t modulus, uint32_t inverse_r)
{
    return (__uint128_t)left * right * inverse_r % modulus;
}

static void put(unsigned char *data, size_t index, uint32_t value)
{
    memcpy(data + 4 * index, &value, sizeof(value));
}

static uint32_t get(const unsigned char *data, size_t index)
{
    uint32_t value;
    memcpy(&value, data + 4 * index, sizeof(value));
    return value;
}

static void check_residues(const unsigned char *actual, const unsigned char *expected,
                           size_t offset, size_t count, uint32_t modulus)
{
    require(!memcmp(actual, expected, offset), "unmodified leading sentinel bytes");
    for (size_t i = 0; i < count; ++i) {
        uint32_t value = get(actual + offset, i);
        require(value < 2 * modulus, "lazy result is below twice the prime");
        require(value % modulus == get(expected + offset, i), "exact residue of lazy arithmetic");
    }
    require(!memcmp(actual + offset + 4 * count, expected + offset + 4 * count, 1200 - offset - 4 * count),
            "unmodified trailing sentinel bytes");
}

static void check_spans(const numz_multiply_fft_methods_t *methods, uint32_t p, uint32_t inverse,
                        uint32_t one, uint32_t square)
{
    uint32_t inverse_r = power(one, p - 2, p);
    uint64_t input[40];
    for (size_t i = 0; i < 40; ++i)
        input[i] = i % 3 ? random_word() : UINT64_MAX;
    unsigned char data[1200], right[1200], roots[1200], expected[1200];
    for (size_t offset = 0; offset < 8; ++offset) {
        unsigned char *a = data + 16 + offset, *b = right + 16 + offset;
        unsigned char *w = roots + 16 + offset, *want = expected + 16 + offset;
        for (size_t n = 0; n <= 79; ++n) {
            memset(data, 0x5a, sizeof(data));
            memset(expected, 0x5a, sizeof(expected));
            size_t words = n / 2;
            methods->import(a, n, input, words, p, inverse, square);
            for (size_t i = 0; i < n; ++i) {
                uint32_t digit = i < 2 * words ? input[i / 2] >> (32 * (i % 2)) : 0;
                put(want, i, (uint64_t)digit * one % p);
            }
            require(!memcmp(data, expected, sizeof(data)), "import, padding and unaligned output bounds");
            uint32_t root = random_word() % p, seed = n & 1 ? random_word() % p : one, value = seed;
            memset(roots, 0x5a, sizeof(roots));
            memset(expected, 0x5a, sizeof(expected));
            methods->powers(w, n, root, seed, p, inverse);
            for (size_t i = 0; i < n; ++i) {
                put(want, i, value);
                value = reference_product(value, root, p, inverse_r);
            }
            require(!memcmp(roots, expected, sizeof(roots)), "consecutive powers and arbitrary vector tails");
            uint32_t factor = random_word() % p;
            for (size_t i = 0; i < n; ++i)
                put(want, i, reference_product(get(a, i), factor, p, inverse_r));
            methods->scale(a, n, factor, p, inverse);
            require(!memcmp(data, expected, sizeof(data)), "scale and unaligned bounded tail");
            for (size_t i = 0; i < n; ++i) {
                uint32_t y = i % 3 ? random_word() % p : p - 1;
                put(b, i, y);
                put(want, i, reference_product(get(a, i), y, p, inverse_r));
            }
            methods->pointwise(a, b, n, p, inverse);
            check_residues(data, expected, 16 + offset, n, p);
            for (size_t i = 0; i < n; ++i)
                put(want, i, reference_product(get(a, i), get(a, i), p, inverse_r));
            methods->pointwise(a, a, n, p, inverse);
            check_residues(data, expected, 16 + offset, n, p);
        }
        for (size_t n = 2; n <= 256; n *= 2) {
            for (size_t width = 2; width <= n; width *= 2) {
                memset(data, 0x5a, sizeof(data));
                memset(expected, 0x5a, sizeof(expected));
                for (size_t i = 0; i < n; ++i)
                    put(a, i, i % 3 ? random_word() % (2 * p) : 2 * p - 1);
                for (size_t i = 0; i < width / 2; ++i)
                    put(w, i, i ? random_word() % p : one);
                for (size_t start = 0; start < n; start += width) {
                    for (size_t i = 0; i < width / 2; ++i) {
                        uint32_t x = get(a, start + i), y = get(a, start + width / 2 + i);
                        put(want, start + i, ((uint64_t)x + y) % p);
                        uint32_t difference = ((uint64_t)x + 2 * p - y) % p;
                        put(want, start + width / 2 + i, reference_product(difference, get(w, i), p, inverse_r));
                    }
                }
                methods->forward(a, n, width, w, p, inverse);
                check_residues(data, expected, 16 + offset, n, p);
                for (size_t start = 0; start < n; start += width) {
                    for (size_t i = 0; i < width / 2; ++i) {
                        uint32_t x = get(a, start + i);
                        uint32_t y = reference_product(get(a, start + width / 2 + i), get(w, i), p, inverse_r);
                        put(want, start + i, ((uint64_t)x + y) % p);
                        put(want, start + width / 2 + i, ((uint64_t)x + p - y) % p);
                    }
                }
                methods->inverse(a, n, width, w, p, inverse);
                check_residues(data, expected, 16 + offset, n, p);
                if (width == n) {
                    uint32_t scale = power(n, p - 2, p), factor = scale;
                    uint32_t base = power(7, (p - 1) / n, p);
                    for (size_t i = 0; i < n / 2; ++i) {
                        put(w, i, factor);
                        factor = (uint64_t)factor * base % p;
                    }
                    for (size_t i = 0; i < n / 2; ++i) {
                        uint32_t x = reference_product(get(a, i), scale, p, inverse_r);
                        uint32_t y = reference_product(get(a, n / 2 + i), get(w, i), p, inverse_r);
                        put(want, i, ((uint64_t)x + y) % p);
                        put(want, n / 2 + i, ((uint64_t)x + p - y) % p);
                    }
                    methods->normalise(a, n, n, w, p, inverse);
                    require(!memcmp(data, expected, sizeof(data)), "final stage returns canonical ordinary residues");
                }
            }
        }
    }
    methods->import(NULL, 0, NULL, 0, p, inverse, square);
    methods->powers(NULL, 0, one, one, p, inverse);
    methods->scale(NULL, 0, one, p, inverse);
    methods->pointwise(NULL, NULL, 0, p, inverse);
}

static void check_guard_pages(const numz_multiply_fft_methods_t *methods, uint32_t p, uint32_t inverse,
                              uint32_t one, uint32_t square)
{
    long page_query = sysconf(_SC_PAGESIZE);
    require(page_query >= 4096, "system page size");
    size_t page = (size_t)page_query;
    unsigned char *input = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    unsigned char *output = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    require(input != MAP_FAILED && output != MAP_FAILED, "guarded fixture mappings");
    require(mprotect(input + page, page, PROT_NONE) == 0 && mprotect(output + page, page, PROT_NONE) == 0,
            "protected boundaries");
    for (size_t n = 0; n <= 33; ++n) {
        uint64_t *words = (uint64_t *)(void *)(input + page - n * sizeof(uint64_t));
        for (size_t i = 0; i < n; ++i)
            words[i] = UINT64_MAX - i;
        unsigned char *residues = output + page - 8 * n;
        methods->import(residues, 2 * n, words, n, p, inverse, square);
        for (size_t i = 0; i < 2 * n; ++i) {
            uint32_t digit = words[i / 2] >> (32 * (i % 2));
            require(get(residues, i) == (uint64_t)digit * one % p, "guarded input and output, odd word tail");
        }
    }
    uint32_t inverse_r = power(one, p - 2, p);
    for (size_t n = 0; n <= 33; ++n) {
        unsigned char *residues = output + page - 4 * n;
        methods->powers(residues, n, one, one, p, inverse);
        methods->scale(residues, n, one, p, inverse);
        methods->pointwise(residues, residues, n, p, inverse);
        for (size_t i = 0; i < n; ++i)
            require(get(residues, i) % p == reference_product(one, one, p, inverse_r), "guarded callback tails");
    }
    require(munmap(input, 2 * page) == 0 && munmap(output, 2 * page) == 0, "release guarded fixture mappings");
}

/* Independently derive every prime constant before checking each available arithmetic backend. */
int main(void)
{
    const uint32_t primes[] = {469762049, 167772161, 377487361};
    const uint32_t generators[] = {3, 3, 7};
    const uint32_t inverses[] = {469762047, 167772159, 377487359};
    const uint32_t ones[] = {67108855, 100663271, 142606325};
    const uint32_t squares[] = {460175152, 40265974, 97121569};
    const unsigned factors[][3] = {{2, 7, 0}, {2, 5, 0}, {2, 3, 5}};
    const numz_multiply_fft_methods_t portable = {
        numz_multiply_fft_forward_c, numz_multiply_fft_inverse_c, numz_multiply_fft_pointwise_c, numz_multiply_fft_powers_c,
        numz_multiply_fft_import_c, numz_multiply_fft_scale_c, numz_multiply_fft_normalise_c
    };
    const numz_multiply_fft_methods_t *methods[] = {&portable, NULL};
#if defined(MARS_NUMZ_MULTIPLY_FFT_NATIVE)
    methods[1] = numz_multiply_fft_native_methods();
#endif
    for (size_t field = 0; field < 3; ++field) {
        uint32_t p = primes[field];
        for (uint32_t d = 2; (uint64_t)d * d <= p; ++d)
            require(p % d != 0, "prime modulus by independent trial division");
        for (size_t i = 0; i < 3; ++i)
            if (factors[field][i])
                require(power(generators[field], (p - 1) / factors[field][i], p) != 1, "primitive generator order");
        require((uint32_t)((uint64_t)p * inverses[field]) == UINT32_MAX, "negative Montgomery inverse");
        require((UINT64_C(1) << 32) % p == ones[field], "Montgomery unity");
        require((uint64_t)ones[field] * ones[field] % p == squares[field], "Montgomery conversion square");
        for (size_t engine = 0; engine < 2; ++engine) {
            if (!methods[engine])
                continue;
            check_spans(methods[engine], p, inverses[field], ones[field], squares[field]);
            check_guard_pages(methods[engine], p, inverses[field], ones[field], squares[field]);
        }
    }
    const uint64_t pair = (uint64_t)primes[0] * primes[1];
    require((uint64_t)(primes[0] % primes[1]) * UINT64_C(130489458) % primes[1] == 1, "first CRT inverse");
    require((pair % primes[2]) * UINT64_C(308853288) % primes[2] == 1, "second CRT inverse");
    require((__uint128_t)pair * primes[2] > ((__uint128_t)1 << 84), "combined coefficient range");
    printf("PASS transform callbacks and guard pages: %zu assertions; native=%s\n", checks,
           methods[1] ? "yes" : "no");
    return 0;
}
