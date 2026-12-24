/**
 * @file number2.c
 * @brief Representation-independent ownership and primitive arithmetic for number2.
 *
 * The facade follows number_t's separation of backend operations from value ownership.
 * A single dense primitive table supplies concrete operation rows. Homogeneous arithmetic
 * dispatches through its owning row; mixed integer representations use the tested coercion
 * matrix. No numerical storage layout or arena is exposed here.
 */
#include <errno.h>
#include <ctype.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_PRIMITIVE_INTERNAL_ACCESS
#include "number2_primitive_internal.h"
#define MARS_NUMBER2_RATIONAL_INTERNAL_ACCESS
#include "number2_rational_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"

/* Index primitive rows directly; the heap backend and unsupported kinds need no pointer registry. */
const number2_backend_t *num2_backend_for_kind(number2_kind_t kind)
{
    unsigned index = (unsigned)kind - NUMBER2_U16;
    if (index < NUMBER2_I128 - NUMBER2_U16 + 1)
        return &number2_primitive_backends[index];
    if (kind == NUMBER2_INTEGER)
        return &number2_numz_backend;
    if (kind == NUMBER2_RATIONAL)
        return &number2_numq_backend;
    if (kind == NUMBER2_FLOAT)
        return &number2_numf_backend;
    return kind == NUMBER2_COMPLEX ? &number2_numc_backend : NULL;
}

/* Construct owning zero through the registered integer representation. */
number2_t num2_new(void)
{
    return (number2_t){{0, 0, (uintptr_t)&number2_primitive_backends[NUMBER2_U16 - NUMBER2_U16]}};
}

/* Construct an independently owned positive floating zero without changing the default policy. */
number2_t num2_new_with_prec_bits(size_t precision_bits)
{
    if (!num2_precision_valid(precision_bits)) {
        errno = EINVAL;
        return (number2_t){0};
    }
    return num2_float_publish(numf_small(0, precision_bits));
}

/* Capture a native integer through its representation's constructor. */
#if !defined(MARS_NUMBER2_OWNED_ENTRY_NATIVE)
number2_t num2_create_from_long(long value)
{
    if ((unsigned long)value <= UINT16_MAX)
        return (number2_t){{(uintptr_t)value, 0, (uintptr_t)&number2_primitive_backends[NUMBER2_U16 - NUMBER2_U16]}};
    if (value < 0 && value >= INT16_MIN)
        return (number2_t){{(uint16_t)value, 0, (uintptr_t)&number2_primitive_backends[NUMBER2_I16 - NUMBER2_U16]}};
    return num2_primitive_from_long(value);
}
#endif

static number2_t real_literal(const char *text)
{
    const unsigned char *first_byte = (const unsigned char *)text;
    if (first_byte && (*first_byte == '+' || *first_byte == '-'))
        ++first_byte;
    if (first_byte && (*first_byte == 'n' || *first_byte == 'N' || *first_byte == 'i' || *first_byte == 'I' ||
                       !strcmp((const char *)first_byte, "∞"))) {
        number2_t special;
        return num2_constant_value(text, &special) ? special : (number2_t){0};
    }
    if (first_byte && *first_byte >= 0x80)
        return numq_from_unicode(text);
    if (text && (strchr(text, '.') || strchr(text, 'e') || strchr(text, 'E')))
        return num2_float_from_string(text);
    const char *slash = text ? strchr(text, '/') : NULL;
    if (!slash)
        return num2_primitive_from_string(text);
    size_t length = (size_t)(slash - text);
    char local[128], *first = length < sizeof(local) ? local : malloc(length + 1);
    if (!first)
        return (number2_t){0};
    memcpy(first, text, length);
    first[length] = '\0';
    number2_t n = num2_primitive_from_string(first), d = {0}, result = {0};
    if (first != local)
        free(first);
    if (num2_is_valid(n))
        d = num2_primitive_from_string(slash + 1);
    if (num2_is_valid(d))
        result = num2_div(n, d);
    num2_destroy(&n);
    num2_destroy(&d);
    return result;
}

/* A failed real literal may be the module's canonical Cartesian output. The scan is confined
 * to that cold path; exponent signs remain part of their original scalar component. */
static __attribute__((cold, noinline)) number2_t complex_literal(const char *text)
{
    if (!text) { errno = EINVAL; return (number2_t){0}; }
    size_t length = strlen(text);
    while (length && isspace((unsigned char)text[length - 1])) --length;
    if (!length || text[length - 1] != 'i') { errno = EINVAL; return (number2_t){0}; }
    char local[256], *copy = length < sizeof(local) ? local : malloc(length + 1);
    if (!copy) return (number2_t){0};
    memcpy(copy, text, length - 1); copy[length - 1] = '\0';
    char *first = copy;
    while (isspace((unsigned char)*first)) ++first;
    char *separator = NULL;
    for (char *at = first + (*first != '\0'); *at; ++at)
        if ((*at == '+' || *at == '-') && at[-1] != 'e' && at[-1] != 'E') separator = at;
    bool negative = separator && *separator == '-';
    char *imaginary = separator ? separator + 1 : first;
    if (separator) *separator = '\0';
    char *components[2] = {separator ? first : NULL, imaginary};
    for (unsigned k = 0; k < 2; ++k) if (components[k]) {
        while (isspace((unsigned char)*components[k])) ++components[k];
        char *end = components[k] + strlen(components[k]);
        while (end > components[k] && isspace((unsigned char)end[-1])) --end;
        *end = '\0';
    }
    errno = 0;
    number2_t real = separator ? real_literal(components[0]) : NUM2_ZERO;
    const char *imaginary_text = components[1];
    number2_t ordinate = !*imaginary_text || !strcmp(imaginary_text, "+") ? NUM2_ONE :
        !strcmp(imaginary_text, "-") ? NUM2_NEG_ONE : real_literal(imaginary_text);
    if (negative && num2_is_valid(ordinate)) {
        number2_t negated = num2_neg(ordinate);
        num2_destroy(&ordinate); ordinate = negated;
    }
    number2_t result = num2_is_valid(real) && num2_is_valid(ordinate) ? num2_create_from_parts(real, ordinate) :
                                                                 (number2_t){0};
    num2_destroy(&real); num2_destroy(&ordinate);
    if (copy != local) free(copy);
    return result;
}

/* Scalar literals retain their original path; Cartesian output reparses exact components independently. */
number2_t num2_create_from_string(const char *text)
{
    number2_t value = real_literal(text);
    return num2_is_valid(value) ? value : complex_literal(text);
}

/* Parse before committing, so malformed literals leave the original value untouched. */
int num2_set_from_string(number2_t *number, const char *text)
{
    if (!number) {
        errno = EINVAL;
        return -1;
    }
    number2_t replacement = num2_create_from_string(text);
    if (!num2_is_valid(replacement))
        return -1;
    num2_destroy(number);
    *number = replacement;
    return 0;
}

/* Release through the payload's representation and clear the entire owning handle. */
void num2_destroy(number2_t *value)
{
    const number2_backend_t *backend = num2_backend_of(value);
    if (backend && !backend->primitive && !value->storage[1]) {
        backend->destroy(value);
        return;
    }
    if (value)
        *value = (number2_t){0};
}

/* Replace a value through its current representation without changing storage policy. */
bool num2_set_long_into(number2_t *number, long value)
{
    const number2_backend_t *backend = num2_backend_of(number);
    if (num2_immortal_handle(number)) {
        num2_display_t display = num2_display_override(*number);
        *number = num2_with_display(num2_create_from_long(value), display);
        return num2_is_valid(*number);
    }
    return backend && backend->set_long(number, value);
}

/* Inspect numerical sign through the owning representation. */
int num2_sign_of(const number2_t *value)
{
    const number2_backend_t *backend = num2_backend_of(value);
    return backend ? backend->sign(value) : 0;
}

/* Keep owning clone temporaries out of the ordinary reusable-copy call frame. */
static __attribute__((cold, noinline)) bool copy_mixed(number2_t *result, const number2_t *value)
{
    const number2_backend_t *backend = num2_backend_of(value), *destination = num2_backend_of(result);
    if (destination->kind == NUMBER2_INTEGER && backend->kind <= NUMBER2_I128) {
        if (!numz_copy_handle(value, result)) return false;
        if (backend->clone == num2_display_clone || destination->clone == num2_display_clone)
            *result = num2_with_display(*result, num2_display_kind(*value));
        return true;
    }
    number2_t copy = backend->clone(*value);
    if (!num2_is_valid(copy))
        return false;
    num2_destroy(result);
    *result = copy;
    return true;
}

/* Copy numerically into compatible reusable storage, preserving its private arena policy. */
bool num2_copy(number2_t *result, const number2_t *value)
{
    const number2_backend_t *backend = num2_backend_of(value), *destination = num2_backend_of(result);
    if (!backend)
        return false;
    if (destination && (num2_immortal_handle(result) || num2_immortal_handle(value))) {
        number2_t copy = num2_clone(*value);
        if (!num2_is_valid(copy))
            return false;
        num2_destroy(result);
        *result = copy;
        return true;
    }
    if (__builtin_expect(backend == destination, 1))
        return backend->copy(result, value);
    return destination && copy_mixed(result, value);
}

/* Publish quotient and remainder only through compatible, distinct destination payloads. */
bool num2_divmod_into(const number2_t *dividend, const number2_t *divisor,
                      number2_t *quotient, number2_t *remainder)
{
    return num2_primitive_divmod(dividend, divisor, quotient, remainder);
}

/* Render through the numerical backend, without converting through a competitor representation. */
char *num2_to_c_string(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend) {
        errno = EINVAL;
        return NULL;
    }
    return backend->to_text(num2_payload(&number));
}

/* Replace a live or cleared destination, using num_set_long()'s zero-success convention. */
int num2_set_long(number2_t *number, long value)
{
    if (!number)
        return -1;
    if (num2_is_valid(*number))
        return num2_set_long_into(number, value) ? 0 : -1;
    number2_t result = num2_create_from_long(value);
    if (!num2_is_valid(result))
        return -1;
    *number = result;
    return 0;
}

/* Compute both owned division results before replacing either caller-owned output. */
int num2_divmod(const number2_t dividend, const number2_t divisor,
                  number2_t *quotient, number2_t *remainder)
{
    if (!quotient || !remainder || quotient == remainder ||
        (num2_payload(quotient) && num2_payload(quotient) == num2_payload(remainder)))
        return -1;
    const number2_backend_t *backend = num2_backend_of(&dividend);
    if (!backend || !num2_is_valid(divisor))
        return -1;
    number2_t q = num2_new(), r = num2_new();
    if (!num2_is_valid(q) || !num2_is_valid(r) || !num2_divmod_into(&dividend, &divisor, &q, &r)) {
        num2_destroy(&q);
        num2_destroy(&r);
        return -1;
    }
    num2_destroy(quotient);
    num2_destroy(remainder);
    *quotient = q;
    *remainder = r;
    return 0;
}

/* Import private magnitudes through the existing concrete owner, promoting native storage only when needed. */
bool num2_set_words(number2_t *value, const uint64_t *words, size_t count, bool negative)
{
    const number2_backend_t *backend = num2_backend_of(value);
    if (!backend || (!words && count) || num2_immortal_handle(value))
        return false;
    if (!backend->primitive && backend->kind != NUMBER2_INTEGER) {
        errno = EDOM;
        return false;
    }
    if (!backend->primitive)
        return numz_import_words(value, words, count, negative);
    while (count && !words[count - 1])
        --count;
    if (count <= 2) {
        unsigned __int128 magnitude = count ? words[0] : 0;
        if (count == 2)
            magnitude |= (unsigned __int128)words[1] << 64;
        number2_kind_t kind = num2_primitive_kind(magnitude, negative);
        if (kind != NUMBER2_INTEGER) {
            *value = num2_primitive_from_bits(kind, negative ? 0 - magnitude : magnitude);
            return true;
        }
    }
    number2_t replacement = number2_numz_backend.create();
    if (!num2_is_valid(replacement) || !numz_import_words(&replacement, words, count, negative)) {
        num2_destroy(&replacement);
        return false;
    }
    *value = replacement;
    return true;
}

/* Read significant magnitude length through the concrete integer table. */
size_t num2_word_count(const number2_t *value)
{
    const number2_backend_t *backend = num2_backend_of(value);
    return backend ? backend->word_count(value) : 0;
}

/* Read an individual magnitude word without exposing any native union or heap layout. */
uint64_t num2_word(const number2_t *value, size_t index)
{
    const number2_backend_t *backend = num2_backend_of(value);
    return backend ? backend->word(value, index) : 0;
}
