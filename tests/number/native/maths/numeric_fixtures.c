/**
 * @file numeric_fixtures.c
 * @brief Shared native scalar-limit and complete dyadic result checks for ordinary numerical tests.
 *
 * Canonical small exact values, signed infinities and indeterminate values need no finite
 * approximation oracle. Persisted tokens are recognised directly; result checks keep
 * classification, physical precision, finite equality and sign separate. Finite word
 * views are borrowed through the controlled numerical facade and compared by the
 * independent root-fixture word arithmetic. The helper introduces no reference-library
 * dependency and retains no numerical owners or borrowed source addresses.
 */
#include <errno.h>
#include <math.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "numeric_fixture.h"

/* Parse the bounded canonical vocabulary while leaving failed destinations unchanged. */
bool test_limit_parse(const char *text, test_limit_t *value)
{
    if (!text || !value) {
        errno = EINVAL;
        return false;
    }
    test_limit_t result = {.negative = *text == '-'};
    const char *magnitude = text + result.negative;
    if (!strcmp(magnitude, "nan") && !result.negative)
        result.nan = true;
    else if (!strcmp(magnitude, "inf"))
        result.infinite = true;
    else if (!strcmp(magnitude, "0"))
        result.zero = true;
    else if (!strcmp(magnitude, "1"))
        result.one = true;
    else if (!strcmp(magnitude, "2") && !result.negative)
        result.two = true;
    else {
        errno = EINVAL;
        return false;
    }
    *value = result;
    return true;
}

/* Observe complete public scalar limit semantics without taking numerical ownership. */
bool test_limit_matches(number2_t answer, test_limit_t expected, size_t precision)
{
    if (!precision || !num2_is_valid(answer) || num2_get_prec_bits(answer) != precision ||
        num2_get_effective_prec_bits(answer) != precision || num2_is_nan(answer) != expected.nan ||
        num2_is_inf(answer) != expected.infinite || num2_is_zero(answer) != expected.zero)
        return false;
    if (expected.nan)
        return true;
    number2_t finite = expected.one ? (expected.negative ? NUM2_NEG_ONE : NUM2_ONE) :
                      expected.two ? NUM2_TWO : NUM2_ZERO;
    if (!expected.infinite && !num2_eq(answer, finite))
        return false;
    return !!signbit(num2_to_double(answer)) == expected.negative;
}

/* Keep complete finite comparisons independent of a numerical conversion or text round trip. */
bool test_numeric_dyadic_matches(number2_t value, size_t precision, test_root_dyadic_t expected)
{
    if (!precision || !num2_is_valid(value) || !num2_is_real(value) || num2_get_prec_bits(value) != precision)
        return false;
    numr_t real = num2_real_borrow(value);
    numf_view_t view;
    if (!numr_borrow_float(&real, &view) || view.precision != precision)
        return false;
    return test_root_dyadic_equal((test_root_dyadic_t){view.words, view.count, view.scale, view.negative}, expected);
}
