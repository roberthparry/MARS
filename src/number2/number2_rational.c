/**
 * @file number2_rational.c
 * @brief Exact rational registration, mixed arithmetic and ordinary number2 ownership.
 *
 * Reduced numq payloads use the same operation row and temporary-scope contract as
 * integers. Arithmetic cancels denominator GCDs or cross factors before products;
 * denominator-one results compact to existing integer representations. All operands
 * remain borrowed. Integer-only operations reject fractions through explicit slots.
 */
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_RATIONAL_INTERNAL_ACCESS
#include "number2_rational_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_SCOPE_INTERNAL_ACCESS
#include "number2_scope_internal.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"

static __attribute__((noinline)) number2_t compact_integer(numq_t *value)
{
    number2_t result = numq_numerator(value);
    numq_free(value);
    return result;
}

static __attribute__((noinline)) number2_t publish_scoped(numq_t *value)
{
    number2_t result = {{(uintptr_t)value, 0, (uintptr_t)&number2_numq_backend}};
    if (!num2_scope_register(result)) {
        numq_free(value);
        return (number2_t){0};
    }
    return result;
}

/* Keep unscoped fractional results out of integer compaction and scope-registration call frames. */
number2_t num2_rational_publish(numq_t *value)
{
    if (!value)
        return (number2_t){0};
    if (numq_is_integer(value))
        return compact_integer(value);
    if (num2_scope_current)
        return publish_scoped(value);
    return (number2_t){{(uintptr_t)value, 0, (uintptr_t)&number2_numq_backend}};
}

/* Extract both parts before replacing either possibly aliased caller-owned output. */
bool num2_get_fraction_parts(number2_t value, number2_t *numerator, number2_t *denominator)
{
    const number2_backend_t *backend = num2_backend_of(&value);
    if (!num2_integer_distinct_outputs(numerator, denominator) || !backend) {
        errno = EINVAL;
        return false;
    }
    number2_t n, d;
    if (backend->kind == NUMBER2_FLOAT)
        return num2_float_ratio(value, numerator, denominator);
    if (backend->kind == NUMBER2_COMPLEX) {
        errno = EDOM;
        return false;
    }
    if (backend->kind == NUMBER2_RATIONAL) {
        n = numq_numerator(num2_payload(&value));
        d = num2_is_valid(n) ? numq_denominator(num2_payload(&value)) : (number2_t){0};
    } else {
        n = num2_clone(value);
        d = num2_is_valid(n) ? num2_create_from_long(1) : (number2_t){0};
    }
    if (!num2_is_valid(n) || !num2_is_valid(d)) {
        num2_destroy(&n);
        num2_destroy(&d);
        return false;
    }
    num2_destroy(numerator);
    num2_destroy(denominator);
    *numerator = n;
    *denominator = d;
    return true;
}

/* Native fraction construction follows the same reduction and ownership policy as division. */
number2_t num2_create_from_frac(long numerator, long denominator)
{
    number2_t n = num2_create_from_long(numerator), d = num2_create_from_long(denominator);
    number2_t result = num2_rational_publish(numq_create(n, d));
    num2_destroy(&n);
    num2_destroy(&d);
    return result;
}

/* Publish a replacement only after construction has succeeded. */
int num2_set_frac(number2_t *number, long numerator, long denominator)
{
    if (!number) {
        errno = EINVAL;
        return -1;
    }
    number2_t value = num2_create_from_frac(numerator, denominator);
    if (!num2_is_valid(value))
        return -1;
    num2_destroy(number);
    *number = value;
    return 0;
}

static void release_parts(number2_t *values, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        num2_destroy(values + i);
}

static number2_t quotient(number2_t value, number2_t common, number2_t *owned)
{
    if (num2_is_one(common))
        return value;
    *owned = num2_divexact(value, common);
    return *owned;
}

static bool fraction_views(const number2_t *value, number2_integer_view_t *n, number2_integer_view_t *d)
{
    const number2_backend_t *backend = num2_backend_of(value);
    if (!backend)
        return false;
    if (backend->kind == NUMBER2_RATIONAL) {
        numq_view_t view;
        numq_borrow(num2_payload(value), &view);
        *n = (number2_integer_view_t){.words = view.numerator, .count = view.numerator_count,
                                     .negative = view.negative};
        *d = (number2_integer_view_t){.words = view.denominator, .count = view.denominator_count};
        return true;
    }
    if (!num2_integer_borrow(value, n))
        return false;
    *d = (number2_integer_view_t){.count = 1, .native = {1}};
    d->words = d->native;
    return true;
}

static __attribute__((noinline)) number2_t sum_wide_common(const number2_t p[4], number2_t common, bool subtract)
{
    number2_t t[9] = {0}, result = {0};
    t[0] = common;
    t[1] = num2_divexact(p[3], t[0]);
    t[2] = num2_divexact(p[1], t[0]);
    if (!num2_is_valid(t[1]) || !num2_is_valid(t[2]))
        goto finish;
    t[3] = num2_mul(p[0], t[1]);
    t[4] = num2_mul(p[2], t[2]);
    if (!num2_is_valid(t[3]) || !num2_is_valid(t[4]))
        goto finish;
    t[5] = subtract ? num2_sub(t[3], t[4]) : num2_add(t[3], t[4]);
    if (!num2_is_valid(t[5]))
        goto finish;
    t[6] = num2_gcd(t[5], t[0]);
    if (!num2_is_valid(t[6]))
        goto finish;
    number2_t reduced_n = quotient(t[5], t[6], t + 7);
    if (!num2_is_valid(reduced_n))
        goto finish;
    number2_t owned_d = {0}, reduced_d = quotient(p[3], t[6], &owned_d);
    if (num2_is_valid(reduced_d))
        t[8] = num2_mul(t[2], reduced_d);
    num2_destroy(&owned_d);
    if (num2_is_valid(t[8]))
        result = num2_rational_publish(numq_capture_canonical(reduced_n, t[8]));
finish:
    release_parts(t + 1, 8);
    return result;
}

static number2_t sum_parts(const number2_t p[4], const number2_integer_view_t views[4], bool subtract)
{
    number2_t common = num2_integer_gcd_views(views + 1, views + 3), result = {0};
    number2_integer_view_t divisor;
    if (!num2_integer_borrow(&common, &divisor))
        return result;
    if (divisor.count == 1 && divisor.words[0] == 1)
        result = num2_rational_publish(numq_capture_coprime_sum(views, subtract));
    else if (divisor.count == 1)
        result = num2_rational_publish(numq_capture_word_sum(views, divisor.words[0], subtract));
    else
        result = sum_wide_common(p, common, subtract);
    num2_destroy(&common);
    return result;
}

static __attribute__((noinline)) number2_t product_wide_common(const number2_t p[4], number2_t first,
                                                              number2_t second)
{
    number2_t t[6] = {first, second}, result = {0};
    number2_t a = quotient(p[0], t[0], t + 2), b = quotient(p[3], t[0], t + 3);
    number2_t c = quotient(p[2], t[1], t + 4), d = quotient(p[1], t[1], t + 5);
    if (!num2_is_valid(a) || !num2_is_valid(b) || !num2_is_valid(c) || !num2_is_valid(d))
        goto finish;
    number2_t reduced[4] = {a, d, c, b};
    number2_integer_view_t factors[4];
    bool valid = true;
    for (size_t i = 0; i < 4; ++i)
        valid = num2_integer_borrow(reduced + i, factors + i) && valid;
    if (valid)
        result = num2_rational_publish(numq_capture_products(factors));
finish:
    release_parts(t + 2, 4);
    return result;
}

static number2_t product_components(const number2_t p[4], const number2_integer_view_t views[4])
{
    number2_t first = num2_integer_gcd_views(views, views + 3);
    number2_t second = num2_integer_gcd_views(views + 2, views + 1), result = {0};
    number2_integer_view_t a, b;
    if (!num2_integer_borrow(&first, &a) || !num2_integer_borrow(&second, &b))
        goto finish;
    if (a.count == 1 && b.count == 1 && a.words[0] == 1 && b.words[0] == 1)
        result = num2_rational_publish(numq_capture_products(views));
    else if (a.count == 1 && b.count == 1)
        result = num2_rational_publish(numq_capture_word_products(views, a.words[0], b.words[0]));
    else
        result = product_wide_common(p, first, second);
finish:
    num2_destroy(&first);
    num2_destroy(&second);
    return result;
}

static __attribute__((noinline)) number2_t divide_components(const number2_t p[4],
                                                             const number2_integer_view_t views[4])
{
    if (!views[2].count) {
        errno = EDOM;
        return (number2_t){0};
    }
    number2_t inverted[4] = {p[0], p[1], p[3], p[2]};
    number2_integer_view_t factors[4] = {views[0], views[1], views[3], views[2]};
    return product_components(inverted, factors);
}

static number2_t product_parts(const number2_t p[4], const number2_integer_view_t views[4], bool divide)
{
    return divide ? divide_components(p, views) : product_components(p, views);
}

static number2_t fraction_operation(number2_t left, number2_t right,
                                    number2_integer_views_fn operation, bool option)
{
    number2_integer_view_t views[4];
    if (!fraction_views(&left, views, views + 1) || !fraction_views(&right, views + 2, views + 3)) {
        errno = EINVAL;
        return (number2_t){0};
    }
    return num2_integer_apply_views(views, operation, option);
}

static number2_t sum(const number2_t *left, const number2_t *right, bool subtract)
{
    bool matched;
    numq_t *result = numq_add_short(*left, *right, subtract, &matched);
    return matched ? num2_rational_publish(result) : fraction_operation(*left, *right, sum_parts, subtract);
}

static number2_t product(number2_t left, number2_t right, bool divide)
{
    bool matched;
    numq_t *result = numq_mul_short(left, right, divide, &matched);
    return matched ? num2_rational_publish(result) : fraction_operation(left, right, product_parts, divide);
}

static number2_t add(const number2_t *left, const number2_t *right)
{
    return sum(left, right, false);
}

static number2_t subtract(const number2_t *left, const number2_t *right)
{
    return sum(left, right, true);
}

static number2_t multiply(const number2_t *left, const number2_t *right)
{
    return product(*left, *right, false);
}

/* Exact division promotes integer operands only when their quotient needs a fraction. */
#if defined(MARS_NUMBER2_OWNED_ENTRY_NATIVE)
number2_t num2_div_fallback(const number2_t left, const number2_t right)
#else
number2_t num2_div(const number2_t left, const number2_t right)
#endif
{
    const number2_backend_t *a = num2_backend_of(&left), *b = num2_backend_of(&right);
    if (!a || !b) {
        errno = EINVAL;
        return (number2_t){0};
    }
    if (a->clone == num2_display_clone || b->clone == num2_display_clone)
        return num2_display_binary(&left, &right, 3);
    if (a == &number2_numf_backend && b == a)
        return num2_float_divide(&left, &right);
    if (a->kind <= NUMBER2_I128 && b->kind <= NUMBER2_I128)
        return num2_rational_publish(numq_create(left, right));
    if (a->kind >= NUMBER2_FLOAT || b->kind >= NUMBER2_FLOAT)
        return num2_numeric_binary(&left, &right, NUMR_DIVIDE);
    return product(left, right, true);
}

static __attribute__((noinline)) number2_t inverse_integer(number2_t number)
{
    number2_t one = num2_create_from_long(1), result = num2_div(one, number);
    num2_destroy(&one);
    return result;
}

/* Invert the canonical payload directly when the argument is already a fraction. */
number2_t num2_inv(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend) {
        errno = EINVAL;
        return (number2_t){0};
    }
    number2_t result = backend->kind >= NUMBER2_FLOAT ? num2_numeric_inverse(number) :
        backend->kind == NUMBER2_RATIONAL ? num2_rational_publish(numq_reciprocal(num2_payload(&number))) :
                                           inverse_integer(number);
    return num2_with_display(result, num2_display_override(number));
}

/* Squaring retains exact components and normal integer compaction. */
number2_t num2_sqr(const number2_t number)
{
    return num2_mul(number, number);
}

/* Compare by exact cross products, retaining a separate success channel for allocation failure. */
bool num2_rational_compare(number2_t left, number2_t right, int *order)
{
    if (!order || !num2_is_valid(left) || !num2_is_valid(right)) {
        errno = EINVAL;
        return false;
    }
    int a = num2_sign(left), b = num2_sign(right);
    if (a != b || !a) {
        *order = (a > b) - (a < b);
        return true;
    }
    number2_t p[4] = {0}, x = {0}, y = {0};
    bool ok = num2_get_fraction_parts(left, p, p + 1) && num2_get_fraction_parts(right, p + 2, p + 3);
    if (ok) {
        x = num2_mul(p[0], p[3]);
        y = num2_mul(p[2], p[1]);
        ok = num2_is_valid(x) && num2_is_valid(y);
    }
    if (ok)
        *order = num2_cmp(x, y);
    num2_destroy(&x);
    num2_destroy(&y);
    release_parts(p, 4);
    return ok;
}

static int compare(const void *left, const void *right)
{
    number2_t a = {{(uintptr_t)left, 0, (uintptr_t)&number2_numq_backend}};
    number2_t b = {{(uintptr_t)right, 0, (uintptr_t)&number2_numq_backend}};
    int order = 0;
    num2_rational_compare(a, b, &order);
    return order;
}

static number2_t clone(number2_t value)
{
    return num2_rational_publish(numq_clone(num2_payload(&value)));
}

static number2_t with_sign(number2_t value, number2_sign_mode_t mode)
{
    const numq_t *source = num2_payload(&value);
    bool negative = mode == NUMBER2_SIGN_NEGATIVE || (mode == NUMBER2_SIGN_REVERSE && numq_sign(source) > 0);
    return num2_rational_publish(numq_copy_sign(source, negative));
}

static void destroy(number2_t *value)
{
    if (!value)
        return;
    numq_t *payload = num2_payload(value);
    if (num2_scope_current)
        num2_scope_forget(payload);
    numq_free(payload);
    *value = (number2_t){0};
}

static bool set_long(number2_t *value, long input)
{
    number2_t replacement = num2_create_from_long(input);
    if (!num2_is_valid(replacement))
        return false;
    num2_destroy(value);
    *value = replacement;
    return true;
}

static bool copy(number2_t *result, const number2_t *value)
{
    number2_t replacement = clone(*value);
    if (!num2_is_valid(replacement))
        return false;
    num2_destroy(result);
    *result = replacement;
    return true;
}

static int sign(const number2_t *value)
{
    return numq_sign(num2_payload(value));
}

static char *to_text(const void *value)
{
    return numq_to_c_string(value);
}

static size_t word_count(const number2_t *value)
{
    (void)value;
    return 0;
}

static uint64_t word(const number2_t *value, size_t index)
{
    (void)value;
    (void)index;
    return 0;
}

static number2_t reject_binary(const number2_t *left, const number2_t *right)
{
    (void)left;
    (void)right;
    errno = EDOM;
    return (number2_t){0};
}

static number2_t reject_unary(number2_t value)
{
    (void)value;
    errno = EDOM;
    return (number2_t){0};
}

static number2_t reject_shift(number2_t value, long bits)
{
    (void)bits;
    return reject_unary(value);
}

static bool reject_reusable(const void *left, const void *right, void *result)
{
    (void)left;
    (void)right;
    (void)result;
    errno = EDOM;
    return false;
}

static bool reject_divmod(const void *left, const void *right, void *q, void *r)
{
    (void)r;
    return reject_reusable(left, right, q);
}

const number2_backend_t number2_numq_backend = {
    .owned_binary = {
        [NUMBER2_ADD]      = add,
        [NUMBER2_SUBTRACT] = subtract,
        [NUMBER2_MULTIPLY] = multiply,
        [NUMBER2_GCD]      = reject_binary,
    },
    .kind = NUMBER2_RATIONAL,
    .exact = true,
    .word_count = word_count,
    .word = word,
    .owned_bitwise = {reject_binary, reject_binary, reject_binary},
    .complement = reject_unary,
    .shift_left = reject_shift,
    .shift_right = reject_shift,
    .compare = compare,
    .with_sign = with_sign,
    .create = num2_new,
    .from_long = num2_create_from_long,
    .from_string = num2_create_from_string,
    .clone = clone,
    .destroy = destroy,
    .set_long = set_long,
    .sign = sign,
    .to_text = to_text,
    .copy = copy,
    .binary = {reject_reusable, reject_reusable, reject_reusable, reject_reusable},
    .divmod = reject_divmod,
    .integer_root = reject_unary,
};
