/**
 * @file expr_stringout_expr.c
 * @brief Native expression wrappers and condition bindings.
 *
 * Assembles native result text, conditioned cases and binding sections around rendered bodies. It is responsible
 * for the parseable expression-level envelope rather than recursive node emission.
 *
 * This is part of the expr_t implementation. Preserve expression ownership, symbol identity and mathematical
 * domain restrictions when extending these operations.
 */

#include <stdlib.h>
#include <string.h>

#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_bindings.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_stringout.h"
#define MARS_EXPR_STRINGOUT_INTERNAL_ACCESS
#include "expr_stringout_internal.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_series_notation.h"

static string_t *expr_text_from_owned_c_string(char *raw)
{
    string_t *text = raw ? string_new_with(raw) : NULL;

    free(raw);
    return text;
}

static string_t *expr_to_text_expr_mode(const expr_t *f, bool preserve_root_symbol, bool bindings_only,
                                       const expr_text_colours_t *colours)
{
    sbuf_t b;
    autoname_table_t vnames;
    varlist_t vl;
    varlist_t cl;
    const expr_t *g = f;
    expr_t *resolved = NULL;
    string_t *out;

    if (f && f->binding_expr && !expr_is_const(f) && !(preserve_root_symbol && expr_is_var(f)) &&
        !expr_binding_expr_is_array(f->binding_expr))
        return bindings_only ? NULL : expr_text_from_owned_c_string(expr_binding_expr_to_string(f->binding_expr));

    if (expr_is_integral_transform(f)) {
        resolved = expr_transform_result(f);
        if (resolved)
            g = resolved;
    }
    const bool conditioned = expr_is_op(g, &ops_real_domain);

    autoname_init(&vnames);
    assign_unnamed_vars_dfs((expr_t *)f, &vnames);

    varlist_init(&vl);
    find_vars_dfs(g, &vl);

    varlist_init(&cl);
    find_explicit_named_consts_dfs(f, &cl);
    find_named_consts_dfs(g, &cl);

    sbuf_init(&b);
    if (vl.count == 0u && cl.count == 0u && !conditioned) {
        emit_expr(g, &b, PREC_LOWEST);
    } else {
        sbuf_putc(&b, '{');
        sbuf_putc(&b, ' ');
        const expr_t *qualified = expr_distribution_expr_body(g, &b);
        sbuf_putc(&b, ' ');
        sbuf_putc(&b, '|');
        sbuf_putc(&b, ' ');
        if (bindings_only) {
            sbuf_free(&b);
            sbuf_init(&b);
        }

        for (size_t i = 0u; i < vl.count; ++i) {
            expr_t *v = vl.vars[i];
            char *valbuf = binding_rhs_expr_string_local(v);

            expr_colour_begin(&b, colours, false);
            emit_name(&b, expr_name_or_default(v, "x"));
            sbuf_puts(&b, " = ");
            if (valbuf) {
                sbuf_puts(&b, valbuf);
                free(valbuf);
            }
            expr_colour_end(&b, colours, false);
            if (i + 1u < vl.count)
                sbuf_puts(&b, ", ");
        }

        if (cl.count > 0u) {
            sbuf_puts(&b, "; ");
            for (size_t i = 0u; i < cl.count; ++i) {
                expr_t *c = cl.vars[i];
                char *valbuf = binding_rhs_expr_string_local(c);

                expr_colour_begin(&b, colours, true);
                emit_name(&b, c->name);
                sbuf_puts(&b, " = ");
                if (valbuf) {
                    sbuf_puts(&b, valbuf);
                    free(valbuf);
                }
                expr_colour_end(&b, colours, true);
                if (i + 1u < cl.count)
                    sbuf_puts(&b, ", ");
            }
        }

        if (conditioned) {
            for (const expr_t *pair = g->b; pair; pair = pair->b->b) {
                if (vl.count || cl.count || pair != g->b)
                    sbuf_puts(&b, "; ");
                const expr_t *nonzero = expr_domain_nonzero_operand(pair);
                if (expr_is_op(pair->a, &ops_real_greater) || expr_is_op(pair->a, &ops_real_at_least)) {
                    emit_expr(pair->a->a, &b, PREC_LOWEST);
                    sbuf_puts(&b, expr_is_op(pair->a, &ops_real_at_least) ? " ≥ " : " > ");
                    emit_expr(pair->a->b, &b, PREC_LOWEST);
                    continue;
                }
                if (nonzero) {
                    emit_expr(nonzero, &b, PREC_LOWEST);
                    sbuf_puts(&b, " ≠ 0");
                    continue;
                }
                if (expr_is_op(pair->a, &ops_nonnegative_integer) || expr_is_op(pair->a, &ops_real_parameter)) {
                    emit_expr(pair->a->a, &b, PREC_LOWEST);
                    sbuf_puts(&b, expr_is_op(pair->a, &ops_real_parameter) ? " ∈ ℝ" : " ∈ ℤ≥0");
                    continue;
                }
                sbuf_puts(&b, "Re(");
                emit_expr(pair->a, &b, PREC_LOWEST);
                sbuf_puts(&b, ") > ");
                emit_expr(pair->b->a, &b, PREC_LOWEST);
            }
        }
        if (qualified) {
            if (vl.count || cl.count || conditioned)
                sbuf_puts(&b, "; ");
            expr_distribution_expr_caption(qualified, &b);
        }
        if (!bindings_only) {
            sbuf_putc(&b, ' ');
            sbuf_putc(&b, '}');
        }
    }

    out = bindings_only && !vl.count && !cl.count && !conditioned ? NULL : sbuf_to_string(&b);
    sbuf_free(&b);
    free(vl.vars);
    free(cl.vars);
    autoname_restore(&vnames);
    expr_free(resolved);
    return out;
}

/* Render a standalone expression using its normal binding-value semantics. */
string_t *expr_to_text_expr(const expr_t *expr)
{
    return expr_to_text_expr_mode(expr, false, false, NULL);
}

/* Retain a bound root variable when rendering an entry of a larger mathematical object. */
string_t *expr_to_text_symbolic(const expr_t *expr)
{
    return expr_to_text_expr_mode(expr, true, false, NULL);
}

/* Render an expression envelope with semantic binding prefixes selected by its caller. */
string_t *expr_to_text_expr_coloured(const expr_t *expr, const expr_text_colours_t *colours)
{
    return expr_to_text_expr_mode(expr, false, false, colours);
}

/* Share the owning native binding and condition renderer with equation output. */
string_t *expr_binding_section_coloured(const expr_t *expr, const expr_text_colours_t *colours)
{
    return expr_to_text_expr_mode(expr, false, true, colours);
}

static void emit_conditioned_bindings(sbuf_t *buffer, const varlist_t *bindings)
{
    for (size_t i = 0u; i < bindings->count; ++i) {
        const expr_t *binding = bindings->vars[i];
        char *value = binding_rhs_expr_string_local(binding);

        if (i)
            sbuf_puts(buffer, ", ");
        emit_name(buffer, expr_name_or_default(binding, "x"));
        sbuf_puts(buffer, " = ");
        sbuf_puts(buffer, value && strcmp(value, "NAN") != 0 ? value : "?");
        free(value);
    }
}

static void emit_conditioned_case(sbuf_t *buffer, const expr_t *body, const expr_t *order,
                                  const char *comparison, const varlist_t *variables, const varlist_t *constants)
{
    sbuf_puts(buffer, "{ ");
    emit_expr(body, buffer, PREC_LOWEST);
    sbuf_puts(buffer, " | ");
    emit_conditioned_bindings(buffer, variables);
    sbuf_puts(buffer, "; ");
    emit_conditioned_bindings(buffer, constants);
    sbuf_puts(buffer, "; ");
    emit_expr(order, buffer, PREC_LOWEST);
    sbuf_puts(buffer, comparison);
    sbuf_puts(buffer, " }");
}

/* Render finite-series cases for display without changing the parseable source expression. */
char *expr_conditioned_cases_to_string(const expr_t *expr)
{
    const expr_t *order = NULL;
    const expr_t *endpoint = NULL;
    expr_t *digamma;
    expr_t *gamma;
    expr_t *harmonic;
    autoname_table_t names;
    varlist_t variables;
    varlist_t constants;
    sbuf_t buffer;
    char *out;

    if (!expr_series_zeta_difference_parts(expr, &order, &endpoint))
        return NULL;
    digamma = expr_digamma(endpoint);
    gamma = expr_from_string("gamma", NULL);
    harmonic = digamma && gamma ? expr_add(digamma, gamma) : NULL;
    expr_free(digamma);
    expr_free(gamma);
    if (!harmonic)
        return NULL;

    autoname_init(&names);
    assign_unnamed_vars_dfs((expr_t *)expr, &names);
    varlist_init(&variables);
    varlist_init(&constants);
    find_vars_dfs(expr, &variables);
    find_explicit_named_consts_dfs(expr, &constants);
    find_named_consts_dfs(expr, &constants);
    sbuf_init(&buffer);
    emit_conditioned_case(&buffer, harmonic, order, " = 1", &variables, &constants);
    sbuf_putc(&buffer, '\n');
    emit_conditioned_case(&buffer, expr, order, " ≠ 1", &variables, &constants);
    out = sbuf_to_c_string(&buffer);
    sbuf_free(&buffer);
    free(variables.vars);
    free(constants.vars);
    autoname_restore(&names);
    expr_free(harmonic);
    return out;
}

string_t *expr_to_text_unbound(const expr_t *f)
{
    sbuf_t b;
    autoname_table_t vnames;
    const expr_t *g = f;
    string_t *out;

    if (f && f->binding_expr && !expr_is_const(f) && !expr_is_var(f) &&
        !expr_binding_expr_is_array(f->binding_expr))
        return expr_text_from_owned_c_string(expr_binding_expr_to_string(f->binding_expr));

    autoname_init(&vnames);
    assign_unnamed_vars_dfs((expr_t *)f, &vnames);

    sbuf_init(&b);
    emit_expr(g, &b, PREC_LOWEST);

    out = sbuf_to_string(&b);
    sbuf_free(&b);
    autoname_restore(&vnames);
    return out;
}
