/**
 * @file integer_text_fixture.h
 * @brief Independent native decimal expectations for integer conversion checks.
 *
 * Ordinary numerical tests and optional reference benchmarks share this small
 * unsigned accumulator. It consumes borrowed base-two words and uses base-ten
 * Horner arithmetic, independently of the production conversion's division and
 * recursive radix splitting. It needs no numerical library or private layouts.
 */
#ifndef MARS_TEST_INTEGER_TEXT_FIXTURE_H
#define MARS_TEST_INTEGER_TEXT_FIXTURE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Form independent canonical decimal text from an unsigned word span and a sign.
 * @param words Borrowed least-significant-first 64-bit words, unchanged and never retained;
 * may be NULL when count is zero. High zero words are permitted.
 * @param count Number of readable words, bounded by available address space and resources.
 * @param negative Whether to prefix a non-zero magnitude with a minus; zero is always "0".
 * @return Independent NUL-terminated text released with free(), or NULL with EINVAL,
 * EOVERFLOW or ENOMEM. No production numerical operation, default or host rounding mode
 * is used or changed. Scratch is released before return; immutable calls are reentrant.
 */
char *test_integer_decimal_text(const uint64_t *words, size_t count, bool negative);

#endif
