/**
 * @file expr_simplify.c
 * @brief Expression graph simplification orchestration.
 *
 * Runs rewrite stages and tracks simplification state across graph nodes. Structural matchers, term handling and
 * individual algebraic rules are separated into companion files.
 *
 * This is part of the expr_t implementation. Preserve expression ownership, symbol identity and mathematical
 * domain restrictions when extending these operations.
 */

/* expr_simplify.c - algebraic simplification of differentiable value nodes
 *
 * expr_simplify() rewrites a DAG node into a canonical form using a small set
 * of structural rules applied bottom-up.  It is called automatically by
 * expr_create_deriv() so that derivative expressions stay readable.
 *
 * Rules applied (in order):
 *   1. Constant folding — a sub-tree with no variable leaves is replaced by
 *      a single const node holding the evaluated value.
 *   2. Identity removal — x+0, x*1, x^1, neg(neg(x)), etc. are collapsed.
 *   3. Multiplication flattening — a chain of mul/neg nodes is collected into
 *      (scalar_coefficient * term₁ * term₂ * ...) with the coefficient folded
 *      into a single leading const node.
 *   4. Like-term collection in additions — terms with the same symbolic
 *      structure have their coefficients summed, e.g. 2x + 3x → 5x.
 *
 * expr_simplify() returns a new owning node (refcount = 1).  The input node is
 * borrowed; its refcount is not changed.
 */

#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "string-t.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "internal/number_internal.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_bindings.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_internal.h"

/* forward declaration — helpers below call expr_simplify recursively */
expr_t *expr_simplify(const expr_t *expr);
static expr_t *expr_simplify_mark_current(expr_t *expr);
static expr_t *expr_simplify_try_const_over_e_local(expr_t *a, expr_t *b);
static number_t *expr_simplify_number_array_alloc_local(size_t n);
static void expr_simplify_number_array_free_local(number_t *values, size_t n);
static bool expr_simplify_collect_poly_local(const expr_t *expr, const expr_t *var, number_t *out, size_t n);
static expr_t *expr_simplify_build_flat_poly_local(const expr_t *var, const number_t *coeffs, size_t n);
static int expr_simplify_exact_sqrt_radicand_local(const expr_t *expr, number_t *radicand_out);
static expr_t *expr_simplify_try_rational_atan_denominator_local(const expr_t *numerator, const expr_t *denominator);
static expr_t *expr_simplify_try_cartesian_root_local(const expr_t *base);

static void *expr_xrealloc(void *ptr, size_t size)
{
    void *grown = realloc(ptr, size);

    if (grown)
        return grown;

    fprintf(stderr, "expr_simplify: out of memory\n");
    abort();
}

static expr_t *expr_new_const_owned_local(number_t value)
{
    NUM_SCOPE_SUSPEND(saved_scope);
    /* Exact cancellation of imaginary coefficients has no signed-zero cut side. */
    if (num_is_complex_backend(value) && num_is_exact(value) && num_is_real(value)) {
        number_t real = num_real_part(value);
        expr_t *out = expr_new_const(real);
        num_destroy(&real);
        return out;
    }
    expr_t *out = expr_new_const(value);

    return out;
}

static expr_t *expr_new_cartesian_const_local(number_t value)
{
    number_t real_value = num_real_part(value);
    number_t imaginary_value = num_imag_part(value);
    number_t imaginary_magnitude = num_abs(imaginary_value);
    expr_t *real = expr_new_const(real_value);
    expr_t *magnitude = expr_new_const(imaginary_magnitude);
    expr_t *imaginary_unit = expr_new_const(NUM_I);
    expr_t *imaginary_term = NULL;
    expr_t *out = NULL;

    if (magnitude && imaginary_unit)
        imaginary_term = num_is_one(imaginary_magnitude) ? expr_clone(imaginary_unit)
                                                         : expr_mul(magnitude, imaginary_unit);
    if (imaginary_term) {
        if (num_is_zero(real_value))
            out = num_sign(imaginary_value) < 0 ? expr_neg(imaginary_term) : expr_clone(imaginary_term);
        else
            out = num_sign(imaginary_value) < 0 ? expr_sub(real, imaginary_term) : expr_add(real, imaginary_term);
    }

    expr_free(imaginary_term);
    expr_free(imaginary_unit);
    expr_free(magnitude);
    expr_free(real);
    num_destroy(&imaginary_magnitude);
    num_destroy(&imaginary_value);
    num_destroy(&real_value);
    return out;
}

static expr_t *expr_make_scaled_owned_local(number_t coeff, expr_t *base)
{
    NUM_SCOPE_SUSPEND(saved_scope);
    expr_t *out = expr_make_scaled(coeff, base);

    return out;
}

/* Consume the base expression, but borrow the numeric exponent. */
static expr_t *expr_make_pow_like_owned_local(expr_t *base, number_t exponent)
{
    NUM_SCOPE_SUSPEND(saved_scope);
    expr_t *out = expr_make_pow_like(base, exponent);

    return out;
}

static bool expr_simplify_is_literal_euler_const_local(const expr_t *expr)
{
    const char *canon;

    if (!expr_is_op(expr, &ops_const) || !num_eq(expr->c, NUM_E))
        return false;

    if (!expr->binding_expr)
        return true;

    if (!expr->name || !*expr->name)
        return false;

    canon = expr_default_constant_canonical_name(expr->name);
    return canon && strcmp(canon, "e") == 0;
}

static bool expr_simplify_is_literal_ten_const_local(const expr_t *expr)
{
    if (!expr_is_op(expr, &ops_const) || !num_eq(expr->c, NUM_TEN))
        return false;
    if (expr->name && *expr->name)
        return false;
    return !expr->binding_expr || expr->binding_expr->kind == EXPR_BINDING_EXPR_NUMBER;
}

static bool expr_simplify_is_i_const_local(const expr_t *expr)
{
    return expr && expr_is_op(expr, &ops_const) && num_eq(expr->c, NUM_I);
}

static bool expr_simplify_is_i_times_unary_local(const expr_t *expr, const expr_ops_t *ops, const expr_t **arg_out)
{
    const expr_t *candidate;

    if (!expr || !arg_out || !expr_is_op(expr, &ops_mul))
        return false;

    if (expr_simplify_is_i_const_local(expr->a)) {
        candidate = expr->b;
    } else if (expr_simplify_is_i_const_local(expr->b)) {
        candidate = expr->a;
    } else {
        return false;
    }

    if (!expr_is_op(candidate, ops))
        return false;

    *arg_out = candidate->a;
    return true;
}

static bool expr_simplify_is_euler_sum_operands_local(const expr_t *a, const expr_t *b, const expr_t **arg_out)
{
    const expr_t *cos_arg = NULL;
    const expr_t *sin_arg = NULL;

    if (!a || !b || !arg_out)
        return false;

    if (expr_is_op(a, &ops_cos) && expr_simplify_is_i_times_unary_local(b, &ops_sin, &sin_arg)) {
        cos_arg = a->a;
    } else if (expr_is_op(b, &ops_cos) && expr_simplify_is_i_times_unary_local(a, &ops_sin, &sin_arg)) {
        cos_arg = b->a;
    } else {
        return false;
    }

    if (!expr_struct_eq(cos_arg, sin_arg))
        return false;

    *arg_out = cos_arg;
    return true;
}

static bool expr_simplify_is_euler_sum_local(const expr_t *expr, const expr_t **arg_out)
{
    return expr && expr_is_op(expr, &ops_add) && expr_simplify_is_euler_sum_operands_local(expr->a, expr->b, arg_out);
}

static expr_t *expr_simplify_try_euler_sum_exp_local(const expr_t *a, const expr_t *b)
{
    const expr_t *arg = NULL;
    expr_t *i_term;
    expr_t *raw_arg;
    expr_t *raw_exp;
    expr_t *out;

    if (!expr_simplify_is_euler_sum_operands_local(a, b, &arg))
        return NULL;

    i_term = expr_new_named_const(NUM_I, "i");
    raw_arg = expr_mul(i_term, arg);
    raw_exp = expr_exp(raw_arg);
    out = expr_simplify(raw_exp);

    expr_free(raw_exp);
    expr_free(raw_arg);
    expr_free(i_term);
    return out;
}

static expr_t *expr_simplify_try_euler_square_local(expr_t *base)
{
    const expr_t *arg = NULL;
    expr_t *two;
    expr_t *raw_double_arg;
    expr_t *double_arg;
    expr_t *cos_term;
    expr_t *sin_term;
    expr_t *i_term;
    expr_t *imag_term;
    expr_t *raw;
    expr_t *out;

    if (!expr_simplify_is_euler_sum_local(base, &arg))
        return NULL;

    two = expr_new_const(NUM_TWO);
    raw_double_arg = expr_mul(two, arg);
    double_arg = expr_simplify(raw_double_arg);
    cos_term = expr_cos(double_arg);
    sin_term = expr_sin(double_arg);
    i_term = expr_new_named_const(NUM_I, "i");
    imag_term = expr_mul(i_term, sin_term);
    raw = expr_add(cos_term, imag_term);
    out = expr_simplify(raw);

    expr_free(raw);
    expr_free(imag_term);
    expr_free(i_term);
    expr_free(sin_term);
    expr_free(cos_term);
    expr_free(double_arg);
    expr_free(raw_double_arg);
    expr_free(two);
    expr_free(base);
    return out;
}

static bool expr_simplify_i_unit_sign_local(const expr_t *expr, int *sign_out)
{
    int child_sign;

    if (!expr || !sign_out)
        return false;
    if (expr_is_op(expr, &ops_const)) {
        if (num_eq(expr->c, NUM_I)) {
            *sign_out = 1;
            return true;
        }
        if (num_eq(expr->c, NUM_NEG_I)) {
            *sign_out = -1;
            return true;
        }
    }
    if (expr_is_op(expr, &ops_neg) && expr_simplify_i_unit_sign_local(expr->a, &child_sign)) {
        *sign_out = -child_sign;
        return true;
    }
    return false;
}

static expr_t *expr_simplify_extract_i_coefficient_local(const expr_t *expr, int *sign_out)
{
    number_t real_part;
    number_t imaginary_part;
    number_t magnitude;
    expr_t *coefficient;
    int child_sign;

    if (!expr || !sign_out)
        return NULL;
    if (expr_simplify_i_unit_sign_local(expr, sign_out)) {
        return expr_new_const(NUM_ONE);
    }
    if (expr_is_op(expr, &ops_const) && !num_is_real(expr->c)) {
        real_part = num_real_part(expr->c);
        imaginary_part = num_imag_part(expr->c);
        if (!num_is_zero(real_part) || num_is_zero(imaginary_part)) {
            num_destroy(&imaginary_part);
            num_destroy(&real_part);
            return NULL;
        }
        *sign_out = num_sign(imaginary_part) < 0 ? -1 : 1;
        magnitude = num_abs(imaginary_part);
        coefficient = expr_new_const(magnitude);
        num_destroy(&magnitude);
        num_destroy(&imaginary_part);
        num_destroy(&real_part);
        return coefficient;
    }
    if (expr_is_op(expr, &ops_neg)) {
        coefficient = expr_simplify_extract_i_coefficient_local(expr->a, &child_sign);
        if (coefficient) {
            *sign_out = -child_sign;
            return coefficient;
        }
    }
    if (expr_is_op(expr, &ops_mul)) {
        const expr_t *other;

        coefficient = expr_simplify_extract_i_coefficient_local(expr->a, &child_sign);
        other = expr->b;
        if (!coefficient) {
            coefficient = expr_simplify_extract_i_coefficient_local(expr->b, &child_sign);
            other = expr->a;
        }
        if (coefficient) {
            expr_t *raw = expr_mul(coefficient, other);
            expr_t *simplified = raw ? expr_simplify(raw) : NULL;

            expr_free(raw);
            expr_free(coefficient);
            *sign_out = child_sign;
            return simplified;
        }
    }
    return NULL;
}

static expr_t *expr_simplify_try_cartesian_square_local(const expr_t *base)
{
    const expr_t *left;
    const expr_t *right;
    const expr_t *real;
    const expr_t *imaginary_coefficient;
    expr_t *left_coefficient = NULL;
    expr_t *right_coefficient = NULL;
    expr_t *real_square = NULL;
    expr_t *imaginary_square = NULL;
    expr_t *real_part = NULL;
    expr_t *cross_product = NULL;
    expr_t *scaled_cross_product = NULL;
    expr_t *imaginary_unit = NULL;
    expr_t *imaginary_term = NULL;
    expr_t *raw = NULL;
    expr_t *out = NULL;
    int left_sign = 1;
    int right_sign = 1;
    int imaginary_sign;
    bool left_is_imaginary;
    bool right_is_imaginary;
    bool subtract;

    if (!expr_match_binary_op(base, EXPR_KIND_ADD, &left, &right) &&
        !expr_match_binary_op(base, EXPR_KIND_SUB, &left, &right))
        goto cleanup;
    subtract = expr_match_binary_op(base, EXPR_KIND_SUB, &left, &right);
    left_coefficient = expr_simplify_extract_i_coefficient_local(left, &left_sign);
    right_coefficient = expr_simplify_extract_i_coefficient_local(right, &right_sign);
    left_is_imaginary = left_coefficient != NULL;
    right_is_imaginary = right_coefficient != NULL;
    if (left_is_imaginary == right_is_imaginary)
        goto cleanup;

    if (right_is_imaginary) {
        real = left;
        imaginary_coefficient = right_coefficient;
        imaginary_sign = subtract ? -right_sign : right_sign;
    } else {
        imaginary_coefficient = left_coefficient;
        imaginary_sign = subtract ? -left_sign : left_sign;
        real = right;
    }
    real_square = expr_pow_long(real, 2L);
    imaginary_square = expr_pow_long(imaginary_coefficient, 2L);
    real_part = real_square && imaginary_square ? expr_sub(real_square, imaginary_square) : NULL;
    cross_product = expr_mul(real, imaginary_coefficient);
    scaled_cross_product = cross_product ? expr_mul_long(cross_product, 2L) : NULL;
    imaginary_unit = expr_new_named_const(NUM_I, "i");
    imaginary_term = scaled_cross_product && imaginary_unit ? expr_mul(scaled_cross_product, imaginary_unit) : NULL;
    raw = real_part && imaginary_term
              ? (imaginary_sign < 0 ? expr_sub(real_part, imaginary_term) : expr_add(real_part, imaginary_term))
              : NULL;
    out = raw ? expr_simplify(raw) : NULL;

cleanup:
    expr_free(raw);
    expr_free(imaginary_term);
    expr_free(imaginary_unit);
    expr_free(scaled_cross_product);
    expr_free(cross_product);
    expr_free(real_part);
    expr_free(imaginary_square);
    expr_free(real_square);
    expr_free(right_coefficient);
    expr_free(left_coefficient);
    return out;
}

static int binding_expr_power_base_local(const expr_binding_expr_t *expr, expr_binding_expr_t **base_out,
                                         number_t *exponent_out);
static expr_t *expr_from_preserved_binding_expr_local(expr_binding_expr_t *expr);

typedef struct {
    expr_t *base;
    number_t exponent;
} expr_factor_t;

static void expr_free_factors_local(expr_factor_t *factors, size_t n)
{
    size_t i;

    for (i = 0u; i < n; ++i) {
        expr_free(factors[i].base);
        num_destroy(&factors[i].exponent);
    }
    free(factors);
}

static void expr_append_factor_local(expr_factor_t **factors, size_t *n, size_t *cap, const expr_t *base,
                                     number_t exponent)
{
    size_t i;

    for (i = 0u; i < *n; ++i) {
        if (expr_struct_eq((*factors)[i].base, base)) {
            number_t sum = num_add((*factors)[i].exponent, exponent);

            num_destroy(&(*factors)[i].exponent);
            (*factors)[i].exponent = num_scope_detach(sum);
            return;
        }
    }

    if (*n == *cap) {
        *cap = *cap ? *cap * 2u : 8u;
        *factors = expr_xrealloc(*factors, *cap * sizeof(**factors));
    }

    expr_retain(base);
    (*factors)[*n].base = (expr_t *)base;
    (*factors)[*n].exponent = num_scope_detach(num_clone(exponent));
    ++(*n);
}

static void expr_split_product_factors_scaled_local(const expr_t *expr, number_t sign, bool split_symbolic_scalar_power,
                                                    expr_factor_t **factors, size_t *n, size_t *cap)
{
    if (!expr)
        return;
    if (expr_is_op(expr, &ops_mul)) {
        expr_split_product_factors_scaled_local(expr->a, sign, split_symbolic_scalar_power, factors, n, cap);
        expr_split_product_factors_scaled_local(expr->b, sign, split_symbolic_scalar_power, factors, n, cap);
        return;
    }
    if (expr_is_div(expr)) {
        number_t neg_sign = num_neg(sign);

        expr_split_product_factors_scaled_local(expr->a, sign, split_symbolic_scalar_power, factors, n, cap);
        expr_split_product_factors_scaled_local(expr->b, neg_sign, split_symbolic_scalar_power, factors, n, cap);
        num_destroy(&neg_sign);
        return;
    }
    if (split_symbolic_scalar_power && expr_is_op(expr, &ops_pow) && expr->a && expr->b && expr_is_op(expr->a, &ops_mul)) {
        const expr_t *scalar = NULL;
        const expr_t *remainder = NULL;

        if (expr_simplify_is_plain_real_const(expr->a->a) && num_gt(expr->a->a->c, NUM_ZERO)) {
            scalar = expr->a->a;
            remainder = expr->a->b;
        } else if (expr_simplify_is_plain_real_const(expr->a->b) && num_gt(expr->a->b->c, NUM_ZERO)) {
            scalar = expr->a->b;
            remainder = expr->a->a;
        }
        if (scalar && remainder) {
            long numerator = 0L;
            long denominator = 0L;
            bool reciprocal_integer = num_get_small_rational(scalar->c, &numerator, &denominator) &&
                                      numerator == 1L && denominator > 1L;
            expr_t *scalar_base = reciprocal_integer ? expr_const_long(denominator) : (expr_t *)scalar;
            expr_t *scalar_power = expr_pow_xp(scalar_base, expr->b);
            expr_t *remainder_power = expr_pow_xp(remainder, expr->b);
            number_t scalar_sign = reciprocal_integer ? num_neg(sign) : num_clone(sign);

            expr_append_factor_local(factors, n, cap, scalar_power, scalar_sign);
            expr_append_factor_local(factors, n, cap, remainder_power, sign);
            num_destroy(&scalar_sign);
            expr_free(remainder_power);
            expr_free(scalar_power);
            if (reciprocal_integer)
                expr_free(scalar_base);
            return;
        }
    }
    if (expr_is_pow_d_expr(expr)) {
        number_t exponent = num_mul(expr->c, sign);

        expr_append_factor_local(factors, n, cap, expr->a, exponent);
        num_destroy(&exponent);
        return;
    }
    expr_append_factor_local(factors, n, cap, expr, sign);
}

static expr_t *expr_simplify_atan_tan_sawtooth(expr_t *inner)
{
    expr_t *arg;
    expr_t *pi_divisor;
    expr_t *arg_over_pi;
    expr_t *half;
    expr_t *shifted;
    expr_t *floored;
    expr_t *pi_multiplier;
    expr_t *periods;
    expr_t *out;

    if (!inner || !expr_is_op(inner, &ops_tan))
        return NULL;

    expr_retain(inner->a);
    arg = inner->a;

    pi_divisor = expr_new_named_const(NUM_PI, "@pi");
    arg_over_pi = expr_div(arg, pi_divisor);
    half = expr_new_const(NUM_HALF);
    shifted = expr_add(arg_over_pi, half);
    floored = expr_floor(shifted);
    pi_multiplier = expr_new_named_const(NUM_PI, "@pi");
    periods = expr_mul(pi_multiplier, floored);
    out = expr_sub(arg, periods);

    expr_free(periods);
    expr_free(pi_multiplier);
    expr_free(floored);
    expr_free(shifted);
    expr_free(half);
    expr_free(arg_over_pi);
    expr_free(pi_divisor);
    expr_free(arg);
    expr_free(inner);

    return out;
}

static int expr_is_pi_const_local(const expr_t *expr)
{
    return expr && expr_is_op(expr, &ops_const) && num_eq(expr->c, NUM_PI);
}

static int expr_is_pi_times_floor_local(const expr_t *expr)
{
    const expr_t *left;
    const expr_t *right;

    if (!expr || !expr_is_op(expr, &ops_mul))
        return 0;

    left = expr->a;
    right = expr->b;

    return (expr_is_pi_const_local(left) && expr_is_op(right, &ops_floor)) ||
           (expr_is_pi_const_local(right) && expr_is_op(left, &ops_floor));
}

static int expr_collect_pi_floor_product_local(const expr_t *expr, number_t *coeff, int *has_pi, int *has_floor)
{
    if (!expr)
        return 0;

    if (expr_is_op(expr, &ops_neg)) {
        number_t negated;

        if (!expr_collect_pi_floor_product_local(expr->a, coeff, has_pi, has_floor))
            return 0;
        negated = num_neg(*coeff);
        num_destroy(coeff);
        *coeff = negated;
        return 1;
    }

    if (expr_is_op(expr, &ops_mul))
        return expr_collect_pi_floor_product_local(expr->a, coeff, has_pi, has_floor) &&
               expr_collect_pi_floor_product_local(expr->b, coeff, has_pi, has_floor);

    if (expr_is_op(expr, &ops_const) && !expr->binding_expr && (!expr->name || !*expr->name) && num_is_real(expr->c)) {
        number_t product = num_mul(*coeff, expr->c);

        num_destroy(coeff);
        *coeff = product;
        return 1;
    }

    if (expr_is_pi_const_local(expr) && !*has_pi) {
        *has_pi = 1;
        return 1;
    }

    if (expr_is_op(expr, &ops_floor) && !*has_floor) {
        *has_floor = 1;
        return 1;
    }

    return 0;
}

static int expr_is_pos_pi_times_floor_local(const expr_t *expr)
{
    NUM_SCOPE(scope);
    number_t coeff = num_const(NUM_ONE);
    int has_pi = 0;
    int has_floor = 0;
    int ok;

    if (expr_is_pi_times_floor_local(expr))
        return 1;

    ok = expr_collect_pi_floor_product_local(expr, &coeff, &has_pi, &has_floor) && has_pi && has_floor &&
         num_eq(coeff, NUM_ONE);
    num_destroy(&coeff);
    return ok;
}

static int expr_is_period_pi_base_local(const expr_t *expr)
{
    return expr_is_pi_const_local(expr) || expr_is_pos_pi_times_floor_local(expr);
}

static void expr_free_addends_local(addend_t *terms, size_t n)
{
    size_t i;

    for (i = 0u; i < n; ++i) {
        expr_free(terms[i].base);
        num_destroy(&terms[i].coeff);
    }
    free(terms);
}

static expr_t *expr_tan_periodic_base_local(expr_t *arg)
{
    number_t c_const = num_const(NUM_ZERO);
    addend_t *terms = NULL;
    size_t n = 0u;
    size_t cap = 0u;
    expr_t *base = NULL;
    int have_base = 0;
    int have_period = 0;
    size_t i;

    expr_collect_addends(arg, NUM_ONE, &c_const, &terms, &n, &cap);

    if (!num_is_zero(c_const))
        goto fail;

    for (i = 0u; i < n; ++i) {
        if (num_is_zero(terms[i].coeff))
            continue;

        if (expr_is_period_pi_base_local(terms[i].base) && num_is_integer(terms[i].coeff)) {
            have_period = 1;
            continue;
        }

        if (!num_eq(terms[i].coeff, NUM_ONE) || have_base)
            goto fail;

        expr_retain(terms[i].base);
        base = terms[i].base;
        have_base = 1;
    }

    if (!have_period)
        goto fail;

    expr_free_addends_local(terms, n);
    num_destroy(&c_const);
    return base ? base : expr_new_const(NUM_ZERO);

fail:
    if (base)
        expr_free(base);
    expr_free_addends_local(terms, n);
    num_destroy(&c_const);
    return NULL;
}

static expr_t *expr_try_simplify_tan_period_floor(expr_t *arg)
{
    expr_t *base;
    expr_t *out;

    base = expr_tan_periodic_base_local(arg);
    if (!base)
        return NULL;

    out = expr_tan(base);
    expr_free(base);
    expr_free(arg);
    return out;
}

static expr_t *expr_rebuild_factors_local(expr_factor_t *factors, size_t n)
{
    expr_t **num_terms = NULL;
    expr_t **den_terms = NULL;
    size_t nnum = 0u;
    size_t nden = 0u;
    size_t num_cap = 0u;
    size_t den_cap = 0u;
    expr_t *numerator;
    expr_t *denominator;
    expr_t *out;
    size_t i;

    for (i = 0u; i < n; ++i) {
        expr_t *factor;

        if (num_is_zero(factors[i].exponent)) {
            expr_free(factors[i].base);
            num_destroy(&factors[i].exponent);
            continue;
        }

        if (num_lt(factors[i].exponent, NUM_ZERO)) {
            number_t den_exponent = num_neg(factors[i].exponent);

            factor = expr_make_pow_like_owned_local(factors[i].base, den_exponent);
            num_destroy(&den_exponent);
            expr_append_node(&den_terms, &nden, &den_cap, factor);
        } else {
            factor = expr_make_pow_like_owned_local(factors[i].base, factors[i].exponent);
            expr_append_node(&num_terms, &nnum, &num_cap, factor);
        }
        num_destroy(&factors[i].exponent);
    }

    free(factors);
    numerator = expr_rebuild_product_chain(NUM_ONE, num_terms, nnum);
    if (nden == 0u) {
        free(den_terms);
        return numerator;
    }

    denominator = expr_rebuild_division_chain(den_terms, nden);
    out = expr_div(numerator, denominator);
    expr_free(numerator);
    expr_free(denominator);
    return out;
}

static void expr_keep_common_factors_local(expr_factor_t *common, size_t *ncommon, const expr_factor_t *factors,
                                           size_t n)
{
    size_t i;

    for (i = 0u; i < *ncommon; ++i) {
        size_t j;
        int found = 0;

        for (j = 0u; j < n; ++j) {
            if (!expr_struct_eq(common[i].base, factors[j].base))
                continue;

            if (num_lt(factors[j].exponent, common[i].exponent)) {
                num_destroy(&common[i].exponent);
                common[i].exponent = num_clone(factors[j].exponent);
            }
            found = 1;
            break;
        }

        if (!found) {
            num_destroy(&common[i].exponent);
            common[i].exponent = num_clone(NUM_ZERO);
        }
    }
}

static int expr_common_factors_nonempty_local(const expr_factor_t *factors, size_t n)
{
    size_t i;

    for (i = 0u; i < n; ++i) {
        if (!num_is_zero(factors[i].exponent))
            return 1;
    }
    return 0;
}

static int expr_common_factors_useful_local(const expr_factor_t *factors, size_t n)
{
    size_t i;
    int useful = 0;

    for (i = 0u; i < n; ++i) {
        if (num_is_zero(factors[i].exponent))
            continue;
        if (num_lt(factors[i].exponent, NUM_ZERO)) {
            if ((!expr_is_op(factors[i].base, &ops_pow) || !factors[i].base->a ||
                 !expr_simplify_is_plain_real_const(factors[i].base->a) ||
                 !num_eq(factors[i].base->a->c, NUM_TWO)) &&
                !expr_simplify_is_plain_real_const(factors[i].base)) {
                return 0;
            }
            useful = 1;
        } else if (!expr_is_op(factors[i].base, &ops_var)) {
            useful = 1;
        }
    }
    return useful;
}

static expr_t *expr_reduce_by_common_factors_local(const expr_t *base, const expr_factor_t *common, size_t ncommon,
                                                   bool split_symbolic_scalar_power)
{
    expr_factor_t *factors = NULL;
    size_t n = 0u;
    size_t cap = 0u;
    size_t i;

    expr_split_product_factors_scaled_local(base, NUM_ONE, split_symbolic_scalar_power, &factors, &n, &cap);

    for (i = 0u; i < ncommon; ++i) {
        size_t j;

        if (num_is_zero(common[i].exponent))
            continue;

        for (j = 0u; j < n; ++j) {
            number_t diff;

            if (!expr_struct_eq(factors[j].base, common[i].base))
                continue;

            diff = num_sub(factors[j].exponent, common[i].exponent);
            num_destroy(&factors[j].exponent);
            factors[j].exponent = diff;
            break;
        }
    }

    return expr_rebuild_factors_local(factors, n);
}

static int expr_factor_values_close_local(number_t before, number_t after)
{
    number_t delta;
    number_t abs_delta;
    number_t abs_before;
    number_t abs_after;
    number_t scale;
    number_t tolerance;
    number_t scaled_tolerance;
    int ok;

    if (num_is_nan(before) && num_is_nan(after))
        return 1;
    if (num_is_nan(before) || num_is_nan(after))
        return 0;
    if (num_eq(before, after))
        return 1;
    if (!num_is_finite(before) || !num_is_finite(after))
        return 0;

    delta = num_sub(before, after);
    abs_delta = num_abs(delta);
    abs_before = num_abs(before);
    abs_after = num_abs(after);
    scale = num_clone(NUM_ONE);
    if (num_gt(abs_before, scale)) {
        num_destroy(&scale);
        scale = num_clone(abs_before);
    }
    if (num_gt(abs_after, scale)) {
        num_destroy(&scale);
        scale = num_clone(abs_after);
    }
    tolerance = num_create_from_string("1e-24");
    scaled_tolerance = num_mul(tolerance, scale);
    ok = num_le(abs_delta, scaled_tolerance);

    num_destroy(&scaled_tolerance);
    num_destroy(&tolerance);
    num_destroy(&scale);
    num_destroy(&abs_after);
    num_destroy(&abs_before);
    num_destroy(&abs_delta);
    num_destroy(&delta);
    return ok;
}

static int expr_factor_candidate_preserves_value_local(const expr_t *before, const expr_t *after)
{
    number_t before_value;
    number_t after_value;
    int ok;

    if (!before || !after)
        return 0;

    before_value = expr_eval_num_internal(before);
    after_value = expr_eval_num_internal(after);
    ok = expr_factor_values_close_local(before_value, after_value);
    return ok;
}

static expr_t *expr_try_factor_common_symbolic_product_mode_local(expr_t *sum, bool split_symbolic_scalar_power)
{
    number_t c_const = num_const(NUM_ZERO);
    addend_t *terms = NULL;
    size_t n = 0u;
    size_t cap = 0u;
    expr_factor_t *common = NULL;
    size_t ncommon = 0u;
    size_t common_cap = 0u;
    expr_t *inner = NULL;
    expr_t *common_factor;
    expr_t *factored;
    size_t i;
    size_t nonzero = 0u;

    expr_collect_addends(sum, NUM_ONE, &c_const, &terms, &n, &cap);
    if (!num_is_zero(c_const))
        goto no_factor;

    for (i = 0u; i < n; ++i) {
        if (terms[i].base && !num_is_zero(terms[i].coeff))
            ++nonzero;
    }
    if (nonzero < 2u)
        goto no_factor;

    for (i = 0u; i < n; ++i) {
        expr_factor_t *factors = NULL;
        size_t nfactors = 0u;
        size_t fcap = 0u;

        if (!terms[i].base || num_is_zero(terms[i].coeff))
            continue;

        expr_split_product_factors_scaled_local(terms[i].base, NUM_ONE, split_symbolic_scalar_power, &factors,
                                                &nfactors, &fcap);
        if (!common) {
            common = factors;
            ncommon = nfactors;
            common_cap = fcap;
            continue;
        }

        expr_keep_common_factors_local(common, &ncommon, factors, nfactors);
        expr_free_factors_local(factors, nfactors);
    }

    (void)common_cap;
    if (!expr_common_factors_nonempty_local(common, ncommon) || !expr_common_factors_useful_local(common, ncommon))
        goto no_factor;

    for (i = 0u; i < n; ++i) {
        expr_t *reduced;
        expr_t *term;

        if (!terms[i].base || num_is_zero(terms[i].coeff)) {
            if (terms[i].base)
                expr_free(terms[i].base);
            num_destroy(&terms[i].coeff);
            continue;
        }

        reduced = expr_reduce_by_common_factors_local(terms[i].base, common, ncommon, split_symbolic_scalar_power);
        if (reduced) {
            term = expr_make_scaled_owned_local(terms[i].coeff, reduced);
        } else {
            term = expr_new_const_owned_local(terms[i].coeff);
        }

        expr_free(terms[i].base);
        num_destroy(&terms[i].coeff);

        if (!inner) {
            inner = term;
        } else {
            expr_t *tmp = expr_add(inner, term);

            expr_free(inner);
            expr_free(term);
            inner = tmp;
        }
    }

    free(terms);
    num_destroy(&c_const);

    if (!inner) {
        expr_free_factors_local(common, ncommon);
        return NULL;
    }

    common_factor = expr_rebuild_factors_local(common, ncommon);
    if (!common_factor) {
        expr_free(inner);
        return NULL;
    }

    factored = expr_mul(common_factor, inner);
    expr_free(common_factor);
    expr_free(inner);
    if (!expr_factor_candidate_preserves_value_local(sum, factored)) {
        expr_free(factored);
        return NULL;
    }
    return factored;

no_factor:
    if (common)
        expr_free_factors_local(common, ncommon);
    for (i = 0u; i < n; ++i) {
        expr_free(terms[i].base);
        num_destroy(&terms[i].coeff);
    }
    free(terms);
    num_destroy(&c_const);
    return NULL;
}

static expr_t *expr_try_factor_common_symbolic_product_local(expr_t *sum)
{
    return expr_try_factor_common_symbolic_product_mode_local(sum, false);
}

static bool expr_term_has_explicit_i_factor_local(const expr_t *expr)
{
    number_t real_part;
    int sign;

    if (!expr)
        return false;
    if (expr_simplify_i_unit_sign_local(expr, &sign))
        return true;
    if (expr_is_op(expr, &ops_const) && !num_is_real(expr->c)) {
        bool is_pure_imaginary;

        real_part = num_real_part(expr->c);
        is_pure_imaginary = num_is_zero(real_part);
        num_destroy(&real_part);
        if (is_pure_imaginary)
            return true;
    }
    if (expr_is_op(expr, &ops_neg))
        return expr_term_has_explicit_i_factor_local(expr->a);
    if (expr_is_op(expr, &ops_mul))
        return expr_term_has_explicit_i_factor_local(expr->a) || expr_term_has_explicit_i_factor_local(expr->b);
    return false;
}

static void expr_sum_cartesian_parts_local(const expr_t *expr, bool *has_real, bool *has_imaginary)
{
    if (!expr || !has_real || !has_imaginary)
        return;
    if (expr_is_op(expr, &ops_add) || expr_is_op(expr, &ops_sub)) {
        expr_sum_cartesian_parts_local(expr->a, has_real, has_imaginary);
        expr_sum_cartesian_parts_local(expr->b, has_real, has_imaginary);
        return;
    }

    if (expr_term_has_explicit_i_factor_local(expr))
        *has_imaginary = true;
    else
        *has_real = true;
}

static bool expr_sum_has_explicit_cartesian_split_local(const expr_t *expr)
{
    bool has_real = false;
    bool has_imaginary = false;

    expr_sum_cartesian_parts_local(expr, &has_real, &has_imaginary);
    return has_real && has_imaginary;
}

static bool expr_product_has_half_factor_local(const expr_t *expr)
{
    if (!expr)
        return false;
    if (expr_is_const(expr))
        return num_eq(expr->c, NUM_HALF);
    if (!expr_is_mul(expr))
        return false;
    return expr_product_has_half_factor_local(expr->a) || expr_product_has_half_factor_local(expr->b);
}

bool expr_contains_half_scaled_symbolic_power(const expr_t *expr)
{
    if (!expr)
        return false;
    if (expr_is_op(expr, &ops_pow) && expr_product_has_half_factor_local(expr->a))
        return true;
    return expr_contains_half_scaled_symbolic_power(expr->a) || expr_contains_half_scaled_symbolic_power(expr->b);
}

expr_t *expr_factor_common_post_calculus(const expr_t *expr)
{
    expr_t *left;
    expr_t *right;
    expr_t *out;
    expr_t *factored;

    if (!expr)
        return NULL;
    if (!expr_is_addsub(expr) && !expr_is_op(expr, &ops_mul) && !expr_is_div(expr)) {
        expr_retain((expr_t *)expr);
        return (expr_t *)expr;
    }

    left = expr_factor_common_post_calculus(expr->a);
    right = expr_factor_common_post_calculus(expr->b);
    if (!left || !right) {
        expr_free(right);
        expr_free(left);
        return NULL;
    }

    if (expr_is_op(expr, &ops_add))
        out = expr_add_simplify_owned(left, right);
    else if (expr_is_op(expr, &ops_sub))
        out = expr_sub_simplify_owned(left, right);
    else if (expr_is_op(expr, &ops_mul))
        out = expr_mul_simplify_owned(left, right);
    else
        out = expr_div_simplify_owned(left, right);

    if (!out || !expr_is_addsub(out))
        return out;
    factored = expr_try_factor_common_symbolic_product_mode_local(out, true);
    if (!factored)
        return out;
    expr_free(out);
    return factored;
}

static long expr_gcd_long_local(long a, long b)
{
    if (a < 0L)
        a = -a;
    if (b < 0L)
        b = -b;
    while (b != 0L) {
        long t = a % b;

        a = b;
        b = t;
    }
    return a;
}

static long expr_lcm_long_local(long a, long b)
{
    long g;

    if (a < 0L)
        a = -a;
    if (b < 0L)
        b = -b;
    if (a == 0L || b == 0L)
        return 0L;
    g = expr_gcd_long_local(a, b);
    return g ? (a / g) * b : 0L;
}

static int expr_number_small_rational_local(number_t value, long *numerator, long *denominator)
{
    return num_get_small_rational(value, numerator, denominator) ? 1 : 0;
}

static int expr_update_abs_coeff_rational_gcd_local(number_t abs_coeff, long *gcd_numer, long *lcm_denom)
{
    long numer;
    long denom;

    if (!expr_number_small_rational_local(abs_coeff, &numer, &denom))
        return 0;
    if (numer < 0L)
        numer = -numer;
    if (numer == 0L)
        return 1;
    *gcd_numer = *gcd_numer ? expr_gcd_long_local(*gcd_numer, numer) : numer;
    *lcm_denom = *lcm_denom ? expr_lcm_long_local(*lcm_denom, denom) : denom;
    return *lcm_denom != 0L;
}

static number_t expr_number_from_small_rational_local(long numerator, long denominator)
{
    if (denominator == 1L)
        return num_create_from_long(numerator);
    return num_create_from_frac(numerator, denominator);
}

static int expr_update_abs_coeff_gcd_local(number_t abs_coeff, long *gcd_value)
{
    if (!num_is_integer(abs_coeff))
        return 0;
    double d = num_to_double(abs_coeff);

    if (d < 1.0 || d > 1000000000.0)
        return 0;
    long value = (long)(d + 0.5);

    if ((double)value != d)
        return 0;
    *gcd_value = *gcd_value ? expr_gcd_long_local(*gcd_value, value) : value;
    return 1;
}

static int expr_try_common_abs_coeff_local(const addend_t *terms, size_t n, number_t c_const, number_t *out)
{
    number_t common = num_new();
    int have_common = 0;
    int equal_common = 1;
    int gcd_common = 1;
    int rational_common = 1;
    long gcd_value = 0L;
    long rational_gcd_numer = 0L;
    long rational_lcm_denom = 1L;
    size_t nonzero = 0u;
    size_t i;

    if (!num_is_zero(c_const)) {
        number_t abs_coeff = num_abs(c_const);

        num_destroy(&common);
        common = num_clone(abs_coeff);
        have_common = 1;
        if (!expr_update_abs_coeff_gcd_local(abs_coeff, &gcd_value))
            gcd_common = 0;
        if (!expr_update_abs_coeff_rational_gcd_local(abs_coeff, &rational_gcd_numer, &rational_lcm_denom))
            rational_common = 0;
        num_destroy(&abs_coeff);
        ++nonzero;
    }

    for (i = 0u; i < n; ++i) {
        number_t abs_coeff;

        if (!terms[i].base || num_is_zero(terms[i].coeff))
            continue;

        abs_coeff = num_abs(terms[i].coeff);
        if (!have_common) {
            num_destroy(&common);
            common = num_clone(abs_coeff);
            have_common = 1;
        } else if (!num_eq(common, abs_coeff)) {
            equal_common = 0;
        }

        if (gcd_common && !expr_update_abs_coeff_gcd_local(abs_coeff, &gcd_value))
            gcd_common = 0;
        if (rational_common &&
            !expr_update_abs_coeff_rational_gcd_local(abs_coeff, &rational_gcd_numer, &rational_lcm_denom))
            rational_common = 0;
        num_destroy(&abs_coeff);
        ++nonzero;
    }

    if (!have_common || nonzero < 2u) {
        num_destroy(&common);
        return 0;
    }

    if (equal_common && !num_is_one(common)) {
        num_destroy(out);
        *out = common;
        return 1;
    }

    num_destroy(&common);
    if (rational_common && rational_gcd_numer > 0L && rational_lcm_denom > 0L) {
        common = expr_number_from_small_rational_local(rational_gcd_numer, rational_lcm_denom);
        if (!num_is_one(common)) {
            num_destroy(out);
            *out = common;
            return 1;
        }
        num_destroy(&common);
    }

    if (!gcd_common || gcd_value <= 1L)
        return 0;
    common = num_create_from_long(gcd_value);
    num_destroy(out);
    *out = common;
    return 1;
}

static bool expr_contains_var_local(const expr_t *expr)
{
    if (!expr)
        return false;
    if (expr_is_var(expr))
        return true;
    return expr_contains_var_local(expr->a) || expr_contains_var_local(expr->b);
}

static bool expr_is_numeric_arithmetic_const_local(const expr_t *expr)
{
    if (!expr_is_op(expr, &ops_const) || !num_is_finite(expr->c))
        return false;

    if (num_is_real(expr->c) && !num_is_exact(expr->c) && num_constant_name(expr->c) && !num_eq(expr->c, NUM_I) &&
        !num_eq(expr->c, NUM_NEG_I))
        return false;

    if (expr->name && *expr->name && !num_eq(expr->c, NUM_I) && !num_eq(expr->c, NUM_NEG_I))
        return false;

    if (!expr->binding_expr)
        return true;

    return !num_is_real(expr->c) || num_eq(expr->c, NUM_I) || num_eq(expr->c, NUM_NEG_I);
}

static bool expr_is_pure_numeric_arithmetic_local(const expr_t *expr)
{
    if (!expr)
        return false;

    if (expr_is_numeric_arithmetic_const_local(expr))
        return true;

    if (expr_is_op(expr, &ops_neg))
        return expr_is_pure_numeric_arithmetic_local(expr->a);

    if (expr_is_op(expr, &ops_add) || expr_is_op(expr, &ops_sub) || expr_is_op(expr, &ops_mul) || expr_is_op(expr, &ops_div))
        return expr_is_pure_numeric_arithmetic_local(expr->a) && expr_is_pure_numeric_arithmetic_local(expr->b);

    return false;
}

static expr_t *expr_try_fold_numeric_complex_integer_power_local(const expr_t *base, number_t exponent)
{
    number_t base_value;
    number_t folded;

    if (!num_is_real(exponent) || !num_is_integer(exponent) || !expr_is_pure_numeric_arithmetic_local(base))
        return NULL;

    base_value = expr_eval(base);
    if (!num_is_finite(base_value) || num_is_real(base_value)) {
        num_destroy(&base_value);
        return NULL;
    }

    folded = num_pow(base_value, exponent);
    num_destroy(&base_value);
    return expr_new_const_owned_local(folded);
}

static expr_t *expr_try_fold_numeric_complex_rational_power_local(const expr_t *base, number_t exponent)
{
    binding_exact_complex_t exact_base = {number_invalid(), number_invalid()};
    number_t candidate = number_invalid();
    expr_t *out = NULL;
    bool exact_base_live = false;
    long numerator;
    long denominator;

    /* Explicit reciprocal powers denote the complete root family.  Keep the
     * power node intact; sqrt() is the separate, single-valued operation. */
    if (num_get_small_rational(exponent, &numerator, &denominator) && numerator == 1L && denominator > 1L)
        return NULL;

    exact_base_live = expr_exact_complex_value(base, &exact_base);
    if (exact_base_live && expr_exact_complex_rational_power(&exact_base, exponent, &candidate))
        out = expr_new_const_owned_local(candidate);

    num_destroy(&candidate);
    if (exact_base_live)
        expr_binding_exact_complex_clear(&exact_base);
    else {
        num_destroy(&exact_base.imag);
        num_destroy(&exact_base.real);
    }
    return out;
}

static expr_t *expr_try_fold_numeric_arithmetic_local(const expr_t *expr, expr_t *a, expr_t *b)
{
    expr_t *raw;
    number_t value;
    expr_t *out;

    if (!expr || !expr->ops->apply_binary || !expr_is_pure_numeric_arithmetic_local(a) ||
        !expr_is_pure_numeric_arithmetic_local(b))
        return NULL;

    raw = expr->ops->apply_binary(a, b);
    value = expr_eval(raw);
    expr_free(raw);

    if (!num_is_finite(value)) {
        num_destroy(&value);
        return NULL;
    }

    out = expr_new_const_owned_local(value);
    num_destroy(&value);
    return out;
}

static expr_t *expr_try_simplify_exp_quarter_turn(const expr_t *arg)
{
    NUM_SCOPE(scope);
    number_t arg_value;
    number_t exp_value;

    if (!arg || expr_contains_var_local(arg))
        return NULL;

    arg_value = expr_eval(arg);
    exp_value = num_exp(arg_value);

    if (num_eq(exp_value, NUM_I)) {
        num_destroy(&exp_value);
        num_destroy(&arg_value);
        return expr_new_named_const(NUM_I, "i");
    }
    if (num_eq(exp_value, NUM_NEG_ONE)) {
        num_destroy(&exp_value);
        num_destroy(&arg_value);
        return expr_new_const(NUM_NEG_ONE);
    }
    if (num_eq(exp_value, NUM_NEG_I)) {
        expr_t *i = expr_new_named_const(NUM_I, "i");
        expr_t *out = expr_neg(i);

        expr_free(i);
        num_destroy(&exp_value);
        num_destroy(&arg_value);
        return out;
    }
    if (num_eq(exp_value, NUM_ONE)) {
        num_destroy(&exp_value);
        num_destroy(&arg_value);
        return expr_new_const(NUM_ONE);
    }

    num_destroy(&exp_value);
    num_destroy(&arg_value);
    return NULL;
}

/* Fold only native proven angle identities; numerical near-matches remain symbolic. */
int expr_fold_sin_const(const number_t *in, number_t *out)
{
    return in && out && number_sincos_identity(*in, out, NULL);
}

/* Keep cosine simplification on the same native identity path as evaluation. */
int expr_fold_cos_const(const number_t *in, number_t *out)
{
    return in && out && number_sincos_identity(*in, NULL, out);
}

/* Poles remain unevaluated; recognised finite quotients share native tangent rules. */
int expr_fold_tan_const(const number_t *in, number_t *out)
{
    number_t sine, cosine;
    if (!in || !out || !number_sincos_identity(*in, &sine, &cosine))
        return 0;
    bool finite = !num_is_zero(cosine);
    num_destroy(&cosine);
    num_destroy(&sine);
    if (finite)
        *out = num_tan(*in);
    return finite;
}

int expr_fold_zero_to_zero(const number_t *in, number_t *out)
{
    if (!in || !out || !num_eq(*in, NUM_ZERO))
        return 0;
    *out = NUM_ZERO;
    return 1;
}

int expr_fold_trigamma_const(const number_t *in, number_t *out)
{
    if (!in || !out || !num_is_inf(*in) || num_get_sign(*in) <= 0)
        return 0;
    *out = NUM_ZERO;
    return 1;
}

int expr_fold_zero_to_one(const number_t *in, number_t *out)
{
    if (!in || !out || !num_eq(*in, NUM_ZERO))
        return 0;
    *out = NUM_ONE;
    return 1;
}

int expr_fold_asin_const(const number_t *in, number_t *out)
{
    number_t neg_half;
    number_t neg_sqrt2_over_two;
    number_t neg_sqrt3_over_two;

    if (!in || !out)
        return 0;
    neg_half = num_neg(NUM_HALF);
    neg_sqrt2_over_two = num_neg(NUM_SQRT2_OVER_TWO);
    neg_sqrt3_over_two = num_neg(NUM_SQRT3_OVER_TWO);
    if (num_eq(*in, NUM_NEG_ONE)) {
        *out = NUM_NEG_PI_2;
        goto matched;
    }
    if (num_eq(*in, neg_half)) {
        *out = num_neg(NUM_PI_6);
        goto matched;
    }
    if (num_eq(*in, neg_sqrt2_over_two)) {
        *out = num_neg(NUM_PI_4);
        goto matched;
    }
    if (num_eq(*in, neg_sqrt3_over_two)) {
        *out = num_neg(NUM_PI_3);
        goto matched;
    }
    if (num_eq(*in, NUM_ZERO)) {
        *out = NUM_ZERO;
        goto matched;
    }
    if (num_eq(*in, NUM_HALF)) {
        *out = NUM_PI_6;
        goto matched;
    }
    if (num_eq(*in, NUM_SQRT2_OVER_TWO)) {
        *out = NUM_PI_4;
        goto matched;
    }
    if (num_eq(*in, NUM_SQRT3_OVER_TWO)) {
        *out = NUM_PI_3;
        goto matched;
    }
    if (num_eq(*in, NUM_ONE)) {
        *out = NUM_PI_2;
        goto matched;
    }
    num_destroy(&neg_sqrt3_over_two);
    num_destroy(&neg_sqrt2_over_two);
    num_destroy(&neg_half);
    return 0;

matched:
    num_destroy(&neg_sqrt3_over_two);
    num_destroy(&neg_sqrt2_over_two);
    num_destroy(&neg_half);
    return 1;
}

int expr_inverse_trig_exact_pi_ratio(const expr_ops_t *ops, const number_t *in, long *numer_out,
                                     unsigned long *denom_out)
{
    number_t three;
    number_t neg_half;
    number_t neg_sqrt2_over_two;
    number_t neg_sqrt3_over_two;
    number_t sqrt3_over_three;
    number_t neg_sqrt3_over_three;
    number_t two_sqrt3;
    number_t two_sqrt3_over_three;
    number_t neg_two_sqrt3_over_three;
    number_t neg_sqrt3;
    number_t neg_sqrt2;
    number_t neg_two;
    int matched = 0;
    long numer = 0L;
    unsigned long denom = 1u;

    if (!in || !ops || !numer_out || !denom_out)
        return 0;

    three = num_create_from_long(3L);
    neg_half = num_neg(NUM_HALF);
    neg_sqrt2_over_two = num_neg(NUM_SQRT2_OVER_TWO);
    neg_sqrt3_over_two = num_neg(NUM_SQRT3_OVER_TWO);
    sqrt3_over_three = num_div(NUM_ONE, NUM_SQRT3);
    neg_sqrt3_over_three = num_neg(sqrt3_over_three);
    two_sqrt3 = num_mul(NUM_TWO, NUM_SQRT3);
    two_sqrt3_over_three = num_div(NUM_TWO, NUM_SQRT3);
    neg_two_sqrt3_over_three = num_neg(two_sqrt3_over_three);
    neg_sqrt3 = num_neg(NUM_SQRT3);
    neg_sqrt2 = num_neg(NUM_SQRT2);
    neg_two = num_neg(NUM_TWO);

    if (ops == &ops_asin) {
        if (num_eq(*in, NUM_NEG_ONE)) {
            numer = -1L;
            denom = 2u;
            matched = 1;
        } else if (num_eq(*in, neg_half)) {
            numer = -1L;
            denom = 6u;
            matched = 1;
        } else if (num_eq(*in, neg_sqrt2_over_two)) {
            numer = -1L;
            denom = 4u;
            matched = 1;
        } else if (num_eq(*in, neg_sqrt3_over_two)) {
            numer = -1L;
            denom = 3u;
            matched = 1;
        } else if (num_eq(*in, NUM_ZERO)) {
            numer = 0L;
            denom = 1u;
            matched = 1;
        } else if (num_eq(*in, NUM_HALF)) {
            numer = 1L;
            denom = 6u;
            matched = 1;
        } else if (num_eq(*in, NUM_SQRT2_OVER_TWO)) {
            numer = 1L;
            denom = 4u;
            matched = 1;
        } else if (num_eq(*in, NUM_SQRT3_OVER_TWO)) {
            numer = 1L;
            denom = 3u;
            matched = 1;
        } else if (num_eq(*in, NUM_ONE)) {
            numer = 1L;
            denom = 2u;
            matched = 1;
        }
    } else if (ops == &ops_acos) {
        if (num_eq(*in, NUM_ONE)) {
            numer = 0L;
            denom = 1u;
            matched = 1;
        } else if (num_eq(*in, NUM_SQRT3_OVER_TWO)) {
            numer = 1L;
            denom = 6u;
            matched = 1;
        } else if (num_eq(*in, NUM_SQRT2_OVER_TWO)) {
            numer = 1L;
            denom = 4u;
            matched = 1;
        } else if (num_eq(*in, NUM_HALF)) {
            numer = 1L;
            denom = 3u;
            matched = 1;
        } else if (num_eq(*in, NUM_ZERO)) {
            numer = 1L;
            denom = 2u;
            matched = 1;
        } else if (num_eq(*in, neg_half)) {
            numer = 2L;
            denom = 3u;
            matched = 1;
        } else if (num_eq(*in, neg_sqrt2_over_two)) {
            numer = 3L;
            denom = 4u;
            matched = 1;
        } else if (num_eq(*in, neg_sqrt3_over_two)) {
            numer = 5L;
            denom = 6u;
            matched = 1;
        } else if (num_eq(*in, NUM_NEG_ONE)) {
            numer = 1L;
            denom = 1u;
            matched = 1;
        }
    } else if (ops == &ops_atan) {
        if (num_eq(*in, neg_sqrt3)) {
            numer = -1L;
            denom = 3u;
            matched = 1;
        } else if (num_eq(*in, NUM_NEG_ONE)) {
            numer = -1L;
            denom = 4u;
            matched = 1;
        } else if (num_eq(*in, neg_sqrt3_over_three)) {
            numer = -1L;
            denom = 6u;
            matched = 1;
        } else if (num_eq(*in, NUM_ZERO)) {
            numer = 0L;
            denom = 1u;
            matched = 1;
        } else if (num_eq(*in, sqrt3_over_three)) {
            numer = 1L;
            denom = 6u;
            matched = 1;
        } else if (num_eq(*in, NUM_ONE)) {
            numer = 1L;
            denom = 4u;
            matched = 1;
        } else if (num_eq(*in, NUM_SQRT3)) {
            numer = 1L;
            denom = 3u;
            matched = 1;
        }
    } else if (ops == &ops_asec) {
        if (num_eq(*in, NUM_ONE)) {
            numer = 0L;
            denom = 1u;
            matched = 1;
        } else if (num_eq(*in, two_sqrt3_over_three)) {
            numer = 1L;
            denom = 6u;
            matched = 1;
        } else if (num_eq(*in, NUM_SQRT2)) {
            numer = 1L;
            denom = 4u;
            matched = 1;
        } else if (num_eq(*in, NUM_TWO)) {
            numer = 1L;
            denom = 3u;
            matched = 1;
        } else if (num_is_inf(*in) && num_get_sign(*in) > 0) {
            numer = 1L;
            denom = 2u;
            matched = 1;
        } else if (num_eq(*in, NUM_NEG_ONE)) {
            numer = 1L;
            denom = 1u;
            matched = 1;
        } else if (num_eq(*in, neg_two_sqrt3_over_three)) {
            numer = 5L;
            denom = 6u;
            matched = 1;
        } else if (num_eq(*in, neg_sqrt2)) {
            numer = 3L;
            denom = 4u;
            matched = 1;
        } else if (num_eq(*in, neg_two)) {
            numer = 2L;
            denom = 3u;
            matched = 1;
        } else if (num_is_inf(*in) && num_get_sign(*in) < 0) {
            numer = 1L;
            denom = 2u;
            matched = 1;
        }
    } else if (ops == &ops_acosec) {
        if (num_eq(*in, NUM_NEG_ONE)) {
            numer = -1L;
            denom = 2u;
            matched = 1;
        } else if (num_eq(*in, neg_two_sqrt3_over_three)) {
            numer = -1L;
            denom = 3u;
            matched = 1;
        } else if (num_eq(*in, neg_sqrt2)) {
            numer = -1L;
            denom = 4u;
            matched = 1;
        } else if (num_eq(*in, neg_two)) {
            numer = -1L;
            denom = 6u;
            matched = 1;
        } else if (num_is_inf(*in) && num_get_sign(*in) < 0) {
            numer = 0L;
            denom = 1u;
            matched = 1;
        } else if (num_is_inf(*in) && num_get_sign(*in) > 0) {
            numer = 0L;
            denom = 1u;
            matched = 1;
        } else if (num_eq(*in, NUM_TWO)) {
            numer = 1L;
            denom = 6u;
            matched = 1;
        } else if (num_eq(*in, NUM_SQRT2)) {
            numer = 1L;
            denom = 4u;
            matched = 1;
        } else if (num_eq(*in, two_sqrt3_over_three)) {
            numer = 1L;
            denom = 3u;
            matched = 1;
        } else if (num_eq(*in, NUM_ONE)) {
            numer = 1L;
            denom = 2u;
            matched = 1;
        }
    } else if (ops == &ops_acot) {
        if (num_is_inf(*in) && num_get_sign(*in) > 0) {
            numer = 0L;
            denom = 1u;
            matched = 1;
        } else if (num_eq(*in, NUM_SQRT3)) {
            numer = 1L;
            denom = 6u;
            matched = 1;
        } else if (num_eq(*in, NUM_ONE)) {
            numer = 1L;
            denom = 4u;
            matched = 1;
        } else if (num_eq(*in, sqrt3_over_three)) {
            numer = 1L;
            denom = 3u;
            matched = 1;
        } else if (num_eq(*in, NUM_ZERO)) {
            numer = 1L;
            denom = 2u;
            matched = 1;
        } else if (num_eq(*in, neg_sqrt3_over_three)) {
            numer = 2L;
            denom = 3u;
            matched = 1;
        } else if (num_eq(*in, NUM_NEG_ONE)) {
            numer = 3L;
            denom = 4u;
            matched = 1;
        } else if (num_eq(*in, neg_sqrt3)) {
            numer = 5L;
            denom = 6u;
            matched = 1;
        } else if (num_is_inf(*in) && num_get_sign(*in) < 0) {
            numer = 1L;
            denom = 1u;
            matched = 1;
        }
    }

    num_destroy(&neg_two);
    num_destroy(&neg_sqrt2);
    num_destroy(&neg_sqrt3);
    num_destroy(&neg_two_sqrt3_over_three);
    num_destroy(&two_sqrt3_over_three);
    num_destroy(&two_sqrt3);
    num_destroy(&neg_sqrt3_over_three);
    num_destroy(&sqrt3_over_three);
    num_destroy(&neg_sqrt3_over_two);
    num_destroy(&neg_sqrt2_over_two);
    num_destroy(&neg_half);
    num_destroy(&three);

    if (!matched)
        return 0;

    *numer_out = numer;
    *denom_out = denom;
    return 1;
}

static int expr_fold_to_pi_ratio(long numer, unsigned long denom, number_t *out)
{
    number_t n;
    number_t d;
    number_t scaled;

    if (!out || denom == 0u)
        return 0;
    if (numer == 0L) {
        *out = NUM_ZERO;
        return 1;
    }

    n = num_create_from_long(numer);
    d = num_create_from_long((long)denom);
    scaled = num_mul(NUM_PI, n);
    *out = num_div(scaled, d);
    num_destroy(&scaled);
    num_destroy(&d);
    num_destroy(&n);
    return 1;
}

int expr_fold_acos_const(const number_t *in, number_t *out)
{
    long numer;
    unsigned long denom;

    return expr_inverse_trig_exact_pi_ratio(&ops_acos, in, &numer, &denom) && expr_fold_to_pi_ratio(numer, denom, out);
}

int expr_fold_atan_const(const number_t *in, number_t *out)
{
    long numer;
    unsigned long denom;

    return expr_inverse_trig_exact_pi_ratio(&ops_atan, in, &numer, &denom) && expr_fold_to_pi_ratio(numer, denom, out);
}

int expr_fold_asec_const(const number_t *in, number_t *out)
{
    long numer;
    unsigned long denom;

    return expr_inverse_trig_exact_pi_ratio(&ops_asec, in, &numer, &denom) && expr_fold_to_pi_ratio(numer, denom, out);
}

int expr_fold_acosec_const(const number_t *in, number_t *out)
{
    long numer;
    unsigned long denom;

    return expr_inverse_trig_exact_pi_ratio(&ops_acosec, in, &numer, &denom) &&
           expr_fold_to_pi_ratio(numer, denom, out);
}

int expr_fold_acot_const(const number_t *in, number_t *out)
{
    long numer;
    unsigned long denom;

    return expr_inverse_trig_exact_pi_ratio(&ops_acot, in, &numer, &denom) && expr_fold_to_pi_ratio(numer, denom, out);
}

int expr_fold_log_const(const number_t *in, number_t *out)
{
    if (!in || !out)
        return 0;
    if (num_eq(*in, NUM_ONE)) {
        *out = NUM_ZERO;
        return 1;
    }
    if (num_eq(*in, NUM_E)) {
        *out = NUM_ONE;
        return 1;
    }
    return 0;
}

static bool expr_long_perfect_square_root_local(long value, long *root_out)
{
    long lo = 0L;
    long hi = value;

    if (value < 0L || !root_out)
        return false;

    while (lo <= hi) {
        long mid = lo + (hi - lo) / 2L;
        long square;

        if (mid != 0L && mid > value / mid) {
            hi = mid - 1L;
            continue;
        }

        square = mid * mid;
        if (square == value) {
            *root_out = mid;
            return true;
        }
        if (square < value)
            lo = mid + 1L;
        else
            hi = mid - 1L;
    }

    return false;
}

static int expr_long_power_compare_local(long base, unsigned long exponent, long value)
{
    long product = 1L;

    if (exponent == 0u)
        return 1L < value ? -1 : (1L > value ? 1 : 0);
    if (base == 0L)
        return value == 0L ? 0 : -1;
    if (base == 1L)
        return value == 1L ? 0 : -1;

    for (unsigned long i = 0u; i < exponent; ++i) {
        if (base != 0L && product > value / base)
            return 1;
        product *= base;
    }
    return product < value ? -1 : (product > value ? 1 : 0);
}

static bool expr_long_perfect_nth_root_local(long value, unsigned long order, long *root_out)
{
    long lo = 0L;
    long hi = value;

    if (value < 0L || order <= 1u || !root_out)
        return false;

    while (lo <= hi) {
        long mid = lo + (hi - lo) / 2L;
        int comparison = expr_long_power_compare_local(mid, order, value);

        if (comparison == 0) {
            *root_out = mid;
            return true;
        }
        if (comparison < 0)
            lo = mid + 1L;
        else
            hi = mid - 1L;
    }
    return false;
}

int expr_fold_sqrt_const(const number_t *in, number_t *out)
{
    long numerator;
    long denominator;
    long root_numerator;
    long root_denominator;
    number_t numerator_value;
    number_t denominator_value;
    number_t root;

    if (!in || !out)
        return 0;
    if (!num_get_small_rational(*in, &numerator, &denominator) || numerator < 0L || denominator <= 0L ||
        !expr_long_perfect_square_root_local(numerator, &root_numerator) ||
        !expr_long_perfect_square_root_local(denominator, &root_denominator) || root_denominator == 0L)
        return 0;

    numerator_value = num_create_from_long(root_numerator);
    denominator_value = num_create_from_long(root_denominator);
    root = num_div(numerator_value, denominator_value);
    num_destroy(&denominator_value);
    num_destroy(&numerator_value);
    num_destroy(out);
    *out = root;
    return 1;
}

/* Certify rational powers using integer roots, without rounding or changing complex branches. */
bool expr_fold_rational_power_const(const number_t *base, number_t exponent, number_t *out)
{
    long numerator, denominator, power, order, root_numerator, root_denominator;
    if (!base || !out || !num_is_exact(*base) || !num_get_small_rational(*base, &numerator, &denominator) ||
        numerator < 0L || denominator <= 0L || !num_get_small_rational(exponent, &power, &order) ||
        order <= 1L || power < INT_MIN || power > INT_MAX || (numerator == 0L && power < 0L) ||
        (power == 1L && order != 2L) ||
        !expr_long_perfect_nth_root_local(numerator, (unsigned long)order, &root_numerator) ||
        !expr_long_perfect_nth_root_local(denominator, (unsigned long)order, &root_denominator))
        return false;

    number_t root = num_create_from_frac(root_numerator, root_denominator);
    number_t value = num_pow_int(root, (int)power);
    num_destroy(&root);
    if (!num_is_exact(value) || !num_is_finite(value)) {
        num_destroy(&value);
        return false;
    }
    num_destroy(out);
    *out = value;
    return true;
}

int expr_fold_cubrt_const(const number_t *in, number_t *out)
{
    long numerator;
    long denominator;
    long root_numerator;
    long root_denominator;
    number_t numerator_value;
    number_t denominator_value;
    number_t root;

    if (!in || !out || !num_get_small_rational(*in, &numerator, &denominator) || numerator < 0L || denominator <= 0L ||
        !expr_long_perfect_nth_root_local(numerator, 3u, &root_numerator) ||
        !expr_long_perfect_nth_root_local(denominator, 3u, &root_denominator) || root_denominator == 0L)
        return 0;

    numerator_value = num_create_from_long(root_numerator);
    denominator_value = num_create_from_long(root_denominator);
    root = num_div(numerator_value, denominator_value);
    num_destroy(&denominator_value);
    num_destroy(&numerator_value);
    num_destroy(out);
    *out = root;
    return 1;
}

int expr_fold_floor_const(const number_t *in, number_t *out)
{
    if (!in || !out)
        return 0;
    *out = num_floor(*in);
    return 1;
}

int expr_fold_erf_const(const number_t *in, number_t *out)
{
    if (!in || !out || !num_is_inf(*in))
        return 0;
    *out = num_get_sign(*in) < 0 ? NUM_NEG_ONE : NUM_ONE;
    return 1;
}

int expr_fold_erfc_const(const number_t *in, number_t *out)
{
    if (!in || !out || !num_is_inf(*in))
        return 0;
    *out = num_get_sign(*in) < 0 ? NUM_TWO : NUM_ZERO;
    return 1;
}

static expr_t *expr_try_simplify_preserved_i_power_local(const expr_binding_expr_t *base_expr, number_t exponent);

static bool expr_is_negative_real_power_local(const expr_t *expr)
{
    number_t exponent = num_new();
    bool out = false;

    if (expr_is_pow_d_expr(expr) && expr->a) {
        num_destroy(&exponent);
        exponent = num_clone(expr->c);
    } else if (expr_is_op(expr, &ops_pow) && expr->a && expr->b && expr_simplify_is_plain_real_const(expr->b)) {
        num_destroy(&exponent);
        exponent = num_clone(expr->b->c);
    } else {
        num_destroy(&exponent);
        return false;
    }

    out = num_is_real(exponent) && num_lt(exponent, NUM_ZERO);
    num_destroy(&exponent);
    return out;
}

static bool expr_collect_negative_power_as_reciprocal_local(expr_t *expr, int in_denominator, expr_t ***terms,
                                                            size_t *nterms, size_t *term_cap, expr_t ***den_terms,
                                                            size_t *nden_terms, size_t *den_cap)
{
    const expr_t *base = NULL;
    number_t exponent = num_new();
    number_t positive_exponent;
    expr_t *factor;

    if (expr_is_pow_d_expr(expr) && expr->a) {
        base = expr->a;
        num_destroy(&exponent);
        exponent = num_clone(expr->c);
    } else if (expr_is_op(expr, &ops_pow) && expr->a && expr->b && expr_simplify_is_plain_real_const(expr->b)) {
        base = expr->a;
        num_destroy(&exponent);
        exponent = num_clone(expr->b->c);
    } else {
        num_destroy(&exponent);
        return false;
    }

    if (!num_is_real(exponent) || !num_lt(exponent, NUM_ZERO)) {
        num_destroy(&exponent);
        return false;
    }

    positive_exponent = num_neg(exponent);
    num_destroy(&exponent);

    expr_retain((expr_t *)base);
    factor = expr_make_pow_like_owned_local((expr_t *)base, positive_exponent);
    num_destroy(&positive_exponent);
    if (in_denominator)
        expr_append_node(terms, nterms, term_cap, factor);
    else
        expr_append_node(den_terms, nden_terms, den_cap, factor);
    return true;
}

/* ========================================================================= */
/* Multiplication flattening                                                  */
/* ========================================================================= */

static void collect_mul_flat(expr_t *expr, number_t *c_acc, int *is_zero, expr_t ***terms, size_t *nterms, size_t *cap)
{
    NUM_SCOPE(scope);
    if (*is_zero) {
        num_scope_leave(&(scope));
        return;
    }

    if (expr_is_op(expr, &ops_const) && (num_eq(expr->c, NUM_I) || num_eq(expr->c, NUM_NEG_I)) &&
        (!expr->binding_expr || expr->binding_expr->kind == EXPR_BINDING_EXPR_NUMBER ||
         expr->binding_expr->kind == EXPR_BINDING_EXPR_CONST)) {
        NUM_SCOPE_SUSPEND(saved_scope);
        number_t product = num_mul(*c_acc, expr->c);

        num_destroy(c_acc);
        *c_acc = product;
        num_scope_leave(&(scope));
        return;
    }

    if (expr_is_unnamed_const(expr) && (num_is_exact(expr->c) || !num_constant_name(expr->c)) &&
        (!expr->binding_expr || expr->binding_expr->kind == EXPR_BINDING_EXPR_NUMBER)) {
        if (num_is_zero(expr->c)) {
            *is_zero = 1;
            num_scope_leave(&(scope));
            return;
        }
        {
            NUM_SCOPE_SUSPEND(saved_scope);
            number_t product = num_mul(*c_acc, expr->c);

            num_destroy(c_acc);
            *c_acc = product;
        }
        num_scope_leave(&(scope));
        return;
    }
    if (expr_is_unnamed_const(expr) && num_is_real(expr->c) && expr->binding_expr) {
        number_t coeff;
        expr_binding_expr_t *rest_expr = NULL;

        if (expr_binding_expr_split_leading_number(expr->binding_expr, &coeff, &rest_expr)) {
            if (num_is_zero(coeff)) {
                num_destroy(&coeff);
                expr_binding_expr_free(rest_expr);
                *is_zero = 1;
                num_scope_leave(&(scope));
                return;
            }
            {
                NUM_SCOPE_SUSPEND(saved_scope);
                number_t product = num_mul(*c_acc, coeff);

                num_destroy(c_acc);
                *c_acc = product;
            }
            num_destroy(&coeff);
            if (rest_expr) {
                expr_t *rest = expr_binding_expr_eval_expr(rest_expr);

                expr_binding_expr_free(rest_expr);
                if (*nterms == *cap) {
                    *cap = (*cap == 0 ? 4 : *cap * 2);
                    *terms = expr_xrealloc(*terms, *cap * sizeof(expr_t *));
                }
                (*terms)[(*nterms)++] = rest;
            }
            num_scope_leave(&(scope));
            return;
        }
    }
    if (expr_is_unnamed_const(expr) && expr->binding_expr && expr->binding_expr->kind == EXPR_BINDING_EXPR_DIV) {
        expr_t *expanded = expr_binding_expr_eval_expr(expr->binding_expr);

        if (expanded) {
            collect_mul_flat(expanded, c_acc, is_zero, terms, nterms, cap);
            expr_free(expanded);
            num_scope_leave(&(scope));
            return;
        }
    }
    if (expr_is_unnamed_const(expr) && expr->binding_expr) {
        expr_binding_expr_t *base_expr = NULL;
        number_t exponent;

        if (binding_expr_power_base_local(expr->binding_expr, &base_expr, &exponent)) {
            expr_t *i_power = expr_try_simplify_preserved_i_power_local(base_expr, exponent);

            if (i_power) {
                expr_binding_expr_free(base_expr);
                num_destroy(&exponent);
                collect_mul_flat(i_power, c_acc, is_zero, terms, nterms, cap);
                expr_free(i_power);
                num_scope_leave(&(scope));
                return;
            }

            expr_t *base = expr_from_preserved_binding_expr_local(base_expr);
            expr_t *powered = base ? expr_pow(base, &exponent) : NULL;

            num_destroy(&exponent);
            if (base)
                expr_free(base);
            if (powered) {
                collect_mul_flat(powered, c_acc, is_zero, terms, nterms, cap);
                expr_free(powered);
                num_scope_leave(&(scope));
                return;
            }
        }
    }
    {
        expr_t *positive = expr_simplify_positive_part_if_negative(expr);

        if (positive) {
            NUM_SCOPE_SUSPEND(saved_scope);
            number_t negated = num_neg(*c_acc);

            num_destroy(c_acc);
            *c_acc = negated;
            num_scope_leave(&(scope));
            collect_mul_flat(positive, c_acc, is_zero, terms, nterms, cap);
            expr_free(positive);
            return;
        }
    }
    if (expr_is_op(expr, &ops_neg)) {
        NUM_SCOPE_SUSPEND(saved_scope);
        number_t negated = num_neg(*c_acc);

        num_destroy(c_acc);
        *c_acc = negated;
        num_scope_leave(&(scope));
        collect_mul_flat(expr->a, c_acc, is_zero, terms, nterms, cap);
        return;
    }
    if (expr_is_op(expr, &ops_mul)) {
        num_scope_leave(&(scope));
        collect_mul_flat(expr->a, c_acc, is_zero, terms, nterms, cap);
        collect_mul_flat(expr->b, c_acc, is_zero, terms, nterms, cap);
        return;
    }
    if (*nterms == *cap) {
        *cap = (*cap == 0 ? 4 : *cap * 2);
        *terms = expr_xrealloc(*terms, *cap * sizeof(expr_t *));
    }
    expr_retain(expr);
    (*terms)[(*nterms)++] = expr;
    num_scope_leave(&(scope));
}

static bool expr_is_exact_zero_node_local(const expr_t *expr)
{
    return expr == EXPR_ZERO || (expr_simplify_is_simplifiable_const(expr) && expr_const_is_zero(expr));
}

static expr_t *expr_try_simplify_i_power_local(expr_t *base, number_t exponent)
{
    long numerator;
    long denominator;

    if (!base || !expr_is_op(base, &ops_const))
        return NULL;
    if (base->binding_expr && base->binding_expr->kind != EXPR_BINDING_EXPR_NUMBER &&
        base->binding_expr->kind != EXPR_BINDING_EXPR_CONST)
        return NULL;
    if (!num_eq(base->c, NUM_I) && !num_eq(base->c, NUM_NEG_I))
        return NULL;
    if (!num_get_small_rational(exponent, &numerator, &denominator) || denominator != 1L)
        return NULL;

    {
        number_t folded = num_pow(base->c, exponent);
        expr_t *out = expr_new_const_owned_local(folded);

        expr_free(base);
        return out;
    }
}

static int binding_expr_power_base_local(const expr_binding_expr_t *expr, expr_binding_expr_t **base_out,
                                         number_t *exponent_out)
{
    number_t exponent_value;
    if (!expr || !base_out || !exponent_out)
        return 0;

    if (expr->kind == EXPR_BINDING_EXPR_POWI) {
        *base_out = expr_binding_expr_clone(expr->u.powi.base);
        *exponent_out = num_create_from_long(expr->u.powi.exponent);
        return 1;
    }

    if (expr->kind == EXPR_BINDING_EXPR_BINARY_OP && expr->u.binary_op.ops == &ops_pow &&
        expr_binding_expr_number_value(expr->u.binary_op.right, &exponent_value)) {
        if (!num_is_real(exponent_value) || !num_is_finite(exponent_value)) {
            num_destroy(&exponent_value);
            return 0;
        }

        *base_out = expr_binding_expr_clone(expr->u.binary_op.left);
        *exponent_out = num_clone(exponent_value);
        num_destroy(&exponent_value);
        return 1;
    }

    return 0;
}

static expr_t *expr_from_preserved_binding_expr_local(expr_binding_expr_t *expr)
{
    number_t value;
    expr_t *node;

    if (!expr)
        return NULL;

    expr = expr_binding_expr_simplify(expr);
    value = expr_binding_expr_eval(expr);
    node = expr_new_const(value);
    num_destroy(&value);
    node->binding_expr = expr;
    return node;
}

static expr_t *expr_try_simplify_preserved_integer_power_local(expr_t *base, number_t exponent)
{
    long numerator;
    long denominator;
    expr_binding_expr_t *pow_expr;
    expr_t *out;

    if (!expr_is_unnamed_const(base) || !base->binding_expr || base->binding_expr->kind == EXPR_BINDING_EXPR_NUMBER ||
        !num_get_small_rational(exponent, &numerator, &denominator) || denominator != 1L)
        return NULL;

    if (!num_is_real(base->c)) {
        number_t folded = num_pow(base->c, exponent);

        expr_free(base);
        return expr_new_const_owned_local(folded);
    }

    pow_expr = expr_binding_expr_new_powi(expr_binding_expr_clone(base->binding_expr), numerator);
    out = expr_from_preserved_binding_expr_local(pow_expr);
    expr_free(base);
    return out;
}

/* Fold certified rational powers, preserving irrational and named symbolic values. */
static expr_t *expr_try_simplify_exact_rational_power_local(expr_t *base, number_t exponent)
{
    number_t exact = NUM_NAN;
    if (!expr_simplify_is_plain_real_const(base) || !expr_fold_rational_power_const(&base->c, exponent, &exact)) {
        num_destroy(&exact);
        return NULL;
    }
    expr_t *result = expr_new_const(exact);
    num_destroy(&exact);
    if (result)
        expr_free(base);
    return result;
}

static expr_t *expr_try_simplify_preserved_rational_const_power_local(expr_t *base, number_t exponent)
{
    long numerator;
    long denominator;
    expr_binding_expr_t *base_expr = NULL;
    expr_binding_expr_t *exponent_expr = NULL;
    expr_binding_expr_t *pow_expr = NULL;
    expr_t *out = NULL;
    string_t *base_text = NULL;
    string_t *exponent_text = NULL;

    if (!expr_simplify_is_plain_real_const(base) || !num_is_finite(base->c) || !num_gt(base->c, NUM_ZERO) ||
        !num_get_small_rational(exponent, &numerator, &denominator) || denominator == 1L) {
        return NULL;
    }

    expr_t *exact_root = expr_try_simplify_exact_rational_power_local(base, exponent);
    if (exact_root)
        return exact_root;

    if (base->binding_expr) {
        base_expr = expr_binding_expr_clone(base->binding_expr);
    } else {
        base_text = num_to_string(base->c);
        base_expr = expr_binding_expr_new_number_text(base_text ? string_c_str(base_text) : "NAN");
    }

    exponent_text = num_to_string(exponent);
    exponent_expr = expr_binding_expr_new_number_text(exponent_text ? string_c_str(exponent_text) : "NAN");
    pow_expr = base_expr && exponent_expr ? expr_binding_expr_new_binary_op(&ops_pow, base_expr, exponent_expr) : NULL;
    if (pow_expr) {
        base_expr = NULL;
        exponent_expr = NULL;
        out = expr_from_preserved_binding_expr_local(pow_expr);
    }

    expr_binding_expr_free(exponent_expr);
    expr_binding_expr_free(base_expr);
    string_free(exponent_text);
    string_free(base_text);
    if (out)
        expr_free(base);
    return out;
}

static expr_t *expr_try_simplify_preserved_i_power_local(const expr_binding_expr_t *base_expr, number_t exponent)
{
    expr_t *base;
    expr_t *out;

    if (!base_expr || base_expr->kind != EXPR_BINDING_EXPR_CONST || base_expr->u.const_id != EXPR_BINDING_CONST_I)
        return NULL;

    base = expr_new_const(NUM_I);
    out = expr_try_simplify_i_power_local(base, exponent);
    if (!out)
        expr_free(base);

    return out;
}

static void collect_quotient_flat(expr_t *expr, int in_denominator, number_t *c_acc, int *is_zero, expr_t ***terms,
                                  size_t *nterms, size_t *term_cap, expr_t ***den_terms, size_t *nden_terms,
                                  size_t *den_cap)
{
    NUM_SCOPE(scope);

    if (*is_zero) {
        num_scope_leave(&(scope));
        return;
    }

    if (expr_simplify_is_plain_real_const(expr) && (num_is_exact(expr->c) || !num_constant_name(expr->c))) {
        NUM_SCOPE_SUSPEND(saved_scope);
        number_t next;

        if (num_is_zero(expr->c) && !in_denominator) {
            *is_zero = 1;
            num_scope_leave(&(scope));
            return;
        }

        next = in_denominator ? num_div(*c_acc, expr->c) : num_mul(*c_acc, expr->c);
        num_destroy(c_acc);
        *c_acc = next;
        num_scope_leave(&(scope));
        return;
    }

    if (expr_is_unnamed_const(expr) && num_is_real(expr->c) && expr->binding_expr) {
        expr_binding_expr_t *base_expr = NULL;
        number_t exponent;

        if (binding_expr_power_base_local(expr->binding_expr, &base_expr, &exponent)) {
            expr_t *base = expr_from_preserved_binding_expr_local(base_expr);
            expr_t *powered = base ? expr_pow(base, &exponent) : NULL;

            num_destroy(&exponent);
            if (base)
                expr_free(base);
            if (powered) {
                collect_quotient_flat(powered, in_denominator, c_acc, is_zero, terms, nterms, term_cap, den_terms,
                                      nden_terms, den_cap);
                expr_free(powered);
                num_scope_leave(&(scope));
                return;
            }
        }
    }

    if (expr_is_op(expr, &ops_neg)) {
        NUM_SCOPE_SUSPEND(saved_scope);
        number_t negated = num_neg(*c_acc);

        num_destroy(c_acc);
        *c_acc = negated;
        num_scope_leave(&(scope));
        collect_quotient_flat(expr->a, in_denominator, c_acc, is_zero, terms, nterms, term_cap, den_terms, nden_terms,
                              den_cap);
        return;
    }

    if (expr_is_op(expr, &ops_mul)) {
        num_scope_leave(&(scope));
        collect_quotient_flat(expr->a, in_denominator, c_acc, is_zero, terms, nterms, term_cap, den_terms, nden_terms,
                              den_cap);
        collect_quotient_flat(expr->b, in_denominator, c_acc, is_zero, terms, nterms, term_cap, den_terms, nden_terms,
                              den_cap);
        return;
    }

    if (expr_is_div(expr)) {
        num_scope_leave(&(scope));
        collect_quotient_flat(expr->a, in_denominator, c_acc, is_zero, terms, nterms, term_cap, den_terms, nden_terms,
                              den_cap);
        collect_quotient_flat(expr->b, !in_denominator, c_acc, is_zero, terms, nterms, term_cap, den_terms, nden_terms,
                              den_cap);
        return;
    }

    if (expr_collect_negative_power_as_reciprocal_local(expr, in_denominator, terms, nterms, term_cap, den_terms,
                                                        nden_terms, den_cap)) {
        num_scope_leave(&(scope));
        return;
    }

    if (in_denominator) {
        expr_retain(expr);
        expr_append_node(den_terms, nden_terms, den_cap, expr);
    } else {
        expr_retain(expr);
        expr_append_node(terms, nterms, term_cap, expr);
    }

    num_scope_leave(&(scope));
}

static void expr_simplify_split_small_rational_quotient_coeff_local(number_t *c_acc, size_t nterms, expr_t ***den_terms,
                                                                    size_t *nden_terms, size_t *den_cap)
{
    long numerator;
    long denominator;
    bool should_split;
    number_t numerator_value;
    number_t denominator_value;
    expr_t *denominator_node;

    if (!c_acc || !den_terms || !nden_terms || !den_cap || *nden_terms == 0u) {
        return;
    }

    if (!num_get_small_rational(*c_acc, &numerator, &denominator) || denominator <= 1L) {
        return;
    }
    should_split = nterms == 0u;
    for (size_t i = 0u; !should_split && i < *nden_terms; ++i) {
        should_split = (numerator == 1L || numerator == -1L) && expr_is_sqrt_expr((*den_terms)[i]);
    }
    if (!should_split)
        return;

    numerator_value = num_create_from_long(numerator);
    denominator_value = num_create_from_long(denominator);
    denominator_node = expr_new_const(denominator_value);

    num_destroy(c_acc);
    *c_acc = numerator_value;
    expr_append_node(den_terms, nden_terms, den_cap, denominator_node);
    num_destroy(&denominator_value);
}

static expr_t *expr_simplify_radical_ratio_factor_local(const expr_t *numerator_factor,
                                                        const expr_t *denominator_factor)
{
    number_t square;
    number_t common_factor;
    number_t radicand;
    expr_t *radicand_expr;
    expr_t *raw_root;
    expr_t *ratio;
    expr_t *one;
    expr_t *inside;
    expr_t *out;
    bool add_ratio;

    if (!expr_is_addsub(numerator_factor) || !expr_is_sqrt_expr(numerator_factor->a) ||
        !expr_struct_eq(numerator_factor->a, denominator_factor) ||
        !expr_simplify_is_plain_real_const(numerator_factor->b) || !denominator_factor->a ||
        !expr_simplify_is_plain_real_const(denominator_factor->a))
        return NULL;

    square = num_mul(numerator_factor->b->c, numerator_factor->b->c);
    if (!num_is_integer(square) || !num_is_integer(denominator_factor->a->c)) {
        num_destroy(&square);
        return NULL;
    }
    common_factor = num_gcd(square, denominator_factor->a->c);
    if (!num_gt(common_factor, NUM_ONE)) {
        num_destroy(&common_factor);
        num_destroy(&square);
        return NULL;
    }
    num_destroy(&common_factor);

    radicand = num_div(square, denominator_factor->a->c);
    radicand_expr = expr_new_const(radicand);
    raw_root = radicand_expr ? expr_sqrt(radicand_expr) : NULL;
    ratio = raw_root ? expr_simplify(raw_root) : NULL;
    num_destroy(&radicand);
    num_destroy(&square);
    expr_free(raw_root);
    expr_free(radicand_expr);
    if (!ratio)
        return NULL;

    add_ratio = (expr_is_op(numerator_factor, &ops_add) && num_gt(numerator_factor->b->c, NUM_ZERO)) ||
                (expr_is_op(numerator_factor, &ops_sub) && num_lt(numerator_factor->b->c, NUM_ZERO));
    one = expr_new_const(NUM_ONE);
    inside = add_ratio ? expr_add(one, ratio) : expr_sub(one, ratio);
    expr_free(one);
    expr_free(ratio);
    out = inside ? expr_simplify(inside) : NULL;
    expr_free(inside);
    return out;
}

static expr_t *expr_simplify_flat_quotient_local(expr_t *a, expr_t *b)
{
    number_t c_acc = num_const(NUM_ONE);
    expr_t **terms = NULL;
    expr_t **den_terms = NULL;
    size_t nterms = 0u;
    size_t nden_terms = 0u;
    size_t term_cap = 0u;
    size_t den_cap = 0u;
    int is_zero = 0;
    expr_t *numerator;
    expr_t *denominator;
    expr_t *out;

    collect_quotient_flat(a, 0, &c_acc, &is_zero, &terms, &nterms, &term_cap, &den_terms, &nden_terms, &den_cap);
    collect_quotient_flat(b, 1, &c_acc, &is_zero, &terms, &nterms, &term_cap, &den_terms, &nden_terms, &den_cap);
    expr_free(a);
    expr_free(b);

    if (is_zero) {
        expr_free_node_array(terms, nterms);
        expr_free_node_array(den_terms, nden_terms);
        num_destroy(&c_acc);
        return expr_new_const(NUM_ZERO);
    }

    expr_combine_like_powers(terms, nterms);
    expr_combine_like_powers(den_terms, nden_terms);
    expr_cancel_common_powers(terms, nterms, den_terms, nden_terms);
    for (size_t i = 0u; i < nterms; ++i) {
        for (size_t j = 0u; j < nden_terms; ++j) {
            expr_t *replacement = expr_simplify_radical_ratio_factor_local(terms[i], den_terms[j]);

            if (!replacement)
                continue;
            expr_free(terms[i]);
            expr_free(den_terms[j]);
            terms[i] = replacement;
            den_terms[j] = NULL;
            break;
        }
    }
    for (size_t i = 0u; i < nterms; ++i) {
        expr_t *term = terms[i];

        if (!term || !expr_is_op(term, &ops_pow) || !term->a || !term->b)
            continue;

        for (size_t j = 0u; j < nden_terms; ++j) {
            expr_t *den = den_terms[j];
            expr_t *base;
            expr_t *exponent;
            expr_t *one;
            expr_t *shifted;
            expr_t *replacement;

            if (!den || !expr_struct_eq(term->a, den))
                continue;

            expr_retain(term->a);
            expr_retain(term->b);
            base = term->a;
            exponent = term->b;
            expr_free(term);
            expr_free(den);

            one = expr_new_const(NUM_ONE);
            shifted = expr_sub(exponent, one);
            expr_free(exponent);
            expr_free(one);

            replacement = shifted ? expr_pow_xp(base, shifted) : NULL;
            expr_free(base);
            expr_free(shifted);

            terms[i] = replacement;
            den_terms[j] = NULL;
            break;
        }
    }
    expr_combine_exp_terms(terms, nterms);
    expr_merge_sqrt_terms(terms, nterms);
    expr_merge_sqrt_terms(den_terms, nden_terms);
    expr_merge_coefficient_sqrt_terms(&c_acc, terms, nterms);
    expr_merge_sqrt_quotient_terms(terms, nterms, den_terms, nden_terms);

    expr_simplify_split_small_rational_quotient_coeff_local(&c_acc, nterms, &den_terms, &nden_terms, &den_cap);

    numerator = expr_rebuild_product_chain(c_acc, terms, nterms);
    num_destroy(&c_acc);

    if (nden_terms == 0u) {
        free(den_terms);
        return numerator;
    }

    denominator = expr_rebuild_division_chain(den_terms, nden_terms);
    if (!denominator)
        return numerator;
    out = expr_simplify_try_rational_atan_denominator_local(numerator, denominator);
    if (out) {
        expr_free(numerator);
        expr_free(denominator);
        return out;
    }
    out = expr_div(numerator, denominator);
    expr_free(numerator);
    expr_free(denominator);
    return out;
}

/* ========================================================================= */
/* Unary function simplification                                             */
/* ========================================================================= */

expr_t *expr_simplify_passthrough(const expr_t *expr, expr_t *a, expr_t *b)
{
    if (a)
        expr_free(a);
    if (b)
        expr_free(b);
    expr_retain((expr_t *)expr);
    return (expr_t *)expr;
}

expr_t *expr_simplify_rebuild_binary_operator(const expr_t *expr, expr_t *a, expr_t *b)
{
    if (!expr || !a || !b)
        return expr_simplify_passthrough(expr, a, b);
    return expr_new_binary_internal(expr->ops, a, b);
}

/* Write -k*(u-v) as k*(v-u) in exponential arguments, retaining the magnitude of the scale. */
static expr_t *expr_simplify_reverse_negative_difference_local(const expr_t *expr)
{
    number_t scale = num_new();
    const expr_t *base = NULL;
    expr_t *positive = NULL;
    expr_t *reversed = NULL;
    expr_t *out = NULL;

    if (!expr_match_scaled_expr(expr, &scale, &base) || !num_is_real(scale) || !num_is_finite(scale) ||
        !num_lt(scale, NUM_ZERO) || !expr_is_addsub(base))
        goto cleanup;
    if (expr_is_op(base, &ops_sub)) {
        reversed = expr_sub(base->b, base->a);
    } else if ((positive = expr_simplify_positive_part_if_negative(base->b))) {
        reversed = expr_sub(positive, base->a);
    } else if ((positive = expr_simplify_positive_part_if_negative(base->a))) {
        reversed = expr_sub(positive, base->b);
    }
    if (reversed) {
        number_t magnitude = num_neg(scale);

        if (num_is_one(magnitude)) {
            out = reversed;
            reversed = NULL;
        } else {
            out = expr_mul_num(reversed, &magnitude);
        }
        num_destroy(&magnitude);
    }

cleanup:
    expr_free(reversed);
    expr_free(positive);
    num_destroy(&scale);
    return out;
}

expr_t *expr_simplify_unary_operator(const expr_t *expr, expr_t *a, expr_t *b)
{
    NUM_SCOPE(scope);
    expr_t *branch_inverse;
    expr_t *direct_inverse;
    expr_t *imag_bridge;
    expr_t *lambert_argument;

    (void)b;
    /* Literal real magnitudes are exact; named and symbolic constants retain their identity. */
    if (expr_is_op(expr, &ops_abs) && expr_simplify_is_plain_real_const(a) && num_is_finite(a->c)) {
        expr_t *out = expr_new_const_owned_local(num_abs(a->c));

        expr_free(a);
        return out;
    }
    /* Preserve the exact dilogarithm endpoint values needed by definite integration. */
    if (expr_is_op(expr, &ops_dilog) && expr_simplify_allows_const_identity_fold(a) &&
        (num_is_zero(a->c) || num_eq(a->c, NUM_ONE) || num_eq(a->c, NUM_NEG_ONE))) {
        expr_t *out = NULL;

        if (num_is_zero(a->c)) {
            out = expr_const_zero();
        } else {
            expr_t *pi = expr_new_named_const(NUM_PI, "@pi");
            expr_t *square = pi ? expr_mul(pi, pi) : NULL;

            out = square ? expr_div_long(square, num_eq(a->c, NUM_ONE) ? 6 : -12) : NULL;
            expr_free(square);
            expr_free(pi);
        }
        if (out) {
            expr_free(a);
            return out;
        }
    }
    if (expr_is_exp_expr(expr)) {
        expr_t *positive_scale = expr_simplify_reverse_negative_difference_local(a);

        if (positive_scale) {
            expr_free(a);
            a = positive_scale;
        }
        expr_t *quarter_turn = expr_try_simplify_exp_quarter_turn(a);
        expr_t *lambert_exp;

        if (quarter_turn) {
            expr_free(a);
            return quarter_turn;
        }

        lambert_exp = expr_simplify_try_lambert_exp(a);
        if (lambert_exp) {
            expr_free(a);
            return lambert_exp;
        }
    }

    if (expr_is_op(expr, &ops_lambert_w) || expr_is_op(expr, &ops_lambert_W0)) {
        lambert_argument = expr_simplify_try_lambert_argument(a);
        if (lambert_argument) {
            expr_free(a);
            return lambert_argument;
        }
    }

    direct_inverse = expr_simplify_direct_inverse_pair_from_raw(expr, expr->a, a);
    if (direct_inverse)
        return direct_inverse;

    if (expr_is_op(expr, &ops_atan)) {
        branch_inverse = expr_simplify_atan_tan_sawtooth(a);
        if (branch_inverse)
            return branch_inverse;
    }

    direct_inverse = expr_simplify_direct_inverse_pair(expr, a);
    if (direct_inverse)
        return direct_inverse;

    direct_inverse = expr_simplify_try_vtable_inverse_argument(expr, a);
    if (direct_inverse) {
        expr_free(a);
        return direct_inverse;
    }

    if (expr_is_op(expr, &ops_tan)) {
        expr_t *periodic = expr_try_simplify_tan_period_floor(a);

        if (periodic)
            return periodic;
    }

    if (expr_is_op(expr, &ops_tanh)) {
        const expr_t *positive_argument = NULL;

        if (expr_is_neg(a) && a->a) {
            positive_argument = a->a;
            expr_t *positive_tanh = expr_tanh(positive_argument);
            expr_t *out = positive_tanh ? expr_negate_owned(positive_tanh) : NULL;

            if (out) {
                expr_free(a);
                return out;
            }
        }
    }

    imag_bridge = expr_simplify_try_imag_trig_bridge(expr, a);
    if (imag_bridge)
        return imag_bridge;

    if (expr_is_op(expr, &ops_log10)) {
        expr_t *log10_power = expr_simplify_try_log10_power_of_ten(a);

        if (log10_power)
            return log10_power;
    }

    {
        expr_t *floor_ceil_const = expr_simplify_try_floor_ceil_const(expr, a);

        if (floor_ceil_const)
            return floor_ceil_const;
    }

    {
        expr_t *const_fold = expr_simplify_try_unary_const_fold(expr, a);

        if (const_fold)
            return const_fold;
    }

    {
        expr_t *value_fold = expr_simplify_try_unary_const_value_fold(expr, a);

        if (value_fold)
            return value_fold;
    }

    if (expr_is_op(expr, &ops_sqrt)) {
        expr_t *quotient = expr_simplify_try_sqrt_square_denominator(a);
        if (quotient)
            return quotient;
        expr_t *sqrt_scaled = expr_simplify_try_sqrt_scaled_square_const(a);

        if (sqrt_scaled)
            return sqrt_scaled;
    }

    /* Canonicalise the argument without splitting logarithms or roots, preserving their branches. */
    if (expr_is_op(expr, &ops_log) || expr_is_op(expr, &ops_log10) ||
        expr_is_op(expr, &ops_sqrt) || expr_is_op(expr, &ops_cubrt)) {
        expr_t *reversed = expr_simplify_reverse_negative_difference_local(a);

        if (reversed) {
            expr_t *out = expr->ops->apply_unary(reversed);

            expr_free(reversed);
            expr_free(a);
            return out;
        }
    }

    if (expr->ops->apply_unary && a != expr->a) {
        expr_t *out = expr->ops->apply_unary(a);
        expr_free(a);
        return out;
    }

    expr_free(a);
    expr_retain((expr_t *)expr);
    return (expr_t *)expr;
}

expr_t *expr_simplify_binary_operator(const expr_t *expr, expr_t *a, expr_t *b)
{
    if ((!a || !b) || !expr->ops->apply_binary) {
        return expr_simplify_passthrough(expr, a, b);
    }

    expr_t *out = expr->ops->apply_binary(a, b);
    expr_free(a);
    expr_free(b);
    return out;
}

expr_t *expr_simplify_root_operator(const expr_t *expr, expr_t *a, expr_t *b)
{
    long numerator;
    long denominator;
    long order;
    long order_denominator;
    long root_numerator;
    long root_denominator;

    if (!expr || !a || !b)
        return expr_simplify_passthrough(expr, a, b);

    if (expr_is_unnamed_const(b) && num_get_small_rational(b->c, &order, &order_denominator) &&
        order_denominator == 1L && order > 1L) {
        if (expr_is_unnamed_const(a) && num_get_small_rational(a->c, &numerator, &denominator) && numerator >= 0L &&
            denominator > 0L && expr_long_perfect_nth_root_local(numerator, (unsigned long)order, &root_numerator) &&
            expr_long_perfect_nth_root_local(denominator, (unsigned long)order, &root_denominator) &&
            root_denominator != 0L) {
            number_t root_numerator_value = num_create_from_long(root_numerator);
            number_t root_denominator_value = num_create_from_long(root_denominator);
            number_t value = num_div(root_numerator_value, root_denominator_value);
            expr_t *out = expr_new_const_owned_local(value);

            num_destroy(&value);
            num_destroy(&root_denominator_value);
            num_destroy(&root_numerator_value);
            expr_free(a);
            expr_free(b);
            return out;
        }

        if (order == 2L) {
            expr_t *out = expr_sqrt(a);

            expr_free(a);
            expr_free(b);
            return out;
        }
        if (order == 3L) {
            expr_t *out = expr_cubrt(a);

            expr_free(a);
            expr_free(b);
            return out;
        }
    }

    return expr_simplify_binary_operator(expr, a, b);
}

/* ========================================================================= */
/* Per-operation simplifiers                                                 */
/* ========================================================================= */

expr_t *expr_simplify_neg_operator(const expr_t *expr, expr_t *a, expr_t *b)
{
    NUM_SCOPE(scope);
    (void)expr;
    (void)b;
    {
        expr_t *positive = expr_simplify_positive_part_if_negative(a);

        if (positive) {
            expr_free(a);
            return positive;
        }
    }
    /* neg(c) -> -c, but only for plain numeric literals. Named constants
     * and numeric-expression constants must keep their symbolic identity. */
    if (expr_simplify_is_plain_real_const(a) && !a->binding_expr) {
        number_t c = num_neg(a->c);
        expr_t *out = expr_new_const_owned_local(c);

        expr_free(a);
        return out;
    }
    expr_t *r = expr_neg(a);
    expr_free(a);
    return r;
}

/* --- */

static expr_t *expr_try_simplify_log_const_difference_local(expr_t *a, expr_t *b)
{
    number_t left = NUM_ZERO;
    number_t right = NUM_ZERO;
    number_t quotient = NUM_ZERO;
    expr_t *quotient_expr;
    expr_t *raw_log;
    expr_t *out;
    string_t *left_text = NULL;
    string_t *right_text = NULL;

    if (!expr_is_op(a, &ops_log) || !expr_is_op(b, &ops_log))
        return NULL;

    if (!expr_simplify_try_get_plain_real_const(a->a, &left))
        return NULL;
    if (!num_gt(left, NUM_ZERO)) {
        num_destroy(&left);
        return NULL;
    }

    if (!expr_simplify_try_get_plain_real_const(b->a, &right)) {
        num_destroy(&left);
        return NULL;
    }
    if (!num_gt(right, NUM_ZERO)) {
        num_destroy(&right);
        num_destroy(&left);
        return NULL;
    }

    quotient = num_div(left, right);
    if (!num_is_finite(quotient) || !num_gt(quotient, NUM_ZERO)) {
        num_destroy(&right);
        num_destroy(&left);
        num_destroy(&quotient);
        return NULL;
    }

    quotient_expr = expr_new_const_owned_local(quotient);
    if (quotient_expr && !num_is_integer(quotient) && num_is_integer(left) && num_is_integer(right)) {
        left_text = num_to_string(left);
        right_text = num_to_string(right);
        if (left_text && right_text) {
            quotient_expr->binding_expr =
                expr_binding_expr_new_div(expr_binding_expr_new_number_text(string_c_str(left_text)),
                                          expr_binding_expr_new_number_text(string_c_str(right_text)));
        }
    }
    string_free(right_text);
    string_free(left_text);
    num_destroy(&right);
    num_destroy(&left);
    num_destroy(&quotient);
    raw_log = expr_log(quotient_expr);
    expr_free(quotient_expr);
    out = expr_simplify(raw_log);
    expr_free(raw_log);
    return out;
}

static int expr_simplify_exact_sqrt_radicand_local(const expr_t *expr, number_t *radicand_out)
{
    if (expr_is_sqrt_expr(expr) && expr->a && expr_simplify_is_plain_real_const(expr->a)) {
        num_destroy(radicand_out);
        *radicand_out = num_clone(expr->a->c);
        return 1;
    }

    if (expr_is_unnamed_const(expr) && expr->binding_expr && expr->binding_expr->kind == EXPR_BINDING_EXPR_UNARY_OP &&
        expr->binding_expr->u.unary_op.ops == &ops_sqrt) {
        expr_t *radicand = expr_binding_expr_eval_expr(expr->binding_expr->u.unary_op.child);
        int matched = radicand && expr_simplify_is_plain_real_const(radicand);

        if (matched) {
            num_destroy(radicand_out);
            *radicand_out = num_clone(radicand->c);
        }
        expr_free(radicand);
        return matched;
    }

    return 0;
}

static int expr_simplify_atan_const_over_sqrt_local(const expr_t *expr, number_t *numerator_out, number_t *radicand_out)
{
    const expr_t *arg;
    expr_t *numerator = NULL;
    expr_t *root = NULL;
    int matched = 0;

    if (!expr_is_op(expr, &ops_atan) || !expr->a)
        return 0;
    arg = expr->a;

    if (expr_simplify_is_plain_real_const(arg)) {
        num_destroy(numerator_out);
        *numerator_out = num_clone(arg->c);
        num_destroy(radicand_out);
        *radicand_out = num_const(NUM_ONE);
        return 1;
    } else if (expr_is_div(arg)) {
        numerator = expr_retain_expr(arg->a);
        root = expr_retain_expr(arg->b);
    } else if (expr_is_unnamed_const(arg) && arg->binding_expr && arg->binding_expr->kind == EXPR_BINDING_EXPR_DIV) {
        numerator = expr_binding_expr_eval_expr(arg->binding_expr->u.binary.left);
        root = expr_binding_expr_eval_expr(arg->binding_expr->u.binary.right);
    }

    if (numerator && root && expr_simplify_is_plain_real_const(numerator) &&
        expr_simplify_exact_sqrt_radicand_local(root, radicand_out)) {
        num_destroy(numerator_out);
        *numerator_out = num_clone(numerator->c);
        matched = 1;
    }

    expr_free(root);
    expr_free(numerator);
    return matched;
}

static expr_t *expr_try_simplify_atan_const_difference_local(expr_t *a, expr_t *b)
{
    NUM_SCOPE(scope);
    number_t left_numerator = num_new();
    number_t right_numerator = num_new();
    number_t left_radicand = num_new();
    number_t right_radicand = num_new();
    number_t product = num_new();
    number_t denominator = num_new();
    number_t difference = num_new();
    number_t abs_difference = num_new();
    number_t coefficient = num_new();
    expr_t *root = NULL;
    expr_t *radicand = NULL;
    expr_t *coefficient_denominator = NULL;
    expr_t *argument = NULL;
    expr_t *atan_argument = NULL;
    expr_t *out = NULL;

    if (!expr_simplify_atan_const_over_sqrt_local(a, &left_numerator, &left_radicand) ||
        !expr_simplify_atan_const_over_sqrt_local(b, &right_numerator, &right_radicand) ||
        !num_eq(left_radicand, right_radicand))
        goto cleanup;

    num_destroy(&product);
    product = num_mul(left_numerator, right_numerator);
    num_destroy(&denominator);
    denominator = num_add(left_radicand, product);
    if (!num_gt(denominator, NUM_ZERO))
        goto cleanup;

    num_destroy(&difference);
    difference = num_sub(left_numerator, right_numerator);
    if (num_is_zero(difference)) {
        out = expr_new_const(NUM_ZERO);
        goto cleanup;
    }

    num_destroy(&abs_difference);
    abs_difference = num_abs(difference);
    num_destroy(&coefficient);
    coefficient = num_div(abs_difference, denominator);
    if (num_is_one(left_radicand)) {
        argument = expr_new_const_owned_local(coefficient);
    } else {
        radicand = expr_new_const(left_radicand);
        root = radicand ? expr_sqrt(radicand) : NULL;
    }
    if (root && !argument) {
        long numerator_value;
        long denominator_value;

        if (expr_number_small_rational_local(coefficient, &numerator_value, &denominator_value) &&
            numerator_value == 1L && denominator_value > 1L) {
            coefficient_denominator = expr_new_const(num_create_from_long(denominator_value));
            argument = coefficient_denominator ? expr_div(root, coefficient_denominator) : NULL;
        } else {
            argument = expr_make_scaled(coefficient, root);
            root = NULL;
        }
    }
    atan_argument = argument ? expr_atan(argument) : NULL;
    out = atan_argument && num_lt(difference, NUM_ZERO) ? expr_neg(atan_argument) : expr_retain_expr(atan_argument);

cleanup:
    expr_free(atan_argument);
    expr_free(argument);
    expr_free(coefficient_denominator);
    expr_free(root);
    expr_free(radicand);
    num_destroy(&coefficient);
    num_destroy(&abs_difference);
    num_destroy(&difference);
    num_destroy(&denominator);
    num_destroy(&product);
    num_destroy(&right_radicand);
    num_destroy(&left_radicand);
    num_destroy(&right_numerator);
    num_destroy(&left_numerator);
    return out;
}

static int expr_combine_atan_difference_addends_local(addend_t *terms, size_t n)
{
    int combined_any = 0;

    for (size_t i = 0; i < n; ++i) {
        if (!terms[i].base || num_is_zero(terms[i].coeff))
            continue;
        for (size_t j = i + 1; j < n; ++j) {
            number_t neg_j;
            expr_t *combined;
            number_t combined_coeff;

            if (!terms[j].base || num_is_zero(terms[j].coeff))
                continue;
            neg_j = num_neg(terms[j].coeff);
            if (!num_eq(terms[i].coeff, neg_j)) {
                num_destroy(&neg_j);
                continue;
            }
            num_destroy(&neg_j);

            if (num_gt(terms[i].coeff, NUM_ZERO)) {
                combined = expr_try_simplify_atan_const_difference_local(terms[i].base, terms[j].base);
                combined_coeff = num_clone(terms[i].coeff);
            } else {
                combined = expr_try_simplify_atan_const_difference_local(terms[j].base, terms[i].base);
                combined_coeff = num_clone(terms[j].coeff);
            }
            if (!combined) {
                num_destroy(&combined_coeff);
                continue;
            }

            if (expr_is_op(combined, &ops_neg)) {
                expr_t *positive = expr_retain_expr(combined->a);
                number_t negative_coeff = num_neg(combined_coeff);

                expr_free(combined);
                num_destroy(&combined_coeff);
                combined = positive;
                combined_coeff = negative_coeff;
            }

            expr_free(terms[i].base);
            terms[i].base = combined;
            num_destroy(&terms[i].coeff);
            terms[i].coeff = combined_coeff;
            num_destroy(&terms[j].coeff);
            terms[j].coeff = num_const(NUM_ZERO);
            combined_any = 1;
            break;
        }
    }
    return combined_any;
}

static expr_t *expr_try_simplify_atan_const_sum_local(const expr_t *a, const expr_t *b)
{
    NUM_SCOPE(scope);
    number_t left = num_new();
    number_t right = num_new();
    number_t left_radicand = num_new();
    number_t right_radicand = num_new();
    number_t sum = num_new();
    number_t product = num_new();
    number_t denominator = num_new();
    expr_t *out = NULL;

    if (!expr_simplify_atan_const_over_sqrt_local(a, &left, &left_radicand) ||
        !expr_simplify_atan_const_over_sqrt_local(b, &right, &right_radicand) ||
        !num_is_one(left_radicand) || !num_is_one(right_radicand) ||
        !num_gt(left, NUM_ZERO) || !num_gt(right, NUM_ZERO))
        goto cleanup;

    num_destroy(&sum);
    sum = num_add(left, right);
    num_destroy(&product);
    product = num_mul(left, right);
    num_destroy(&denominator);
    denominator = num_sub(NUM_ONE, product);
    if (num_gt(denominator, NUM_ZERO) && num_eq(sum, denominator)) {
        expr_t *pi = expr_new_named_const(NUM_PI, "@pi");

        out = pi ? expr_div_long(pi, 4L) : NULL;
        expr_free(pi);
    }

cleanup:
    num_destroy(&denominator);
    num_destroy(&product);
    num_destroy(&sum);
    num_destroy(&right_radicand);
    num_destroy(&left_radicand);
    num_destroy(&right);
    num_destroy(&left);
    return out;
}

static int expr_combine_atan_sum_addends_local(addend_t *terms, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        if (!terms[i].base || num_is_zero(terms[i].coeff))
            continue;
        for (size_t j = i + 1; j < n; ++j) {
            expr_t *combined;

            if (!terms[j].base || num_is_zero(terms[j].coeff) ||
                !num_eq(terms[i].coeff, terms[j].coeff))
                continue;
            combined = expr_try_simplify_atan_const_sum_local(terms[i].base, terms[j].base);
            if (!combined)
                continue;

            expr_free(terms[i].base);
            terms[i].base = combined;
            num_destroy(&terms[j].coeff);
            terms[j].coeff = num_const(NUM_ZERO);
            return 1;
        }
    }
    return 0;
}

static int expr_combine_log_difference_addends_local(addend_t *terms, size_t n)
{
    int combined_any = 0;

    for (size_t i = 0; i < n; ++i) {
        if (!terms[i].base || num_is_zero(terms[i].coeff))
            continue;
        for (size_t j = i + 1; j < n; ++j) {
            number_t neg_j;
            expr_t *combined;
            number_t combined_coeff;

            if (!terms[j].base || num_is_zero(terms[j].coeff))
                continue;
            neg_j = num_neg(terms[j].coeff);
            if (!num_eq(terms[i].coeff, neg_j)) {
                num_destroy(&neg_j);
                continue;
            }
            num_destroy(&neg_j);

            if (num_gt(terms[i].coeff, NUM_ZERO)) {
                combined = expr_try_simplify_log_const_difference_local(terms[i].base, terms[j].base);
                combined_coeff = num_clone(terms[i].coeff);
            } else {
                combined = expr_try_simplify_log_const_difference_local(terms[j].base, terms[i].base);
                combined_coeff = num_clone(terms[j].coeff);
            }
            if (!combined) {
                num_destroy(&combined_coeff);
                continue;
            }

            expr_free(terms[i].base);
            terms[i].base = combined;
            num_destroy(&terms[i].coeff);
            terms[i].coeff = combined_coeff;
            num_destroy(&terms[j].coeff);
            terms[j].coeff = num_const(NUM_ZERO);
            combined_any = 1;
            break;
        }
    }
    return combined_any;
}

static int expr_contains_atan_local(const expr_t *expr)
{
    return expr &&
           (expr_is_op(expr, &ops_atan) || expr_contains_atan_local(expr->a) || expr_contains_atan_local(expr->b));
}

static int expr_addends_contain_constant_atan_local(const addend_t *terms, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        if (terms[i].base && !expr_contains_var_local(terms[i].base) && expr_contains_atan_local(terms[i].base))
            return 1;
    }
    return 0;
}

static bool expr_contains_arbitrary_function_local(const expr_t *expr)
{
    return expr && (expr_is_arbitrary_function(expr) || expr_contains_arbitrary_function_local(expr->a) ||
                    expr_contains_arbitrary_function_local(expr->b));
}

expr_t *expr_simplify_add_sub_operator(const expr_t *expr, expr_t *a, expr_t *b)
{
    NUM_SCOPE(scope);
    number_t c_const = num_const(NUM_ZERO);
    number_t common_coeff = num_const(NUM_ONE);
    addend_t *terms = NULL;
    size_t n = 0, cap = 0;
    int combined_atan_difference = 0;
    expr_t *folded_numeric = expr_try_fold_numeric_arithmetic_local(expr, a, b);

    if (folded_numeric) {
        expr_free(a);
        expr_free(b);
        num_destroy(&c_const);
        num_destroy(&common_coeff);
        return folded_numeric;
    }

    if (expr_polynomial_is_zero_deg4(expr)) {
        expr_free(a);
        expr_free(b);
        num_destroy(&c_const);
        num_destroy(&common_coeff);
        return expr_new_const(NUM_ZERO);
    }

    if (expr_is_op(expr, &ops_add)) {
        expr_t *euler_exp = expr_simplify_try_euler_sum_exp_local(a, b);

        if (euler_exp) {
            expr_free(a);
            expr_free(b);
            num_destroy(&c_const);
            num_destroy(&common_coeff);
            return euler_exp;
        }

        expr_t *trig_weighted_sum = expr_simplify_try_trig_weighted_sum(a, b);

        if (trig_weighted_sum) {
            expr_free(a);
            expr_free(b);
            num_destroy(&c_const);
            num_destroy(&common_coeff);
            return trig_weighted_sum;
        }
        expr_t *basic_sum = expr_simplify_try_basic_sum(a, b);

        if (basic_sum) {
            expr_free(a);
            expr_free(b);
            num_destroy(&c_const);
            num_destroy(&common_coeff);
            return basic_sum;
        }
    }

    if (expr_is_op(expr, &ops_sub)) {
        expr_t *atan_difference = expr_try_simplify_atan_const_difference_local(a, b);

        if (atan_difference) {
            expr_free(a);
            expr_free(b);
            num_destroy(&c_const);
            num_destroy(&common_coeff);
            return atan_difference;
        }
    }

    if (expr_is_op(expr, &ops_sub)) {
        expr_t *log_difference = expr_try_simplify_log_const_difference_local(a, b);

        if (log_difference) {
            expr_free(a);
            expr_free(b);
            num_destroy(&c_const);
            num_destroy(&common_coeff);
            return log_difference;
        }
    }
    if (expr_is_op(expr, &ops_add)) {
        expr_t *log_difference = NULL;

        if (expr_is_op(a, &ops_neg))
            log_difference = expr_try_simplify_log_const_difference_local(b, a->a);
        else if (expr_is_op(b, &ops_neg))
            log_difference = expr_try_simplify_log_const_difference_local(a, b->a);

        if (log_difference) {
            expr_free(a);
            expr_free(b);
            num_destroy(&c_const);
            num_destroy(&common_coeff);
            return log_difference;
        }
    }

    expr_collect_addends(a, NUM_ONE, &c_const, &terms, &n, &cap);
    expr_free(a);
    expr_collect_addends(b, expr_is_op(expr, &ops_sub) ? NUM_NEG_ONE : NUM_ONE, &c_const, &terms, &n, &cap);
    expr_free(b);

    expr_combine_atan_sum_addends_local(terms, n);
    combined_atan_difference = expr_combine_atan_difference_addends_local(terms, n);
    expr_combine_log_difference_addends_local(terms, n);
    expr_combine_common_denominator_addends(terms, n);
    expr_combine_trig_pythagorean_addends(terms, n);
    expr_sort_addends(terms, n);
    /* Keep arbitrary-function families additive instead of introducing an outer numerical factor. */
    bool has_arbitrary_function = false;

    for (size_t i = 0u; !has_arbitrary_function && i < n; ++i)
        has_arbitrary_function = !num_is_zero(terms[i].coeff) && expr_contains_arbitrary_function_local(terms[i].base);
    if (!has_arbitrary_function) {
        expr_extract_common_addend_coeff(terms, n, c_const, &common_coeff);
        if (num_is_one(common_coeff) && !combined_atan_difference && !expr_addends_contain_constant_atan_local(terms, n))
            expr_try_common_abs_coeff_local(terms, n, c_const, &common_coeff);
    }

    expr_t *identity = expr_try_trig_pythagorean_identity(terms, n, c_const, common_coeff);

    if (identity) {
        for (size_t i = 0; i < n; ++i) {
            expr_free(terms[i].base);
            num_destroy(&terms[i].coeff);
        }
        free(terms);
        num_destroy(&c_const);
        num_destroy(&common_coeff);
        return identity;
    }
    number_t scaled_const = num_div(c_const, common_coeff);

    /* find the leading non-cancelled symbolic term */
    int leading_neg = 0;
    for (size_t i = 0; i < n; ++i) {
        if (!num_is_zero(terms[i].coeff)) {
            leading_neg = num_lt(terms[i].coeff, NUM_ZERO);
            break;
        }
    }

    expr_t *cur = NULL;

    /* emit a positive constant before any leading negative symbolic term so
     * the expression reads "1 - tanh²(x)" rather than "-tanh²(x) + 1" */
    int const_emitted = 0;
    if (!num_is_zero(scaled_const) && num_gt(scaled_const, NUM_ZERO) && leading_neg) {
        cur = expr_new_const(scaled_const);
        const_emitted = 1;
    }

    size_t preferred_positive = n;
    if (!const_emitted && leading_neg) {
        for (size_t i = 0; i < n; ++i) {
            if (!num_is_zero(terms[i].coeff) && num_gt(terms[i].coeff, NUM_ZERO)) {
                preferred_positive = i;
                break;
            }
        }
    }

    if (preferred_positive < n) {
        number_t scaled_coeff = num_div(terms[preferred_positive].coeff, common_coeff);
        cur = expr_make_scaled(scaled_coeff, terms[preferred_positive].base);
        num_destroy(&terms[preferred_positive].coeff);
    }

    for (size_t i = 0; i < n; ++i) {
        if (i == preferred_positive)
            continue;
        if (num_is_zero(terms[i].coeff)) {
            expr_free(terms[i].base);
            num_destroy(&terms[i].coeff);
            continue;
        }
        number_t scaled_coeff = num_div(terms[i].coeff, common_coeff);
        expr_t *term = expr_make_scaled(scaled_coeff, terms[i].base);

        num_destroy(&terms[i].coeff);
        if (!cur)
            cur = term;
        else {
            expr_t *tmp = expr_add(cur, term);
            expr_free(cur);
            expr_free(term);
            cur = tmp;
        }
    }
    free(terms);

    if (!const_emitted && !num_is_zero(scaled_const)) {
        expr_t *cterm = expr_new_const(scaled_const);
        if (!cur)
            cur = cterm;
        else {
            expr_t *tmp = expr_add(cur, cterm);
            expr_free(cur);
            expr_free(cterm);
            cur = tmp;
        }
    }

    if (!cur)
        cur = expr_new_const(NUM_ZERO);

    if (!const_emitted && num_is_zero(scaled_const) && !expr_sum_has_explicit_cartesian_split_local(cur)) {
        expr_t *factored = expr_try_factor_common_symbolic_product_local(cur);

        if (factored) {
            expr_free(cur);
            cur = factored;
        }
    }

    if (!num_is_one(common_coeff)) {
        expr_t *scaled = expr_make_scaled(common_coeff, cur);

        cur = scaled;
    }

    num_destroy(&scaled_const);
    num_destroy(&c_const);
    num_destroy(&common_coeff);

    return cur;
}

/* --- */

static bool expr_simplify_match_square_local(const expr_t *expr, const expr_t **base_out)
{
    if (!expr || !base_out)
        return false;

    if (expr_is_pow_d_expr(expr) && expr->a && num_eq(expr->c, NUM_TWO)) {
        *base_out = expr->a;
        return true;
    }

    if (expr_is_op(expr, &ops_pow) && expr->a && expr->b && expr_simplify_is_plain_real_const(expr->b) &&
        num_eq(expr->b->c, NUM_TWO)) {
        *base_out = expr->a;
        return true;
    }

    return false;
}

/* v²((u/v)² + 1) = u² + v².  This form occurs naturally when
 * differentiating atan(u/v); expanding the right-hand side also exposes
 * the polynomial simplifications needed for a compact final derivative. */
static expr_t *expr_simplify_try_squared_quotient_sum_product_local(const expr_t *square_factor,
                                                                    const expr_t *sum_factor)
{
    const expr_t *denominator = NULL;
    const expr_t *quotient_square = NULL;
    const expr_t *quotient = NULL;
    const expr_t *var = NULL;
    number_t *polynomial = NULL;
    expr_t *numerator_squared = NULL;
    expr_t *denominator_squared = NULL;
    expr_t *sum = NULL;
    expr_t *expanded = NULL;

    if (!expr_simplify_match_square_local(square_factor, &denominator) || !expr_is_op(sum_factor, &ops_add))
        return NULL;

    if (expr_simplify_is_simplifiable_const(sum_factor->a) && expr_const_is_one(sum_factor->a)) {
        quotient_square = sum_factor->b;
    } else if (expr_simplify_is_simplifiable_const(sum_factor->b) && expr_const_is_one(sum_factor->b)) {
        quotient_square = sum_factor->a;
    } else {
        return NULL;
    }

    if (!expr_simplify_match_square_local(quotient_square, &quotient) || !expr_is_div(quotient) ||
        !expr_struct_eq(quotient->b, denominator))
        return NULL;

    numerator_squared = expr_mul_simplify_owned(expr_clone(quotient->a), expr_clone(quotient->a));
    denominator_squared = expr_mul_simplify_owned(expr_clone(denominator), expr_clone(denominator));
    sum = (numerator_squared && denominator_squared) ? expr_add(numerator_squared, denominator_squared) : NULL;
    if (sum && expr_collect_single_var(sum, &var) && var) {
        polynomial = expr_simplify_number_array_alloc_local(9u);
        if (polynomial && expr_simplify_collect_poly_local(sum, var, polynomial, 9u))
            expanded = expr_simplify_build_flat_poly_local(var, polynomial, 9u);
    }

    expr_simplify_number_array_free_local(polynomial, 9u);
    expr_free(sum);
    expr_free(denominator_squared);
    expr_free(numerator_squared);
    return expanded;
}

expr_t *expr_simplify_mul_operator(const expr_t *expr, expr_t *a, expr_t *b)
{
    NUM_SCOPE(scope);
    expr_t **terms = NULL;
    expr_t **den_terms = NULL;
    size_t nterms = 0, term_cap = 0;
    size_t nden_terms = 0, den_cap = 0;
    number_t c_acc = num_const(NUM_ONE);
    int is_zero = 0;
    expr_t *expanded;
    expr_t *numerator;
    expr_t *denominator;
    expr_t *division;

    {
        expr_t *folded_numeric = expr_try_fold_numeric_arithmetic_local(expr, a, b);

        if (folded_numeric) {
            expr_free(a);
            expr_free(b);
            num_destroy(&c_acc);
            return folded_numeric;
        }
    }

    if (expr_is_exact_zero_node_local(a) || expr_is_exact_zero_node_local(b)) {
        expr_free(a);
        expr_free(b);
        return expr_new_const(NUM_ZERO);
    }
    if (expr_simplify_is_simplifiable_const(a) && expr_const_is_one(a)) {
        expr_free(a);
        return b;
    }
    if (expr_simplify_is_simplifiable_const(b) && expr_const_is_one(b)) {
        expr_free(b);
        return a;
    }
    if (expr_simplify_is_simplifiable_const(a) && expr_const_is_minus_one(a)) {
        expr_t *out = expr_neg(b);

        expr_free(a);
        expr_free(b);
        return out;
    }
    if (expr_simplify_is_simplifiable_const(b) && expr_const_is_minus_one(b)) {
        expr_t *out = expr_neg(a);

        expr_free(a);
        expr_free(b);
        return out;
    }

    {
        expr_t *quotient_sum = expr_simplify_try_squared_quotient_sum_product_local(a, b);

        if (!quotient_sum)
            quotient_sum = expr_simplify_try_squared_quotient_sum_product_local(b, a);
        if (quotient_sum) {
            expr_free(a);
            expr_free(b);
            return quotient_sum;
        }
    }

    {
        expr_t *basic_product = expr_simplify_try_basic_product(a, b);

        if (basic_product) {
            expr_free(a);
            expr_free(b);
            return basic_product;
        }
    }

    {
        expr_t *const_over_e = expr_simplify_try_const_over_e_local(a, b);

        if (const_over_e)
            return const_over_e;
    }

    {
        expr_t *i_unit_product = expr_simplify_try_i_unit_product(a, b);

        if (i_unit_product) {
            expr_free(a);
            expr_free(b);
            return i_unit_product;
        }
    }

    {
        expr_t *lambert_identity = expr_simplify_try_lambert_product(a, b);

        if (lambert_identity) {
            expr_free(a);
            expr_free(b);
            return lambert_identity;
        }
    }

    {
        expr_t *trig_identity = expr_simplify_try_trig_product(a, b);

        if (trig_identity) {
            expr_free(a);
            expr_free(b);
            return trig_identity;
        }
    }

    if (expr_is_div(a) && expr_struct_eq(a->b, b)) {
        expr_t *out;

        expr_retain(a->a);
        out = a->a;
        expr_free(a);
        expr_free(b);
        return out;
    }

    if (expr_is_div(b) && expr_struct_eq(b->b, a)) {
        expr_t *out;

        expr_retain(b->a);
        out = b->a;
        expr_free(a);
        expr_free(b);
        return out;
    }

    collect_mul_flat(a, &c_acc, &is_zero, &terms, &nterms, &term_cap);
    collect_mul_flat(b, &c_acc, &is_zero, &terms, &nterms, &term_cap);
    expr_free(a);
    expr_free(b);

    if (is_zero) {
        expr_free_node_array(terms, nterms);
        num_destroy(&c_acc);
        return expr_new_const(NUM_ZERO);
    }

    expr_split_division_terms(&c_acc, &is_zero, terms, nterms, &den_terms, &nden_terms, &den_cap);

    if (is_zero) {
        expr_free_node_array(terms, nterms);
        expr_free_node_array(den_terms, nden_terms);
        num_destroy(&c_acc);
        return expr_new_const(NUM_ZERO);
    }

    expr_combine_like_powers(den_terms, nden_terms);
    expr_combine_like_powers(terms, nterms);
    expr_cancel_common_powers(terms, nterms, den_terms, nden_terms);
    expr_combine_exp_terms(terms, nterms);
    expr_merge_sqrt_terms(terms, nterms);
    expr_merge_sqrt_terms(den_terms, nden_terms);
    expr_merge_coefficient_sqrt_terms(&c_acc, terms, nterms);
    expr_merge_sqrt_quotient_terms(terms, nterms, den_terms, nden_terms);

    expanded = expr_try_expand_shallow_product(c_acc, terms, nterms, den_terms, nden_terms);
    if (expanded) {
        num_destroy(&c_acc);
        return expanded;
    }

    numerator = expr_rebuild_product_chain(c_acc, terms, nterms);
    num_destroy(&c_acc);
    if (nden_terms == 0) {
        free(den_terms);
        return numerator;
    }

    denominator = expr_rebuild_division_chain(den_terms, nden_terms);
    if (!denominator)
        return numerator;
    division = expr_div(numerator, denominator);
    expr_free(numerator);
    expr_free(denominator);
    numerator = expr_simplify(division);
    expr_free(division);
    return numerator;
}

/* --- */

static expr_t *expr_simplify_try_reciprocal_unary(expr_t *numerator, expr_t *denominator)
{
    const expr_ops_t *replacement_ops;

    if (!expr_simplify_is_simplifiable_const(numerator) || !expr_const_is_one(numerator) || !denominator ||
        !denominator->ops || !denominator->a)
        return NULL;

    replacement_ops = expr_ops_reciprocal_unary(denominator->ops);
    if (replacement_ops && replacement_ops->apply_unary) {
        expr_t *arg = denominator->a;
        expr_t *out;

        expr_retain(arg);
        out = replacement_ops->apply_unary(arg);
        expr_free(arg);
        expr_free(numerator);
        expr_free(denominator);
        return out;
    }

    return NULL;
}

static expr_t *expr_simplify_try_reciprocal_unary_power(expr_t *numerator, expr_t *denominator)
{
    const expr_t *base = NULL;
    const expr_ops_t *replacement_ops = NULL;
    number_t exponent = num_new();
    bool matched_power = false;
    expr_t *arg = NULL;
    expr_t *replacement = NULL;
    expr_t *out = NULL;

    if (!expr_simplify_is_simplifiable_const(numerator) || !expr_const_is_one(numerator) || !denominator ||
        !denominator->ops) {
        goto cleanup;
    }

    if (expr_is_pow_d_expr(denominator) && denominator->a) {
        base = denominator->a;
        num_destroy(&exponent);
        exponent = num_clone(denominator->c);
        matched_power = true;
    } else if (expr_is_op(denominator, &ops_pow) && denominator->a && denominator->b &&
               expr_simplify_is_plain_real_const(denominator->b)) {
        base = denominator->a;
        num_destroy(&exponent);
        exponent = num_clone(denominator->b->c);
        matched_power = true;
    }

    if (!matched_power || !num_is_real(exponent) || !num_is_integer(exponent) || !num_gt(exponent, NUM_ZERO) || !base ||
        !base->ops || !base->a) {
        goto cleanup;
    }

    replacement_ops = expr_ops_reciprocal_unary(base->ops);
    if (!replacement_ops || !replacement_ops->apply_unary)
        goto cleanup;

    expr_retain(base->a);
    arg = base->a;
    replacement = replacement_ops->apply_unary(arg);
    out = replacement ? expr_make_pow_like_owned_local(replacement, exponent) : NULL;
    replacement = NULL;
    if (out) {
        expr_free(numerator);
        expr_free(denominator);
    }

cleanup:
    expr_free(replacement);
    expr_free(arg);
    num_destroy(&exponent);
    return out;
}

static bool expr_simplify_is_exp_minus_one_local(const expr_t *expr)
{
    return expr && expr_is_exp_expr(expr) && expr->a && expr_simplify_is_simplifiable_const(expr->a) &&
           expr_const_is_minus_one(expr->a);
}

static expr_t *expr_simplify_try_const_over_e_local(expr_t *a, expr_t *b)
{
    expr_t *coeff = NULL;
    expr_t *e_const = NULL;
    expr_t *out = NULL;

    if (expr_simplify_is_plain_real_const(a) && expr_simplify_is_exp_minus_one_local(b)) {
        expr_retain(a);
        coeff = a;
    } else if (expr_simplify_is_plain_real_const(b) && expr_simplify_is_exp_minus_one_local(a)) {
        expr_retain(b);
        coeff = b;
    } else {
        return NULL;
    }

    e_const = expr_new_named_const(NUM_E, "e");
    out = e_const ? expr_div(coeff, e_const) : NULL;
    expr_free(e_const);
    expr_free(coeff);
    if (!out)
        return NULL;

    expr_free(a);
    expr_free(b);
    return out;
}

static void expr_simplify_zero_number_array_local(number_t *values, size_t n)
{
    for (size_t i = 0u; i < n; ++i)
        values[i] = num_new();
}

static void expr_simplify_reset_number_array_local(number_t *values, size_t n)
{
    for (size_t i = 0u; i < n; ++i) {
        num_destroy(&values[i]);
        values[i] = num_new();
    }
}

static void expr_simplify_clear_number_array_local(number_t *values, size_t n)
{
    for (size_t i = 0u; i < n; ++i)
        num_destroy(&values[i]);
}

static void expr_simplify_copy_number_array_local(number_t *dst, const number_t *src, size_t n)
{
    for (size_t i = 0u; i < n; ++i) {
        num_destroy(&dst[i]);
        dst[i] = num_clone(src[i]);
    }
}

static number_t *expr_simplify_number_array_alloc_local(size_t n)
{
    number_t *values = calloc(n, sizeof(*values));

    if (!values)
        return NULL;
    expr_simplify_zero_number_array_local(values, n);
    return values;
}

static void expr_simplify_number_array_free_local(number_t *values, size_t n)
{
    if (!values)
        return;
    expr_simplify_clear_number_array_local(values, n);
    free(values);
}

static bool expr_simplify_poly_mul_local(const number_t *left, const number_t *right, number_t *out, size_t n)
{
    size_t product_count = 2u * n - 1u;
    number_t *product = NULL;
    bool fits = true;

    if (n == 0u || n > 65u)
        return false;

    product = expr_simplify_number_array_alloc_local(product_count);
    if (!product)
        return false;
    for (size_t i = 0u; i < n; ++i) {
        for (size_t j = 0u; j < n; ++j) {
            number_t term = num_mul(left[i], right[j]);
            number_t sum = num_add(product[i + j], term);

            num_destroy(&product[i + j]);
            product[i + j] = sum;
            num_destroy(&term);
        }
    }

    for (size_t i = n; i < product_count; ++i) {
        if (!num_is_zero(product[i])) {
            fits = false;
            break;
        }
    }
    if (fits)
        expr_simplify_copy_number_array_local(out, product, n);
    expr_simplify_number_array_free_local(product, product_count);
    return fits;
}

static long expr_simplify_poly_exponent_local(number_t value, size_t n)
{
    if (!num_is_real(value) || !num_is_integer(value))
        return -1L;

    for (long exponent = 0L; exponent < (long)n; ++exponent) {
        number_t candidate = num_create_from_long(exponent);
        bool equal = num_eq(value, candidate);

        num_destroy(&candidate);
        if (equal)
            return exponent;
    }
    return -1L;
}

/* Exact polynomial arithmetic may capture an ordinary integral point without changing its value.
 * Named irrational sources retain their algebra even when coarse rounding happens to produce an integer. */
static bool expr_simplify_exact_polynomial_constant_local(const expr_t *expr, number_t *out)
{
    number_t value = num_new();
    if (!expr_match_const_value(expr, &value))
        return false;
    if (!num_is_exact(value)) {
        if (!num_is_real(value) || !num_is_finite(value) || !num_is_integer(value) || num_constant_name(value)) {
            num_destroy(&value);
            return false;
        }
        double small = num_to_double(value);
        if (!isfinite(small) || small < (double)LONG_MIN || small >= -(double)LONG_MIN) {
            num_destroy(&value);
            return false;
        }
        number_t integer = num_create_from_long((long)small);
        if (!num_eq(value, integer)) {
            num_destroy(&integer);
            num_destroy(&value);
            return false;
        }
        num_destroy(&value);
        value = integer;
    }
    num_destroy(out);
    *out = value;
    return true;
}

static bool expr_simplify_poly_degree_local(const expr_t *expr, const expr_t *var, size_t max_degree,
                                            size_t *degree_out)
{
    const expr_t *base = NULL;
    const expr_t *left = NULL;
    const expr_t *right = NULL;
    number_t value = num_new();
    size_t left_degree = 0u;
    size_t right_degree = 0u;
    long exponent = 0L;
    bool is_sub = false;
    bool ok = false;

    if (!expr || !var || !degree_out)
        goto cleanup;

    if (expr_struct_eq(expr, var)) {
        *degree_out = 1u;
        ok = max_degree >= 1u;
        goto cleanup;
    }

    if (expr_simplify_exact_polynomial_constant_local(expr, &value)) {
        *degree_out = 0u;
        ok = true;
        goto cleanup;
    }

    if (expr_match_unary_op(expr, EXPR_KIND_NEG, &base)) {
        ok = expr_simplify_poly_degree_local(base, var, max_degree, degree_out);
        goto cleanup;
    }

    if (expr_match_add_sub_expr(expr, &left, &right, &is_sub)) {
        (void)is_sub;
        ok = expr_simplify_poly_degree_local(left, var, max_degree, &left_degree) &&
             expr_simplify_poly_degree_local(right, var, max_degree, &right_degree);
        if (ok) {
            *degree_out = left_degree > right_degree ? left_degree : right_degree;
            ok = *degree_out <= max_degree;
        }
        goto cleanup;
    }

    if (expr_match_mul_expr(expr, &left, &right)) {
        ok = expr_simplify_poly_degree_local(left, var, max_degree, &left_degree) &&
             expr_simplify_poly_degree_local(right, var, max_degree, &right_degree);
        if (ok) {
            ok = left_degree <= max_degree && right_degree <= max_degree && left_degree + right_degree <= max_degree;
            if (ok)
                *degree_out = left_degree + right_degree;
        }
        goto cleanup;
    }

    if (expr_match_pow_const(expr, &base, &value)) {
        exponent = expr_simplify_poly_exponent_local(value, max_degree + 1u);
        ok = exponent >= 0L && expr_simplify_poly_degree_local(base, var, max_degree, &left_degree) &&
             left_degree <= max_degree && (size_t)exponent <= max_degree &&
             left_degree * (size_t)exponent <= max_degree;
        if (ok)
            *degree_out = left_degree * (size_t)exponent;
        goto cleanup;
    }

cleanup:
    num_destroy(&value);
    return ok;
}

static bool expr_simplify_collect_poly_local(const expr_t *expr, const expr_t *var, number_t *out, size_t n)
{
    number_t value = num_new();
    const expr_t *left = NULL;
    const expr_t *right = NULL;
    bool is_sub = false;

    if (!expr || !var || !out || n < 2u || n > 65u)
        goto no_match;

    if (expr_struct_eq(expr, var)) {
        expr_simplify_reset_number_array_local(out, n);
        num_destroy(&out[1]);
        out[1] = num_clone(NUM_ONE);
        num_destroy(&value);
        return true;
    }

    if (expr_simplify_exact_polynomial_constant_local(expr, &value)) {
        expr_simplify_reset_number_array_local(out, n);
        num_destroy(&out[0]);
        out[0] = num_clone(value);
        num_destroy(&value);
        return true;
    }

    if (expr_match_add_sub_expr(expr, &left, &right, &is_sub)) {
        number_t *left_poly = NULL;
        number_t *right_poly = NULL;
        bool ok;

        left_poly = expr_simplify_number_array_alloc_local(n);
        right_poly = expr_simplify_number_array_alloc_local(n);
        if (!left_poly || !right_poly) {
            expr_simplify_number_array_free_local(right_poly, n);
            expr_simplify_number_array_free_local(left_poly, n);
            num_destroy(&value);
            return false;
        }
        ok = expr_simplify_collect_poly_local(left, var, left_poly, n) &&
             expr_simplify_collect_poly_local(right, var, right_poly, n);
        if (ok) {
            for (size_t i = 0u; i < n; ++i) {
                number_t sum = is_sub ? num_sub(left_poly[i], right_poly[i]) : num_add(left_poly[i], right_poly[i]);

                num_destroy(&out[i]);
                out[i] = sum;
            }
        }
        expr_simplify_number_array_free_local(right_poly, n);
        expr_simplify_number_array_free_local(left_poly, n);
        num_destroy(&value);
        return ok;
    }

    if (expr_match_unary_op(expr, EXPR_KIND_NEG, &left)) {
        number_t *inner_poly = NULL;
        bool ok;

        inner_poly = expr_simplify_number_array_alloc_local(n);
        if (!inner_poly) {
            num_destroy(&value);
            return false;
        }
        ok = expr_simplify_collect_poly_local(left, var, inner_poly, n);
        if (ok) {
            for (size_t i = 0u; i < n; ++i) {
                number_t negated = num_neg(inner_poly[i]);

                num_destroy(&out[i]);
                out[i] = negated;
            }
        }
        expr_simplify_number_array_free_local(inner_poly, n);
        num_destroy(&value);
        return ok;
    }

    if (expr_match_mul_expr(expr, &left, &right)) {
        number_t *left_poly = NULL;
        number_t *right_poly = NULL;
        bool ok;

        left_poly = expr_simplify_number_array_alloc_local(n);
        right_poly = expr_simplify_number_array_alloc_local(n);
        if (!left_poly || !right_poly) {
            expr_simplify_number_array_free_local(right_poly, n);
            expr_simplify_number_array_free_local(left_poly, n);
            num_destroy(&value);
            return false;
        }
        ok = expr_simplify_collect_poly_local(left, var, left_poly, n) &&
             expr_simplify_collect_poly_local(right, var, right_poly, n) &&
             expr_simplify_poly_mul_local(left_poly, right_poly, out, n);
        expr_simplify_number_array_free_local(right_poly, n);
        expr_simplify_number_array_free_local(left_poly, n);
        num_destroy(&value);
        return ok;
    }

    if (expr_match_pow_const(expr, &left, &value)) {
        long exponent = expr_simplify_poly_exponent_local(value, n);
        number_t *base_poly = NULL;
        number_t *result = NULL;
        bool ok = exponent >= 0L;

        base_poly = expr_simplify_number_array_alloc_local(n);
        result = expr_simplify_number_array_alloc_local(n);
        if (!base_poly || !result) {
            expr_simplify_number_array_free_local(result, n);
            expr_simplify_number_array_free_local(base_poly, n);
            num_destroy(&value);
            return false;
        }
        num_destroy(&result[0]);
        result[0] = num_clone(NUM_ONE);

        if (ok)
            ok = expr_simplify_collect_poly_local(left, var, base_poly, n);
        for (long i = 0L; ok && i < exponent; ++i) {
            number_t *next = expr_simplify_number_array_alloc_local(n);

            if (!next) {
                ok = false;
                break;
            }
            ok = expr_simplify_poly_mul_local(result, base_poly, next, n);
            if (ok)
                expr_simplify_copy_number_array_local(result, next, n);
            expr_simplify_number_array_free_local(next, n);
        }
        if (ok)
            expr_simplify_copy_number_array_local(out, result, n);
        expr_simplify_number_array_free_local(result, n);
        expr_simplify_number_array_free_local(base_poly, n);
        num_destroy(&value);
        return ok;
    }

no_match:
    num_destroy(&value);
    return false;
}

static expr_t *expr_simplify_build_flat_poly_local(const expr_t *var, const number_t *coeffs, size_t n)
{
    expr_t *sum = NULL;

    if (!var || !coeffs)
        return NULL;

    for (size_t i = n; i-- > 0u;) {
        expr_t *base = NULL;
        expr_t *term = NULL;

        if (num_is_zero(coeffs[i]))
            continue;

        if (i == 0u) {
            term = expr_new_const(coeffs[i]);
        } else {
            if (i == 1u) {
                base = expr_retain_expr(var);
            } else {
                number_t exponent = num_create_from_long((long)i);

                base = expr_pow(var, &exponent);
                num_destroy(&exponent);
            }
            term = base ? expr_mul_num(base, &coeffs[i]) : NULL;
            expr_free(base);
        }

        if (!term) {
            expr_free(sum);
            return NULL;
        }
        if (sum) {
            expr_t *next = expr_add(sum, term);

            expr_free(sum);
            expr_free(term);
            sum = next;
        } else {
            sum = term;
        }
    }

    return sum ? expr_simplify_owned(sum) : expr_new_const(NUM_ZERO);
}

static bool expr_simplify_denominator_is_quadratic_poly_local(const expr_t *expr, const expr_t *var)
{
    const expr_t *base = NULL;
    number_t exponent = num_new();
    number_t *poly = NULL;
    size_t count = 3u;
    bool ok = false;

    poly = expr_simplify_number_array_alloc_local(count);
    if (!poly)
        goto cleanup_exponent;

    if (expr_match_pow_const(expr, &base, &exponent)) {
        if (!num_is_integer(exponent) || !num_gt(exponent, NUM_ZERO))
            goto cleanup;
    } else {
        base = expr;
    }

    if (!expr_simplify_collect_poly_local(base, var, poly, count) || num_is_zero(poly[2])) {
        goto cleanup;
    }

    ok = true;

cleanup:
    expr_simplify_number_array_free_local(poly, count);
cleanup_exponent:
    num_destroy(&exponent);
    return ok;
}

static expr_t *expr_simplify_try_exact_poly_quotient_local(const expr_t *a, const expr_t *b)
{
    enum { MAX_EXACT_QUOTIENT_DEGREE = 12 };
    const expr_t *var = NULL;
    number_t *numerator = NULL;
    number_t *denominator = NULL;
    number_t *remainder = NULL;
    number_t *quotient = NULL;
    size_t numerator_degree = 0u;
    size_t denominator_degree = 0u;
    size_t count = 0u;
    expr_t *out = NULL;

    if (!a || !b || !expr_collect_single_var(a, &var) || !var ||
        !expr_simplify_poly_degree_local(a, var, MAX_EXACT_QUOTIENT_DEGREE, &numerator_degree) ||
        !expr_simplify_poly_degree_local(b, var, MAX_EXACT_QUOTIENT_DEGREE, &denominator_degree) ||
        denominator_degree == 0u || numerator_degree < denominator_degree) {
        return NULL;
    }

    count = numerator_degree + 1u;
    numerator = expr_simplify_number_array_alloc_local(count);
    denominator = expr_simplify_number_array_alloc_local(count);
    remainder = expr_simplify_number_array_alloc_local(count);
    quotient = expr_simplify_number_array_alloc_local(count);
    if (!numerator || !denominator || !remainder || !quotient ||
        !expr_simplify_collect_poly_local(a, var, numerator, count) ||
        !expr_simplify_collect_poly_local(b, var, denominator, count) || num_is_zero(denominator[denominator_degree])) {
        goto cleanup;
    }

    expr_simplify_copy_number_array_local(remainder, numerator, count);
    for (size_t degree = numerator_degree + 1u; degree-- > denominator_degree;) {
        size_t quotient_degree = degree - denominator_degree;
        number_t factor = num_div(remainder[degree], denominator[denominator_degree]);

        num_destroy(&quotient[quotient_degree]);
        quotient[quotient_degree] = num_clone(factor);
        for (size_t i = 0u; i <= denominator_degree; ++i) {
            size_t index = quotient_degree + i;
            number_t product = num_mul(factor, denominator[i]);
            number_t difference = num_sub(remainder[index], product);

            num_destroy(&remainder[index]);
            remainder[index] = difference;
            num_destroy(&product);
        }
        num_destroy(&factor);
    }

    for (size_t i = 0u; i < denominator_degree; ++i) {
        if (!num_is_zero(remainder[i]))
            goto cleanup;
    }
    out = expr_simplify_build_flat_poly_local(var, quotient, numerator_degree - denominator_degree + 1u);

cleanup:
    expr_simplify_number_array_free_local(quotient, count);
    expr_simplify_number_array_free_local(remainder, count);
    expr_simplify_number_array_free_local(denominator, count);
    expr_simplify_number_array_free_local(numerator, count);
    return out;
}

static expr_t *expr_simplify_try_poly_quotient_numerator_local(expr_t *a, expr_t *b)
{
    enum { MAX_EAGER_QUOTIENT_NUMERATOR_DEGREE = 7 };
    const expr_t *var = NULL;
    number_t *poly = NULL;
    size_t numerator_degree = 0u;
    size_t count = 0u;
    expr_t *rewritten_a = NULL;
    expr_t *quotient = NULL;
    expr_t *out = NULL;

    if (!a || !b || !expr_collect_single_var(a, &var) || !var ||
        !expr_simplify_poly_degree_local(a, var, MAX_EAGER_QUOTIENT_NUMERATOR_DEGREE, &numerator_degree) ||
        !expr_simplify_denominator_is_quadratic_poly_local(b, var))
        goto cleanup;

    count = numerator_degree + 1u;
    if (count < 2u)
        count = 2u;
    poly = expr_simplify_number_array_alloc_local(count);
    if (!poly || !expr_simplify_collect_poly_local(a, var, poly, count))
        goto cleanup;

    rewritten_a = expr_simplify_build_flat_poly_local(var, poly, count);
    if (!rewritten_a || expr_struct_eq(a, rewritten_a))
        goto cleanup;

    quotient = expr_div(rewritten_a, b);
    out = expr_simplify_mark_current(quotient);
    quotient = NULL;

cleanup:
    expr_free(quotient);
    expr_free(rewritten_a);
    expr_simplify_number_array_free_local(poly, count);
    return out;
}

static bool expr_simplify_contains_sqrt_local(const expr_t *expr)
{
    if (!expr)
        return false;
    if (expr_is_sqrt_expr(expr))
        return true;
    if (expr_is_unnamed_const(expr) && expr->binding_expr && expr->binding_expr->kind == EXPR_BINDING_EXPR_UNARY_OP &&
        expr->binding_expr->u.unary_op.ops == &ops_sqrt) {
        return true;
    }
    return expr_simplify_contains_sqrt_local(expr->a) || expr_simplify_contains_sqrt_local(expr->b);
}

/* Put N/(1 + (u/v)^2) over the polynomial denominator u^2 + v^2 after
 * quotient flattening has cancelled any radical factors in N. */
static expr_t *expr_simplify_try_rational_atan_denominator_local(const expr_t *numerator, const expr_t *denominator)
{
    enum { MAX_ATAN_POLYNOMIAL_DEGREE = 8 };
    const expr_t *quotient_square = NULL;
    const expr_t *quotient = NULL;
    const expr_t *var = NULL;
    number_t *numerator_poly = NULL;
    number_t *denominator_poly = NULL;
    size_t numerator_degree = 0u;
    size_t denominator_degree = 0u;
    size_t numerator_count = 0u;
    size_t denominator_count = 0u;
    expr_t *v_squared = NULL;
    expr_t *scaled_raw = NULL;
    expr_t *scaled = NULL;
    expr_t *normal_denominator = NULL;
    expr_t *normal_numerator = NULL;
    expr_t *monic_denominator = NULL;
    expr_t *raw = NULL;
    expr_t *out = NULL;

    if (!numerator || !denominator || expr_simplify_contains_sqrt_local(numerator) ||
        !expr_is_op(denominator, &ops_add)) {
        return NULL;
    }
    if (expr_simplify_is_simplifiable_const(denominator->a) && expr_const_is_one(denominator->a)) {
        quotient_square = denominator->b;
    } else if (expr_simplify_is_simplifiable_const(denominator->b) && expr_const_is_one(denominator->b)) {
        quotient_square = denominator->a;
    } else {
        return NULL;
    }
    if (!expr_simplify_match_square_local(quotient_square, &quotient) || !expr_is_div(quotient) || !quotient->a ||
        !quotient->b) {
        return NULL;
    }

    {
        number_t two = num_clone(NUM_TWO);

        v_squared = expr_pow(quotient->b, &two);
        num_destroy(&two);
    }
    normal_denominator =
        v_squared ? expr_simplify_try_squared_quotient_sum_product_local(v_squared, denominator) : NULL;
    scaled_raw = v_squared ? expr_mul(numerator, v_squared) : NULL;
    scaled = scaled_raw ? expr_simplify(scaled_raw) : NULL;
    if (!scaled || !normal_denominator ||
        (!expr_collect_single_var(scaled, &var) && !expr_collect_single_var(normal_denominator, &var)) || !var ||
        !expr_simplify_poly_degree_local(scaled, var, MAX_ATAN_POLYNOMIAL_DEGREE, &numerator_degree) ||
        !expr_simplify_poly_degree_local(normal_denominator, var, MAX_ATAN_POLYNOMIAL_DEGREE, &denominator_degree)) {
        goto cleanup;
    }

    numerator_count = numerator_degree + 1u;
    denominator_count = denominator_degree + 1u;
    numerator_poly = expr_simplify_number_array_alloc_local(numerator_count);
    denominator_poly = expr_simplify_number_array_alloc_local(denominator_count);
    if (!numerator_poly || !denominator_poly ||
        !expr_simplify_collect_poly_local(scaled, var, numerator_poly, numerator_count) ||
        !expr_simplify_collect_poly_local(normal_denominator, var, denominator_poly, denominator_count) ||
        num_is_zero(denominator_poly[denominator_degree])) {
        goto cleanup;
    }

    {
        number_t leading = num_clone(denominator_poly[denominator_degree]);

        for (size_t i = 0u; i < numerator_count; ++i) {
            number_t normalised = num_div(numerator_poly[i], leading);

            num_destroy(&numerator_poly[i]);
            numerator_poly[i] = normalised;
        }
        for (size_t i = 0u; i < denominator_count; ++i) {
            number_t normalised = num_div(denominator_poly[i], leading);

            num_destroy(&denominator_poly[i]);
            denominator_poly[i] = normalised;
        }
        num_destroy(&leading);
    }

    normal_numerator = expr_simplify_build_flat_poly_local(var, numerator_poly, numerator_count);
    monic_denominator = expr_simplify_build_flat_poly_local(var, denominator_poly, denominator_count);
    raw = (normal_numerator && monic_denominator) ? expr_div(normal_numerator, monic_denominator) : NULL;
    out = raw ? expr_simplify(raw) : NULL;

cleanup:
    expr_free(raw);
    expr_free(monic_denominator);
    expr_free(normal_numerator);
    expr_free(scaled);
    expr_free(scaled_raw);
    expr_free(normal_denominator);
    expr_free(v_squared);
    expr_simplify_number_array_free_local(denominator_poly, denominator_count);
    expr_simplify_number_array_free_local(numerator_poly, numerator_count);
    return out;
}

static expr_t *expr_simplify_try_extract_half_base_power_over_log_local(const expr_t *numerator,
                                                                        const expr_t *denominator)
{
    number_t numerator_coefficient = num_clone(NUM_ONE);
    expr_t **numerator_terms = NULL;
    size_t numerator_count = 0u;
    size_t numerator_capacity = 0u;
    int numerator_is_zero = 0;
    size_t power_index = SIZE_MAX;
    expr_t *unscaled_base = NULL;
    expr_t *new_numerator = NULL;
    expr_t *shifted_exponent = NULL;
    expr_t *two_power = NULL;
    expr_t *new_denominator = NULL;
    expr_t *division = NULL;
    expr_t *out = NULL;

    if (!numerator || !denominator || !expr_is_op(denominator, &ops_log))
        goto cleanup;

    collect_mul_flat((expr_t *)numerator, &numerator_coefficient, &numerator_is_zero, &numerator_terms,
                     &numerator_count, &numerator_capacity);
    if (numerator_is_zero || (num_eq(numerator_coefficient, NUM_ONE) && numerator_count == 1u))
        goto cleanup;

    for (size_t i = 0u; i < numerator_count; ++i) {
        number_t base_coefficient = num_clone(NUM_ONE);
        expr_t **base_terms = NULL;
        size_t base_count = 0u;
        size_t base_capacity = 0u;
        int base_is_zero = 0;

        if (!expr_is_op(numerator_terms[i], &ops_pow) || !numerator_terms[i]->a || !numerator_terms[i]->b)
            continue;

        collect_mul_flat(numerator_terms[i]->a, &base_coefficient, &base_is_zero, &base_terms, &base_count,
                         &base_capacity);
        if (!base_is_zero && base_count != 0u && num_eq(base_coefficient, NUM_HALF)) {
            unscaled_base = expr_rebuild_product_chain(NUM_ONE, base_terms, base_count);
            base_terms = NULL;
            power_index = i;
        }
        expr_free_node_array(base_terms, base_count);
        num_destroy(&base_coefficient);
        if (power_index != SIZE_MAX)
            break;
    }
    if (power_index == SIZE_MAX || !unscaled_base)
        goto cleanup;
    if (num_eq(numerator_coefficient, NUM_ONE)) {
        int has_sqrt_factor = 0;

        for (size_t i = 0u; i < numerator_count; ++i) {
            if (i != power_index && expr_is_sqrt_expr(numerator_terms[i])) {
                has_sqrt_factor = 1;
                break;
            }
        }
        if (!has_sqrt_factor)
            goto cleanup;
    }

    {
        expr_t *replacement_power = expr_pow_xp(unscaled_base, numerator_terms[power_index]->b);
        expr_t *exponent = expr_clone(numerator_terms[power_index]->b);

        if (num_eq(numerator_coefficient, NUM_HALF)) {
            shifted_exponent = expr_add_simplify_owned(exponent, expr_new_const(NUM_ONE));
            num_destroy(&numerator_coefficient);
            numerator_coefficient = num_clone(NUM_ONE);
        } else {
            shifted_exponent = exponent;
        }
        expr_free(numerator_terms[power_index]);
        numerator_terms[power_index] = replacement_power;
    }
    new_numerator = expr_rebuild_product_chain(numerator_coefficient, numerator_terms, numerator_count);
    numerator_terms = NULL;
    if (shifted_exponent) {
        expr_t *two = expr_new_const(NUM_TWO);

        two_power = expr_pow_xp(two, shifted_exponent);
        expr_free(two);
    }
    new_denominator = two_power ? expr_mul(two_power, (expr_t *)denominator) : NULL;
    division = (new_numerator && new_denominator) ? expr_div(new_numerator, new_denominator) : NULL;
    out = division ? expr_simplify(division) : NULL;

cleanup:
    expr_free(division);
    expr_free(new_denominator);
    expr_free(two_power);
    expr_free(shifted_exponent);
    expr_free(new_numerator);
    expr_free(unscaled_base);
    expr_free_node_array(numerator_terms, numerator_count);
    num_destroy(&numerator_coefficient);
    return out;
}

static expr_t *expr_simplify_absorb_numerator_into_denominator_power_local(const expr_t *numerator,
                                                                           const expr_t *denominator)
{
    const expr_t *power_factor;
    expr_t *remainder = NULL;
    expr_t *power_base = NULL;
    expr_t *power_exponent = NULL;
    expr_t *shifted_exponent;
    expr_t *shifted_power;
    expr_t *new_denominator;

    if (!expr_simplify_is_plain_real_const(numerator))
        return NULL;

    power_factor = denominator;
    if (expr_is_op(denominator, &ops_mul)) {
        power_factor = denominator->a;
        remainder = expr_clone(denominator->b);
        if (!expr_is_op(power_factor, &ops_pow) &&
            !(expr_is_unnamed_const(power_factor) && power_factor->binding_expr &&
              power_factor->binding_expr->kind == EXPR_BINDING_EXPR_BINARY_OP &&
              power_factor->binding_expr->u.binary_op.ops == &ops_pow)) {
            power_factor = denominator->b;
            expr_free(remainder);
            remainder = expr_clone(denominator->a);
        }
    } else if (expr_is_unnamed_const(denominator) && denominator->binding_expr &&
               denominator->binding_expr->kind == EXPR_BINDING_EXPR_BINARY_OP &&
               denominator->binding_expr->u.binary_op.ops == &ops_mul) {
        const expr_binding_expr_t *left = denominator->binding_expr->u.binary_op.left;
        const expr_binding_expr_t *right = denominator->binding_expr->u.binary_op.right;
        bool left_is_power = left && left->kind == EXPR_BINDING_EXPR_BINARY_OP && left->u.binary_op.ops == &ops_pow;
        bool right_is_power = right && right->kind == EXPR_BINDING_EXPR_BINARY_OP && right->u.binary_op.ops == &ops_pow;

        if (left_is_power || right_is_power) {
            const expr_binding_expr_t *power_expr = left_is_power ? left : right;

            power_base = expr_from_preserved_binding_expr_local(expr_binding_expr_clone(power_expr->u.binary_op.left));
            power_exponent =
                expr_from_preserved_binding_expr_local(expr_binding_expr_clone(power_expr->u.binary_op.right));
            remainder = expr_from_preserved_binding_expr_local(expr_binding_expr_clone(left_is_power ? right : left));
        }
    }

    if (!power_base && expr_is_op(power_factor, &ops_pow)) {
        power_base = expr_clone(power_factor->a);
        power_exponent = expr_clone(power_factor->b);
    } else if (!power_base && expr_is_unnamed_const(power_factor) && power_factor->binding_expr &&
               power_factor->binding_expr->kind == EXPR_BINDING_EXPR_BINARY_OP &&
               power_factor->binding_expr->u.binary_op.ops == &ops_pow) {
        power_base = expr_from_preserved_binding_expr_local(
            expr_binding_expr_clone(power_factor->binding_expr->u.binary_op.left));
        power_exponent = expr_from_preserved_binding_expr_local(
            expr_binding_expr_clone(power_factor->binding_expr->u.binary_op.right));
    }
    if (!power_base || !power_exponent || !expr_struct_eq(numerator, power_base)) {
        expr_free(remainder);
        expr_free(power_exponent);
        expr_free(power_base);
        return NULL;
    }

    shifted_exponent = expr_sub_simplify_owned(power_exponent, expr_new_const(NUM_ONE));
    shifted_power = shifted_exponent ? expr_pow_xp(power_base, shifted_exponent) : NULL;
    expr_free(power_base);
    expr_free(shifted_exponent);
    if (!shifted_power) {
        expr_free(remainder);
        return NULL;
    }
    new_denominator = shifted_power && remainder ? expr_mul_simplify_owned(shifted_power, remainder) : shifted_power;
    return new_denominator ? expr_div_simplify_owned(expr_new_const(NUM_ONE), new_denominator) : NULL;
}

static bool expr_clone_effective_power_local(const expr_t *expr, expr_t **base_out, expr_t **exponent_out)
{
    if (!expr || !base_out || !exponent_out)
        return false;

    *base_out = NULL;
    *exponent_out = NULL;
    if (expr_is_op(expr, &ops_pow)) {
        *base_out = expr_clone(expr->a);
        *exponent_out = expr_clone(expr->b);
    } else if (expr_is_unnamed_const(expr) && expr->binding_expr &&
               expr->binding_expr->kind == EXPR_BINDING_EXPR_BINARY_OP &&
               expr->binding_expr->u.binary_op.ops == &ops_pow) {
        *base_out = expr_from_preserved_binding_expr_local(
            expr_binding_expr_clone(expr->binding_expr->u.binary_op.left));
        *exponent_out = expr_from_preserved_binding_expr_local(
            expr_binding_expr_clone(expr->binding_expr->u.binary_op.right));
    }

    if (*base_out && *exponent_out)
        return true;
    expr_free(*exponent_out);
    expr_free(*base_out);
    *base_out = NULL;
    *exponent_out = NULL;
    return false;
}

expr_t *expr_simplify_div_operator(const expr_t *expr, expr_t *a, expr_t *b)
{
    NUM_SCOPE(scope);

    /* Simple quotients do not otherwise visit the flattened product's radical-merging pass. */
    if (expr_is_sqrt_expr(b)) {
        expr_t *numerators[] = {a};
        expr_t *denominators[] = {b};

        expr_merge_sqrt_quotient_terms(numerators, 1u, denominators, 1u);
        if (!denominators[0])
            return numerators[0];
    }

    if (expr_const_is_one(a) &&
        (expr_is_addsub(b) ||
         (expr_is_op(b, &ops_mul) && (expr_is_addsub(b->a) || expr_is_addsub(b->b))))) {
        expr_t *cartesian_root = expr_simplify_try_cartesian_root_local(b);

        if (cartesian_root) {
            expr_free(b);
            b = cartesian_root;
        }
    }

    {
        expr_t *tangent_sum = expr_simplify_try_tangent_addition_quotient(a, b);

        if (tangent_sum) {
            expr_free(a);
            expr_free(b);
            return tangent_sum;
        }
    }
    {
        expr_t *folded_numeric = expr_try_fold_numeric_arithmetic_local(expr, a, b);

        if (folded_numeric) {
            expr_free(a);
            expr_free(b);
            return folded_numeric;
        }
    }

    if (expr_is_op(b, &ops_const) && expr_const_is_one(b)) {
        expr_free(b);
        return a;
    }
    {
        expr_t *a_base = NULL, *a_exponent = NULL, *b_base = NULL, *b_exponent = NULL;

        if (expr_clone_effective_power_local(a, &a_base, &a_exponent) &&
            expr_clone_effective_power_local(b, &b_base, &b_exponent) &&
            expr_simplify_same_factor(a_base, b_base)) {
            number_t base_value = expr_eval(a_base);
            bool nonzero_base = num_is_finite(base_value) && !num_is_zero(base_value);

            num_destroy(&base_value);
            if (nonzero_base) {
                expr_t *difference = expr_sub_simplify_owned(a_exponent, b_exponent);
                expr_t *out = difference ? expr_pow_xp(a_base, difference) : NULL;

                expr_free(difference);
                expr_free(a_base);
                expr_free(b_base);
                expr_free(a);
                expr_free(b);
                return expr_simplify_owned(out);
            }
        }
        expr_free(b_exponent);
        expr_free(b_base);
        expr_free(a_exponent);
        expr_free(a_base);
    }
    if (expr_is_op(a, &ops_pow) && expr_is_op(b, &ops_mul)) {
        const expr_t *power = expr_is_op(b->a, &ops_pow) ? b->a : expr_is_op(b->b, &ops_pow) ? b->b : NULL;
        const expr_t *remainder = power == b->a ? b->b : power == b->b ? b->a : NULL;

        if (power && remainder && power->a && expr_simplify_same_factor(a->a, power->a)) {
            number_t base_value = expr_eval(a->a);
            bool nonzero_base = num_is_finite(base_value) && !num_is_zero(base_value);

            num_destroy(&base_value);
            if (nonzero_base) {
                expr_t *ratio = expr_div_simplify_owned(expr_clone(a), expr_clone(power));
                expr_t *out = ratio ? expr_div_simplify_owned(ratio, expr_clone(remainder)) : NULL;

                expr_free(a);
                expr_free(b);
                return out;
            }
        }
    }
    if (expr_is_op(b, &ops_mul)) {
        const expr_t *power = NULL;
        const expr_t *remainder = NULL;
        const expr_t *power_base = NULL;
        number_t power_exponent = num_new();

        if (expr_match_pow_const(b->a, &power_base, &power_exponent) && num_eq(power_exponent, NUM_NEG_ONE)) {
            power = b->a;
            remainder = b->b;
        } else {
            num_destroy(&power_exponent);
            power_exponent = num_new();
            if (expr_match_pow_const(b->b, &power_base, &power_exponent) && num_eq(power_exponent, NUM_NEG_ONE)) {
                power = b->b;
                remainder = b->a;
            }
        }
        num_destroy(&power_exponent);
        if (power && remainder && power_base) {
            number_t base_value = expr_eval(power_base);
            bool nonzero_base = num_is_finite(base_value) && !num_is_zero(base_value);

            num_destroy(&base_value);
            if (nonzero_base) {
                expr_t *new_numerator = expr_mul_simplify_owned(a, expr_clone(power_base));
                expr_t *out = new_numerator ? expr_div_simplify_owned(new_numerator, expr_clone(remainder)) : NULL;

                expr_free(b);
                return out;
            }
        }
    }
    {
        expr_t *absorbed_power = expr_simplify_absorb_numerator_into_denominator_power_local(a, b);

        if (absorbed_power) {
            expr_free(a);
            expr_free(b);
            return absorbed_power;
        }
    }
    if (expr_simplify_is_plain_real_const(a) && expr_is_op(b, &ops_pow) && b->a && b->b &&
        expr_simplify_is_plain_real_const(b->a)) {
        long numerator = 0L;
        long denominator = 0L;
        long power_base = 0L;
        long power_base_denominator = 0L;

        if (num_get_small_rational(a->c, &numerator, &denominator) && numerator == 1L && denominator > 1L &&
            num_get_small_rational(b->a->c, &power_base, &power_base_denominator) &&
            power_base_denominator == 1L && power_base == denominator) {
            expr_t *shifted_exponent = expr_add_simplify_owned(expr_clone(b->b), expr_new_const(NUM_ONE));
            expr_t *shifted_base = expr_clone(b->a);
            expr_t *shifted_power = expr_pow_xp(shifted_base, shifted_exponent);
            expr_t *one = expr_new_const(NUM_ONE);

            expr_free(shifted_base);
            expr_free(shifted_exponent);
            expr_t *out = expr_div_simplify_owned(one, shifted_power);

            expr_free(a);
            expr_free(b);
            return out;
        }
    }
    if (expr_is_op(a, &ops_mul) && expr_is_op(b, &ops_pow) && b->a && b->b &&
        expr_simplify_is_plain_real_const(b->a)) {
        const expr_t *coefficient = expr_simplify_is_plain_real_const(a->a) ? a->a :
                                    expr_simplify_is_plain_real_const(a->b) ? a->b : NULL;
        const expr_t *remainder = coefficient == a->a ? a->b : coefficient == a->b ? a->a : NULL;
        long numerator = 0L;
        long denominator = 0L;
        long power_base = 0L;
        long power_base_denominator = 0L;

        if (coefficient && remainder && num_get_small_rational(coefficient->c, &numerator, &denominator) &&
            numerator == 1L && denominator > 1L &&
            num_get_small_rational(b->a->c, &power_base, &power_base_denominator) &&
            power_base_denominator == 1L && power_base == denominator) {
            expr_t *shifted_exponent = expr_add_simplify_owned(expr_clone(b->b), expr_new_const(NUM_ONE));
            expr_t *shifted_base = expr_clone(b->a);
            expr_t *shifted_power = expr_pow_xp(shifted_base, shifted_exponent);

            expr_free(shifted_base);
            expr_free(shifted_exponent);
            expr_t *out = expr_div_simplify_owned(expr_clone(remainder), shifted_power);

            expr_free(a);
            expr_free(b);
            return out;
        }
    }
    {
        expr_t *combined_half_power = expr_simplify_try_extract_half_base_power_over_log_local(a, b);

        if (combined_half_power) {
            expr_free(a);
            expr_free(b);
            return combined_half_power;
        }
    }
    if (expr_is_op(a, &ops_exp) && expr_is_op(b, &ops_exp)) {
        expr_t *difference = expr_sub_simplify_owned(expr_clone(a->a), expr_clone(b->a));
        expr_t *out = difference ? expr_exp(difference) : NULL;

        expr_free(difference);
        expr_free(a);
        expr_free(b);
        return out;
    }
    {
        expr_t *exact_poly_quotient = expr_simplify_try_exact_poly_quotient_local(a, b);

        if (exact_poly_quotient) {
            expr_free(a);
            expr_free(b);
            return exact_poly_quotient;
        }
    }
    {
        expr_t *poly_quotient = expr_simplify_try_poly_quotient_numerator_local(a, b);

        if (poly_quotient) {
            expr_free(a);
            expr_free(b);
            return poly_quotient;
        }
    }
    {
        expr_t *sqrt_quotient = expr_simplify_try_sqrt_quotient(a, b);

        if (sqrt_quotient)
            return sqrt_quotient;
    }
    {
        expr_t *reciprocal = expr_simplify_try_reciprocal_unary(a, b);

        if (reciprocal)
            return reciprocal;
    }
    {
        expr_t *reciprocal_power = expr_simplify_try_reciprocal_unary_power(a, b);

        if (reciprocal_power)
            return reciprocal_power;
    }
    if (expr_is_pow_d_expr(b) && expr_struct_eq(a, b->a)) {
        number_t exponent = num_sub(b->c, NUM_ONE);
        expr_t *base;
        expr_t *denom;
        expr_t *one;
        expr_t *out;

        expr_retain(b->a);
        base = b->a;
        expr_free(a);
        expr_free(b);

        if (num_eq(exponent, NUM_ZERO)) {
            num_destroy(&exponent);
            expr_free(base);
            return expr_new_const(NUM_ONE);
        }

        denom = expr_make_pow_like_owned_local(base, exponent);
        num_destroy(&exponent);
        one = expr_new_const(NUM_ONE);
        out = expr_div(one, denom);
        expr_free(one);
        expr_free(denom);
        return out;
    }
    if (expr_is_pow_d_expr(a) && expr_struct_eq(a->a, b)) {
        number_t exponent = num_sub(a->c, NUM_ONE);
        expr_t *base;
        expr_t *out;

        expr_retain(a->a);
        base = a->a;
        expr_free(a);
        expr_free(b);
        out = expr_make_pow_like_owned_local(base, exponent);
        num_destroy(&exponent);
        return out;
    }
    if (expr_is_op(a, &ops_pow) && expr_struct_eq(a->a, b)) {
        expr_t *base;
        expr_t *exponent;
        expr_t *one;
        expr_t *shifted;
        expr_t *out;

        expr_retain(a->a);
        expr_retain(a->b);
        base = a->a;
        exponent = a->b;
        expr_free(a);
        expr_free(b);

        one = expr_new_const(NUM_ONE);
        shifted = expr_sub(exponent, one);
        expr_free(exponent);
        expr_free(one);
        if (!shifted) {
            expr_free(base);
            return NULL;
        }

        out = expr_pow_xp(base, shifted);
        expr_free(base);
        expr_free(shifted);
        return out;
    }
    if (expr_is_op(a, &ops_mul) && expr_struct_eq(a->a, b)) {
        expr_t *rest;

        expr_retain(a->b);
        rest = a->b;
        expr_free(a);
        expr_free(b);
        return rest;
    }
    if (expr_is_op(a, &ops_mul) && expr_struct_eq(a->b, b)) {
        expr_t *rest;

        expr_retain(a->a);
        rest = a->a;
        expr_free(a);
        expr_free(b);
        return rest;
    }
    if (expr_simplify_is_plain_real_const(b) && expr_is_op(a, &ops_mul) && expr_simplify_is_plain_real_const(a->a)) {
        expr_t *rest;
        number_t folded = num_div(a->a->c, b->c);

        expr_retain(a->b);
        rest = a->b;
        expr_free(a);
        expr_free(b);
        expr_t *out = expr_make_scaled_owned_local(folded, rest);

        return out;
    }
    if (expr_simplify_is_plain_real_const(b) && expr_is_op(a, &ops_neg)) {
        expr_t *inner;
        expr_t *quot;
        expr_t *simp;

        expr_retain(a->a);
        inner = a->a;
        quot = expr_div(inner, b);
        expr_free(inner);
        expr_free(b);
        simp = expr_simplify(quot);
        expr_free(quot);
        expr_free(a);
        return expr_simplify_neg_operator(expr, simp, NULL);
    }
    if (expr_simplify_is_plain_real_const(b) && expr_is_addsub(a)) {
        number_t c_const = num_const(NUM_ZERO);
        number_t denom = NUM_ZERO;
        addend_t *terms = NULL;
        size_t n = 0, cap = 0;
        expr_t *cur = NULL;

        if (!num_is_real(b->c)) {
            num_destroy(&c_const);
            goto div_fallback_2;
        }
        denom = num_clone(b->c);

        expr_collect_addends(a, NUM_ONE, &c_const, &terms, &n, &cap);
        expr_free(a);
        expr_free(b);

        for (size_t i = 0; i < n; ++i) {
            expr_t *term;

            if (!terms[i].base || num_is_zero(terms[i].coeff)) {
                if (terms[i].base)
                    expr_free(terms[i].base);
                num_destroy(&terms[i].coeff);
                continue;
            }

            number_t scaled_coeff = num_div(terms[i].coeff, denom);

            term = expr_make_scaled_owned_local(scaled_coeff, terms[i].base);
            num_destroy(&terms[i].coeff);
            if (!cur)
                cur = term;
            else {
                expr_t *tmp = expr_add(cur, term);
                expr_free(cur);
                expr_free(term);
                cur = tmp;
            }
        }
        free(terms);

        if (!num_is_zero(c_const)) {
            number_t scaled_const = num_div(c_const, denom);
            expr_t *cterm = expr_new_const_owned_local(scaled_const);

            if (!cur)
                cur = cterm;
            else {
                expr_t *tmp = expr_add(cur, cterm);
                expr_free(cur);
                expr_free(cterm);
                cur = tmp;
            }
        }

        {
            expr_t *out = cur ? cur : expr_new_const(NUM_ZERO);

            num_destroy(&c_const);
            num_destroy(&denom);
            return out;
        }
    }
div_fallback_2:
    if (((expr_is_addsub(a) || ((expr_is_pow_d_expr(a) || expr_is_sqrt_expr(a)) && expr_is_addsub(a->a))) &&
         (expr_is_addsub(b) || ((expr_is_pow_d_expr(b) || expr_is_sqrt_expr(b)) && expr_is_addsub(b->a)))) ||
        (!expr_is_addsub(a) && (expr_is_op(a, &ops_mul) || expr_is_div(a) || expr_is_negative_real_power_local(a) ||
                                expr_is_op(b, &ops_mul) || expr_is_div(b) || expr_is_negative_real_power_local(b) ||
                                expr_is_neg(a) || expr_is_neg(b))))
        return expr_simplify_flat_quotient_local(a, b);

    if (expr_struct_eq(a, b) || expr_polynomials_equal_deg4(a, b)) {
        expr_free(a);
        expr_free(b);
        return expr_new_const(NUM_ONE);
    }
    if (expr_is_op(a, &ops_const) && expr_const_is_zero(a)) {
        expr_free(a);
        expr_free(b);
        return expr_new_const(NUM_ZERO);
    }
    if (expr_simplify_is_plain_real_const(a) && !a->binding_expr &&
        expr_simplify_is_plain_real_const(b) && !b->binding_expr) {
        number_t q = num_div(a->c, b->c);

        expr_free(a);
        expr_free(b);
        expr_t *out = expr_new_const_owned_local(q);

        return out;
    }

    /* sinh(x)/cosh(x) → tanh(x) */
    if (expr_is_op(a, &ops_sinh) && expr_is_op(b, &ops_cosh) && expr_struct_eq(a->a, b->a)) {
        expr_retain(a->a);
        expr_t *r = expr_tanh(a->a);
        expr_free(a->a);
        expr_free(a);
        expr_free(b);
        return r;
    }
    /* sin(x)/cos(x) → tan(x) */
    if (expr_is_op(a, &ops_sin) && expr_is_op(b, &ops_cos) && expr_struct_eq(a->a, b->a)) {
        expr_retain(a->a);
        expr_t *r = expr_tan(a->a);
        expr_free(a->a);
        expr_free(a);
        expr_free(b);
        return r;
    }
    /* x/abs(x) → abs(x)/x  (canonical sign-function form) */
    if (expr_is_op(b, &ops_abs) && expr_struct_eq(a, b->a)) {
        expr_t *r = expr_div(b, a);
        expr_free(a);
        expr_free(b);
        return r;
    }

    expr_t *r = expr_div(a, b);
    expr_free(a);
    expr_free(b);
    return r;
}

/* --- */

static long expr_simplify_gcd_long_local(long a, long b)
{
    a = a < 0L ? -a : a;
    b = b < 0L ? -b : b;
    while (b != 0L) {
        long remainder = a % b;

        a = b;
        b = remainder;
    }
    return a;
}

static long expr_simplify_square_divisor_root_local(long value)
{
    long remaining = value;
    long root = 1L;

    for (long factor = 2L; factor <= remaining / factor; ++factor) {
        unsigned int exponent = 0u;

        while (remaining % factor == 0L) {
            remaining /= factor;
            exponent++;
        }
        for (unsigned int pair = 0u; pair < exponent / 2u; ++pair)
            root *= factor;
    }
    return root;
}

static bool expr_simplify_match_square_base_local(const expr_t *expr, const expr_t **base_out)
{
    number_t exponent = number_invalid();
    long numerator;
    long denominator;
    bool matched;

    if (!expr || !base_out || !expr_match_pow_const(expr, base_out, &exponent))
        return false;

    matched = num_get_small_rational(exponent, &numerator, &denominator) && numerator == 2L && denominator == 1L;
    num_destroy(&exponent);
    return matched;
}

static bool expr_simplify_match_norm_for_real_part_local(const expr_t *norm, const expr_t *real_part,
                                                         const expr_t **imaginary_part_out)
{
    const expr_t *sum_left = NULL;
    const expr_t *sum_right = NULL;
    const expr_t *left_base = NULL;
    const expr_t *right_base = NULL;
    bool is_subtraction;

    if (!norm || !real_part || !imaginary_part_out || !expr_is_sqrt_expr(norm) ||
        !expr_match_add_sub_expr(norm->a, &sum_left, &sum_right, &is_subtraction) || is_subtraction ||
        !expr_simplify_match_square_base_local(sum_left, &left_base) ||
        !expr_simplify_match_square_base_local(sum_right, &right_base))
        return false;

    if (expr_struct_eq(left_base, real_part)) {
        *imaginary_part_out = right_base;
        return true;
    }
    if (expr_struct_eq(right_base, real_part)) {
        *imaginary_part_out = left_base;
        return true;
    }
    return false;
}

static bool expr_simplify_match_scaled_add_sub_local(const expr_t *expr, bool require_subtraction,
                                                     number_t *scale_out, const expr_t **left_out,
                                                     const expr_t **right_out)
{
    const expr_t *base = expr;
    number_t scale = num_new();
    bool is_subtraction;

    if (!expr || !scale_out || !left_out || !right_out)
        return false;

    if (!expr_match_scaled_expr(expr, &scale, &base)) {
        num_destroy(&scale);
        scale = num_clone(NUM_ONE);
        base = expr;
    }
    if (!expr_match_add_sub_expr(base, left_out, right_out, &is_subtraction)) {
        num_destroy(&scale);
        return false;
    }
    if (require_subtraction && !is_subtraction) {
        if (expr_is_neg(*right_out) && (*right_out)->a) {
            *right_out = (*right_out)->a;
            is_subtraction = true;
        } else if (expr_is_neg(*left_out) && (*left_out)->a) {
            const expr_t *positive = *right_out;

            *right_out = (*left_out)->a;
            *left_out = positive;
            is_subtraction = true;
        }
    }
    if (is_subtraction != require_subtraction) {
        num_destroy(&scale);
        return false;
    }

    num_destroy(scale_out);
    *scale_out = scale;
    return true;
}

static const expr_t *expr_simplify_find_cartesian_imaginary_root_local(const expr_t *expr, const expr_t *norm,
                                                                       const expr_t *real_part, number_t scale)
{
    const expr_t *left = NULL;
    const expr_t *right = NULL;
    number_t candidate_scale = num_new();

    if (!expr)
        goto no_match;
    if (expr_is_sqrt_expr(expr)) {
        bool shape = expr_simplify_match_scaled_add_sub_local(expr->a, true, &candidate_scale, &left, &right);

        if (shape && num_eq(candidate_scale, scale) && expr_struct_eq(left, norm) &&
            expr_struct_eq(right, real_part)) {
            num_destroy(&candidate_scale);
            return expr;
        }
    }
    num_destroy(&candidate_scale);

    if (expr->a) {
        const expr_t *found = expr_simplify_find_cartesian_imaginary_root_local(expr->a, norm, real_part, scale);

        if (found)
            return found;
    }
    return expr->b ? expr_simplify_find_cartesian_imaginary_root_local(expr->b, norm, real_part, scale) : NULL;

no_match:
    num_destroy(&candidate_scale);
    return NULL;
}

static bool expr_simplify_cartesian_root_scale_is_unit_local(const expr_t *outer_scale, number_t root_scale)
{
    expr_t *outer_square = outer_scale ? expr_pow_long(outer_scale, 2L) : expr_const_one();
    expr_t *root_scale_expr = expr_new_const(root_scale);
    expr_t *scaled = outer_square && root_scale_expr ? expr_mul(outer_square, root_scale_expr) : NULL;
    expr_t *doubled = scaled ? expr_mul_long(scaled, 2L) : NULL;
    expr_t *simplified = doubled ? expr_simplify(doubled) : NULL;
    bool is_unit = simplified && expr_const_is_one(simplified);

    expr_free(simplified);
    expr_free(doubled);
    expr_free(scaled);
    expr_free(root_scale_expr);
    expr_free(outer_square);
    return is_unit;
}

static expr_t *expr_simplify_try_cartesian_root_local(const expr_t *base)
{
    const expr_t *outer_scale = NULL;
    const expr_t *sum = base;
    const expr_t *sum_left = NULL;
    const expr_t *sum_right = NULL;
    const expr_t *real_root = NULL;
    const expr_t *imaginary_term = NULL;
    const expr_t *real_sum_left = NULL;
    const expr_t *real_sum_right = NULL;
    const expr_t *norm = NULL;
    const expr_t *real_part = NULL;
    const expr_t *imaginary_part = NULL;
    const expr_t *imaginary_root = NULL;
    const expr_t *product_left = NULL;
    const expr_t *product_right = NULL;
    number_t root_scale = num_new();
    bool sum_is_subtraction;
    bool matched_real_sum;
    expr_t *absolute_imaginary = NULL;
    expr_t *imaginary_orientation = NULL;
    expr_t *oriented_imaginary_root = NULL;
    expr_t *expected_oriented_raw = NULL;
    expr_t *expected_oriented = NULL;
    expr_t *actual_oriented = NULL;
    expr_t *imaginary_unit = NULL;
    expr_t *actual_scaled_raw = NULL;
    expr_t *actual_scaled = NULL;
    expr_t *expected_scaled_product = NULL;
    expr_t *expected_scaled_raw = NULL;
    expr_t *expected_scaled = NULL;
    expr_t *imaginary_product = NULL;
    expr_t *raw_result = NULL;
    expr_t *result = NULL;

    if (!base)
        goto cleanup;

    if (expr_match_mul_expr(base, &product_left, &product_right)) {
        if (expr_is_addsub(product_left)) {
            outer_scale = product_right;
            sum = product_left;
        } else if (expr_is_addsub(product_right)) {
            outer_scale = product_left;
            sum = product_right;
        }
    }
    if (!expr_match_add_sub_expr(sum, &sum_left, &sum_right, &sum_is_subtraction))
        goto cleanup;

    if (expr_is_sqrt_expr(sum_left)) {
        real_root = sum_left;
        imaginary_term = sum_right;
    } else if (!sum_is_subtraction && expr_is_sqrt_expr(sum_right)) {
        real_root = sum_right;
        imaginary_term = sum_left;
    } else {
        goto cleanup;
    }

    matched_real_sum = expr_simplify_match_scaled_add_sub_local(real_root->a, false, &root_scale, &real_sum_left,
                                                                &real_sum_right);
    if (!matched_real_sum || !num_is_exact(root_scale) || !num_is_real(root_scale) || num_sign(root_scale) <= 0)
        goto cleanup;

    if (expr_simplify_match_norm_for_real_part_local(real_sum_left, real_sum_right, &imaginary_part)) {
        norm = real_sum_left;
        real_part = real_sum_right;
    } else if (expr_simplify_match_norm_for_real_part_local(real_sum_right, real_sum_left, &imaginary_part)) {
        norm = real_sum_right;
        real_part = real_sum_left;
    } else {
        goto cleanup;
    }

    imaginary_root = expr_simplify_find_cartesian_imaginary_root_local(imaginary_term, norm, real_part, root_scale);
    if (!imaginary_root)
        goto cleanup;
    if (!expr_simplify_cartesian_root_scale_is_unit_local(outer_scale, root_scale))
        goto cleanup;

    absolute_imaginary = expr_abs(imaginary_part);
    imaginary_unit = expr_new_named_const(NUM_I, "i");
    actual_scaled_raw = absolute_imaginary ? expr_mul(imaginary_term, absolute_imaginary) : NULL;
    actual_scaled = actual_scaled_raw ? expr_simplify(actual_scaled_raw) : NULL;
    expected_scaled_product = imaginary_unit ? expr_mul(imaginary_unit, imaginary_part) : NULL;
    expected_scaled_raw = expected_scaled_product ? expr_mul(expected_scaled_product, imaginary_root) : NULL;
    expected_scaled = expected_scaled_raw ? expr_simplify(expected_scaled_raw) : NULL;
    imaginary_orientation = absolute_imaginary ? expr_div(imaginary_part, absolute_imaginary) : NULL;
    oriented_imaginary_root = imaginary_orientation ? expr_mul(imaginary_orientation, imaginary_root) : NULL;
    expected_oriented_raw = oriented_imaginary_root ? expr_mul(imaginary_unit, oriented_imaginary_root) : NULL;
    expected_oriented = expected_oriented_raw ? expr_simplify(expected_oriented_raw) : NULL;
    actual_oriented = expr_simplify(imaginary_term);
    if ((!actual_scaled || !expected_scaled || !expr_struct_eq(actual_scaled, expected_scaled)) &&
        (!actual_oriented || !expected_oriented || !expr_struct_eq(actual_oriented, expected_oriented)))
        goto cleanup;

    imaginary_product = expr_mul(imaginary_unit, imaginary_part);
    raw_result = imaginary_product
                     ? (sum_is_subtraction ? expr_sub(real_part, imaginary_product)
                                           : expr_add(real_part, imaginary_product))
                     : NULL;
    result = raw_result ? expr_sqrt(raw_result) : NULL;

cleanup:
    expr_free(raw_result);
    expr_free(imaginary_product);
    expr_free(actual_oriented);
    expr_free(expected_oriented);
    expr_free(expected_oriented_raw);
    expr_free(oriented_imaginary_root);
    expr_free(imaginary_orientation);
    expr_free(expected_scaled);
    expr_free(expected_scaled_raw);
    expr_free(expected_scaled_product);
    expr_free(actual_scaled);
    expr_free(actual_scaled_raw);
    expr_free(imaginary_unit);
    expr_free(absolute_imaginary);
    num_destroy(&root_scale);
    return result;
}

static expr_t *expr_simplify_try_cartesian_root_square_local(const expr_t *base)
{
    expr_t *root = expr_simplify_try_cartesian_root_local(base);
    expr_t *result;

    if (!root)
        return NULL;

    result = expr_is_sqrt_expr(root) ? expr_clone(root->a) : NULL;
    expr_free(root);
    return result;
}

static expr_t *expr_simplify_binomial_three_halves_local(const expr_t *base)
{
    const expr_t *constant = NULL;
    const expr_t *radical = NULL;
    number_t constant_value = number_invalid();
    number_t radicand_value = number_invalid();
    long a, radicand, denominator, a_squared, a_cubed, three_a, plain_term, radical_term;
    long square_root;
    bool subtract_radical = false;
    expr_t *radicand_constant = NULL;
    expr_t *radical_expr = NULL;
    expr_t *scaled_radical = NULL;
    expr_t *plain_expr = NULL;
    expr_t *expanded = NULL;
    expr_t *root = NULL;
    expr_t *out = NULL;

    if (expr_is_op(base, &ops_add)) {
        if (expr_is_const(base->a) && expr_is_sqrt_expr(base->b)) {
            constant = base->a;
            radical = base->b;
        } else if (expr_is_const(base->a) && expr_is_neg(base->b) && expr_is_sqrt_expr(base->b->a)) {
            constant = base->a;
            radical = base->b->a;
            subtract_radical = true;
        } else if (expr_is_sqrt_expr(base->a) && expr_is_const(base->b)) {
            constant = base->b;
            radical = base->a;
        } else if (expr_is_neg(base->a) && expr_is_sqrt_expr(base->a->a) && expr_is_const(base->b)) {
            constant = base->b;
            radical = base->a->a;
            subtract_radical = true;
        }
    } else if (expr_is_op(base, &ops_sub) && expr_is_const(base->a) && expr_is_sqrt_expr(base->b)) {
        constant = base->a;
        radical = base->b;
        subtract_radical = true;
    }
    if (!constant || !radical || !expr_match_const_value(constant, &constant_value) ||
        !expr_match_const_value(radical->a, &radicand_value) ||
        !num_get_small_rational(constant_value, &a, &denominator) || denominator != 1L ||
        !num_get_small_rational(radicand_value, &radicand, &denominator) || denominator != 1L || a <= 0L ||
        radicand <= 0L || __builtin_mul_overflow(a, a, &a_squared) ||
        __builtin_mul_overflow(a_squared, a, &a_cubed) ||
        __builtin_mul_overflow(3L, a, &three_a) || __builtin_mul_overflow(three_a, radicand, &plain_term) ||
        __builtin_add_overflow(a_cubed, plain_term, &plain_term) ||
        __builtin_mul_overflow(3L, a_squared, &radical_term) ||
        __builtin_add_overflow(radical_term, radicand, &radical_term))
        goto cleanup;

    square_root = expr_simplify_square_divisor_root_local(expr_simplify_gcd_long_local(plain_term, radical_term));
    plain_term /= square_root * square_root;
    radical_term /= square_root * square_root;
    radicand_constant = expr_const_long(radicand);
    radical_expr = radicand_constant ? expr_sqrt(radicand_constant) : NULL;
    scaled_radical = radical_expr ? expr_mul_long(radical_expr, radical_term) : NULL;
    plain_expr = expr_const_long(plain_term);
    expanded = plain_expr && scaled_radical ? (subtract_radical ? expr_sub(plain_expr, scaled_radical)
                                                                : expr_add(plain_expr, scaled_radical))
                               : NULL;
    root = expanded ? expr_sqrt(expanded) : NULL;
    out = root ? expr_mul_long(root, square_root) : NULL;
    out = expr_simplify_owned(out);

cleanup:
    expr_free(plain_expr);
    expr_free(root);
    expr_free(expanded);
    expr_free(scaled_radical);
    expr_free(radical_expr);
    expr_free(radicand_constant);
    num_destroy(&radicand_value);
    num_destroy(&constant_value);
    return out;
}

expr_t *expr_simplify_pow_d_operator(const expr_t *expr, expr_t *a, expr_t *b)
{
    NUM_SCOPE(scope);
    (void)b;
    number_t exponent = expr->c;

    if (expr_is_exact_zero(a) && expr_simplify_allows_const_identity_fold(a) &&
        num_is_real(exponent) && num_is_integer(exponent) && num_gt(exponent, NUM_ZERO)) {
        expr_free(a);
        return expr_const_zero();
    }

    if (num_eq(exponent, NUM_ONE)) {
        return a;
    }
    if (num_eq(exponent, NUM_ZERO)) {
        expr_free(a);
        return expr_new_const(NUM_ONE);
    }

    if (num_eq(exponent, NUM_TWO)) {
        expr_t *radicand = expr_sqrt_radicand_owned(a);
        if (radicand) {
            expr_free(a);
            return radicand;
        }
        expr_t *cartesian_root_square = expr_simplify_try_cartesian_root_square_local(a);

        if (cartesian_root_square) {
            expr_free(a);
            return cartesian_root_square;
        }

        {
            expr_t *cartesian_square = expr_simplify_try_cartesian_square_local(a);

            if (cartesian_square) {
                expr_free(a);
                return cartesian_square;
            }
        }
    }

    {
        long numerator;
        long denominator;

        if (num_get_small_rational(exponent, &numerator, &denominator) && numerator == 3L && denominator == 2L) {
            expr_t *expanded_root = expr_simplify_binomial_three_halves_local(a);

            if (expanded_root) {
                expr_free(a);
                return expanded_root;
            }
        }
    }

    if (expr_is_pow_d_expr(a)) {
        number_t folded_exponent = num_mul(a->c, exponent);
        expr_t *base;
        expr_t *out;

        expr_retain(a->a);
        base = a->a;
        expr_free(a);
        out = expr_make_pow_like_owned_local(base, folded_exponent);
        num_destroy(&folded_exponent);
        return out;
    }

    {
        expr_t *folded_power = expr_try_fold_numeric_complex_integer_power_local(a, exponent);

        if (folded_power) {
            expr_free(a);
            return folded_power;
        }
    }

    {
        expr_t *folded_power = expr_try_fold_numeric_complex_rational_power_local(a, exponent);

        if (folded_power) {
            expr_free(a);
            return folded_power;
        }
    }

    /* (a^b)^n -> a^(bn), limited to integer n to avoid changing
     * principal-branch behaviour for arbitrary complex powers. */
    if (expr_is_op(a, &ops_pow) && num_is_real(exponent) && num_is_integer(exponent)) {
        expr_t *coefficient = expr_new_const(exponent);
        expr_t *base;
        expr_t *inner_exponent;
        expr_t *scaled_raw;
        expr_t *scaled_exponent;
        expr_t *raw_out;
        expr_t *out;

        expr_retain(a->a);
        expr_retain(a->b);
        base = a->a;
        inner_exponent = a->b;

        scaled_raw = expr_mul(coefficient, inner_exponent);
        scaled_exponent = expr_simplify(scaled_raw);
        raw_out = expr_pow_xp(base, scaled_exponent);
        out = expr_simplify(raw_out);

        expr_free(raw_out);
        expr_free(scaled_exponent);
        expr_free(scaled_raw);
        expr_free(inner_exponent);
        expr_free(base);
        expr_free(coefficient);
        expr_free(a);
        return out;
    }

    {
        expr_t *i_power = expr_try_simplify_i_power_local(a, exponent);

        if (i_power)
            return i_power;
    }

    {
        expr_t *preserved_power = expr_try_simplify_preserved_integer_power_local(a, exponent);

        if (preserved_power)
            return preserved_power;
    }

    {
        expr_t *preserved_power = expr_try_simplify_preserved_rational_const_power_local(a, exponent);

        if (preserved_power)
            return preserved_power;
    }

    if (expr_simplify_is_plain_real_const(a)) {
        number_t v = num_pow(a->c, exponent);

        expr_free(a);
        expr_t *out = expr_new_const_owned_local(v);

        return out;
    }

    /* sqrt(x)^n → x^(n/2) */
    if (expr_is_sqrt_expr(a)) {
        number_t half = num_div(exponent, NUM_TWO);
        expr_retain(a->a);
        expr_t *inner = a->a;
        expr_free(a);
        expr_t *out = expr_make_pow_like_owned_local(inner, half);

        num_destroy(&half);
        return out;
    }

    /* exp(x)^n -> exp(nx). Keep this to integer powers: fractional and
     * arbitrary complex powers have principal-branch subtleties. */
    if (expr_is_exp_expr(a) && num_is_real(exponent) && num_is_integer(exponent)) {
        expr_t *coefficient = expr_new_const(exponent);
        expr_t *inner;
        expr_t *raw_arg;
        expr_t *raw_out;
        expr_t *out;

        expr_retain(a->a);
        inner = a->a;
        raw_arg = expr_mul(coefficient, inner);
        raw_out = expr_exp(raw_arg);
        out = expr_simplify(raw_out);
        expr_free(raw_out);
        expr_free(raw_arg);
        expr_free(inner);
        expr_free(coefficient);
        expr_free(a);
        return out;
    }

    if (num_eq(exponent, NUM_TWO)) {
        expr_t *euler_square = expr_simplify_try_euler_square_local(a);

        if (euler_square)
            return euler_square;
    }

    /* (ab)^2 -> a^2 b^2. Keep this deliberately narrow: it exposes factors
     * like (2√x)^2 to the product simplifier without expanding sums. */
    if (num_eq(exponent, NUM_TWO) && expr_is_op(a, &ops_mul)) {
        expr_t *left_pow = expr_pow(a->a, &exponent);
        expr_t *right_pow = expr_pow(a->b, &exponent);
        expr_t *raw = expr_mul(left_pow, right_pow);
        expr_t *out;

        expr_free(left_pow);
        expr_free(right_pow);
        expr_free(a);
        out = expr_simplify(raw);
        expr_free(raw);
        return out;
    }

    return expr_make_pow_like_owned_local(a, exponent);
}

/* --- */

expr_t *expr_simplify_pow_operator(const expr_t *expr, expr_t *a, expr_t *b)
{
    (void)expr;
    if (expr_is_exact_zero(a) && expr_simplify_allows_const_identity_fold(a) &&
        expr_simplify_is_plain_real_const(b) && num_is_integer(b->c) && num_gt(b->c, NUM_ZERO)) {
        expr_free(a);
        expr_free(b);
        return expr_const_zero();
    }
    if (expr_simplify_is_plain_real_const(b)) {
        expr_t *exact_root = expr_try_simplify_exact_rational_power_local(a, b->c);
        if (exact_root) {
            expr_free(b);
            return exact_root;
        }
    }
    if (expr_is_op(a, &ops_neg) && expr_simplify_is_plain_real_const(b) &&
        num_is_finite(b->c) && num_is_integer(b->c)) {
        expr_t *out = expr_make_pow_like_owned_local(a, b->c);
        expr_free(b);
        return out;
    }
    if (expr_is_op(b, &ops_const) && expr_const_is_one(b)) {
        expr_free(b);
        return a;
    }
    if (expr_is_op(b, &ops_const) && expr_const_is_zero(b)) {
        expr_free(a);
        expr_free(b);
        return expr_new_const(NUM_ONE);
    }
    {
        number_t exponent = number_invalid();
        long numerator;
        long denominator;

        if (expr_match_const_value(b, &exponent) && num_get_small_rational(exponent, &numerator, &denominator) &&
            numerator == 3L && denominator == 2L) {
            expr_t *expanded_root = expr_simplify_binomial_three_halves_local(a);

            num_destroy(&exponent);
            if (expanded_root) {
                expr_free(a);
                expr_free(b);
                return expanded_root;
            }
        } else {
            num_destroy(&exponent);
        }
    }
    if (expr_simplify_is_simplifiable_const(a) && expr_const_is_one(a)) {
        expr_free(a);
        expr_free(b);
        return expr_new_const(NUM_ONE);
    }

    if (expr_is_op(b, &ops_const)) {
        expr_t *folded_power = expr_try_fold_numeric_complex_integer_power_local(a, b->c);

        if (folded_power) {
            expr_free(a);
            expr_free(b);
            return folded_power;
        }
    }

    {
        number_t exponent = number_invalid();
        expr_t *folded_power = NULL;

        if (expr_match_const_value(b, &exponent))
            folded_power = expr_try_fold_numeric_complex_rational_power_local(a, exponent);
        num_destroy(&exponent);

        if (folded_power) {
            expr_free(a);
            expr_free(b);
            return folded_power;
        }
    }

    if (expr_is_op(b, &ops_const)) {
        expr_t *i_power = expr_try_simplify_i_power_local(a, b->c);

        if (i_power) {
            expr_free(b);
            return i_power;
        }
    }

    if (expr_simplify_is_literal_euler_const_local(a)) {
        expr_t *raw;
        expr_t *out;

        raw = expr_exp(b);
        out = expr_simplify(raw);
        expr_free(raw);
        expr_free(a);
        expr_free(b);
        return out;
    }
    if (expr_simplify_is_literal_ten_const_local(a) && expr_is_op(b, &ops_log10)) {
        expr_t *inner = b->a;
        expr_retain(inner);
        expr_free(a);
        expr_free(b);
        return inner;
    }
    expr_t *r = expr_pow_xp(a, b);
    expr_free(a);
    expr_free(b);
    return r;
}

/* --- */

expr_t *expr_simplify_hypot_operator(const expr_t *expr, expr_t *a, expr_t *b)
{
    (void)expr;

    if (expr_is_op(a, &ops_const) && expr_const_is_zero(a)) {
        expr_free(a);
        expr_t *r = expr_abs(b);
        expr_free(b);
        return r;
    }
    if (expr_is_op(b, &ops_const) && expr_const_is_zero(b)) {
        expr_free(b);
        expr_t *r = expr_abs(a);
        expr_free(a);
        return r;
    }

    return expr_simplify_binary_operator(expr, a, b);
}

/* ========================================================================= */
/* Main dispatcher                                                            */
/* ========================================================================= */

static uint64_t expr_simplify_subtree_epoch(const expr_t *expr)
{
    uint64_t epoch;
    uint64_t child_epoch;

    if (!expr)
        return 0;

    epoch = expr->epoch;

    child_epoch = expr_simplify_subtree_epoch(expr->a);
    if (child_epoch > epoch)
        epoch = child_epoch;

    child_epoch = expr_simplify_subtree_epoch(expr->b);
    if (child_epoch > epoch)
        epoch = child_epoch;

    return epoch;
}

static bool expr_simplify_is_current(const expr_t *expr)
{
    return expr && expr->simplified && expr_simplify_subtree_epoch(expr) <= expr->simplify_epoch;
}

static expr_t *expr_simplify_mark_current(expr_t *expr)
{
    if (expr && expr_computation_active()) {
        expr->simplified = true;
        expr->simplify_epoch = expr_simplify_subtree_epoch(expr);
    }
    return expr;
}

/* Rewrite stability observes stored undefined literals; it does not establish algebraic equality. */
static bool expr_rewrite_number_equal(number_t left, number_t right)
{
    return num_eq(left, right) || (num_is_nan(left) && num_is_nan(right) &&
        num_display_kind(left) == num_display_kind(right) && num_get_prec_bits(left) == num_get_prec_bits(right));
}

/* Keep the mathematical matcher strict: recognising an unchanged NaN-containing tree must never
 * make NaN factors cancellable. Ordered children and binding metadata identify rewrite state only. */
static bool expr_rewrite_state_equal(const expr_t *left, const expr_t *right)
{
    if (expr_struct_eq(left, right))
        return true;
    if (!left || !right || left->ops != right->ops)
        return false;
    if (expr_is_const(left)) {
        const char *left_name = left->name ? left->name : "";
        const char *right_name = right->name ? right->name : "";
        return !strcmp(left_name, right_name) && expr_rewrite_number_equal(left->c, right->c) &&
               expr_binding_expr_struct_eq(left->binding_expr, right->binding_expr);
    }
    if (expr_is_var(left))
        return false;
    if (expr_is_pow_d_expr(left) && !expr_rewrite_number_equal(left->c, right->c))
        return false;
    if (expr_is_formal_derivative(left)) {
        if (left->formal_wrt_count != right->formal_wrt_count)
            return false;
        for (size_t i = 0; i < left->formal_wrt_count; ++i)
            if (!expr_rewrite_state_equal(left->formal_wrts[i], right->formal_wrts[i]))
                return false;
    }
    if (expr_is_arbitrary_function(left) &&
        (!left->name || !right->name || strcmp(left->name, right->name)))
        return false;
    return expr_rewrite_state_equal(left->a, right->a) && expr_rewrite_state_equal(left->b, right->b);
}

static expr_t *expr_simplify_once(const expr_t *expr)
{
    expr_t *out;

    if (!expr)
        return NULL;

    if (expr_simplify_is_current(expr)) {
        expr_retain(expr);
        return (expr_t *)expr;
    }

    if (expr->ops->arity == EXPR_OP_ATOM) {
        expr_retain(expr);
        return expr_simplify_mark_current((expr_t *)expr);
    }

    expr_t *a = expr->a ? expr_simplify(expr->a) : NULL;
    expr_t *b = expr->b ? expr_simplify(expr->b) : NULL;
    if (!expr_computation_active()) {
        expr_free(a);
        expr_free(b);
        return expr_retain_expr(expr);
    }

    /* Arithmetic requires both operands: their restrictions govern the whole result,
     * including cancellations such as zero times a restricted expression. Do not
     * move restrictions across binders, conditional branches or function arguments. */
    bool arithmetic = expr_is_addsub(expr) || expr_is_op(expr, &ops_mul) ||
                      expr_is_op(expr, &ops_div) || expr_is_neg(expr);
    if (arithmetic && (expr_is_op(a, &ops_real_domain) || expr_is_op(b, &ops_real_domain))) {
        expr_t *raw = expr_alloc(expr->ops);
        const expr_t *left = a, *right = b;
        while (expr_is_op(left, &ops_real_domain))
            left = left->a;
        while (expr_is_op(right, &ops_real_domain))
            right = right->a;
        raw->a = (expr_t *)left;
        raw->b = (expr_t *)right;
        expr_retain(raw->a);
        expr_retain(raw->b);
        out = expr_simplify(raw);
        expr_free(raw);
        if (out && expr_is_op(a, &ops_real_domain)) {
            expr_t *wrapped = expr_with_domain_of(out, a);
            expr_free(out);
            out = wrapped;
        }
        if (out && expr_is_op(b, &ops_real_domain)) {
            expr_t *wrapped = expr_with_domain_of(out, b);
            expr_free(out);
            out = wrapped;
        }
        expr_free(a);
        expr_free(b);
        return out;
    }

    num_display_t display = expr->ops->result_display;
    if (expr->ops->result_display_matrix && expr_is_op(a, &ops_const) && expr_is_op(b, &ops_const))
        display = number_binary_display(a->c, b->c, expr->ops->result_display_matrix);
    if (expr->ops->simplify)
        out = expr->ops->simplify(expr, a, b);
    else
        out = expr_simplify_passthrough(expr, a, b);

    if (expr_is_op(out, &ops_const) && (display == NUM_DISPLAY_EXACT || display == NUM_DISPLAY_FLOATING) &&
        num_display_kind(out->c) != display) {
        expr_t *classified = expr_new_named_const(number_with_display(out->c, display), out->name);
        classified->binding_expr = expr_binding_expr_clone(out->binding_expr);
        expr_free(out);
        out = classified;
    }

    if (out && out != expr) {
        expr_t *cartesian_root = expr_simplify_try_cartesian_root_local(out);

        if (cartesian_root) {
            expr_free(out);
            return cartesian_root;
        }
    }

    /* Rebuilt but unchanged trees are already fixed points. Recognise them before
     * revisiting fresh child chains, which otherwise repeat the same rewrites. */
    if (expr_rewrite_state_equal(out, expr))
        return expr_simplify_mark_current(out);

    return out;
}

static expr_t *expr_simplify_impl(const expr_t *expr)
{
    enum { MAX_SIMPLIFY_PASSES = 64 };
    expr_t *cur;
    unsigned pass;

    if (!expr)
        return NULL;

    if (expr_simplify_is_current(expr)) {
        expr_retain(expr);
        return (expr_t *)expr;
    }

    cur = expr_simplify_once(expr);
    if (!cur)
        return NULL;

    for (pass = 0u; pass < MAX_SIMPLIFY_PASSES; ++pass) {
        expr_t *next;

        if (!expr_computation_step("expression.simplify")) {
            expr_free(cur);
            return expr_retain_expr(expr);
        }

        if (expr_simplify_is_current(cur))
            return cur;

        next = expr_simplify_once(cur);
        if (!next) {
            expr_free(cur);
            return NULL;
        }

        if (next == cur) {
            expr_free(cur);
            return expr_simplify_mark_current(next);
        }

        if (expr_rewrite_state_equal(next, cur)) {
            expr_free(cur);
            return expr_simplify_mark_current(next);
        }

        expr_free(cur);
        cur = next;
    }

    return cur;
}

/* Simplify an expression while bounding recursion through exceptionally deep or cyclic rewrite trees. */
expr_t *expr_simplify(const expr_t *expr)
{
    static _Thread_local size_t simplify_depth;
    expr_t *out;

    if (!expr)
        return NULL;
    if (!expr_computation_step("expression.simplify"))
        return expr_retain_expr(expr);
    if (expr_is_unnamed_const(expr) && expr->binding_expr && expr->binding_expr->kind == EXPR_BINDING_EXPR_UNARY_OP &&
        expr->binding_expr->u.unary_op.ops == &ops_sqrt) {
        number_t exact_sqrt_seed = num_new();

        if (expr_exact_principal_sqrt_seed(expr, &exact_sqrt_seed)) {
            out = num_is_real(exact_sqrt_seed) ? expr_new_const(exact_sqrt_seed)
                                               : expr_new_cartesian_const_local(exact_sqrt_seed);
            num_destroy(&exact_sqrt_seed);
            return out;
        }
        num_destroy(&exact_sqrt_seed);
    }
    if (simplify_depth >= 128u) {
        expr_retain(expr);
        return (expr_t *)expr;
    }
    simplify_depth++;
    out = expr_simplify_impl(expr);
    simplify_depth--;
    return out;
}
