/**
 * @file polynomial.c
 * @brief Numerical polynomial ownership, arithmetic, evaluation and interpolation.
 *
 * Owns finite number_t coefficients in ascending order and implements univariate arithmetic without changing default
 * precision. Shared span kernels also serve equation root iteration without allocating polynomial control objects.
 * Long operations cooperate with the ambient computation scope; partial owned values are released on failure.
 */
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#include "computation-t.h"
#include "polynomial-t.h"
#define MARS_SHARED_POLYNOMIAL_INTERNAL_ACCESS
#include "polynomial_internal.h"

struct _polynomial_t {
    size_t count;
    number_t coefficients[];
};

static bool step(void)
{
    computation_t *control = computation_current();
    return !control || computation_checkpoint(control, 1);
}

static polynomial_t *allocate(size_t count)
{
    if (count > PTRDIFF_MAX || count > (SIZE_MAX - sizeof(polynomial_t)) / sizeof(number_t)) {
        errno = EOVERFLOW;
        return NULL;
    }
    polynomial_t *result = malloc(sizeof(*result) + count * sizeof(number_t));
    if (!result) {
        errno = ENOMEM;
        return NULL;
    }
    result->count = count;
    for (size_t i = 0; i < count; ++i)
        result->coefficients[i] = num_clone(NUM_ZERO);
    return result;
}

static polynomial_t *normalise(polynomial_t *polynomial)
{
    while (polynomial->count && num_is_zero(polynomial->coefficients[polynomial->count - 1]))
        num_destroy(&polynomial->coefficients[--polynomial->count]);
    return polynomial;
}

static bool store(number_t *slot, number_t value)
{
    num_destroy(slot);
    *slot = value;
    if (num_is_finite(value))
        return true;
    if (!errno)
        errno = EDOM;
    return false;
}

static bool valid(const polynomial_t *polynomial)
{
    if (polynomial)
        return true;
    errno = EINVAL;
    return false;
}

/* Copy finite borrowed coefficients into an independently owned polynomial. */
polynomial_t *poly_new(const number_t *coefficients, size_t count)
{
    if (!coefficients && count) {
        errno = EINVAL;
        return NULL;
    }
    polynomial_t *result = allocate(count);
    if (!result)
        return NULL;
    for (size_t i = 0; i < count; ++i) {
        if (!step()) {
            poly_free(result);
            return NULL;
        }
        if (!num_is_finite(coefficients[i])) {
            poly_free(result);
            errno = EDOM;
            return NULL;
        }
        if (!store(&result->coefficients[i], num_clone(coefficients[i]))) {
            poly_free(result);
            return NULL;
        }
    }
    return normalise(result);
}

/* Clone the owning coefficient sequence. */
polynomial_t *poly_clone(const polynomial_t *polynomial)
{
    return valid(polynomial) ? poly_new(polynomial->coefficients, polynomial->count) : NULL;
}

/* Release every owned coefficient and its containing object. */
void poly_free(polynomial_t *polynomial)
{
    if (!polynomial)
        return;
    for (size_t i = 0; i < polynomial->count; ++i)
        num_destroy(&polynomial->coefficients[i]);
    free(polynomial);
}

/* Return the canonical coefficient count. */
size_t poly_size(const polynomial_t *polynomial)
{
    return valid(polynomial) ? polynomial->count : 0;
}

/* Return -1 for zero, otherwise the highest stored power. */
ptrdiff_t poly_degree(const polynomial_t *polynomial)
{
    return valid(polynomial) ? (ptrdiff_t)polynomial->count - 1 : -1;
}

/* Distinguish a valid zero object from invalid input. */
bool poly_is_zero(const polynomial_t *polynomial)
{
    return valid(polynomial) && !polynomial->count;
}

/* Inspect numerical exactness without changing coefficient precision. */
bool poly_is_exact(const polynomial_t *polynomial)
{
    if (!valid(polynomial))
        return false;
    for (size_t i = 0; i < polynomial->count; ++i) {
        if (!num_is_exact(polynomial->coefficients[i]))
            return false;
    }
    return true;
}

/* Borrow read-only handles for the lifetime of the polynomial. */
const number_t *poly_coefficients(const polynomial_t *polynomial, size_t *count)
{
    if (!count || !valid(polynomial)) {
        if (count)
            *count = 0;
        errno = EINVAL;
        return NULL;
    }
    *count = polynomial->count;
    return polynomial->count ? polynomial->coefficients : NULL;
}

/* Return an owned coefficient, extending the sequence with zeros. */
number_t poly_coefficient(const polynomial_t *polynomial, size_t power)
{
    if (!valid(polynomial))
        return num_clone(NUM_NAN);
    return num_clone(power < polynomial->count ? polynomial->coefficients[power] : NUM_ZERO);
}

static polynomial_t *add_sub(const polynomial_t *left, const polynomial_t *right, bool subtract)
{
    if (!valid(left) || !valid(right))
        return NULL;
    size_t count = left->count > right->count ? left->count : right->count;
    polynomial_t *result = allocate(count);
    if (!result)
        return NULL;
    for (size_t i = 0; i < count; ++i) {
        if (!step())
            goto failure;
        number_t a = i < left->count ? left->coefficients[i] : NUM_ZERO;
        number_t b = i < right->count ? right->coefficients[i] : NUM_ZERO;
        if (!store(&result->coefficients[i], subtract ? num_sub(a, b) : num_add(a, b)))
            goto failure;
    }
    return normalise(result);
failure:
    poly_free(result);
    return NULL;
}

/* Add ascending coefficient sequences. */
polynomial_t *poly_add(const polynomial_t *left, const polynomial_t *right)
{
    return add_sub(left, right, false);
}

/* Subtract ascending coefficient sequences. */
polynomial_t *poly_sub(const polynomial_t *left, const polynomial_t *right)
{
    return add_sub(left, right, true);
}

/* Convolve coefficients, omitting factors that are numerically zero. */
polynomial_t *poly_mul(const polynomial_t *left, const polynomial_t *right)
{
    if (!valid(left) || !valid(right))
        return NULL;
    if (!left->count || !right->count)
        return allocate(0);
    if (left->count > (size_t)PTRDIFF_MAX - right->count + 1) {
        errno = EOVERFLOW;
        return NULL;
    }
    polynomial_t *result = allocate(left->count + right->count - 1);
    if (!result)
        return NULL;
    for (size_t i = 0; i < left->count; ++i) {
        if (!step())
            goto failure;
        if (num_is_zero(left->coefficients[i]))
            continue;
        for (size_t j = 0; j < right->count; ++j) {
            if (!step())
                goto failure;
            if (num_is_zero(right->coefficients[j]))
                continue;
            number_t product = num_mul(left->coefficients[i], right->coefficients[j]);
            number_t sum = num_add(result->coefficients[i + j], product);
            num_destroy(&product);
            if (!store(&result->coefficients[i + j], sum))
                goto failure;
        }
    }
    return normalise(result);
failure:
    poly_free(result);
    return NULL;
}

/* Apply a scalar without mutating the input. */
polynomial_t *poly_scale(const polynomial_t *polynomial, number_t scale)
{
    if (!valid(polynomial))
        return NULL;
    if (!num_is_finite(scale)) {
        errno = EDOM;
        return NULL;
    }
    polynomial_t *result = allocate(polynomial->count);
    if (!result)
        return NULL;
    for (size_t i = 0; i < polynomial->count; ++i) {
        if (!step() || !store(&result->coefficients[i], num_mul(polynomial->coefficients[i], scale))) {
            poly_free(result);
            return NULL;
        }
    }
    return normalise(result);
}

/* Use binary exponentiation with checked result sizes. */
polynomial_t *poly_pow(const polynomial_t *polynomial, size_t exponent)
{
    if (!valid(polynomial))
        return NULL;
    size_t degree = polynomial->count ? polynomial->count - 1 : 0;
    if (degree && exponent > ((size_t)PTRDIFF_MAX - 1) / degree) {
        errno = EOVERFLOW;
        return NULL;
    }
    number_t one = NUM_ONE;
    polynomial_t *result = poly_new(&one, 1);
    polynomial_t *factor = exponent ? poly_clone(polynomial) : NULL;
    if (!result || (exponent && !factor))
        goto failure;
    while (exponent) {
        if (!step())
            goto failure;
        if (exponent & 1) {
            polynomial_t *next = poly_mul(result, factor);
            poly_free(result);
            result = next;
            if (!result)
                goto failure;
        }
        exponent >>= 1;
        if (exponent) {
            polynomial_t *next = poly_mul(factor, factor);
            poly_free(factor);
            factor = next;
            if (!factor)
                goto failure;
        }
    }
    poly_free(factor);
    return result;
failure:
    poly_free(factor);
    poly_free(result);
    return NULL;
}

/* Divide transactionally, eliminating each leading pivot exactly once. */
bool poly_divmod(const polynomial_t *dividend, const polynomial_t *divisor,
                 polynomial_t **quotient, polynomial_t **remainder)
{
    if (!valid(dividend) || !valid(divisor) || !quotient || !remainder || quotient == remainder) {
        errno = EINVAL;
        return false;
    }
    if (!divisor->count) {
        errno = EDOM;
        return false;
    }
    size_t count = dividend->count >= divisor->count ? dividend->count - divisor->count + 1 : 0;
    polynomial_t *q = allocate(count), *r = poly_clone(dividend);
    if (!q || !r)
        goto failure;
    for (size_t i = count; i-- > 0;) {
        if (!step())
            goto failure;
        size_t leading = i + divisor->count - 1;
        number_t factor = num_div(r->coefficients[leading], divisor->coefficients[divisor->count - 1]);
        if (!store(&q->coefficients[i], factor))
            goto failure;
        for (size_t j = 0; j + 1 < divisor->count; ++j) {
            if (!step())
                goto failure;
            number_t product = num_mul(factor, divisor->coefficients[j]);
            number_t difference = num_sub(r->coefficients[i + j], product);
            num_destroy(&product);
            if (!store(&r->coefficients[i + j], difference))
                goto failure;
        }
        store(&r->coefficients[leading], num_clone(NUM_ZERO));
    }
    *quotient = normalise(q);
    *remainder = normalise(r);
    return true;
failure:
    poly_free(q);
    poly_free(r);
    return false;
}

bool polynomial_evaluate_coefficients(const number_t *coefficients, size_t count, number_t argument,
                                      number_t *value_out, number_t *derivative_out)
{
    if ((!coefficients && count) || (!value_out && !derivative_out) ||
        (value_out && value_out == derivative_out) || !num_is_finite(argument)) {
        errno = EINVAL;
        return false;
    }
    number_t value = num_clone(count ? coefficients[count - 1] : NUM_ZERO);
    number_t derivative = num_clone(NUM_ZERO);
    computation_t *control = computation_current();
    bool ok = !control || computation_checkpoint(control, 1);
    for (size_t i = count ? count - 1 : 0; ok && i-- > 0;) {
        if (control && (i & 63u) == 0 && !computation_checkpoint(control, 1)) {
            ok = false;
            break;
        }
        if (derivative_out) {
            number_t product = num_mul(derivative, argument);
            number_t sum = num_add(product, value);
            num_destroy(&product);
            num_destroy(&derivative);
            derivative = sum;
        }
        number_t product = num_mul(value, argument);
        number_t sum = num_add(product, coefficients[i]);
        num_destroy(&product);
        num_destroy(&value);
        value = sum;
    }
    ok = ok && num_is_finite(value) && num_is_finite(derivative);
    if (!ok) {
        store(&value, num_clone(NUM_NAN));
        store(&derivative, num_clone(NUM_NAN));
    }
    if (value_out) {
        num_destroy(value_out);
        *value_out = value;
    } else {
        num_destroy(&value);
    }
    if (derivative_out) {
        num_destroy(derivative_out);
        *derivative_out = derivative;
    } else {
        num_destroy(&derivative);
    }
    return ok;
}

bool polynomial_deflate_coefficients(const number_t *coefficients, size_t count, number_t root, number_t *quotient)
{
    if (!coefficients || count < 2 || !quotient || !num_is_finite(root)) {
        errno = EINVAL;
        return false;
    }
    if (!step() || !store(&quotient[count - 2], num_clone(coefficients[count - 1])))
        return false;
    for (size_t i = count - 2; i > 0; --i) {
        if (!step())
            return false;
        number_t product = num_mul(root, quotient[i]);
        number_t next = num_add(coefficients[i], product);
        num_destroy(&product);
        if (!store(&quotient[i - 1], next))
            return false;
    }
    return true;
}

/* Evaluate only the value, omitting derivative arithmetic. */
number_t poly_eval(const polynomial_t *polynomial, number_t argument)
{
    number_t value = num_clone(NUM_NAN);
    if (valid(polynomial))
        polynomial_evaluate_coefficients(polynomial->coefficients, polynomial->count, argument, &value, NULL);
    return value;
}

/* Publish both owned outputs together, preserving previous handles on failure. */
bool poly_eval_derivative(const polynomial_t *polynomial, number_t argument,
                           number_t *value, number_t *derivative)
{
    if (!valid(polynomial) || !value || !derivative || value == derivative) {
        errno = EINVAL;
        return false;
    }
    number_t v = num_clone(NUM_NAN), d = num_clone(NUM_NAN);
    bool ok = polynomial_evaluate_coefficients(polynomial->coefficients, polynomial->count, argument, &v, &d);
    if (ok) {
        num_destroy(value);
        num_destroy(derivative);
        *value = v;
        *derivative = d;
    } else {
        num_destroy(&v);
        num_destroy(&d);
    }
    return ok;
}

/* Multiply each coefficient by its exponent. */
polynomial_t *poly_derivative(const polynomial_t *polynomial)
{
    if (!valid(polynomial))
        return NULL;
    polynomial_t *result = allocate(polynomial->count ? polynomial->count - 1 : 0);
    if (!result)
        return NULL;
    for (size_t i = 1; i < polynomial->count; ++i) {
        if (!step() || !store(&result->coefficients[i - 1], num_mul_long(polynomial->coefficients[i], (long)i))) {
            poly_free(result);
            return NULL;
        }
    }
    return normalise(result);
}

/* Divide by the new exponent and retain the supplied integration constant. */
polynomial_t *poly_integral(const polynomial_t *polynomial, number_t constant)
{
    if (!valid(polynomial))
        return NULL;
    if (!num_is_finite(constant)) {
        errno = EDOM;
        return NULL;
    }
    polynomial_t *result = allocate(polynomial->count + 1);
    if (!result)
        return NULL;
    store(&result->coefficients[0], num_clone(constant));
    for (size_t i = 0; i < polynomial->count; ++i) {
        if (!step()) {
            poly_free(result);
            return NULL;
        }
        number_t denominator = num_create_from_long((long)(i + 1));
        number_t divided = num_div(polynomial->coefficients[i], denominator);
        num_destroy(&denominator);
        if (!store(&result->coefficients[i + 1], divided)) {
            poly_free(result);
            return NULL;
        }
    }
    return normalise(result);
}

/* Use divided differences and nested multiplication, requiring quadratic arithmetic work. */
polynomial_t *poly_interpolate(const number_t *arguments, const number_t *values, size_t count)
{
    if ((!arguments || !values) && count) {
        errno = EINVAL;
        return NULL;
    }
    polynomial_t *differences = allocate(count);
    polynomial_t *result = allocate(count);
    if (!differences || !result)
        goto failure;
    for (size_t i = 0; i < count; ++i) {
        if (!num_is_finite(arguments[i]) || !num_is_finite(values[i])) {
            errno = EDOM;
            goto failure;
        }
        if (!step() || !store(&differences->coefficients[i], num_clone(values[i])))
            goto failure;
    }
    for (size_t order = 1; order < count; ++order) {
        for (size_t i = count; i-- > order;) {
            if (!step())
                goto failure;
            number_t denominator = num_sub(arguments[i], arguments[i - order]);
            number_t numerator = num_sub(differences->coefficients[i], differences->coefficients[i - 1]);
            bool distinct = num_is_finite(denominator) && !num_is_zero(denominator);
            number_t divided = distinct ? num_div(numerator, denominator) : num_clone(NUM_NAN);
            num_destroy(&numerator);
            num_destroy(&denominator);
            if (!distinct)
                errno = EDOM;
            if (!store(&differences->coefficients[i], divided))
                goto failure;
        }
    }
    size_t used = 0;
    for (size_t i = count; i-- > 0;) {
        if (!step())
            goto failure;
        if (used) {
            store(&result->coefficients[used], num_clone(result->coefficients[used - 1]));
            for (size_t j = used; j-- > 0;) {
                if (!step())
                    goto failure;
                number_t product = num_mul(result->coefficients[j], arguments[i]);
                number_t next = num_sub(j ? result->coefficients[j - 1] : NUM_ZERO, product);
                num_destroy(&product);
                if (!store(&result->coefficients[j], next))
                    goto failure;
            }
        }
        number_t next = num_add(result->coefficients[0], differences->coefficients[i]);
        if (!store(&result->coefficients[0], next))
            goto failure;
        ++used;
    }
    poly_free(differences);
    return normalise(result);
failure:
    poly_free(differences);
    poly_free(result);
    return NULL;
}
