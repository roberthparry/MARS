/**
 * @file quantity_internal.h
 * @brief Private unit algebra, conversion dispatch and owned quantity storage.
 *
 * Used only by the quantity implementation. Public callers use quantity_t.
 * Eight dimension axes and one symbolic pi exponent share bounded rational
 * arithmetic; registry lookup is a collision-free, checked hash lookup.
 */
#ifndef MARS_QUANTITY_INTERNAL_H
#define MARS_QUANTITY_INTERNAL_H
#if !defined(MARS_QUANTITY_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_QUANTITY_INTERNAL_ACCESS."
#endif

#include <stdint.h>

#include "quantity-t.h"

/** @brief Fixed dimension counts, symbolic pi slot and rational exponent bound. */
enum { QUANTITY_AXES = 8, QUANTITY_PI = 8, QUANTITY_POWERS = 9, QUANTITY_LIMIT = 32767 };

/** @brief Reduced rational dimension exponent with a positive denominator. */
typedef struct {
    int32_t numerator; /**< Signed exponent numerator. */
    int32_t denominator; /**< Positive exponent denominator. */
} quantity_power_t;

/** @brief Independently owned scale, dimensions and canonical unit spelling. */
typedef struct {
    number_t numerator; /**< Owned scale numerator. */
    number_t denominator; /**< Owned nonzero scale denominator. */
    number_t offset; /**< Owned coherent-SI temperature offset. */
    quantity_power_t powers[QUANTITY_POWERS]; /**< Physical dimensions and symbolic pi power. */
    string_t *name; /**< Owned canonical or normalised compound spelling. */
    bool point_allowed; /**< Whether the unit can describe an affine temperature reading. */
} quantity_unit_t;

/** @brief Private immutable quantity storage; public callers use quantity-t.h. */
struct _quantity_t {
    number_t value; /**< Owned scalar in the attached unit. */
    quantity_unit_t unit; /**< Owned unit metadata. */
    bool point; /**< True for affine temperature readings, false for linear quantities. */
};

/** @brief Set errno and return NULL for pointer-returning operations. */
void *quantity_fail(int error);

/** @brief Set errno and return false for predicate-returning operations. */
bool quantity_error(int error);

/** @brief Initialise a dimensionless unit with owned exact scale and offset. */
void quantity_unit_init(quantity_unit_t *unit);

/** @brief Release owned unit members; zero-initialised members are permitted. */
void quantity_unit_clear(quantity_unit_t *unit);

/** @brief Copy every unit member, including its independently owned name. */
bool quantity_unit_copy(quantity_unit_t *target, const quantity_unit_t *source);

/** @brief Parse registered aliases and explicit compound-unit expressions. */
bool quantity_unit_parse(quantity_unit_t *unit, const string_t *text);

/** @brief Look up one complete alias through the static perfect hash. */
bool quantity_unit_lookup(quantity_unit_t *unit, const char *name, size_t length);

/** @brief Compare eight physical axes, excluding scale and symbolic pi. */
bool quantity_dimensions_equal(const quantity_unit_t *left, const quantity_unit_t *right);

/** @brief Test for temperature to the first power with no other physical dimensions. */
bool quantity_unit_is_temperature(const quantity_unit_t *unit);

/** @brief Store a reduced bounded rational exponent, reporting EOVERFLOW on excess. */
bool quantity_power_set(quantity_power_t *power, int64_t numerator, int64_t denominator);

/** @brief Combine two rational exponents using addition or subtraction. */
bool quantity_power_add(quantity_power_t *out, quantity_power_t left, quantity_power_t right, int sign);

/** @brief Replace name/scale/offset with coherent SI, retaining physical dimensions. */
bool quantity_unit_coherent(quantity_unit_t *unit);

/** @brief Multiply or divide unit scale fractions without prematurely rounding their integer components. */
void quantity_unit_scale_product(quantity_unit_t *out, const quantity_unit_t *left,
                                 const quantity_unit_t *right, bool divide);

/** @brief Convert a scalar with linear or affine dispatch, preserving exact scale ratios and pi cancellation. */
number_t quantity_convert_value(number_t value, const quantity_unit_t *from, const quantity_unit_t *to, bool point);

/** @brief Copy a unit and finite scalar into a new independently owned quantity. */
quantity_t *quantity_make(number_t value, const quantity_unit_t *unit, bool point);

#endif
