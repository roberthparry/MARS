/**
 * @file number2_integer.c
 * @brief Exact real-value queries, comparisons, signed copies and integer construction helpers.
 *
 * Public operations share the representation table and its existing magnitude
 * kernels. Family implementations use declaration-only helpers for ownership
 * and exact word import, without exposing persistent numerical layouts. Narrow
 * imports share the canonical magnitude constructor rather than repeating its
 * signed-width selection and promotion policy. Concrete native integer conversions use exact casts
 * where possible and guarded native rounding otherwise, retaining an environment-independent fallback.
 */
#include <errno.h>
#include <fenv.h>
#include <float.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_PRIMITIVE_INTERNAL_ACCESS
#include "number2_primitive_internal.h"
#define MARS_NUMBER2_RATIONAL_INTERNAL_ACCESS
#include "number2_rational_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"

bool num2_integer_distinct_outputs(const number2_t *left, const number2_t *right)
{
    return left && right && left != right &&
        (!num2_payload(left) || num2_payload(left) != num2_payload(right));
}

/* Capture a borrowed exact magnitude in its canonical native or owning representation. */
number2_t num2_integer_from_words(const uint64_t *words, size_t count, bool negative)
{
    if (!words && count)
        return (number2_t){0};
    while (count && !words[count - 1])
        --count;
    if (count <= 2) {
        unsigned __int128 magnitude = count ? words[0] : 0;
        if (count == 2)
            magnitude |= (unsigned __int128)words[1] << 64;
        return num2_integer_from_u128(magnitude, negative);
    }
    return numz_owned_words(words, count, negative);
}

bool num2_integer_u128(number2_t number, unsigned __int128 *magnitude)
{
    if (!magnitude || !num2_integer_storage(number) || num2_word_count(&number) > 2)
        return false;
    *magnitude = ((unsigned __int128)num2_word(&number, 1) << 64) | num2_word(&number, 0);
    return true;
}

bool num2_integer_take(number2_t *destination, number2_t value)
{
    if (!destination || !num2_is_valid(value)) {
        num2_destroy(&value);
        return false;
    }
    num2_destroy(destination);
    *destination = value;
    return true;
}

/* Numerical word kernels require actual integer storage, regardless of mathematical integrality. */
bool num2_integer_storage(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    return backend && backend->kind <= NUMBER2_I128;
}

/* Integral floating values and real-valued complex containers are mathematical integers too. */
bool num2_is_integer(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend)
        return false;
    if (backend->kind <= NUMBER2_I128)
        return true;
    if (backend->kind == NUMBER2_FLOAT)
        return numf_is_integer(num2_payload(&number));
    if (backend->kind == NUMBER2_COMPLEX) {
        const numc_t *value = num2_payload(&number);
        const numr_t *imaginary = numc_component(value, NUMC_IMAGINARY);
        return !numr_is_named(imaginary) && numr_is_zero(imaginary) &&
               numr_is_integer(numc_component(value, NUMC_REAL));
    }
    numr_t real = num2_real_borrow(number);
    return numr_is_integer(&real);
}

/* Every currently supported integer or rational has an exact mathematical value. */
bool num2_is_exact(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    return backend && (backend->kind == NUMBER2_COMPLEX ? numc_is_exact(num2_payload(&number)) : backend->exact);
}

/* Both supported exact backends represent real values, including canonical unsigned zero. */
bool num2_is_real(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    return backend && (backend->kind != NUMBER2_COMPLEX || numc_is_real(num2_payload(&number)));
}

/* Component flags combine independently; Numr deliberately prevents recursive complex values. */
static unsigned classification(number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend) return NUMF_CLASS_INVALID;
    if (backend->kind == NUMBER2_FLOAT) return numf_classification(num2_payload(&number));
    if (backend->kind != NUMBER2_COMPLEX) return NUMF_CLASS_FINITE;
    const numc_t *value = num2_payload(&number);
    return classification(numr_borrow_number(numc_component(value, NUMC_REAL))) |
        classification(numr_borrow_number(numc_component(value, NUMC_IMAGINARY)));
}

/* Valid non-finite values remain distinct from cleared or destroyed handles. */
bool num2_is_finite(const number2_t number)
{
    return classification(number) == NUMF_CLASS_FINITE;
}

/* Match Number's NaN query for cleared handles while retaining independent Cartesian flags. */
bool num2_is_nan(const number2_t number)
{
    return (classification(number) & (NUMF_CLASS_NAN | NUMF_CLASS_INVALID)) != 0;
}

/* Both signs of infinity share one classification bit. */
bool num2_is_inf(const number2_t number)
{
    return (classification(number) & NUMF_CLASS_INFINITY) != 0;
}

/* Test validity separately so a cleared handle is not mistaken for zero. */
bool num2_is_zero(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend) return false;
    if (backend->primitive) return num2_primitive_is_zero(&number);
    if (backend->kind == NUMBER2_FLOAT) return numf_is_zero(num2_payload(&number));
    if (backend->kind == NUMBER2_COMPLEX) {
        const numc_t *z = num2_payload(&number);
        return numr_is_zero(numc_component(z, NUMC_REAL)) && numr_is_zero(numc_component(z, NUMC_IMAGINARY));
    }
    return backend->sign(&number) == 0;
}

/* Recognise exact positive one directly from its normalised magnitude. */
bool num2_is_one(const number2_t number)
{
    if (num2_is_valid(number) && num2_backend_of(&number)->kind >= NUMBER2_FLOAT) {
        int order = 1;
        return num2_numeric_compare(number, num2_create_from_long(1), &order) && order == 0;
    }
    return num2_sign(number) == 1 && num2_word_count(&number) == 1 && num2_word(&number, 0) == 1;
}

/* Borrow backend comparison rather than constructing an arithmetic difference. */
int num2_cmp(const number2_t a, const number2_t b)
{
    const number2_backend_t *backend = num2_backend_of(&a);
    if (!backend || !num2_is_valid(b)) {
        errno = EINVAL;
        return 0;
    }
    return num2_primitive_compare(&a, &b);
}

/* Invalid operands have no numerical equality relation. */
bool num2_eq(const number2_t a, const number2_t b)
{
    if (!num2_is_valid(a) || !num2_is_valid(b))
        return false;
    if (num2_backend_of(&a)->kind == NUMBER2_COMPLEX || num2_backend_of(&b)->kind == NUMBER2_COMPLEX) {
        number2_t ar = num2_real_part(a), ai = num2_imag_part(a);
        number2_t br = num2_real_part(b), bi = num2_imag_part(b);
        bool equal = num2_eq(ar, br) && num2_eq(ai, bi);
        num2_destroy(&ar);
        num2_destroy(&ai);
        num2_destroy(&br);
        num2_destroy(&bi);
        return equal;
    }
    if (num2_backend_of(&a)->kind == NUMBER2_FLOAT || num2_backend_of(&b)->kind == NUMBER2_FLOAT) {
        int order;
        return num2_numeric_compare(a, b, &order) && order == 0;
    }
    if (num2_is_valid(a) && num2_is_valid(b) &&
        (num2_backend_of(&a)->kind == NUMBER2_RATIONAL || num2_backend_of(&b)->kind == NUMBER2_RATIONAL)) {
        int order;
        return num2_rational_compare(a, b, &order) && !order;
    }
    return num2_is_valid(a) && num2_is_valid(b) && num2_cmp(a, b) == 0;
}

/* Test a strict ascending relation with the same invalid-input convention. */
bool num2_lt(const number2_t a, const number2_t b)
{
    if (num2_is_valid(a) && num2_is_valid(b) &&
        (num2_backend_of(&a)->kind >= NUMBER2_FLOAT || num2_backend_of(&b)->kind >= NUMBER2_FLOAT)) {
        int order;
        return num2_numeric_compare(a, b, &order) && order < 0;
    }
    if (num2_is_valid(a) && num2_is_valid(b) &&
        (num2_backend_of(&a)->kind == NUMBER2_RATIONAL || num2_backend_of(&b)->kind == NUMBER2_RATIONAL)) {
        int order;
        return num2_rational_compare(a, b, &order) && order < 0;
    }
    return num2_is_valid(a) && num2_is_valid(b) && num2_cmp(a, b) < 0;
}

/* Test ascending order including equality without allocating a difference. */
bool num2_le(const number2_t a, const number2_t b)
{
    if (num2_is_valid(a) && num2_is_valid(b) &&
        (num2_backend_of(&a)->kind >= NUMBER2_FLOAT || num2_backend_of(&b)->kind >= NUMBER2_FLOAT)) {
        int order;
        return num2_numeric_compare(a, b, &order) && order <= 0;
    }
    if (num2_is_valid(a) && num2_is_valid(b) &&
        (num2_backend_of(&a)->kind == NUMBER2_RATIONAL || num2_backend_of(&b)->kind == NUMBER2_RATIONAL)) {
        int order;
        return num2_rational_compare(a, b, &order) && order <= 0;
    }
    return num2_is_valid(a) && num2_is_valid(b) && num2_cmp(a, b) <= 0;
}

/* Reverse the primitive comparison for strict descending order. */
bool num2_gt(const number2_t a, const number2_t b)
{
    return num2_lt(b, a);
}

/* Reverse ascending comparison while retaining equality. */
bool num2_ge(const number2_t a, const number2_t b)
{
    return num2_le(b, a);
}

/* Integer conjugation preserves the real value and returns independent ownership. */
number2_t num2_conj(const number2_t number)
{
    if (num2_is_valid(number) && num2_backend_of(&number)->kind == NUMBER2_COMPLEX)
        return num2_with_display(num2_complex_publish(numc_conjugate(num2_payload(&number))),
                                num2_display_override(number));
    return num2_clone(number);
}

/* Return the independently owned real component of an integer. */
number2_t num2_real_part(const number2_t number)
{
    if (num2_is_valid(number) && num2_backend_of(&number)->kind == NUMBER2_COMPLEX) {
        numr_t copy = numr_clone(numc_component(num2_payload(&number), NUMC_REAL));
        return numr_kind(&copy) ? num2_with_display(num2_real_export(&copy),
                                                  num2_component_display(number, false)) : (number2_t){0};
    }
    return num2_clone(number);
}

/* A valid integer has an exact zero imaginary component. */
number2_t num2_imag_part(const number2_t number)
{
    if (num2_is_valid(number) && num2_backend_of(&number)->kind == NUMBER2_COMPLEX) {
        numr_t copy = numr_clone(numc_component(num2_payload(&number), NUMC_IMAGINARY));
        return numr_kind(&copy) ? num2_with_display(num2_real_export(&copy),
                                                  num2_component_display(number, true)) : (number2_t){0};
    }
    return num2_is_valid(number) ? num2_new() : (number2_t){0};
}

/* Return numerical sign as an owned integer through the concrete sign operation. */
number2_t num2_sgn(const number2_t number)
{
    if (num2_is_valid(number) && num2_backend_of(&number)->kind == NUMBER2_COMPLEX && !num2_is_zero(number)) {
        number2_t magnitude = num2_abs(number), result = num2_div(number, magnitude);
        num2_destroy(&magnitude);
        return result;
    }
    return num2_is_valid(number) ? num2_create_from_long(num2_sign(number)) : (number2_t){0};
}

/* Capture a native addend, then use the same exact arithmetic and promotion route. */
number2_t num2_add_long(const number2_t number, long value)
{
    number2_t native = num2_create_from_long(value), result = num2_add(number, native);
    num2_destroy(&native);
    return result;
}

/* Capture a native multiplier without parsing decimal text. */
number2_t num2_mul_long(const number2_t number, long value)
{
    number2_t native = num2_create_from_long(value), result = num2_mul(number, native);
    num2_destroy(&native);
    return result;
}

/* Inspect the normalised magnitude; zero needs no leading-zero operation. */
size_t num2_bit_length(const number2_t number)
{
    size_t count = num2_word_count(&number);
    return count ? (count - 1) * 64 + 64u - (unsigned)__builtin_clzll(num2_word(&number, count - 1)) : 0;
}

/* Keep exact integer rounding outside the scalar dispatch frame without changing its bit decisions. */
static __attribute__((noinline)) double integer_binary64(const number2_t number)
{
    _Static_assert(sizeof(double) == sizeof(uint64_t) && DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024,
                   "This conversion requires IEEE binary64");
    uint64_t encoded = num2_sign(number) < 0 ? UINT64_C(1) << 63 : 0;
    if (!num2_is_valid(number)) {
        errno = EINVAL;
        encoded = UINT64_C(0x7ff8000000000000);
    } else {
        size_t bits = num2_bit_length(number);
        if (bits > 1024) {
            encoded |= UINT64_C(0x7ff0000000000000);
        } else if (bits) {
            size_t shift = bits > 53 ? bits - 53 : 0;
            size_t word = shift / 64;
            unsigned offset = (unsigned)(shift % 64);
            uint64_t leading = num2_word(&number, word) >> offset;
            if (offset)
                leading |= num2_word(&number, word + 1) << (64 - offset);
            if (bits < 53)
                leading <<= 53 - bits;
            if (shift) {
                bool guard = (num2_word(&number, (shift - 1) / 64) >> ((shift - 1) % 64)) & 1;
                bool sticky = false;
                size_t lower = (shift - 1) / 64;
                for (size_t i = 0; i < lower; ++i)
                    sticky |= num2_word(&number, i) != 0;
                unsigned rest = (unsigned)((shift - 1) % 64);
                if (rest)
                    sticky |= (num2_word(&number, lower) & ((UINT64_C(1) << rest) - 1)) != 0;
                if (guard && (sticky || (leading & 1)))
                    ++leading;
                if (leading == (UINT64_C(1) << 53)) {
                    leading >>= 1;
                    ++bits;
                }
            }
            if (bits > 1024)
                encoded |= UINT64_C(0x7ff0000000000000);
            else
                encoded |= ((uint64_t)(bits - 1 + 1023) << 52) | (leading & UINT64_C(0x000fffffffffffff));
        }
    }
    double result;
    memcpy(&result, &encoded, sizeof(result));
    return result;
}

static double unsigned16_binary64(number2_t number)
{
    return (double)(uint16_t)number.storage[0];
}

static double signed16_binary64(number2_t number)
{
    return (double)(int16_t)number.storage[0];
}

static double unsigned32_binary64(number2_t number)
{
    return (double)(uint32_t)number.storage[0];
}

static double signed32_binary64(number2_t number)
{
    return (double)(int32_t)number.storage[0];
}

static double unsigned64_binary64(number2_t number)
{
    return (double)(uint64_t)number.storage[0];
}

static double signed64_binary64(number2_t number)
{
    return (double)(int64_t)number.storage[0];
}

static double unsigned128_binary64(number2_t number)
{
    return (double)((unsigned __int128)number.storage[1] << 64 | number.storage[0]);
}

static double signed128_binary64(number2_t number)
{
    return (double)(__int128)((unsigned __int128)number.storage[1] << 64 | number.storage[0]);
}

typedef struct {
    double (*convert)(number2_t);
    bool exact;
} native_binary64_t;

/* Small casts are always exact; wider casts use the native instruction only in the requested rounding mode. */
static const native_binary64_t native_binary64[] = {
    [0] = {unsigned16_binary64,  true},
    [1] = {signed16_binary64,    true},
    [2] = {unsigned32_binary64,  true},
    [3] = {signed32_binary64,    true},
    [4] = {unsigned64_binary64,  false},
    [5] = {signed64_binary64,    false},
    [6] = {unsigned128_binary64, false},
    [7] = {signed128_binary64,   false},
};

/* Dispatch original storage without borrowing the integer implementation's large scratch frame. */
double num2_to_double(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (backend && backend->kind == NUMBER2_FLOAT) {
        const numf_t *value = backend->primitive ? NULL : num2_payload(&number);
        return numf_to_double(value);
    }
    if (backend && backend->kind == NUMBER2_COMPLEX)
        return num2_numeric_double(number);
    if (backend && backend->kind == NUMBER2_RATIONAL)
        return num2_rational_double(number, NULL);
    if (backend) {
        unsigned native = (unsigned)backend->kind - NUMBER2_U16;
        if (native < sizeof(native_binary64) / sizeof(*native_binary64)) {
            const native_binary64_t *policy = native_binary64 + native;
            if (policy->exact || fegetround() == FE_TONEAREST) return policy->convert(number);
        }
    }
    return integer_binary64(number);
}
