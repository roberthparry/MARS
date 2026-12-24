/**
 * @file number2_numeric.c
 * @brief Public floating/complex ownership rows and mixed real-component arithmetic.
 *
 * These immutable backend rows preserve the existing integer ABI. Persistent complex values contain two
 * real-only numr components. Mixed arithmetic dispatches once at that boundary; exact components retain
 * their storage. Unsupported integer operations reject the new kinds before inspecting integer payloads.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_SCOPE_INTERNAL_ACCESS
#include "number2_scope_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"

/* Bounded exact polynomial work shares checked Gaussian products before wider fallback. */
bool num2_gaussian128_product(__int128 ar, __int128 ai, __int128 br, __int128 bi,
                              __int128 *real, __int128 *imaginary)
{
    if (!real || !imaginary || real == imaginary) { errno = EINVAL; return false; }
    __int128 ac, bd, ad, bc, r, i;
    bool ok = !__builtin_mul_overflow(ar, br, &ac) && !__builtin_mul_overflow(ai, bi, &bd) &&
              !__builtin_mul_overflow(ar, bi, &ad) && !__builtin_mul_overflow(ai, br, &bc) &&
              !__builtin_sub_overflow(ac, bd, &r) && !__builtin_add_overflow(ad, bc, &i);
    if (ok) { *real = r; *imaginary = i; }
    return ok;
}

/* Integer-valued finite and axial handles share the same checked C-int boundary as native integers. */
bool num2_int_argument(number2_t source, int *result)
{
    if (!result || !num2_is_valid(source)) {
        errno = EINVAL;
        return false;
    }
    if (!num2_is_real(source) || !num2_is_integer(source)) {
        errno = EDOM;
        return false;
    }
    long integer;
    if (num2_to_long(source, &integer)) {
        if (integer >= INT_MIN && integer <= INT_MAX) {
            *result = (int)integer;
            return true;
        }
    } else if (num2_backend_of(&source)->kind >= NUMBER2_RATIONAL) {
        double value = num2_to_double(source);
        if (isfinite(value) && value >= INT_MIN && value <= INT_MAX) {
            *result = (int)value;
            return true;
        }
    }
    errno = EDOM;
    return false;
}

static __attribute__((noinline, cold)) number2_t publish_complex_scoped(numc_t *value,
                                                                      const number2_backend_t *backend)
{
    number2_t result = num2_wrap(value, backend);
    if (!num2_scope_register(result)) {
        numc_free(value);
        return (number2_t){0};
    }
    return result;
}

static number2_t publish_complex(numc_t *value, const number2_backend_t *backend)
{
    return value && num2_scope_current ? publish_complex_scoped(value, backend) : num2_wrap(value, backend);
}

/* Embedded component owners remain detached; the scope owns their containing root. */
number2_t num2_complex_publish(numc_t *value)
{
    return publish_complex(value, &number2_numc_backend);
}

/* Integer presentation is known before publishing, without materialising another by-value root handle. */
number2_t num2_complex_publish_integral(numc_t *value)
{
    return value ? publish_complex(value, num2_integral_backend(true)) : (number2_t){0};
}

numc_t *num2_complex_copy(number2_t value)
{
    const number2_backend_t *backend = num2_backend_of(&value);
    if (!backend)
        return NULL;
    if (backend->kind == NUMBER2_COMPLEX)
        return numc_clone(num2_payload(&value));
    numr_t real = num2_real_borrow(value), zero = num2_real_borrow(num2_new());
    return numc_create(&real, &zero);
}

static size_t pair_precision(number2_t a, number2_t b)
{
    size_t p = num2_get_effective_prec_bits(a), q = num2_get_effective_prec_bits(b);
    return p > q ? p : q;
}

static number2_t inverse_float(number2_t source, size_t precision)
{
    numr_t one = num2_real_borrow(NUM2_ONE), value = num2_real_borrow(source);
    numr_t result = numr_binary(&one, &value, NUMR_DIVIDE, precision);
    return num2_real_export(&result);
}

static number2_t inverse_complex(number2_t source, size_t precision)
{
    numr_t one = num2_real_borrow(NUM2_ONE);
    return num2_complex_publish(numc_real_binary(num2_payload(&source), &one, NUMR_DIVIDE, true, precision));
}

/* A unary reciprocal inherits its source budget; an exact literal one must not inject a new default. */
number2_t num2_numeric_inverse(number2_t source)
{
    typedef number2_t (*inverse_t)(number2_t, size_t);
    static const inverse_t operations[NUMBER2_KIND_COUNT] = {
        [NUMBER2_FLOAT]   = inverse_float,
        [NUMBER2_COMPLEX] = inverse_complex,
    };
    const number2_backend_t *backend = num2_backend_of(&source);
    if (!backend || (unsigned)backend->kind >= NUMBER2_KIND_COUNT || !operations[backend->kind]) {
        errno = EINVAL;
        return (number2_t){0};
    }
    return operations[backend->kind](source, num2_get_effective_prec_bits(source));
}

/* Keep collective and complex conversion owners outside the homogeneous floating call frame. */
static __attribute__((noinline)) number2_t mixed_numeric_binary(const number2_t *left, const number2_t *right,
                                                               numr_operation_t operation,
                                                               const number2_backend_t *a,
                                                               const number2_backend_t *b)
{
    size_t p = pair_precision(*left, *right);
    if (a->kind == NUMBER2_COMPLEX || b->kind == NUMBER2_COMPLEX) {
        if ((a->kind == NUMBER2_COMPLEX) != (b->kind == NUMBER2_COMPLEX)) {
            bool scalar_left = b->kind == NUMBER2_COMPLEX;
            numr_t scalar = num2_real_borrow(scalar_left ? *left : *right);
            const numc_t *value = num2_payload(scalar_left ? right : left);
            return num2_complex_publish(numc_real_binary(value, &scalar, operation, scalar_left, p));
        }
        numc_t *x = num2_complex_copy(*left), *y = num2_complex_copy(*right);
        numc_t *result = x && y ? numc_binary(x, y, operation, p) : NULL;
        numc_free(x);
        numc_free(y);
        return num2_complex_publish(result);
    }
    numr_t x = num2_real_borrow(*left), y = num2_real_borrow(*right);
    numr_t result = numr_binary(&x, &y, operation, p);
    return numr_kind(&result) ? num2_real_export(&result) : (number2_t){0};
}

number2_t num2_numeric_binary(const number2_t *left, const number2_t *right, numr_operation_t operation)
{
    const number2_backend_t *a = num2_backend_of(left), *b = num2_backend_of(right);
    if (!a || !b || (unsigned)operation >= NUMR_OPERATION_COUNT) {
        errno = EINVAL;
        return (number2_t){0};
    }
    if (a->kind == NUMBER2_FLOAT && b->kind == NUMBER2_FLOAT &&
        a->clone != num2_display_clone && b->clone != num2_display_clone) {
        static const numf_operation_t columns[NUMR_OPERATION_COUNT] = {
            [NUMR_ADD]      = NUMF_ADD,
            [NUMR_SUBTRACT] = NUMF_SUBTRACT,
            [NUMR_MULTIPLY] = NUMF_MULTIPLY,
            [NUMR_DIVIDE]   = NUMF_DIVIDE,
        };
        return num2_float_binary(left, right, columns[operation]);
    }
    return mixed_numeric_binary(left, right, operation, a, b);
}

bool num2_numeric_compare(number2_t left, number2_t right, int *order)
{
    const number2_backend_t *left_backend = num2_backend_of(&left), *right_backend = num2_backend_of(&right);
    if (!order || !left_backend || !right_backend) {
        errno = EINVAL;
        return false;
    }
    int saved = errno;
    errno = 0;
    if (left_backend->kind == NUMBER2_FLOAT && right_backend->kind == NUMBER2_FLOAT) {
        int comparison = numf_order(num2_payload(&left), num2_payload(&right));
        if (errno)
            return false;
        *order = comparison;
        errno = saved;
        return true;
    }
    number2_t parts[2] = {0};
    number2_t source[2] = {left, right};
    bool ok = order != NULL;
    for (unsigned i = 0; ok && i < 2; ++i) {
        const number2_backend_t *backend = num2_backend_of(&source[i]);
        ok = backend != NULL;
        if (ok && backend->kind == NUMBER2_COMPLEX) {
            const numc_t *z = num2_payload(&source[i]);
            ok = numc_is_real(z);
            if (ok) {
                numr_t copy = numr_clone(numc_component(z, NUMC_REAL));
                parts[i] = numr_kind(&copy) ? num2_real_export(&copy) : (number2_t){0};
                source[i] = parts[i];
                ok = num2_is_valid(parts[i]);
            }
        }
    }
    if (ok) {
        number2_t a[2] = {0}, b[2] = {0}, x = {0}, y = {0};
        ok = num2_get_fraction_parts(source[0], a, a + 1) &&
             num2_get_fraction_parts(source[1], b, b + 1);
        if (ok) {
            x = num2_mul(a[0], b[1]);
            y = num2_mul(b[0], a[1]);
            ok = num2_is_valid(x) && num2_is_valid(y);
        }
        if (ok)
            *order = num2_cmp(x, y);
        num2_destroy(&a[0]);
        num2_destroy(&a[1]);
        num2_destroy(&b[0]);
        num2_destroy(&b[1]);
        num2_destroy(&x);
        num2_destroy(&y);
    }
    num2_destroy(&parts[0]);
    num2_destroy(&parts[1]);
    if (!ok) {
        if (num2_is_nan(left) || num2_is_nan(right)) { errno = EDOM; return false; }
        bool left_infinite = num2_is_inf(left), right_infinite = num2_is_inf(right);
        if ((left_infinite || right_infinite) && num2_is_real(left) && num2_is_real(right)) {
            int first = num2_sign(left), second = num2_sign(right);
            *order = left_infinite && right_infinite ? (first > second) - (first < second) :
                left_infinite ? first : -second;
            errno = saved;
            return true;
        }
        if (!errno)
            errno = EDOM;
    } else
        errno = saved;
    return ok;
}

static number2_t add(const number2_t *a, const number2_t *b)
{
    return num2_numeric_binary(a, b, NUMR_ADD);
}

static number2_t subtract(const number2_t *a, const number2_t *b)
{
    return num2_numeric_binary(a, b, NUMR_SUBTRACT);
}

static number2_t multiply(const number2_t *a, const number2_t *b)
{
    return num2_numeric_binary(a, b, NUMR_MULTIPLY);
}

static number2_t float_clone(number2_t value)
{
    if (num2_backend_of(&value)->inline_payload)
        return value;
    const numf_t *source = num2_payload(&value);
    return num2_float_publish(numf_with_precision(source, numf_precision(source)));
}

static number2_t complex_clone(number2_t value)
{
    return num2_complex_publish(numc_clone(num2_payload(&value)));
}

static void complex_destroy(number2_t *value)
{
    void *payload = num2_payload(value);
    if (num2_scope_current)
        num2_scope_forget(payload);
    numc_free(payload);
    *value = (number2_t){0};
}

static number2_t float_sign_copy(number2_t value, number2_sign_mode_t mode)
{
    bool negative = mode == NUMBER2_SIGN_REVERSE ? !numf_signbit(num2_payload(&value)) :
                                                   mode == NUMBER2_SIGN_NEGATIVE;
    return num2_float_with_sign(value, negative);
}

static number2_t complex_sign_copy(number2_t value, number2_sign_mode_t mode)
{
    if (mode == NUMBER2_SIGN_REVERSE)
        return num2_complex_publish(numc_neg(num2_payload(&value)));
    number2_t result = num2_hypot(value, NUM2_ZERO);
    if (mode == NUMBER2_SIGN_NEGATIVE) {
        number2_t negative = num2_neg(result);
        num2_destroy(&result);
        result = negative;
    }
    return result;
}

static int float_sign(const number2_t *value)
{
    return numf_sign(num2_payload(value));
}

static int complex_sign(const number2_t *value)
{
    const numc_t *z = num2_payload(value);
    if (numc_is_real(z))
        return numr_sign(numc_component(z, NUMC_REAL));
    errno = EDOM;
    return 0;
}

static int float_compare(const void *a, const void *b)
{
    return numf_order(a, b);
}

static int complex_compare(const void *a, const void *b)
{
    number2_t x = num2_wrap((void *)a, &number2_numc_backend);
    number2_t y = num2_wrap((void *)b, &number2_numc_backend);
    int order = 0;
    num2_numeric_compare(x, y, &order);
    return order;
}

static bool set_long(number2_t *value, long input)
{
    number2_t replacement = num2_create_from_long(input);
    num2_destroy(value);
    *value = replacement;
    return true;
}

static bool copy(number2_t *result, const number2_t *value)
{
    number2_t replacement = num2_clone(*value);
    if (!num2_is_valid(replacement))
        return false;
    num2_destroy(result);
    *result = replacement;
    return true;
}

static char *float_text(const void *value)
{
    return num2_float_text(value);
}

static char *complex_text(const void *value)
{
    return num2_complex_text(value);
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

static number2_t reject_binary(const number2_t *a, const number2_t *b)
{
    (void)a;
    (void)b;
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

static bool reject_reusable(const void *a, const void *b, void *r)
{
    (void)a;
    (void)b;
    (void)r;
    errno = EDOM;
    return false;
}

static bool reject_divmod(const void *a, const void *b, void *q, void *r)
{
    (void)r;
    return reject_reusable(a, b, q);
}

/* A positive finite decimal factor preserves each special coordinate independently. */
static numf_t *decimal_float_result(const numf_t *value, int exponent, size_t precision)
{
    return numf_classification(value) == NUMF_CLASS_FINITE ? numf_scaled_decimal(value, exponent, precision) :
                                                          numf_with_precision(value, precision);
}

/* Retain an ordinary input's exact dyadic and regenerate named inputs throughout decimal scaling. */
static number2_t float_decimal_scale(number2_t source, int exponent)
{
    const numf_t *value = num2_payload(&source);
    return num2_float_publish(decimal_float_result(value, exponent, numf_precision(value)));
}

/* Dispatch independent real components at the collective budget while retaining exact components. */
#if !defined(MARS_NUMBER2_OWNED_ENTRY_NATIVE)
number2_t num2_complex_decimal_scale(number2_t source, int exponent)
{
    return num2_complex_publish(numc_scale_decimal((const numc_t *)source.storage[0], exponent));
}
#endif

/* Rows are explicit rather than macro-generated: supported and rejected operations are visible together. */
const number2_backend_t number2_numf_backend = {
    .owned_binary = {num2_float_add, num2_float_subtract, num2_float_multiply, reject_binary},
    .kind = NUMBER2_FLOAT,
    .word_count = word_count,
    .word = word,
    .owned_bitwise = {reject_binary, reject_binary, reject_binary},
    .complement = reject_unary,
    .shift_left = reject_shift,
    .shift_right = reject_shift,
    .compare = float_compare,
    .with_sign = float_sign_copy,
    .create = num2_new,
    .from_long = num2_create_from_long,
    .from_string = num2_create_from_string,
    .clone = float_clone,
    .destroy = num2_float_destroy,
    .set_long = set_long,
    .sign = float_sign,
    .to_text = float_text,
    .copy = copy,
    .binary = {reject_reusable, reject_reusable, reject_reusable, reject_reusable},
    .divmod = reject_divmod,
    .multiply_pow10 = float_decimal_scale,
};

static number2_backend_t inline_float_backend;
static pthread_once_t inline_float_once = PTHREAD_ONCE_INIT;

static void initialise_inline_float(void)
{
    inline_float_backend = number2_numf_backend;
    inline_float_backend.inline_payload = true;
}

/* Inline finite values reuse every numerical operation while keeping their complete payload in the handle. */
const number2_backend_t *num2_float_inline_dispatch(void)
{
    pthread_once(&inline_float_once, initialise_inline_float);
    return &inline_float_backend;
}

const number2_backend_t number2_numc_backend = {
    .owned_binary = {add, subtract, multiply, reject_binary},
    .kind = NUMBER2_COMPLEX,
    .word_count = word_count,
    .word = word,
    .owned_bitwise = {reject_binary, reject_binary, reject_binary},
    .complement = reject_unary,
    .shift_left = reject_shift,
    .shift_right = reject_shift,
    .compare = complex_compare,
    .with_sign = complex_sign_copy,
    .create = num2_new,
    .from_long = num2_create_from_long,
    .from_string = num2_create_from_string,
    .clone = complex_clone,
    .destroy = complex_destroy,
    .set_long = set_long,
    .sign = complex_sign,
    .to_text = complex_text,
    .copy = copy,
    .binary = {reject_reusable, reject_reusable, reject_reusable, reject_reusable},
    .divmod = reject_divmod,
    .multiply_pow10 = num2_complex_decimal_scale,
};
