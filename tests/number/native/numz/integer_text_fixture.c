/**
 * @file integer_text_fixture.c
 * @brief Independently expand binary integer fixtures with native decimal Horner arithmetic.
 *
 * Each 32-bit source digit advances a base-1,000,000,000 accumulator. All partial
 * products fit unsigned 64-bit arithmetic. This deliberately simple test-only
 * route shares no production parser, division, decimal table or numerical type.
 * Optional benchmarks additionally verify the resulting bytes with their oracle.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "integer_text_fixture.h"

/* Render a borrowed binary magnitude without calling the numerical implementation. */
char *test_integer_decimal_text(const uint64_t *words, size_t count, bool negative)
{
    if (count && !words) {
        errno = EINVAL;
        return NULL;
    }
    if (count > (SIZE_MAX - 2) / 27 || count > SIZE_MAX / (3 * sizeof(uint32_t))) {
        errno = EOVERFLOW;
        return NULL;
    }
    while (count && !words[count - 1])
        --count;
    if (!count) {
        char *zero = malloc(2);
        if (zero)
            memcpy(zero, "0", 2);
        return zero;
    }
    size_t capacity = count * 3;
    uint32_t *decimal = calloc(capacity, sizeof(*decimal));
    if (!decimal)
        return NULL;
    size_t used = 1;
    for (size_t index = count * 2; index-- > 0;) {
        uint64_t carry = (uint32_t)(words[index / 2] >> ((index % 2) * 32));
        for (size_t digit = 0; digit < used; ++digit) {
            uint64_t next = (uint64_t)decimal[digit] * UINT64_C(4294967296) + carry;
            decimal[digit] = (uint32_t)(next % UINT64_C(1000000000));
            carry = next / UINT64_C(1000000000);
        }
        while (carry) {
            if (used == capacity) {
                free(decimal);
                errno = EOVERFLOW;
                return NULL;
            }
            decimal[used++] = (uint32_t)(carry % UINT64_C(1000000000));
            carry /= UINT64_C(1000000000);
        }
    }
    size_t bytes = capacity * 9 + 2;
    char *text = malloc(bytes);
    if (text) {
        size_t offset = negative;
        if (negative)
            text[0] = '-';
        int written = snprintf(text + offset, bytes - offset, "%u", decimal[used - 1]);
        bool ok = written > 0 && (size_t)written < bytes - offset;
        if (ok)
            offset += (size_t)written;
        for (size_t digit = used - 1; ok && digit-- > 0;) {
            written = snprintf(text + offset, bytes - offset, "%09u", decimal[digit]);
            ok = written == 9 && (size_t)written < bytes - offset;
            if (ok)
                offset += 9;
        }
        if (!ok) {
            free(text);
            text = NULL;
            errno = EOVERFLOW;
        }
    }
    free(decimal);
    return text;
}
