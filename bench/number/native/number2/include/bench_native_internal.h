/**
 * @file bench_native_internal.h
 * @brief Native fixed-width arithmetic batches used by the number2 comparison.
 *
 * Separate translation units prevent constant folding or removal of repeated native batches.
 * These are benchmark-owned declarations, with no numerical representation exposed.
 */
#pragma once

#if !defined(MARS_NUMBER2_BENCH_NATIVE_INTERNAL_ACCESS)
#error "Define MARS_NUMBER2_BENCH_NATIVE_INTERNAL_ACCESS immediately before this header"
#endif

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Apply native uint16_t add to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u16_add(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native uint16_t sub to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u16_sub(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native uint16_t mul to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u16_mul(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native uint16_t divmod to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u16_divmod(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native int16_t add to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i16_add(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native int16_t sub to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i16_sub(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native int16_t mul to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i16_mul(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native int16_t divmod to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i16_divmod(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native uint32_t add to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u32_add(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native uint32_t sub to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u32_sub(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native uint32_t mul to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u32_mul(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native uint32_t divmod to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u32_divmod(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native int32_t add to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i32_add(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native int32_t sub to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i32_sub(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native int32_t mul to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i32_mul(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native int32_t divmod to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i32_divmod(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native uint64_t add to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u64_add(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native uint64_t sub to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u64_sub(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native uint64_t mul to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u64_mul(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native uint64_t divmod to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u64_divmod(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native int64_t add to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i64_add(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native int64_t sub to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i64_sub(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native int64_t mul to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i64_mul(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native int64_t divmod to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i64_divmod(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native unsigned __int128 add to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u128_add(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native unsigned __int128 sub to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u128_sub(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native unsigned __int128 mul to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u128_mul(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native unsigned __int128 divmod to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_u128_divmod(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native __int128 add to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i128_add(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native __int128 sub to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i128_sub(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native __int128 mul to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i128_mul(const void *left, const void *right, void *result, void *remainder, size_t count);

/**
 * @brief Apply native __int128 divmod to a batch with representable results.
 * @param left Borrowed typed input array of count elements.
 * @param right Borrowed non-zero divisors for divmod, otherwise arbitrary representable operands.
 * @param result Writable disjoint typed result array of count elements.
 * @param remainder Writable disjoint typed remainder array, used only for divmod.
 * @param count Number of elements; no state is retained and no allocation or failure occurs.
 * @return Nothing. Signed overflow and unrepresentable narrowing are forbidden by the fixtures.
 */
void native_i128_divmod(const void *left, const void *right, void *result, void *remainder, size_t count);
