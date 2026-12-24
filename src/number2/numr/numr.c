/**
 * @file numr.c
 * @brief Owning real-only union of exact integer, rational and classified floating values.
 *
 * Exact values reuse the existing inline/native and arbitrary-width number2 owners. Short floating
 * components copy their complete inline value; a private marker admits other numf owners in the same
 * three-word envelope without another control allocation. Only
 * this implementation decodes the envelope. Scoped exact clones are detached before becoming real
 * components, so a containing complex value has one unambiguous component lifetime.
 * Bounded exact-dyadic capture inspects original storage for numerical boundary proofs; ordinary
 * rounded work conversions remain separate and cannot certify that an original fraction was dyadic.
 */
#include <errno.h>
#include <stddef.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_REAL_INTERNAL_ACCESS
#include "number2_real_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_SCOPE_INTERNAL_ACCESS
#include "number2_scope_internal.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"

typedef union {
    number2_t exact;
    struct {
        numf_t *value;
        uintptr_t display;
        const void *marker;
    } floating;
} real_storage_t;

static const char float_marker;

_Static_assert(sizeof(real_storage_t) == sizeof(numr_t), "Real components must retain the three-word value envelope");
_Static_assert(offsetof(real_storage_t, floating.marker) == 2 * sizeof(uintptr_t), "Real marker offset is private and fixed");

static real_storage_t load(const numr_t *value)
{
    real_storage_t storage = {0};
    if (value)
        memcpy(&storage, value, sizeof(storage));
    return storage;
}

static numr_t store(real_storage_t storage)
{
    numr_t value;
    memcpy(&value, &storage, sizeof(value));
    return value;
}

static __attribute__((noinline)) num2_display_t overridden_display(const numr_t *value)
{
    return num2_display_override(load(value).exact);
}

/* Ordinary real components need no public by-value export; only explicit exact-owner overrides do. */
num2_display_t numr_display_kind(const numr_t *value)
{
    real_storage_t storage = load(value);
    if (storage.floating.marker == &float_marker)
        return storage.floating.display ? (num2_display_t)storage.floating.display : NUM2_DISPLAY_FLOATING;
    const number2_backend_t *backend = num2_backend_of(&storage.exact);
    if (!backend) return NUM2_DISPLAY_INHERIT;
    if (backend->kind == NUMBER2_FLOAT && backend->inline_payload) return num2_display_kind(storage.exact);
    return backend->clone == num2_display_clone ? overridden_display(value) : NUM2_DISPLAY_EXACT;
}

/* Presentation belongs to the component envelope, never to shared numerical digits. */
numr_t numr_with_display(numr_t value, num2_display_t display)
{
    real_storage_t storage = load(&value);
    if (display != NUM2_DISPLAY_EXACT && display != NUM2_DISPLAY_FLOATING) return value;
    if (storage.floating.marker == &float_marker)
        storage.floating.display = display == NUM2_DISPLAY_FLOATING ? 0 : (uintptr_t)display;
    else
        storage.exact = num2_with_display(storage.exact, display);
    return store(storage);
}

static numr_t take_exact(number2_t value)
{
    if (!num2_is_valid(value))
        return (numr_t){0};
    return store((real_storage_t){.exact = num2_scope_detach(value)});
}

/* The descriptor distinguishes floating owners without exposing their marker or recursive numerical storage. */
numr_kind_t numr_kind(const numr_t *value)
{
    if (!value || !value->storage[2])
        return NUMR_INVALID;
    real_storage_t storage = load(value);
    if (storage.floating.marker == &float_marker)
        return storage.floating.value ? NUMR_FLOAT : NUMR_INVALID;
    const number2_backend_t *backend = num2_backend_of(&storage.exact);
    if (!backend)
        return NUMR_INVALID;
    return backend->kind <= NUMBER2_I128 ? NUMR_INTEGER :
           backend->kind == NUMBER2_RATIONAL ? NUMR_RATIONAL :
           backend->kind == NUMBER2_FLOAT && backend->inline_payload ? NUMR_FLOAT : NUMR_INVALID;
}

static numr_t exact_clone(const numr_t *value)
{
    return take_exact(num2_clone(load(value).exact));
}

static void exact_drop(numr_t *value)
{
    real_storage_t storage = load(value);
    num2_destroy(&storage.exact);
}

static numr_t exact_neg(const numr_t *value)
{
    return take_exact(num2_neg(load(value).exact));
}

/* Integer storage already supplies the complete signed magnitude; it needs no copied fraction. */
static numf_t *integer_float(const numr_t *value, size_t precision)
{
    number2_t source = load(value).exact;
    number2_integer_view_t view;
    return num2_integer_borrow(&source, &view) ?
        numf_from_words(view.words, view.count, 0, view.negative, precision) : NULL;
}

static numf_t *exact_float(const numr_t *value, size_t precision)
{
    number2_t n = {0}, d = {0};
    numf_t *result = NULL;
    if (num2_get_fraction_parts(load(value).exact, &n, &d))
        result = numf_from_fraction(n, d, precision);
    num2_destroy(&n);
    num2_destroy(&d);
    return result;
}

static numr_t exact_root(const numr_t *value, unsigned long degree, size_t precision)
{
    number2_t n = {0}, d = {0}, nr = {0}, dr = {0}, nrest = {0}, drest = {0};
    numr_t result = {0};
    if (!num2_get_fraction_parts(load(value).exact, &n, &d))
        goto finish;
    if (num2_sign(n) < 0) {
        errno = EDOM;
        goto finish;
    }
    if (degree != 2) {
        numf_t *floating = numf_root_fraction(n, d, degree, precision);
        if (floating)
            result = numr_take_float(&floating);
        goto finish;
    }
    if (num2_irootrem(n, 2, &nr, &nrest) != 0 || num2_irootrem(d, 2, &dr, &drest) != 0)
        goto finish;
    if (num2_is_zero(nrest) && num2_is_zero(drest))
        result = take_exact(num2_div(nr, dr));
    else {
        numf_t *floating = numf_sqrt_fraction(n, d, precision);
        if (floating)
            result = numr_take_float(&floating);
    }
finish:
    num2_destroy(&n);
    num2_destroy(&d);
    num2_destroy(&nr);
    num2_destroy(&dr);
    num2_destroy(&nrest);
    num2_destroy(&drest);
    return result;
}

static numr_t float_clone(const numr_t *value)
{
    real_storage_t source = load(value);
    if (source.floating.marker != &float_marker)
        return *value;
    numr_t copy = numr_from_float(source.floating.value);
    real_storage_t result = load(&copy);
    if (result.floating.value) result.floating.display = source.floating.display;
    return store(result);
}

static void float_drop(numr_t *value)
{
    real_storage_t storage = load(value);
    if (storage.floating.marker == &float_marker)
        numf_free(storage.floating.value);
}

static numr_t float_neg(const numr_t *value)
{
    const numf_t *source = numr_float_borrow(value);
    numf_view_t view;
    if (!numf_borrow(source, &view)) {
        numf_class_t classification = numf_classification(source);
        if (classification != NUMF_CLASS_INFINITY && classification != NUMF_CLASS_NAN) return (numr_t){0};
        errno = 0;
        numf_t *result = numf_special(classification, !numf_signbit(source), numf_precision(source));
        return result ? numr_take_float(&result) : (numr_t){0};
    }
    numf_t *negated = numf_from_words(view.words, view.count, view.scale, !view.negative, view.precision);
    return negated ? numr_take_float(&negated) : (numr_t){0};
}

static numf_t *float_copy(const numr_t *value, size_t precision)
{
    return numf_with_precision(numr_float_borrow(value), precision);
}

static numr_t float_root(const numr_t *value, unsigned long degree, size_t precision)
{
    numf_t *root = numf_root(numr_float_borrow(value), degree, precision);
    return root ? numr_take_float(&root) : (numr_t){0};
}

/* Canonical denominator-one fractions have already compacted to integer storage. */
static bool exact_integer(const numr_t *value)
{
    return numr_kind(value) == NUMR_INTEGER;
}

/* The canonical odd significand has no fractional bits precisely when its binary scale is non-negative. */
static bool float_integer(const numr_t *value)
{
    return numf_is_integer(numr_float_borrow(value));
}

typedef struct {
    numr_t (*clone)(const numr_t *);
    void (*destroy)(numr_t *);
    numr_t (*negate)(const numr_t *);
    numf_t *(*floating)(const numr_t *, size_t);
    numr_t (*root)(const numr_t *, unsigned long, size_t);
    bool (*integer)(const numr_t *);
} real_policy_t;

static const real_policy_t policies[NUMR_KIND_COUNT] = {
    [NUMR_INTEGER]  = {exact_clone, exact_drop, exact_neg, integer_float, exact_root, exact_integer},
    [NUMR_RATIONAL] = {exact_clone, exact_drop, exact_neg, exact_float, exact_root, exact_integer},
    [NUMR_FLOAT]    = {float_clone, float_drop, float_neg, float_copy, float_root, float_integer},
};

/* Real exact capture preserves primitive storage and gives each heap component one independent lifetime. */
numr_t numr_from_exact(number2_t value)
{
    const number2_backend_t *backend = num2_backend_of(&value);
    if (!backend || (backend->kind > NUMBER2_I128 && backend->kind != NUMBER2_RATIONAL)) {
        errno = EINVAL;
        return (numr_t){0};
    }
    return take_exact(num2_clone(value));
}

/* Float capture clones only the classified owner, without passing through the old numerical engine. */
numr_t numr_from_float(const numf_t *value)
{
    number2_t local = num2_float_inline_copy(value);
    if (num2_is_valid(local))
        return store((real_storage_t){.exact = local});
    numf_t *copy = numf_clone(value);
    numr_t result = copy ? numr_take_float(&copy) : (numr_t){0};
    numf_free(copy);
    return result;
}

/* Persistent owners move directly; an automatic temporary acquires independent digits first. */
numr_t numr_take_float(numf_t **value)
{
    if (!value || !*value) {
        errno = EINVAL;
        return (numr_t){0};
    }
    if (!numf_escape(value))
        return (numr_t){0};
    numr_t result = store((real_storage_t){.floating = {*value, 0, &float_marker}});
    *value = NULL;
    return result;
}

/* A validated parent allocator has already established both embedded component lifetimes. */
void numr_embed_float_pair(numf_t *real, numf_t *imaginary, numr_t *real_handle, numr_t *imaginary_handle)
{
    numr_embed_presented_pair(real, imaginary, NUM2_DISPLAY_FLOATING, NUM2_DISPLAY_FLOATING,
                              real_handle, imaginary_handle);
}

/* Install component metadata during initialisation instead of copying two completed value envelopes. */
void numr_embed_presented_pair(numf_t *real, numf_t *imaginary, num2_display_t real_display,
                               num2_display_t imaginary_display, numr_t *real_handle, numr_t *imaginary_handle)
{
    uintptr_t real_policy = real_display == NUM2_DISPLAY_EXACT ? NUM2_DISPLAY_EXACT : 0;
    uintptr_t imaginary_policy = imaginary_display == NUM2_DISPLAY_EXACT ? NUM2_DISPLAY_EXACT : 0;
    *real_handle = store((real_storage_t){.floating = {real, real_policy, &float_marker}});
    *imaginary_handle = store((real_storage_t){.floating = {imaginary, imaginary_policy, &float_marker}});
}

/* Clone numerical storage and its two real envelopes together, without separately re-querying metadata. */
int numr_allocate_cloned_float_pair(size_t prefix, const numr_t *real, const numr_t *imaginary, void **parent)
{
    if (!real || !imaginary || !parent || prefix < 2 * sizeof(numr_t)) { errno = EINVAL; return -1; }
    if (real->storage[2] != (uintptr_t)&float_marker || imaginary->storage[2] != (uintptr_t)&float_marker) return 0;
    numf_t *real_copy, *imaginary_copy;
    void *result = numf_allocate_cloned_pair(prefix, (const numf_t *)real->storage[0],
                                            (const numf_t *)imaginary->storage[0], &real_copy, &imaginary_copy);
    if (!result) return -1;
    numr_t *handles = result;
    handles[0] = *real;
    handles[1] = *imaginary;
    handles[0].storage[0] = (uintptr_t)real_copy;
    handles[1].storage[0] = (uintptr_t)imaginary_copy;
    *parent = result;
    return 1;
}

/* Concrete lifecycle dispatch never admits a complex component into a real handle. */
numr_t numr_clone(const numr_t *value)
{
    numr_kind_t kind = numr_kind(value);
    if (kind == NUMR_INVALID) {
        errno = EINVAL;
        return (numr_t){0};
    }
    return policies[kind].clone(value);
}

/* Component owners release their own concrete storage, then invalidate the entire envelope. */
void numr_destroy(numr_t *value)
{
    numr_kind_t kind = numr_kind(value);
    if (kind != NUMR_INVALID)
        policies[kind].destroy(value);
    if (value)
        *value = (numr_t){0};
}

/* Numerical sign distinguishes negative values while preserving a separate signed-zero query. */
int numr_sign(const numr_t *value)
{
    real_storage_t storage = load(value);
    return storage.floating.marker == &float_marker ? numf_sign(storage.floating.value) : num2_sign(storage.exact);
}

/* Floating zero retains its sign without changing the meaning of numerical sign. */
bool numr_signbit(const numr_t *value)
{
    const numf_t *floating = numr_float_borrow(value);
    if (floating) return numf_signbit(floating);
    real_storage_t storage = load(value);
    return storage.floating.marker == &float_marker ? numf_signbit(storage.floating.value) : num2_sign(storage.exact) < 0;
}

/* Invalid storage is never mistaken for a numerical zero. */
bool numr_is_zero(const numr_t *value)
{
    real_storage_t storage = load(value);
    if (storage.floating.marker == &float_marker)
        return numf_is_zero(storage.floating.value);
    return num2_is_valid(storage.exact) && num2_sign(storage.exact) == 0;
}

/* Mathematical integer queries use the real-family policy, without constructing an integer owner. */
bool numr_is_integer(const numr_t *value)
{
    numr_kind_t kind = numr_kind(value);
    return kind != NUMR_INVALID && policies[kind].integer(value);
}

/* Exact storage has no finite bit budget. */
size_t numr_precision(const numr_t *value)
{
    return numf_precision(numr_float_borrow(value));
}

/* Pair precision bypasses repeated public-kind queries while retaining each component's own policy. */
size_t numr_pair_precision(const numr_t *real, const numr_t *imaginary)
{
    return numf_pair_precision(numr_float_borrow(real), numr_float_borrow(imaginary));
}

/* Only this real layer decodes the component envelope; floating metadata stays inside its owner. */
const numf_t *numr_nonfinite_axis(const numr_t *real, const numr_t *imaginary,
                                  numf_literal_t *literal, bool *imaginary_negative)
{
    const numf_t *r = numr_float_borrow(real), *i = numr_float_borrow(imaginary);
    if (!r)
        return NULL;
    if (i)
        return numf_nonfinite_axis(r, i, literal, imaginary_negative);
    if (!numr_kind(imaginary) || !numr_is_zero(imaginary))
        return NULL;
    return numf_nonfinite_axis(r, NULL, literal, imaginary_negative);
}

/* Composite mathematical families must regenerate a named component before changing its sign. */
bool numr_is_named(const numr_t *value)
{
    return numr_kind(value) == NUMR_FLOAT && numf_is_named(numr_float_borrow(value));
}

/* Precision changes allocate an independent replacement and leave exact values exact. */
numr_t numr_with_precision(const numr_t *value, size_t precision)
{
    if (!num2_precision_valid(precision) || numr_kind(value) == NUMR_INVALID) {
        errno = EINVAL;
        return (numr_t){0};
    }
    if (numr_kind(value) != NUMR_FLOAT)
        return numr_clone(value);
    numf_t *copy = float_copy(value, precision);
    numr_t result = copy ? numr_take_float(&copy) : (numr_t){0};
    return numr_with_display(result, numr_display_kind(value));
}

/* Signed copies use the concrete real policy, including floating negative zero. */
numr_t numr_neg(const numr_t *value)
{
    numr_kind_t kind = numr_kind(value);
    if (kind == NUMR_INVALID) {
        errno = EINVAL;
        return (numr_t){0};
    }
    numr_t result = policies[kind].negate(value);
    if (kind == NUMR_FLOAT && numr_kind(&result) != NUMR_INVALID) {
        result = numr_with_display(result, numr_display_kind(value));
    }
    return result;
}

/* Unshared finite components can change sign without allocating a replacement significand. */
bool numr_negate_owned(numr_t *value)
{
    numr_kind_t kind = numr_kind(value);
    if (kind == NUMR_INVALID) {
        errno = EINVAL;
        return false;
    }
    if (kind == NUMR_FLOAT) {
        real_storage_t storage = load(value);
        if (storage.floating.marker != &float_marker) {
            number2_t negative = num2_neg(storage.exact);
            if (!num2_is_valid(negative)) return false;
            *value = store((real_storage_t){.exact = negative});
            return true;
        }
        numf_t *negated = numf_scaled_take(storage.floating.value, 0, true);
        if (!negated)
            return false;
        storage.floating.value = negated;
        *value = store(storage);
        return true;
    }
    numr_t replacement = numr_neg(value);
    if (numr_kind(&replacement) == NUMR_INVALID)
        return false;
    numr_destroy(value);
    *value = replacement;
    return true;
}

/* Ordinary exact copies re-enter number2's temporary-scope policy without sharing component ownership. */
number2_t numr_exact_copy(const numr_t *value)
{
    numr_kind_t kind = numr_kind(value);
    if (kind != NUMR_INTEGER && kind != NUMR_RATIONAL) {
        errno = EINVAL;
        return (number2_t){0};
    }
    return num2_clone(load(value).exact);
}

/* Observation borrows an envelope without transferring its component lifetime or materialising constants. */
number2_t numr_borrow_number(const numr_t *value)
{
    real_storage_t storage = load(value);
    if (storage.floating.marker != &float_marker) return storage.exact;
    number2_t result = num2_wrap(storage.floating.value, &number2_numf_backend);
    return storage.floating.display ? num2_with_display(result, (num2_display_t)storage.floating.display) : result;
}

/* Exact ratios are rounded once by the finite quotient kernel. */
numf_t *numr_float_copy(const numr_t *value, size_t precision)
{
    numr_kind_t kind = numr_kind(value);
    if (kind == NUMR_INVALID || !num2_precision_valid(precision)) {
        errno = EINVAL;
        return NULL;
    }
    return policies[kind].floating(value, precision);
}

/* Ordinary floating operands already fit a larger working budget; only actual conversions own a copy. */
const numf_t *numr_float_operand(const numr_t *value, size_t precision, numf_t **owned)
{
    numr_kind_t kind = numr_kind(value);
    if (!owned || kind == NUMR_INVALID || !num2_precision_valid(precision)) {
        errno = EINVAL;
        return NULL;
    }
    *owned = NULL;
    if (kind == NUMR_FLOAT) {
        const numf_t *source = numr_float_borrow(value);
        if (!numf_is_named(source))
            return source;
    }
    *owned = policies[kind].floating(value, precision);
    return *owned;
}

/* Borrowing a representation does not grant permission to copy a permanent descriptor's trailing bytes. */
const numf_t *numr_float_borrow(const numr_t *value)
{
    if (!value) return NULL;
    real_storage_t storage = load(value);
    if (storage.floating.marker == &float_marker) return storage.floating.value;
    const number2_backend_t *backend = num2_backend_of(&storage.exact);
    return backend && backend->kind == NUMBER2_FLOAT && backend->inline_payload ? (const numf_t *)value : NULL;
}

/* Fast mathematical predicates inspect one real envelope and retain named-value regeneration boundaries. */
const numf_t *numr_ordinary_float_borrow(const numr_t *value)
{
    const numf_t *source = numr_float_borrow(value);
    return numf_is_ordinary(source) ? source : NULL;
}

/* Classification can inspect permanent descriptors safely without lending them to copying kernels. */
unsigned numr_classification(const numr_t *value)
{
    if (!value) return NUMF_CLASS_INVALID;
    real_storage_t storage = load(value);
    return storage.floating.marker == &float_marker ? numf_classification(storage.floating.value) : NUMF_CLASS_FINITE;
}

/* Inspect original storage before certifying an exact dyadic numerical boundary. */
int numr_capture_dyadic(const numr_t *value, size_t maximum_bits, numf_t **result)
{
    numr_kind_t kind = numr_kind(value);
    if (!maximum_bits || !result || kind == NUMR_INVALID) {
        errno = EINVAL;
        return -1;
    }
    if (kind == NUMR_FLOAT) {
        const numf_t *ordinary = numr_ordinary_float_borrow(value);
        numf_view_t view;
        if (!ordinary)
            return 0;
        if (!numf_borrow(ordinary, &view))
            return -1;
        size_t bits = view.count ? 64 * (view.count - 1) +
            64 - (unsigned)__builtin_clzll(view.words[view.count - 1]) : 0;
        if (bits > maximum_bits)
            return 0;
        numf_t *captured = numf_clone(ordinary);
        if (!captured)
            return -1;
        *result = captured;
        return 1;
    }
    number2_t exact = numr_exact_copy(value), numerator = {0}, denominator = {0};
    bool valid = num2_is_valid(exact) && num2_get_fraction_parts(exact, &numerator, &denominator);
    int status = valid ? 0 : -1;
    if (valid && num2_popcount(denominator) == 1) {
        size_t bits = num2_bit_length(numerator);
        if (bits <= maximum_bits) {
            numf_t *captured = numf_from_fraction(numerator, denominator, bits ? bits : 1);
            if (captured) {
                *result = captured;
                status = 1;
            } else
                status = -1;
        }
    }
    num2_destroy(&exact);
    num2_destroy(&numerator);
    num2_destroy(&denominator);
    return status;
}

/* Read-only floating views retain the component owner's lifetime and expose no mutable representation. */
bool numr_borrow_float(const numr_t *value, numf_view_t *view)
{
    if (numr_kind(value) != NUMR_FLOAT) {
        errno = EINVAL;
        return false;
    }
    return numf_borrow(numr_float_borrow(value), view);
}

/* Root orders share concrete dispatch and exact-source capture; the complex layer decides promotion. */
numr_t numr_root(const numr_t *value, unsigned long degree, size_t precision)
{
    numr_kind_t kind = numr_kind(value);
    if (kind == NUMR_INVALID || degree < 2 || degree > 100 || !num2_precision_valid(precision)) {
        errno = EINVAL;
        return (numr_t){0};
    }
    if (numr_sign(value) < 0) {
        errno = EDOM;
        return (numr_t){0};
    }
    return policies[kind].root(value, degree, precision);
}

/* The square-root entry retains exact integer and rational squares through the shared root policy. */
numr_t numr_sqrt(const numr_t *value, size_t precision)
{
    return numr_root(value, 2, precision);
}

/* Principal complex promotion keeps the complete floating source and exact roots in their real families. */
numr_t numr_sqrt_magnitude(const numr_t *value, size_t precision)
{
    numr_kind_t kind = numr_kind(value);
    if (kind == NUMR_INVALID || !num2_precision_valid(precision)) {
        errno = EINVAL;
        return (numr_t){0};
    }
    if (kind == NUMR_FLOAT) {
        numf_t *root = numf_sqrt_absolute(numr_float_borrow(value), precision);
        return root ? numr_take_float(&root) : (numr_t){0};
    }
    if (numr_sign(value) >= 0)
        return policies[kind].root(value, 2, precision);
    numr_t magnitude = numr_neg(value);
    numr_t root = numr_kind(&magnitude) != NUMR_INVALID ? policies[kind].root(&magnitude, 2, precision) : (numr_t){0};
    numr_destroy(&magnitude);
    return root;
}

static const numf_operation_t float_columns[NUMR_OPERATION_COUNT] = {
    [NUMR_ADD]      = NUMF_ADD,
    [NUMR_SUBTRACT] = NUMF_SUBTRACT,
    [NUMR_MULTIPLY] = NUMF_MULTIPLY,
    [NUMR_DIVIDE]   = NUMF_DIVIDE,
};

static numr_t exact_pair(const numr_t *left, const numr_t *right, numr_operation_t operation, size_t precision)
{
    (void)precision;
    static number2_t (*const operations[NUMR_OPERATION_COUNT])(number2_t, number2_t) = {
        num2_add, num2_sub, num2_mul, num2_div
    };
    return take_exact(operations[operation](load(left).exact, load(right).exact));
}

static numr_t float_pair(const numr_t *left, const numr_t *right, numr_operation_t operation, size_t precision)
{
    numf_t *result = numf_binary(numr_float_borrow(left), numr_float_borrow(right),
                                float_columns[operation], precision);
    return result ? numr_take_float(&result) : (numr_t){0};
}

static numr_t mixed_pair(const numr_t *floating, const numr_t *exact, numr_operation_t operation,
                         bool reversed, size_t precision)
{
    number2_t numerator = {0}, denominator = {0};
    numf_t *result = NULL;
    if (num2_get_fraction_parts(load(exact).exact, &numerator, &denominator))
        result = numf_binary_fraction(numr_float_borrow(floating), numerator, denominator,
                                      float_columns[operation], reversed, precision);
    num2_destroy(&numerator);
    num2_destroy(&denominator);
    return result ? numr_take_float(&result) : (numr_t){0};
}

static numr_t left_float(const numr_t *left, const numr_t *right, numr_operation_t operation, size_t precision)
{
    return mixed_pair(left, right, operation, false, precision);
}

static numr_t right_float(const numr_t *left, const numr_t *right, numr_operation_t operation, size_t precision)
{
    return mixed_pair(right, left, operation, true, precision);
}

/* One representation-pair table selects the entire exact, floating or single-rounding mixed operation. */
numr_t numr_binary(const numr_t *left, const numr_t *right, numr_operation_t operation, size_t precision)
{
    numr_kind_t a = numr_kind(left), b = numr_kind(right);
    if (a == NUMR_INVALID || b == NUMR_INVALID || (unsigned)operation >= NUMR_OPERATION_COUNT ||
        !num2_precision_valid(precision)) {
        errno = EINVAL;
        return (numr_t){0};
    }
    typedef numr_t (*binary_t)(const numr_t *, const numr_t *, numr_operation_t, size_t);
    static const binary_t pairs[NUMR_KIND_COUNT][NUMR_KIND_COUNT] = {
        [NUMR_INTEGER]  = {NULL, exact_pair, exact_pair, right_float},
        [NUMR_RATIONAL] = {NULL, exact_pair, exact_pair, right_float},
        [NUMR_FLOAT]    = {NULL, left_float, left_float, float_pair},
    };
    return pairs[a][b](left, right, operation, precision);
}

/* Subtract at the original-source boundary, then capture the complementary distance once. */
numf_t *numr_complement_work(const numr_t *value, size_t precision)
{
    numr_t one = num2_real_borrow(NUM2_ONE);
    numr_t difference = numr_binary(&one, value, NUMR_SUBTRACT, precision);
    numf_t *result = numr_kind(&difference) != NUMR_INVALID ? numr_float_copy(&difference, precision) : NULL;
    numr_destroy(&difference);
    return result;
}

/* Numerical facade borrowing never changes or registers an embedded real component. */
numr_t num2_real_borrow(number2_t value)
{
    const number2_backend_t *backend = num2_backend_of(&value);
    if (!backend || backend->kind == NUMBER2_COMPLEX) {
        errno = EINVAL;
        return (numr_t){0};
    }
    if (backend->kind == NUMBER2_FLOAT) {
        if (backend->inline_payload)
            return store((real_storage_t){.exact = value});
        numf_view_t view;
        if (num2_is_immortal(value) && numf_is_named(num2_payload(&value)) &&
            !numf_borrow(num2_payload(&value), &view))
            return (numr_t){0};
        uintptr_t display = backend->clone == num2_display_clone ? num2_display_override(value) : 0;
        return store((real_storage_t){.floating = {num2_payload(&value), display, &float_marker}});
    }
    return store((real_storage_t){.exact = value});
}

/* A real result transfers once into ordinary ownership, without cloning its digits. */
number2_t num2_real_export(numr_t *value)
{
    numr_kind_t kind = numr_kind(value);
    if (kind == NUMR_INVALID) {
        errno = EINVAL;
        return (number2_t){0};
    }
    real_storage_t storage = load(value);
    *value = (numr_t){0};
    if (kind == NUMR_FLOAT) {
        if (storage.floating.marker != &float_marker)
            return storage.exact;
        number2_t result = num2_float_publish(storage.floating.value);
        return storage.floating.display ? num2_with_display(result, (num2_display_t)storage.floating.display) : result;
    }
    number2_t result = storage.exact;
    if (!num2_scope_register(result)) {
        num2_destroy(&result);
        return (number2_t){0};
    }
    return result;
}
