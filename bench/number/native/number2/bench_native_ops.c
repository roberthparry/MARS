/**
 * @file bench_native_ops.c
 * @brief Explicit primitive arithmetic for each requested signed and unsigned integer width.
 *
 * Each function operates on actual typed arrays. There is no indirect call inside a native
 * batch and no volatile operand, competitor code, numerical wrapper or generated C macro.
 */
#include <stddef.h>
#include <stdint.h>

#define MARS_NUMBER2_BENCH_NATIVE_INTERNAL_ACCESS
#include "bench_native_internal.h"

void native_u16_add(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const uint16_t *left = a, *right = b;
    uint16_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (uint16_t)(left[i] + right[i]);
}

void native_u16_sub(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const uint16_t *left = a, *right = b;
    uint16_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (uint16_t)(left[i] - right[i]);
}

void native_u16_mul(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const uint16_t *left = a, *right = b;
    uint16_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (uint16_t)((uint32_t)left[i] * right[i]);
}

void native_u16_divmod(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const uint16_t *left = a, *right = b;
    uint16_t *result = out;
    uint16_t *remainder = rest;
    for (size_t i = 0; i < count; ++i) {
        result[i] = (uint16_t)(left[i] / right[i]);
        remainder[i] = (uint16_t)(left[i] % right[i]);
    }
}

void native_i16_add(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const int16_t *left = a, *right = b;
    int16_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (int16_t)(left[i] + right[i]);
}

void native_i16_sub(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const int16_t *left = a, *right = b;
    int16_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (int16_t)(left[i] - right[i]);
}

void native_i16_mul(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const int16_t *left = a, *right = b;
    int16_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (int16_t)(left[i] * right[i]);
}

void native_i16_divmod(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const int16_t *left = a, *right = b;
    int16_t *result = out;
    int16_t *remainder = rest;
    for (size_t i = 0; i < count; ++i) {
        result[i] = (int16_t)(left[i] / right[i]);
        remainder[i] = (int16_t)(left[i] % right[i]);
    }
}

void native_u32_add(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const uint32_t *left = a, *right = b;
    uint32_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (uint32_t)(left[i] + right[i]);
}

void native_u32_sub(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const uint32_t *left = a, *right = b;
    uint32_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (uint32_t)(left[i] - right[i]);
}

void native_u32_mul(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const uint32_t *left = a, *right = b;
    uint32_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (uint32_t)(left[i] * right[i]);
}

void native_u32_divmod(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const uint32_t *left = a, *right = b;
    uint32_t *result = out;
    uint32_t *remainder = rest;
    for (size_t i = 0; i < count; ++i) {
        result[i] = (uint32_t)(left[i] / right[i]);
        remainder[i] = (uint32_t)(left[i] % right[i]);
    }
}

void native_i32_add(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const int32_t *left = a, *right = b;
    int32_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (int32_t)(left[i] + right[i]);
}

void native_i32_sub(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const int32_t *left = a, *right = b;
    int32_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (int32_t)(left[i] - right[i]);
}

void native_i32_mul(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const int32_t *left = a, *right = b;
    int32_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (int32_t)(left[i] * right[i]);
}

void native_i32_divmod(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const int32_t *left = a, *right = b;
    int32_t *result = out;
    int32_t *remainder = rest;
    for (size_t i = 0; i < count; ++i) {
        result[i] = (int32_t)(left[i] / right[i]);
        remainder[i] = (int32_t)(left[i] % right[i]);
    }
}

void native_u64_add(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const uint64_t *left = a, *right = b;
    uint64_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (uint64_t)(left[i] + right[i]);
}

void native_u64_sub(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const uint64_t *left = a, *right = b;
    uint64_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (uint64_t)(left[i] - right[i]);
}

void native_u64_mul(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const uint64_t *left = a, *right = b;
    uint64_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (uint64_t)(left[i] * right[i]);
}

void native_u64_divmod(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const uint64_t *left = a, *right = b;
    uint64_t *result = out;
    uint64_t *remainder = rest;
    for (size_t i = 0; i < count; ++i) {
        result[i] = (uint64_t)(left[i] / right[i]);
        remainder[i] = (uint64_t)(left[i] % right[i]);
    }
}

void native_i64_add(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const int64_t *left = a, *right = b;
    int64_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (int64_t)(left[i] + right[i]);
}

void native_i64_sub(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const int64_t *left = a, *right = b;
    int64_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (int64_t)(left[i] - right[i]);
}

void native_i64_mul(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const int64_t *left = a, *right = b;
    int64_t *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (int64_t)(left[i] * right[i]);
}

void native_i64_divmod(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const int64_t *left = a, *right = b;
    int64_t *result = out;
    int64_t *remainder = rest;
    for (size_t i = 0; i < count; ++i) {
        result[i] = (int64_t)(left[i] / right[i]);
        remainder[i] = (int64_t)(left[i] % right[i]);
    }
}

void native_u128_add(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const unsigned __int128 *left = a, *right = b;
    unsigned __int128 *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (unsigned __int128)(left[i] + right[i]);
}

void native_u128_sub(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const unsigned __int128 *left = a, *right = b;
    unsigned __int128 *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (unsigned __int128)(left[i] - right[i]);
}

void native_u128_mul(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const unsigned __int128 *left = a, *right = b;
    unsigned __int128 *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (unsigned __int128)(left[i] * right[i]);
}

void native_u128_divmod(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const unsigned __int128 *left = a, *right = b;
    unsigned __int128 *result = out;
    unsigned __int128 *remainder = rest;
    for (size_t i = 0; i < count; ++i) {
        result[i] = (unsigned __int128)(left[i] / right[i]);
        remainder[i] = (unsigned __int128)(left[i] % right[i]);
    }
}

void native_i128_add(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const __int128 *left = a, *right = b;
    __int128 *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (__int128)(left[i] + right[i]);
}

void native_i128_sub(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const __int128 *left = a, *right = b;
    __int128 *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (__int128)(left[i] - right[i]);
}

void native_i128_mul(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const __int128 *left = a, *right = b;
    __int128 *result = out;
    (void)rest;
    for (size_t i = 0; i < count; ++i)
        result[i] = (__int128)(left[i] * right[i]);
}

void native_i128_divmod(const void *a, const void *b, void *out, void *rest, size_t count)
{
    const __int128 *left = a, *right = b;
    __int128 *result = out;
    __int128 *remainder = rest;
    for (size_t i = 0; i < count; ++i) {
        result[i] = (__int128)(left[i] / right[i]);
        remainder[i] = (__int128)(left[i] % right[i]);
    }
}
