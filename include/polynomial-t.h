/**
 * @file polynomial-t.h
 * @brief Univariate polynomials with numerical coefficients.
 *
 * polynomial_t owns a finite sequence of number_t coefficients in ascending power order. It supports exact integer
 * and rational coefficients, finite real and complex coefficients, arithmetic, evaluation, calculus and interpolation.
 * Expression conversion identifies one variable by identity and captures finite numerical parameters.
 *
 * Constructors and operations return independent objects released with poly_free(). Inputs are borrowed and unchanged.
 * Objects have no mutating API; independent operations may share them between threads. Borrowed expression graphs must
 * not be mutated concurrently. Arithmetic follows number_t precision rules and never changes the default precision.
 * Inexact arithmetic and interpolation can round; numerical root finding belongs to the equation module.
 *
 * Leading coefficients equal to zero are removed without a tolerance. The zero polynomial has no coefficients and
 * degree -1. NULL is an invalid polynomial, not zero. Allocation failures set ENOMEM, excessive sizes EOVERFLOW,
 * invalid arguments EINVAL, and non-finite arithmetic EDOM. Long operations honour an active computation_run() scope
 * and propagate its stopping error. Failure releases partial results; existing output objects remain unchanged.
 */
#ifndef MARS_POLYNOMIAL_H
#define MARS_POLYNOMIAL_H

#include <stdbool.h>
#include <stddef.h>

#include "number-t.h"

/** @brief Opaque, immutable numerical polynomial; release an owned instance with poly_free(). */
typedef struct _polynomial_t polynomial_t;

/** @brief Expression handle borrowed by conversion functions; see expression-t.h for its public operations. */
typedef struct _expr_t expr_t;

/**
 * @brief Construct a polynomial from coefficients of 1, x, x squared and subsequent powers.
 * @param coefficients Borrowed finite values, copied by ownership; NULL is allowed only when count is zero.
 * @param count Number of input coefficients; trailing zero coefficients are discarded.
 * @return Owned polynomial, including a valid zero object for count zero, or NULL on invalid input or failure.
 */
polynomial_t *poly_new(const number_t *coefficients, size_t count);

/**
 * @brief Make an independently owned copy.
 * @param polynomial Borrowed valid polynomial.
 * @return Owned copy, or NULL on invalid input or allocation failure; release with poly_free().
 */
polynomial_t *poly_clone(const polynomial_t *polynomial);

/**
 * @brief Release a polynomial and its coefficients.
 * @param polynomial Owned polynomial, consumed; NULL is harmless. Borrowed coefficient views then expire.
 */
void poly_free(polynomial_t *polynomial);

/**
 * @brief Count the stored coefficients, excluding leading zeros.
 * @param polynomial Borrowed polynomial.
 * @return Coefficient count, or zero with EINVAL for NULL. The zero polynomial also has count zero.
 */
size_t poly_size(const polynomial_t *polynomial);

/**
 * @brief Return the highest non-zero power.
 * @param polynomial Borrowed polynomial.
 * @return Degree, or -1 for zero; NULL also returns -1 and sets EINVAL.
 */
ptrdiff_t poly_degree(const polynomial_t *polynomial);

/**
 * @brief Test whether a valid polynomial is zero.
 * @param polynomial Borrowed polynomial.
 * @return True for zero, false otherwise; NULL sets EINVAL and returns false.
 */
bool poly_is_zero(const polynomial_t *polynomial);

/**
 * @brief Test whether every coefficient is exact.
 * @param polynomial Borrowed polynomial.
 * @return True for exact coefficients, including zero; false for inexact input or NULL, which sets EINVAL.
 */
bool poly_is_exact(const polynomial_t *polynomial);

/**
 * @brief Borrow the contiguous coefficient sequence in ascending power order.
 * @param polynomial Borrowed polynomial, which must outlive the returned view.
 * @param count Required output receiving the number of coefficients, set to zero on invalid input.
 * @return Read-only borrowed handles, or NULL for zero or invalid arguments. Never destroy or modify these handles.
 * Invalid arguments set EINVAL. An empty view is not an allocation failure.
 */
const number_t *poly_coefficients(const polynomial_t *polynomial, size_t *count);

/**
 * @brief Copy the coefficient of a specified power.
 * @param polynomial Borrowed polynomial.
 * @param power Non-negative exponent; powers beyond the degree have coefficient zero.
 * @return Owned number released with num_destroy(), or NaN with EINVAL for NULL.
 */
number_t poly_coefficient(const polynomial_t *polynomial, size_t power);

/**
 * @brief Add two polynomials.
 * @param left Borrowed first operand.
 * @param right Borrowed second operand; may be the same object as left.
 * @return Owned sum released with poly_free(), or NULL on invalid input or arithmetic/allocation failure.
 */
polynomial_t *poly_add(const polynomial_t *left, const polynomial_t *right);

/**
 * @brief Subtract one polynomial from another.
 * @param left Borrowed minuend.
 * @param right Borrowed subtrahend; may equal left.
 * @return Owned difference released with poly_free(), or NULL on invalid input or arithmetic/allocation failure.
 */
polynomial_t *poly_sub(const polynomial_t *left, const polynomial_t *right);

/**
 * @brief Multiply two polynomials.
 * @param left Borrowed first factor.
 * @param right Borrowed second factor; may equal left.
 * @return Owned product released with poly_free(), or NULL on invalid input, excessive size or failure.
 */
polynomial_t *poly_mul(const polynomial_t *left, const polynomial_t *right);

/**
 * @brief Multiply every coefficient by a numerical scale.
 * @param polynomial Borrowed polynomial.
 * @param scale Borrowed finite number, not consumed.
 * @return Owned scaled polynomial released with poly_free(), or NULL on invalid input or failure.
 */
polynomial_t *poly_scale(const polynomial_t *polynomial, number_t scale);

/**
 * @brief Raise a polynomial to a non-negative integral power.
 * @param polynomial Borrowed base.
 * @param exponent Non-negative exponent; exponent zero returns the constant one, including for a zero base.
 * @return Owned power released with poly_free(), or NULL on invalid input, excessive size or failure.
 */
polynomial_t *poly_pow(const polynomial_t *polynomial, size_t exponent);

/**
 * @brief Divide with remainder in ascending numerical powers.
 * @param dividend Borrowed numerator.
 * @param divisor Borrowed non-zero denominator.
 * @param quotient Required output slot receiving an owned quotient; its previous pointer is not consumed.
 * @param remainder Required, distinct output slot receiving an owned remainder; its previous pointer is not consumed.
 * @return True on success; release both outputs with poly_free(). False leaves both slots unchanged, setting EDOM
 * for division by zero or a non-finite result, EINVAL for invalid arguments, or an allocation/stopping error.
 * The remainder degree is below the divisor degree. The division identity is exact for exact arithmetic; inexact
 * coefficients incur rounding, and eliminated leading terms are treated as zero.
 */
bool poly_divmod(const polynomial_t *dividend, const polynomial_t *divisor,
                 polynomial_t **quotient, polynomial_t **remainder);

/**
 * @brief Evaluate a polynomial at a finite numerical argument.
 * @param polynomial Borrowed polynomial.
 * @param argument Borrowed finite real or complex value.
 * @return Owned value released with num_destroy(), or NaN on invalid input or arithmetic/stopping failure.
 */
number_t poly_eval(const polynomial_t *polynomial, number_t argument);

/**
 * @brief Evaluate a polynomial and its first derivative together.
 * @param polynomial Borrowed polynomial.
 * @param argument Borrowed finite real or complex value.
 * @param value Required initialised owned handle replaced on success; release with num_destroy().
 * @param derivative Required distinct initialised owned handle replaced on success; release with num_destroy().
 * @return True on success, false on invalid input or arithmetic/stopping failure; failure preserves both outputs.
 * Outputs may contain copies of argument or coefficient values, but must not address borrowed coefficient storage.
 */
bool poly_eval_derivative(const polynomial_t *polynomial, number_t argument,
                           number_t *value, number_t *derivative);

/**
 * @brief Differentiate once with respect to the polynomial variable.
 * @param polynomial Borrowed polynomial.
 * @return Owned derivative released with poly_free(), or NULL on invalid input or failure. Constants give zero.
 */
polynomial_t *poly_derivative(const polynomial_t *polynomial);

/**
 * @brief Integrate once with a specified constant term.
 * @param polynomial Borrowed integrand.
 * @param constant Borrowed finite integration constant.
 * @return Owned antiderivative released with poly_free(), or NULL on invalid input, excessive size or failure.
 * Integer coefficients may become exact rationals. The returned derivative equals the input in exact arithmetic.
 */
polynomial_t *poly_integral(const polynomial_t *polynomial, number_t constant);

/**
 * @brief Interpolate numerical samples with a polynomial of degree below the sample count.
 * @param arguments Borrowed finite, pairwise distinct abscissae; NULL is allowed when count is zero.
 * @param values Borrowed finite ordinates paired by index with arguments; NULL is allowed when count is zero.
 * @param count Number of pairs; zero returns the zero polynomial.
 * @return Owned interpolant released with poly_free(), or NULL on invalid input, duplicate abscissae (EDOM),
 * excessive size or arithmetic/allocation/stopping failure. Exact inputs retain exact arithmetic. Inexact or nearly
 * coincident samples can amplify rounding; no numerical conditioning guarantee is made.
 */
polynomial_t *poly_interpolate(const number_t *arguments, const number_t *values, size_t count);

/**
 * @brief Capture a numerical polynomial from an expression in one variable.
 * @param expression Borrowed expression containing constants, sums, products and non-negative integral powers.
 * @param variable Borrowed variable node identified by identity, even if it currently has a numerical binding.
 * @param maximum_degree Largest accepted degree; SIZE_MAX allows any representable size.
 * @return Owned polynomial released with poly_free(), or NULL for invalid arguments, unsupported expressions
 * (ENOTSUP), a degree limit (EOVERFLOW), or arithmetic/allocation/stopping failure. Independent finite numerical
 * bindings are captured at the time of the call. Variable denominators and unresolved parameters are unsupported.
 * Expression evaluation may update its caches; do not mutate the borrowed graph concurrently.
 */
polynomial_t *poly_from_expression(const expr_t *expression, const expr_t *variable, size_t maximum_degree);

/**
 * @brief Form an expression by substituting an expression for the polynomial variable.
 * @param polynomial Borrowed numerical polynomial.
 * @param argument Borrowed expression; retained by the returned expression as needed.
 * @return Owned expanded expression released with expr_free(), or NULL on invalid input or allocation/stopping
 * failure. The coefficients are captured independently; neither input needs to outlive the result.
 */
expr_t *poly_to_expression(const polynomial_t *polynomial, const expr_t *argument);

#endif
