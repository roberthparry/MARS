/**
 * @file numz_modular_power.c
 * @brief Exact buffered modular exponentiation with odd-modulus Montgomery reduction.
 *
 * One conversion places the signed base in radix-scaled form. Squaring and
 * multiplication then reuse fixed residue and product spans, without division
 * or numerical ownership changes per exponent bit. Final cancellation restores
 * the ordinary residue. The owner supplies all workspace and constructs only
 * the final result; arbitrary-width exponents and leading zero residues remain exact.
 */
#include <stdint.h>
#include <string.h>

#define MARS_NUMZ_WORDS_INTERNAL_ACCESS
#include "numz_words.h"
#define MARS_NUMZ_MULTIPLY_INTERNAL_ACCESS
#include "numz_multiply.h"
#define MARS_NUMZ_DIVIDE_INTERNAL_ACCESS
#include "numz_divide.h"
#define MARS_NUMZ_MODULAR_INTERNAL_ACCESS
#include "numz_modular.h"

typedef struct _modular_plan_t modular_plan_t;

struct _modular_plan_t {
    const uint64_t *modulus;
    size_t count;
    uint64_t inverse;
    uint64_t *product;
    uint64_t *multiply_workspace;
    void (*multiply)(uint64_t *, const uint64_t *, const uint64_t *, const modular_plan_t *);
    void (*finish)(uint64_t *, const uint64_t *, const modular_plan_t *);
};

static size_t normalised_count(const uint64_t *words, size_t count)
{
    while (count && !words[count - 1])
        --count;
    return count;
}

/* Reserve one conversion frame or one recursive product frame, whichever is larger. */
size_t numz_powmod_storage_words(size_t base_count, size_t modulus_count)
{
    size_t limit = SIZE_MAX / sizeof(uint64_t);
    if (!modulus_count || modulus_count > (limit - 3) / 7 || base_count > (limit - 5 * modulus_count - 3) / 3)
        return SIZE_MAX;
    size_t conversion = 3 * base_count + 3 * modulus_count + 3;
    size_t multiply = numz_multiply_workspace_words(modulus_count, modulus_count);
    size_t square = numz_square_workspace_words(modulus_count);
    if (square > multiply)
        multiply = square;
    if (multiply == SIZE_MAX || multiply > limit - 4 * modulus_count - 2)
        return SIZE_MAX;
    size_t product = 2 * modulus_count + 2 + multiply;
    return 2 * modulus_count + (conversion > product ? conversion : product);
}

static void cancel_product(uint64_t *output, const modular_plan_t *plan)
{
    numz_montgomery_reduce(output, plan->product, plan->modulus, plan->count, plan->inverse);
}

static void multiply_residue(uint64_t *output, const uint64_t *left, const uint64_t *right,
                              const modular_plan_t *plan)
{
    size_t na = normalised_count(left, plan->count), nb = normalised_count(right, plan->count);
    if (left == right)
        (void)numz_multiply_square(plan->product, left, na, plan->multiply_workspace);
    else
        (void)numz_multiply_words(plan->product, left, na, right, nb, plan->multiply_workspace);
    size_t written = na && nb ? na + nb : 0;
    memset(plan->product + written, 0, (2 * plan->count + 1 - written) * sizeof(uint64_t));
    cancel_product(output, plan);
}

static void multiply_pair(uint64_t *output, const uint64_t *left, const uint64_t *right,
                           const modular_plan_t *plan)
{
    numz_montgomery_pair(output, left, right, plan->modulus, plan->inverse);
}

static void multiply_base(uint64_t *output, const uint64_t *left, const uint64_t *right,
                           const modular_plan_t *plan)
{
    if (left == right)
        (void)numz_words_square(plan->product, left, plan->count);
    else
        (void)numz_words_mul(plan->product, left, plan->count, right, plan->count);
    plan->product[2 * plan->count] = 0;
    cancel_product(output, plan);
}

static void finish_residue(uint64_t *output, const uint64_t *residue, const modular_plan_t *plan)
{
    memcpy(plan->product, residue, plan->count * sizeof(*residue));
    memset(plan->product + plan->count, 0, (plan->count + 1) * sizeof(*plan->product));
    cancel_product(output, plan);
}

static void finish_pair(uint64_t *output, const uint64_t *residue, const modular_plan_t *plan)
{
    numz_montgomery_pair_exit(output, residue, plan->modulus, plan->inverse);
}

static void convert_base(uint64_t *output, const uint64_t *base, size_t base_count,
                           const uint64_t *modulus, size_t n, uint64_t *workspace)
{
    if (n == 1) {
        uint64_t residue = numz_remainder_word(base, base_count, modulus[0]);
        output[0] = numz_divide_digit(residue, 0, modulus[0]).remainder;
        return;
    }
    size_t count = n + base_count;
    uint64_t *quotient = workspace + count, *division = quotient + base_count + 1;
    memset(workspace, 0, n * sizeof(*workspace));
    memcpy(workspace + n, base, base_count * sizeof(*base));
    if (n == 2) {
        unsigned __int128 divisor = ((unsigned __int128)modulus[1] << 64) | modulus[0];
        unsigned __int128 residue = numz_remainder_pair(workspace, count, divisor);
        output[0] = (uint64_t)residue;
        output[1] = (uint64_t)(residue >> 64);
        return;
    }
    size_t rest;
    (void)numz_divide_magnitudes(quotient, output, workspace, count, modulus, n, division, &rest);
}

/* Consume every exponent bit in fixed buffers; only the final ordinary residue is published. */
size_t numz_powmod_odd_words(uint64_t *output, const uint64_t *base, size_t base_count, bool negative,
                             const uint64_t *exponent, size_t exponent_count,
                             const uint64_t *modulus, size_t modulus_count, uint64_t *workspace)
{
    size_t n = modulus_count;
    if (!exponent_count) {
        output[0] = 1;
        return 1;
    }
    if (!base_count)
        return 0;
    uint64_t *scaled = workspace, *result = scaled + n, *temporary = result + n;
    convert_base(scaled, base, base_count, modulus, n, temporary);
    if (!normalised_count(scaled, n))
        return 0;
    if (negative)
        (void)numz_words_sub(scaled, modulus, scaled, n);
    uint64_t inverse = numz_odd_inverse_bytes[(modulus[0] & 255) / 2];
    for (unsigned i = 0; i < 3; ++i)
        inverse *= 2 - modulus[0] * inverse;
    static const struct {
        void (*multiply)(uint64_t *, const uint64_t *, const uint64_t *, const modular_plan_t *);
        void (*finish)(uint64_t *, const uint64_t *, const modular_plan_t *);
    } methods[3] = {
        [0] = {multiply_residue, finish_residue},
        [1] = {multiply_pair,    finish_pair   },
        [2] = {multiply_base,    finish_residue},
    };
    unsigned method = n == 2 ? 1 : (n <= 9 ? 2 : 0);
    modular_plan_t plan = {modulus, n, 0 - inverse, temporary, temporary + 2 * n + 2,
                            methods[method].multiply, methods[method].finish};
    memcpy(result, scaled, n * sizeof(*result));
    size_t word = exponent_count - 1;
    unsigned bit = 63 - (unsigned)__builtin_clzll(exponent[word]);
    while (bit || word) {
        if (bit)
            --bit;
        else {
            --word;
            bit = 63;
        }
        plan.multiply(result, result, result, &plan);
        if ((exponent[word] >> bit) & 1)
            plan.multiply(result, result, scaled, &plan);
    }
    plan.finish(output, result, &plan);
    return normalised_count(output, n);
}
