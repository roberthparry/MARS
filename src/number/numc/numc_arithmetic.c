/**
 * @file numc_arithmetic.c
 * @brief Complex arithmetic preserving independent exact or floating real components.
 *
 * Every operation combines numr components through their existing representation-pair dispatch. Exact
 * integers and fractions stay exact; a floating component does not force the other component into the
 * same concrete storage. No complex component can recursively contain another complex value.
 */
#include <errno.h>

#include "number-t.h"
#define MARS_NUMBER_FLOAT_INTERNAL_ACCESS
#include "number_float_internal.h"
#define MARS_NUMBER_REAL_INTERNAL_ACCESS
#include "number_real_internal.h"
#define MARS_NUMBER_COMPLEX_INTERNAL_ACCESS
#include "number_complex_internal.h"

static void clear(numr_t *values, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        numr_destroy(values + i);
}

static numc_t *sum(const numc_t *a, const numc_t *b, numr_operation_t op, size_t p)
{
    numr_t r = numr_binary(numc_component(a, NUMC_REAL), numc_component(b, NUMC_REAL), op, p);
    numr_t i = numr_binary(numc_component(a, NUMC_IMAGINARY), numc_component(b, NUMC_IMAGINARY), op, p);
    numc_t *result = numr_kind(&r) && numr_kind(&i) ? numc_take(&r, &i) : NULL;
    numr_destroy(&r);
    numr_destroy(&i);
    return result;
}

static numc_t *add(const numc_t *a, const numc_t *b, size_t p) { return sum(a, b, NUMR_ADD, p); }
static numc_t *subtract(const numc_t *a, const numc_t *b, size_t p) { return sum(a, b, NUMR_SUBTRACT, p); }

/* Scalar-aware publication shares the ordinary two-component product below. */
static numc_t *scaled(const numc_t *value, const numr_t *factor, bool divide, size_t precision);

/* Complex zero division multiplies each numerator coordinate by the signed real infinity. */
static numc_t *divide_by_zero(const numc_t *value, bool negative, size_t precision);

/* A scalar has no imaginary operand: retain the complex side's zero sign instead of adding artificial zero. */
numc_t *numc_real_binary(const numc_t *value, const numr_t *scalar, numr_operation_t operation,
                         bool scalar_left, size_t precision)
{
    if (!value || !numr_kind(scalar) || (unsigned)operation >= NUMR_OPERATION_COUNT) {
        errno = EINVAL;
        return NULL;
    }
    if (operation == NUMR_DIVIDE && !scalar_left && numr_is_zero(scalar))
        return divide_by_zero(value, numr_signbit(scalar), precision);
    if (operation == NUMR_MULTIPLY || (operation == NUMR_DIVIDE && !scalar_left))
        return scaled(value, scalar, operation == NUMR_DIVIDE, precision);
    if (operation == NUMR_DIVIDE) {
        numr_t zero = numr_from_exact(NUM_ZERO);
        numc_t *numerator = numr_kind(&zero) ? numc_create(scalar, &zero) : NULL;
        numc_t *result = numerator ? numc_binary(numerator, value, NUMR_DIVIDE, precision) : NULL;
        numc_free(numerator); numr_destroy(&zero);
        return result;
    }
    const numr_t *real = numc_component(value, NUMC_REAL);
    numr_t result_real = numr_binary(scalar_left ? scalar : real, scalar_left ? real : scalar,
                                    operation, precision);
    numr_t result_imaginary = numr_with_precision(numc_component(value, NUMC_IMAGINARY), precision);
    if (numr_kind(&result_imaginary) && scalar_left && operation == NUMR_SUBTRACT &&
        !numr_negate_owned(&result_imaginary)) {
        numr_destroy(&result_real);
        numr_destroy(&result_imaginary);
        return NULL;
    }
    numc_t *result = numr_kind(&result_real) && numr_kind(&result_imaginary)
                         ? numc_take(&result_real, &result_imaginary) : NULL;
    numr_destroy(&result_real);
    numr_destroy(&result_imaginary);
    return result;
}

/* A real scalar needs two component operations. Omitting the zero cross-products both saves work
 * and prevents an unrelated floating component from rounding an exact rational component. */
static numc_t *scaled(const numc_t *value, const numr_t *factor, bool divide, size_t precision)
{
    numr_operation_t operation = divide ? NUMR_DIVIDE : NUMR_MULTIPLY;
    const numr_t *real_source = numc_component(value, NUMC_REAL), *imaginary_source = numc_component(value, NUMC_IMAGINARY);
    bool finite_factor = !numr_classification(factor) && (!divide || !numr_is_zero(factor));
    numr_t real = finite_factor && numr_kind(real_source) != NUMR_FLOAT && numr_is_zero(real_source) ?
        numr_clone(real_source) : numr_binary(real_source, factor, operation, precision);
    numr_t imaginary = finite_factor && numr_kind(imaginary_source) != NUMR_FLOAT && numr_is_zero(imaginary_source) ?
        numr_clone(imaginary_source) : numr_binary(imaginary_source, factor, operation, precision);
    numc_t *result = numr_kind(&real) && numr_kind(&imaginary) ? numc_take(&real, &imaginary) : NULL;
    numr_destroy(&real);
    numr_destroy(&imaginary);
    return result;
}

static numc_t *product(const numc_t *a, const numc_t *b, bool divide, size_t p)
{
    const numr_t *ar = numc_component(a, NUMC_REAL), *ai = numc_component(a, NUMC_IMAGINARY);
    const numr_t *br = numc_component(b, NUMC_REAL), *bi = numc_component(b, NUMC_IMAGINARY);
    if (numr_kind(bi) != NUMR_FLOAT && numr_is_zero(bi))
        return scaled(a, br, divide, p);
    if (!divide && numr_kind(ai) != NUMR_FLOAT && numr_is_zero(ai))
        return scaled(b, ar, false, p);
    numr_t v[9] = {numr_binary(ar, br, NUMR_MULTIPLY, p), numr_binary(ai, bi, NUMR_MULTIPLY, p),
                   numr_binary(ar, bi, NUMR_MULTIPLY, p), numr_binary(ai, br, NUMR_MULTIPLY, p)};
    numc_t *result = NULL;
    for (size_t i = 0; i < 4; ++i)
        if (!numr_kind(v + i))
            goto finish;
    v[4] = numr_binary(v, v + 1, divide ? NUMR_ADD : NUMR_SUBTRACT, p);
    v[5] = divide ? numr_binary(v + 3, v + 2, NUMR_SUBTRACT, p) : numr_binary(v + 2, v + 3, NUMR_ADD, p);
    if (!numr_kind(v + 4) || !numr_kind(v + 5))
        goto finish;
    if (divide) {
        v[6] = numr_binary(br, br, NUMR_MULTIPLY, p);
        v[7] = numr_binary(bi, bi, NUMR_MULTIPLY, p);
        if (!numr_kind(v + 6) || !numr_kind(v + 7))
            goto finish;
        v[8] = numr_binary(v + 6, v + 7, NUMR_ADD, p);
        if (!numr_kind(v + 8))
            goto finish;
        if (numr_is_zero(v + 8)) {
            errno = EDOM;
            goto finish;
        }
        numr_t r = numr_binary(v + 4, v + 8, NUMR_DIVIDE, p);
        numr_t i = numr_binary(v + 5, v + 8, NUMR_DIVIDE, p);
        numr_destroy(v + 4);
        numr_destroy(v + 5);
        v[4] = r;
        v[5] = i;
    }
    if (numr_kind(v + 4) && numr_kind(v + 5))
        result = numc_take(v + 4, v + 5);
finish:
    clear(v, 9);
    return result;
}

static numc_t *multiply(const numc_t *a, const numc_t *b, size_t p) { return product(a, b, false, p); }
static numc_t *divide(const numc_t *a, const numc_t *b, size_t p) { return product(a, b, true, p); }

static unsigned part_classification(const numr_t *value)
{
    return numr_classification(value);
}

static unsigned special_flags(const numc_t *value)
{
    return part_classification(numc_component(value, NUMC_REAL)) |
        part_classification(numc_component(value, NUMC_IMAGINARY));
}

static numr_t special_part(unsigned classification, bool negative, size_t precision)
{
    numf_t *value = classification ? numf_special((numf_class_t)classification, negative, precision) :
        numf_from_words(NULL, 0, 0, negative, precision);
    numr_t result = value ? numr_take_float(&value) : (numr_t){0};
    numf_free(value);
    return result;
}

static numc_t *special_pair(unsigned a, bool a_negative, unsigned b, bool b_negative, size_t precision)
{
    const numf_literal_t literals[2] = {{0, (numf_class_t)a, a_negative}, {0, (numf_class_t)b, b_negative}};
    return numc_literal_pair(literals, precision);
}

static int signed_indicator(const numr_t *value, bool infinite_only)
{
    unsigned classification = part_classification(value);
    if (classification == NUMF_CLASS_NAN || numr_is_zero(value) ||
        (infinite_only && classification != NUMF_CLASS_INFINITY)) return 0;
    return numr_signbit(value) ? -1 : 1;
}

/* Annex G's recovery retains infinite coordinates and removes unrelated NaNs only when both
 * naive components are indeterminate. Finite magnitudes cannot resolve two independent infinities. */
static numc_t *special_multiply(const numc_t *a, const numc_t *b, unsigned a_flags, unsigned b_flags, size_t p)
{
    if (!((a_flags | b_flags) & NUMF_CLASS_INFINITY))
        return special_pair(NUMF_CLASS_NAN, false, NUMF_CLASS_NAN, false, p);
    numc_t *raw = product(a, b, false, p);
    if (!raw) return NULL;
    const numr_t *r = numc_component(raw, NUMC_REAL), *i = numc_component(raw, NUMC_IMAGINARY);
    int real = part_classification(r) == NUMF_CLASS_INFINITY ? (numr_signbit(r) ? -1 : 1) : 0;
    int imaginary = part_classification(i) == NUMF_CLASS_INFINITY ? (numr_signbit(i) ? -1 : 1) : 0;
    numc_free(raw);
    if (!real && !imaginary) {
        int ar = signed_indicator(numc_component(a, NUMC_REAL), (a_flags & NUMF_CLASS_INFINITY) != 0);
        int ai = signed_indicator(numc_component(a, NUMC_IMAGINARY), (a_flags & NUMF_CLASS_INFINITY) != 0);
        int br = signed_indicator(numc_component(b, NUMC_REAL), (b_flags & NUMF_CLASS_INFINITY) != 0);
        int bi = signed_indicator(numc_component(b, NUMC_IMAGINARY), (b_flags & NUMF_CLASS_INFINITY) != 0);
        real = ar * br - ai * bi; imaginary = ar * bi + ai * br;
    }
    return special_pair(real ? NUMF_CLASS_INFINITY : NUMF_CLASS_NAN, real < 0,
                         imaginary ? NUMF_CLASS_INFINITY : NUMF_CLASS_NAN, imaginary < 0, p);
}

/* Non-zero unit multipliers retain exact finite components. Signed zero factors stay floating. */
static numr_t normalised_part(const numr_t *value, size_t precision)
{
    if (part_classification(value) == NUMF_CLASS_INFINITY)
        return numr_from_exact(num_create_from_long(numr_signbit(value) ? -1 : 1));
    return special_part(NUMF_CLASS_FINITE, numr_signbit(value), precision);
}

static numr_t finite_term(const numr_t *a, const numr_t *b, size_t precision)
{
    if (numr_is_zero(a) || numr_is_zero(b))
        return special_part(NUMF_CLASS_FINITE, numr_signbit(a) != numr_signbit(b), precision);
    return numr_binary(a, b, NUMR_MULTIPLY, precision);
}

/* The sign of an exact rational difference is preserved before producing an infinity or signed zero. */
static numc_t *special_division_forms(const numc_t *normalise, const numc_t *finite, bool zeros, size_t p)
{
    const numr_t *x = numc_component(finite, NUMC_REAL), *y = numc_component(finite, NUMC_IMAGINARY);
    numr_t v[8] = {normalised_part(numc_component(normalise, NUMC_REAL), p),
                   normalised_part(numc_component(normalise, NUMC_IMAGINARY), p)};
    bool ok = numr_kind(v) && numr_kind(v + 1);
    if (ok) {
        v[2] = finite_term(v, x, p); v[3] = finite_term(v + 1, y, p);
        v[4] = finite_term(v + 1, x, p); v[5] = finite_term(v, y, p);
        for (unsigned k = 2; k < 6; ++k) ok = ok && numr_kind(v + k);
    }
    if (ok) {
        v[6] = numr_binary(v + 2, v + 3, NUMR_ADD, p);
        v[7] = numr_binary(v + (zeros ? 5 : 4), v + (zeros ? 4 : 5), NUMR_SUBTRACT, p);
        ok = numr_kind(v + 6) && numr_kind(v + 7);
    }
    numc_t *result = NULL;
    if (ok) {
        int signs[2] = {numr_sign(v + 6), numr_sign(v + 7)};
        result = special_pair(zeros ? NUMF_CLASS_FINITE : signs[0] ? NUMF_CLASS_INFINITY : NUMF_CLASS_NAN,
            zeros ? numr_signbit(v + 6) : signs[0] < 0,
            zeros ? NUMF_CLASS_FINITE : signs[1] ? NUMF_CLASS_INFINITY : NUMF_CLASS_NAN,
            zeros ? numr_signbit(v + 7) : signs[1] < 0, p);
    }
    clear(v, 8);
    return result;
}

static numc_t *divide_by_zero(const numc_t *value, bool negative, size_t precision)
{
    numr_t infinity = special_part(NUMF_CLASS_INFINITY, negative, precision);
    numr_t real = numr_kind(&infinity) ?
        numr_binary(&infinity, numc_component(value, NUMC_REAL), NUMR_MULTIPLY, precision) : (numr_t){0};
    numr_t imaginary = numr_kind(&real) ?
        numr_binary(&infinity, numc_component(value, NUMC_IMAGINARY), NUMR_MULTIPLY, precision) : (numr_t){0};
    numc_t *result = numr_kind(&real) && numr_kind(&imaginary) ? numc_take(&real, &imaginary) : NULL;
    numr_destroy(&infinity); numr_destroy(&real); numr_destroy(&imaginary);
    return result;
}

static numc_t *special_divide(const numc_t *a, const numc_t *b, unsigned a_flags, unsigned b_flags, size_t p)
{
    const numr_t *br = numc_component(b, NUMC_REAL), *bi = numc_component(b, NUMC_IMAGINARY);
    if (numr_is_zero(br) && numr_is_zero(bi)) return divide_by_zero(a, numr_signbit(br), p);
    if ((a_flags & NUMF_CLASS_INFINITY) && !b_flags) return special_division_forms(a, b, false, p);
    if (!a_flags && (b_flags & NUMF_CLASS_INFINITY)) return special_division_forms(b, a, true, p);
    return special_pair(NUMF_CLASS_NAN, false, NUMF_CLASS_NAN, false, p);
}

/* A single operation column handles exact, mixed and fully floating components. */
numc_t *numc_binary(const numc_t *a, const numc_t *b, numr_operation_t op, size_t p)
{
    static numc_t *(*const functions[NUMR_OPERATION_COUNT])(const numc_t *, const numc_t *, size_t) = {
        [NUMR_ADD]      = add,
        [NUMR_SUBTRACT] = subtract,
        [NUMR_MULTIPLY] = multiply,
        [NUMR_DIVIDE]   = divide,
    };
    if (!a || !b || (unsigned)op >= NUMR_OPERATION_COUNT) {
        errno = EINVAL;
        return NULL;
    }
    if (op == NUMR_DIVIDE && numc_is_real(b) && numr_is_zero(numc_component(b, NUMC_REAL)))
        return divide_by_zero(a, numr_signbit(numc_component(b, NUMC_REAL)), p);
    if (op >= NUMR_MULTIPLY) {
        unsigned a_flags = special_flags(a), b_flags = special_flags(b);
        if (a_flags || b_flags)
            return op == NUMR_MULTIPLY ? special_multiply(a, b, a_flags, b_flags, p) :
                                        special_divide(a, b, a_flags, b_flags, p);
    }
    return functions[op](a, b, p);
}
