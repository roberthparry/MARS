/**
 * @file number2_round_decimal.c
 * @brief Exact-source decimal rounding with independent real and Cartesian storage dispatch.
 *
 * Exact values retain complete rational answers. Floating coordinates decide decimal halves from
 * their stored dyadic digits, then undergo one final nearest-even capture at their original precision.
 * Provable unchanged and zero cases avoid digit-count-sized allocations. Separate-exponent floating
 * work belongs to numf; Cartesian coordinates keep their own precision and exactness independently.
 */
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"

static void clear(number2_t *values, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        num2_destroy(values + i);
}

static number2_t clone_exact(number2_t source)
{
    return num2_with_display(num2_clone(source), NUM2_DISPLAY_EXACT);
}

/* A denominator containing only twos and fives has a finite decimal expansion. */
static int terminating_places(number2_t denominator, size_t *places)
{
    number2_t two = num2_create_from_long(2), five = num2_create_from_long(5), a = {0}, b = {0};
    size_t twos = 0, fives = 0;
    int status = -1;
    if (num2_is_valid(two) && num2_is_valid(five) &&
        !num2_remove_factor(denominator, two, &a, &twos) &&
        !num2_remove_factor(a, five, &b, &fives)) {
        status = num2_is_one(b);
        if (status)
            *places = twos > fives ? twos : fives;
    }
    num2_destroy(&two); num2_destroy(&five); num2_destroy(&a); num2_destroy(&b);
    return status;
}

static number2_t exact_places(number2_t source, int64_t places)
{
    if (!places)
        return num2_round(source);
    if (num2_is_zero(source))
        return clone_exact(source);
    number2_t t[5] = {0}, result = {0};
    if (!num2_get_fraction_parts(source, t, t + 1))
        return result;
    size_t needed;
    int finite = places > 0 ? terminating_places(t[1], &needed) : 0;
    if (finite < 0)
        goto finish;
    if (finite && (uint64_t)places >= needed) {
        result = clone_exact(source);
        goto finish;
    }
    uint64_t magnitude = places < 0 ? 0u - (uint64_t)places : (uint64_t)places;
    if (places < 0 && magnitude > (unsigned __int128)num2_bit_length(t[0]) + 2) {
        result = num2_create_from_long(0);
        goto finish;
    }
    if (magnitude > INT_MAX) {
        errno = EOVERFLOW;
        goto finish;
    }
    t[2] = num2_pow10((int)magnitude);
    if (!num2_is_valid(t[2]))
        goto finish;
    t[3] = places > 0 ? num2_mul(source, t[2]) : num2_div(source, t[2]);
    if (!num2_is_valid(t[3]))
        goto finish;
    t[4] = num2_round(t[3]);
    if (num2_is_valid(t[4]))
        result = places > 0 ? num2_div(t[4], t[2]) : num2_mul(t[4], t[2]);
finish:
    clear(t, 5);
    return result;
}

/* String lengths propose an order only; the exact power comparison decides its boundary. */
static bool exact_order(number2_t source, int64_t *order)
{
    number2_t t[4] = {0};
    bool ok = num2_get_fraction_parts(source, t, t + 1);
    if (ok)
        t[2] = num2_abs(t[0]);
    char *n = num2_is_valid(t[2]) ? num2_to_c_string(t[2]) : NULL;
    char *d = n ? num2_to_c_string(t[1]) : NULL;
    ok = n && d;
    int64_t exponent = 0;
    if (ok) {
        size_t nn = strlen(n), nd = strlen(d);
        ok = nn <= INT_MAX && nd <= INT_MAX;
        if (ok)
            exponent = (int64_t)nn - (int64_t)nd;
        else
            errno = EOVERFLOW;
    }
    free(n); free(d);
    number2_t power = ok ? num2_pow10((int)(exponent < 0 ? -exponent : exponent)) : (number2_t){0};
    if (num2_is_valid(power))
        t[3] = num2_mul(exponent < 0 ? t[2] : t[1], power);
    ok = num2_is_valid(t[3]);
    if (ok) {
        if (exponent < 0 ? num2_lt(t[3], t[1]) : num2_lt(t[2], t[3]))
            --exponent;
        *order = exponent;
    }
    num2_destroy(&power);
    clear(t, 4);
    return ok;
}

static number2_t exact_digits_work(number2_t source, int64_t digits, num2_display_t *display)
{
    if (num2_is_zero(source))
        return clone_exact(source);
    number2_t n = {0}, d = {0};
    if (!num2_get_fraction_parts(source, &n, &d))
        return (number2_t){0};
    size_t needed;
    int finite = terminating_places(d, &needed);
    bool unchanged = finite > 0 && (unsigned __int128)digits >
        (unsigned __int128)num2_bit_length(n) + num2_bit_length(d);
    num2_destroy(&n); num2_destroy(&d);
    if (finite < 0)
        return (number2_t){0};
    if (unchanged)
        return clone_exact(source);
    int64_t order;
    if (!exact_order(source, &order))
        return (number2_t){0};
    int64_t places = digits - 1 - order;
    number2_t result = exact_places(source, places);
    if (num2_is_valid(result) && display)
        *display = places ? NUM2_DISPLAY_FLOATING : NUM2_DISPLAY_EXACT;
    return result;
}

static number2_t exact_digits(number2_t source, int64_t digits)
{
    return exact_digits_work(source, digits, NULL);
}

static number2_t publish_decimal(numf_t *result, num2_display_t display)
{
    number2_t answer = num2_float_publish(result);
    return display == NUM2_DISPLAY_EXACT ? num2_with_display(answer, display) : answer;
}

static number2_t floating_round(number2_t source, int64_t parameter, bool significant)
{
    const numf_t *input = num2_payload(&source);
    numf_class_t classification = numf_classification(input);
    if (classification != NUMF_CLASS_FINITE && !significant)
        return num2_float_round(source);
    size_t precision = numf_precision(input);
    num2_display_t display = NUM2_DISPLAY_FLOATING;
    if (classification != NUMF_CLASS_FINITE) {
        display = num2_display_kind(source);
        return publish_decimal(numf_special(classification, numf_signbit(input), precision), display);
    }
    numf_t *snapshot = numf_is_named(input) ? numf_with_precision(input, precision) : NULL;
    const numf_t *original = snapshot ? snapshot : input;
    if (numf_is_named(input) && !snapshot)
        return (number2_t){0};
    numf_view_t view;
    number2_t answer = {0}, t[4] = {0};
    if (!numf_borrow(original, &view))
        goto finish;
    if (!view.count || (!significant && parameter >= 0 && (__int128)view.scale + parameter >= 0)) {
        answer = num2_float_publish(numf_from_words(view.words, view.count, view.scale, view.negative, precision));
        goto finish;
    }
    if (snapshot) {
        numf_t *ordinary = numf_from_words(view.words, view.count, view.scale, view.negative, precision);
        numf_free(snapshot);
        snapshot = ordinary;
        original = ordinary;
        if (!ordinary || !numf_borrow(ordinary, &view))
            goto finish;
    }
    numf_t *compact = numf_round_decimal(original, parameter, significant, precision, &display);
    if (compact) {
        answer = publish_decimal(compact, display);
        goto finish;
    }
    if (errno != ERANGE)
        goto finish;
    /* Rational materialisation is bounded by the source's precision, never its separate exponent. */
    uint64_t scale = view.scale < 0 ? 0u - (uint64_t)view.scale : (uint64_t)view.scale;
    if (scale > 65536 && scale > (unsigned __int128)precision * 4) {
        goto finish;
    }
    number2_t borrowed = num2_wrap((void *)original, &number2_numf_backend);
    if (!num2_float_ratio(borrowed, t, t + 1))
        goto finish;
    t[2] = num2_div(t[0], t[1]);
    if (!num2_is_valid(t[2]))
        goto finish;
    t[3] = significant ? exact_digits_work(t[2], parameter, &display) : exact_places(t[2], parameter);
    if (!num2_is_valid(t[3]))
        goto finish;
    num2_destroy(t); num2_destroy(t + 1);
    if (num2_get_fraction_parts(t[3], t, t + 1)) {
        numf_t *result = num2_is_zero(t[0]) ? numf_from_words(NULL, 0, 0, view.negative, precision) :
                                            numf_from_fraction(t[0], t[1], precision);
        answer = publish_decimal(result, display);
    }
finish:
    clear(t, 4);
    numf_free(snapshot);
    return answer;
}

static number2_t float_places(number2_t source, int64_t parameter)
{
    if (numf_is_zero(num2_payload(&source)))
        return num2_float_publish(numf_clone(num2_payload(&source)));
    return floating_round(source, parameter, false);
}

static number2_t float_digits(number2_t source, int64_t parameter)
{
    if (numf_is_zero(num2_payload(&source)))
        return num2_clone(source);
    return floating_round(source, parameter, true);
}

static number2_t decimal_dispatch(number2_t source, int64_t parameter, bool significant);

static number2_t cartesian_round(number2_t source, int64_t parameter, bool significant)
{
    numc_t *captured = NULL;
    int status = numc_decimal_capture(num2_payload(&source), parameter, significant,
                                     num2_display_override(source), &captured);
    if (status)
        return num2_complex_publish(captured);
    number2_t t[4] = {num2_real_part(source), num2_imag_part(source)}, result = {0};
    if (num2_is_valid(t[0]))
        t[2] = decimal_dispatch(t[0], parameter, significant);
    if (num2_is_valid(t[1]))
        t[3] = decimal_dispatch(t[1], parameter, significant);
    if (num2_is_valid(t[2]) && num2_is_valid(t[3]))
        result = num2_create_from_parts(t[2], t[3]);
    clear(t, 4);
    return result;
}

static number2_t cartesian_places(number2_t source, int64_t parameter)
{
    return cartesian_round(source, parameter, false);
}

static number2_t cartesian_digits(number2_t source, int64_t parameter)
{
    return cartesian_round(source, parameter, true);
}

static number2_t decimal_dispatch(number2_t source, int64_t parameter, bool significant)
{
    static number2_t (*const methods[NUMBER2_KIND_COUNT][2])(number2_t, int64_t) = {
        [NUMBER2_INTEGER]  = {exact_places,     exact_digits},
        [NUMBER2_U16]      = {exact_places,     exact_digits},
        [NUMBER2_I16]      = {exact_places,     exact_digits},
        [NUMBER2_U32]      = {exact_places,     exact_digits},
        [NUMBER2_I32]      = {exact_places,     exact_digits},
        [NUMBER2_U64]      = {exact_places,     exact_digits},
        [NUMBER2_I64]      = {exact_places,     exact_digits},
        [NUMBER2_U128]     = {exact_places,     exact_digits},
        [NUMBER2_I128]     = {exact_places,     exact_digits},
        [NUMBER2_RATIONAL] = {exact_places,     exact_digits},
        [NUMBER2_FLOAT]    = {float_places,     float_digits},
        [NUMBER2_COMPLEX]  = {cartesian_places, cartesian_digits},
    };
    const number2_backend_t *backend = num2_backend_of(&source);
    if (!backend || (unsigned)backend->kind >= NUMBER2_KIND_COUNT || !methods[backend->kind][significant]) {
        errno = EINVAL;
        return (number2_t){0};
    }
    return methods[backend->kind][significant](source, parameter);
}

/* Decide decimal halves before the sole floating capture, independently for each coordinate. */
number2_t num2_roundn(const number2_t number, int places)
{
    if (!places)
        return num2_round(number);
    return decimal_dispatch(number, places, false);
}

/* Significant-digit selection uses a verified decimal order for the original coordinate. */
number2_t num2_rounds(const number2_t number, unsigned digits)
{
    if (!digits) {
        errno = EDOM;
        return (number2_t){0};
    }
    return decimal_dispatch(number, digits, true);
}
