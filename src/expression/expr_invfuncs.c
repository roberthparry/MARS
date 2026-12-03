/**
 * @file expr_invfuncs.c
 * @brief Shared implicit calculus callbacks for inverse nodes in their owning mathematical families.
 *
 * Owning operator definitions provide each forward relationship and integration anchor. Derivatives use the implicit
 * function theorem and preserve the selected inverse node. Primitives use inverse integration by parts,
 * retaining a bounded forward integral when no elementary primitive exists. No unconditional composition
 * cancellation is introduced across branch restrictions. Numeric finite sums use the ordinary term engine.
 */
#include "number-t.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_maths.h"
#define MARS_EXPR_INTEGRATE_INTERNAL_ACCESS
#include "expr_integrate_internal.h"

static expr_t *inverse_expression_forward(const expr_t *inverse, const expr_t *x, const expr_t *parameter)
{
    const expr_ops_t *ops = inverse->ops, *forward = ops->inverse_of;
    if (ops->arity == EXPR_OP_UNARY) return ops->inverse_unary ? ops->inverse_unary(x) : NULL;
    if (!forward || !forward->apply_binary) return NULL;
    return ops->inverse_argument ? forward->apply_binary(parameter, x) : forward->apply_binary(x, parameter);
}



static expr_t *inverse_reciprocal(const expr_t *x)
{
    number_t exponent = NUM_NEG_ONE;
    return expr_pow(x, &exponent);
}

static expr_t *inverse_substitute_pair(const expr_t *body, const expr_t *x, const expr_t *value,
                                       const expr_t *parameter, const expr_t *parameter_value)
{
    expr_t *out = expr_substitute(body, x, value);
    if (out && parameter_value) {
        expr_t *substituted = expr_substitute(out, parameter, parameter_value);
        expr_free(out);
        out = substituted;
    }
    return out;
}

expr_t *deriv_selected_inverse(expr_t *expr)
{
    bool binary = expr->ops->arity == EXPR_OP_BINARY;
    expr_t *x = expr_new_var(NUM_NAN), *p = binary ? expr_new_var(NUM_NAN) : NULL;
    expr_t *forward = inverse_expression_forward(expr, x, p);
    expr_t *fx = forward ? expr_create_deriv(forward, x) : NULL;
    expr_t *slope = fx ? inverse_substitute_pair(fx, x, expr, p, expr->b) : NULL;
    expr_t *dy = expr_get_dx_internal(expr->a), *numerator = dy;
    if (binary) {
        expr_t *fp = forward ? expr_create_deriv(forward, p) : NULL;
        expr_t *partial = fp ? inverse_substitute_pair(fp, x, expr, p, expr->b) : NULL;
        expr_t *dp = expr_get_dx_internal(expr->b);
        expr_t *term = partial && dp ? expr_mul(partial, dp) : NULL;
        numerator = term && dy ? expr_sub(dy, term) : NULL;
        expr_free(term); expr_free(dp); expr_free(partial); expr_free(fp);
    }
    expr_t *reciprocal = slope ? inverse_reciprocal(slope) : NULL;
    expr_t *out = reciprocal && numerator ? expr_mul(reciprocal, numerator) : NULL;
    if (numerator != dy) expr_free(numerator);
    expr_free(reciprocal); expr_free(dy); expr_free(slope); expr_free(fx); expr_free(forward); expr_free(p); expr_free(x);
    return out;
}

void reverse_selected_inverse(const expr_t *expr, const number_t *out_bar, number_t *a_bar, number_t *b_bar)
{
    NUM_SCOPE(scope);
    bool binary = expr->ops->arity == EXPR_OP_BINARY;
    expr_t *x = expr_new_var(expr_eval_num_internal(expr));
    expr_t *p = binary ? expr_new_var(expr_eval_num_internal(expr->b)) : NULL;
    expr_t *forward = inverse_expression_forward(expr, x, p);
    expr_t *fx = forward ? expr_create_deriv(forward, x) : NULL;
    number_t slope = fx ? expr_eval(fx) : num_clone(NUM_NAN);
    *a_bar = num_scope_detach(num_div(*out_bar, slope));
    if (binary) {
        expr_t *fp = forward ? expr_create_deriv(forward, p) : NULL;
        number_t partial = fp ? expr_eval(fp) : num_clone(NUM_NAN);
        *b_bar = num_scope_detach(num_neg(num_mul(*a_bar, partial)));
        expr_free(fp);
    } else *b_bar = num_scope_detach(num_clone(NUM_ZERO));
    expr_free(fx); expr_free(forward); expr_free(p); expr_free(x);
}

expr_t *integrate_selected_inverse(const expr_t *expr, const expr_t *wrt)
{
    if (!expr || !expr->ops || !expr->ops->inverse_of) return NULL;
    if (expr->ops->arity == EXPR_OP_BINARY) {
        expr_t *dp = expr_create_deriv(expr->b, wrt);
        expr_t *simple = dp ? expr_simplify(dp) : NULL;
        bool constant = simple && expr_is_const(simple) && num_is_zero(simple->c);
        expr_free(simple); expr_free(dp);
        if (!constant) return NULL;
    }
    number_t offset = NUM_NAN, coefficient = NUM_NAN;
    if (!match_nonconstant_affine_linear_expr(expr->a, wrt, &offset, &coefficient)) return NULL;
    expr_t *x = expr_new_var(NUM_NAN);
    expr_t *forward = inverse_expression_forward(expr, x, expr->b);
    expr_t *primitive = forward ? expr_integrate(forward, x) : NULL;
    expr_t *at_inverse = primitive ? expr_substitute(primitive, x, expr) : NULL;
    if (!at_inverse && forward) {
        number_t anchor_value = num_create_from_long(expr->ops->inverse_integral_anchor);
        expr_t *anchor = expr_new_const(anchor_value);
        num_destroy(&anchor_value);
        at_inverse = anchor ? expr_integral_with_bounds_internal(forward, anchor, expr, x) : NULL;
        expr_free(anchor);
    }
    expr_t *product = expr_mul(expr->a, expr);
    expr_t *difference = product && at_inverse ? expr_sub(product, at_inverse) : NULL;
    number_t reciprocal = num_inv(coefficient);
    expr_t *factor = expr_new_const(reciprocal);
    expr_t *out = difference && factor ? expr_mul(factor, difference) : NULL;
    expr_free(factor); num_destroy(&reciprocal); num_destroy(&coefficient); num_destroy(&offset);
    expr_free(difference); expr_free(product); expr_free(at_inverse); expr_free(primitive); expr_free(forward); expr_free(x);
    return out;
}
