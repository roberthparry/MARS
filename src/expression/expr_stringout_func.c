/**
 * @file expr_stringout_func.c
 * @brief Executable function wrappers and binding declarations.
 *
 * Constructs function representations for expressions, transforms and calculus requests, including parameters and
 * initialisations. It preserves executable syntax while sharing the same native algebra as other result styles.
 * Shared naming plans also select a bounded pair of local definitions for lengthy domain coordinates, keeping
 * mathematical snapshots concise without changing source expressions or numerical restrictions.
 *
 * This is part of the expr_t implementation. Preserve expression ownership, symbol identity and mathematical
 * domain restrictions when extending these operations.
 */

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "dictionary-t.h"

#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "internal/expr_internal.h"
#define MARS_SHARED_TeX_INTERNAL_ACCESS
#include "internal/TeX_internal.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_bindings.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_stringout.h"
#define MARS_EXPR_STRINGOUT_INTERNAL_ACCESS
#include "expr_stringout_internal.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_series_notation.h"

static void emit_name_c(sbuf_t *b, const char *name)
{
    emit_name_func(b, name);
}

static void emit_assignment_value(sbuf_t *b, const char *value)
{
    string_t *source;
    string_t *translated;
    string_cursor_t *cursor;
    bool failed = false;

    if (!value) {
        sbuf_puts(b, "NAN");
        return;
    }

    source = string_new_with(value);
    translated = string_new();
    cursor = source ? string_cursor_new(source) : NULL;
    if (!source || !translated || !cursor)
        failed = true;

    while (!failed && !string_cursor_done(cursor)) {
        rune_t symbol = string_cursor_peek(cursor);
        const char *alias = expr_greek_symbol_alias(symbol);
        int status = alias ? string_append_cstr(translated, alias) : string_append_rune(translated, symbol);

        if (status != 0)
            failed = true;
        string_cursor_next(cursor);
    }

    emit_func_fragment(b, failed ? value : string_c_str(translated));
    string_cursor_free(cursor);
    string_free(translated);
    string_free(source);
}

/* Share canonical Function binding values with other native mathematical modules. */
char *expr_binding_to_function_value(const expr_t *expr)
{
    if (!expr)
        return NULL;
    char *value = binding_rhs_c_string_local(expr);
    if (!value)
        return NULL;
    sbuf_t buffer;
    sbuf_init(&buffer);
    emit_assignment_value(&buffer, value);
    char *text = sbuf_to_c_string(&buffer);
    sbuf_free(&buffer);
    free(value);
    return text;
}

static void emit_function_output_arg_list(sbuf_t *b, const varlist_t *vl, const varlist_t *cl,
                                          const expr_text_colours_t *colours)
{
    for (size_t i = 0u; i < vl->count; ++i) {
        if (i > 0u)
            sbuf_puts(b, ", ");
        expr_colour_begin(b, colours, false);
        emit_name_c(b, expr_name_or_default(vl->vars[i], "x"));
        expr_colour_end(b, colours, false);
    }
    for (size_t i = 0u; i < cl->count; ++i) {
        if (vl->count > 0u || i > 0u)
            sbuf_puts(b, ", ");
        expr_colour_begin(b, colours, true);
        emit_name_c(b, cl->vars[i]->name);
        expr_colour_end(b, colours, true);
    }
}

static bool binding_is_array(const expr_t *binding)
{
    return binding && expr_binding_expr_is_array(binding->binding_expr);
}

static void emit_bindings(sbuf_t *b, const varlist_t *bindings, bool constants, const expr_text_colours_t *colours)
{
    for (size_t i = 0u; i < bindings->count; ++i) {
        const expr_t *binding = bindings->vars[i];
        char *value = binding_rhs_c_string_local(binding);
        bool unknown = !value || strcmp(value, "NAN") == 0;

        expr_colour_begin(b, colours, constants);
        if (constants) {
            if (binding_is_array(binding))
                sbuf_puts(b, "array const ");
            else
                sbuf_puts(b, "const ");
        }
        emit_name_c(b, expr_name_or_default(binding, "x"));
        sbuf_puts(b, " = ");
        if (unknown)
            sbuf_putc(b, '?');
        else
            emit_assignment_value(b, value);
        if (colours && (constants ? colours->constant : colours->variable)) {
            sbuf_putc(b, '.');
            expr_colour_end(b, colours, constants);
            sbuf_putc(b, '\n');
        } else {
            sbuf_puts(b, ".\n");
        }
        free(value);
    }
}

static void emit_function_param_list(sbuf_t *b, const varlist_t *vl, const varlist_t *cl,
                                     const expr_text_colours_t *colours)
{
    if (vl->count == 0u && cl->count == 0u)
        return;

    for (size_t i = 0u; i < vl->count; ++i) {
        if (i > 0u)
            sbuf_puts(b, ", ");
        expr_colour_begin(b, colours, false);
        if (binding_is_array(vl->vars[i]))
            sbuf_puts(b, "array ");
        emit_name_c(b, expr_name_or_default(vl->vars[i], "x"));
        expr_colour_end(b, colours, false);
    }
    for (size_t i = 0u; i < cl->count; ++i) {
        if (vl->count > 0u || i > 0u)
            sbuf_puts(b, ", ");
        expr_colour_begin(b, colours, true);
        sbuf_puts(b, binding_is_array(cl->vars[i]) ? "array const " : "const ");
        emit_name_c(b, cl->vars[i]->name);
        expr_colour_end(b, colours, true);
    }
}

typedef struct {
    const expr_t **nodes;
    char **names;
    bool *constants;
    size_t count;
    size_t capacity;
} function_temporary_table_t;

typedef struct {
    const expr_t **nodes;
    size_t *incoming;
    size_t count;
    size_t capacity;
} function_dag_table_t;

typedef struct _expr_function_temporaries_t {
    function_temporary_table_t temporaries;
    autoname_table_t autonames;
    varlist_t variables;
    varlist_t constants;
} expr_function_temporaries_t;

static void function_temporary_table_init(function_temporary_table_t *table)
{
    memset(table, 0, sizeof(*table));
}

static void function_temporary_table_free(function_temporary_table_t *table)
{
    if (!table)
        return;
    for (size_t index = 0u; index < table->count; ++index)
        free(table->names[index]);
    free(table->constants);
    free(table->names);
    free(table->nodes);
    function_temporary_table_init(table);
}

static void function_dag_table_init(function_dag_table_t *table)
{
    memset(table, 0, sizeof(*table));
}

static void function_dag_table_free(function_dag_table_t *table)
{
    if (!table)
        return;
    free(table->incoming);
    free(table->nodes);
    function_dag_table_init(table);
}

static size_t function_dag_table_find(const function_dag_table_t *table, const expr_t *node)
{
    for (size_t index = 0u; index < table->count; ++index) {
        if (table->nodes[index] == node || expr_struct_eq(table->nodes[index], node))
            return index;
    }
    return (size_t)-1;
}

static size_t function_dag_table_register(function_dag_table_t *table, const expr_t *node)
{
    size_t found;
    size_t index;

    if (!node)
        return (size_t)-1;
    found = function_dag_table_find(table, node);
    if (found != (size_t)-1) {
        size_t child = function_dag_table_register(table, node->a);

        if (child != (size_t)-1)
            table->incoming[child]++;
        child = function_dag_table_register(table, node->b);
        if (child != (size_t)-1)
            table->incoming[child]++;
        return found;
    }

    if (table->count == table->capacity) {
        size_t capacity = table->capacity ? table->capacity * 2u : 32u;
        const expr_t **nodes = realloc(table->nodes, capacity * sizeof(*nodes));
        size_t *incoming;

        if (!nodes)
            return (size_t)-1;
        table->nodes = nodes;
        incoming = realloc(table->incoming, capacity * sizeof(*incoming));
        if (!incoming)
            return (size_t)-1;
        table->incoming = incoming;
        table->capacity = capacity;
    }

    index = table->count++;
    table->nodes[index] = node;
    table->incoming[index] = 0u;
    if (node->a) {
        size_t child = function_dag_table_register(table, node->a);

        if (child != (size_t)-1)
            table->incoming[child]++;
    }
    if (node->b) {
        size_t child = function_dag_table_register(table, node->b);

        if (child != (size_t)-1)
            table->incoming[child]++;
    }
    return index;
}

#define FUNCTION_FACTOR_LIMIT 64u

static size_t function_flatten_mul_factors(const expr_t *node, const expr_t **factors, size_t count)
{
    if (!node || count >= FUNCTION_FACTOR_LIMIT)
        return count;
    if (expr_is_mul(node)) {
        count = function_flatten_mul_factors(node->a, factors, count);
        return function_flatten_mul_factors(node->b, factors, count);
    }
    factors[count++] = node;
    return count;
}

static bool function_product_parts(const expr_t *node, const expr_t **numerator, const expr_t **denominator)
{
    if (expr_is_op(node, &ops_div)) {
        *numerator = node->a;
        *denominator = node->b;
        return true;
    }
    if (expr_is_mul(node)) {
        *numerator = node;
        *denominator = NULL;
        return true;
    }
    return false;
}

static bool function_product_factors_are_subset(const expr_t *candidate, const expr_t *container)
{
    const expr_t *candidate_factors[FUNCTION_FACTOR_LIMIT];
    const expr_t *container_factors[FUNCTION_FACTOR_LIMIT];
    bool matched[FUNCTION_FACTOR_LIMIT] = {false};
    const expr_t *candidate_numerator = NULL;
    const expr_t *candidate_denominator = NULL;
    const expr_t *container_numerator = NULL;
    const expr_t *container_denominator = NULL;
    size_t candidate_count;
    size_t container_count;

    if (!function_product_parts(candidate, &candidate_numerator, &candidate_denominator) ||
        !function_product_parts(container, &container_numerator, &container_denominator) ||
        ((candidate_denominator || container_denominator) &&
         (!candidate_denominator || !container_denominator ||
          !expr_struct_eq(candidate_denominator, container_denominator))))
        return false;
    candidate_count = function_flatten_mul_factors(candidate_numerator, candidate_factors, 0u);
    container_count = function_flatten_mul_factors(container_numerator, container_factors, 0u);
    if (candidate_count + (candidate_denominator ? 1u : 0u) < 2u || candidate_count > container_count)
        return false;

    for (size_t candidate_index = 0u; candidate_index < candidate_count; ++candidate_index) {
        bool found = false;

        for (size_t container_index = 0u; container_index < container_count; ++container_index) {
            if (!matched[container_index] &&
                (candidate_factors[candidate_index] == container_factors[container_index] ||
                 expr_struct_eq(candidate_factors[candidate_index], container_factors[container_index]))) {
                matched[container_index] = true;
                found = true;
                break;
            }
        }
        if (!found)
            return false;
    }
    return true;
}

static size_t function_count_factored_occurrences(const expr_t *node, const expr_t *candidate,
                                                  bool parent_is_product)
{
    const bool node_is_product = expr_is_mul(node) || expr_is_op(node, &ops_div);
    size_t count = 0u;

    if (!node)
        return 0u;
    if (node_is_product && !parent_is_product && function_product_factors_are_subset(candidate, node))
        count++;
    count += function_count_factored_occurrences(node->a, candidate, node_is_product);
    count += function_count_factored_occurrences(node->b, candidate, expr_is_mul(node));
    return count;
}

static void function_dag_table_register_factored_occurrences(function_dag_table_t *table,
                                                             const expr_t *const *roots, size_t root_count)
{
    for (size_t candidate_index = 0u; candidate_index < table->count; ++candidate_index) {
        size_t occurrences = 0u;

        if (!expr_is_mul(table->nodes[candidate_index]) && !expr_is_op(table->nodes[candidate_index], &ops_div))
            continue;
        for (size_t root_index = 0u; root_index < root_count; ++root_index)
            occurrences += function_count_factored_occurrences(roots[root_index], table->nodes[candidate_index],
                                                               false);
        if (occurrences > table->incoming[candidate_index])
            table->incoming[candidate_index] = occurrences;
    }
}

static bool function_temporary_table_contains(const function_temporary_table_t *table, const expr_t *node)
{
    for (size_t index = 0u; index < table->count; ++index) {
        if (table->nodes[index] == node || expr_struct_eq(table->nodes[index], node))
            return true;
    }
    return false;
}

static bool function_node_is_constant(const expr_t *node)
{
    if (!node)
        return true;
    if (expr_is_var(node))
        return false;
    if (expr_is_const(node))
        return true;
    return function_node_is_constant(node->a) && function_node_is_constant(node->b);
}

static bool function_temporary_name_is_available(const char *name, const varlist_t *variables,
                                                 const varlist_t *constants)
{
    for (size_t index = 0u; index < variables->count; ++index) {
        if (strcmp(name, expr_name_or_default(variables->vars[index], "x")) == 0)
            return false;
    }
    for (size_t index = 0u; index < constants->count; ++index) {
        if (strcmp(name, expr_name_or_default(constants->vars[index], "x")) == 0)
            return false;
    }
    return true;
}

static bool function_temporary_table_name_is_available(const function_temporary_table_t *table, const char *name,
                                                        const varlist_t *variables, const varlist_t *constants)
{
    if (!function_temporary_name_is_available(name, variables, constants))
        return false;
    for (size_t index = 0u; index < table->count; ++index) {
        if (strcmp(name, table->names[index]) == 0)
            return false;
    }
    return true;
}

static bool function_temporary_table_append(function_temporary_table_t *table, const expr_t *node,
                                            const varlist_t *variables, const varlist_t *constants)
{
    char candidate[48];
    bool is_constant = function_node_is_constant(node);
    size_t ordinal = 1u;

    /* Bounds and argument packs are syntax metadata, never standalone expressions. */
    if (expr_is_op(node, &ops_argument_list))
        return true;

    if (table->count == table->capacity) {
        size_t capacity = table->capacity ? table->capacity * 2u : 16u;
        const expr_t **nodes = realloc(table->nodes, capacity * sizeof(*nodes));
        char **names;
        bool *constant_flags;

        if (!nodes)
            return false;
        table->nodes = nodes;
        names = realloc(table->names, capacity * sizeof(*names));
        if (!names)
            return false;
        table->names = names;
        constant_flags = realloc(table->constants, capacity * sizeof(*constant_flags));
        if (!constant_flags)
            return false;
        table->constants = constant_flags;
        table->capacity = capacity;
    }

    do {
        snprintf(candidate, sizeof(candidate), "%c%zu", is_constant ? 'c' : 'v', ordinal++);
    } while (!function_temporary_table_name_is_available(table, candidate, variables, constants));

    table->names[table->count] = expr_tostring_xstrdup(candidate);
    if (!table->names[table->count])
        return false;
    table->nodes[table->count] = node;
    table->constants[table->count] = is_constant;
    table->count++;
    return true;
}

static void function_temporary_table_group_constants(function_temporary_table_t *table)
{
    size_t constant_count = 0u;

    if (!table)
        return;

    for (size_t index = 0u; index < table->count; ++index) {
        const expr_t *node;
        char *name;

        if (!table->constants[index])
            continue;

        node = table->nodes[index];
        name = table->names[index];
        for (size_t move = index; move > constant_count; --move) {
            table->nodes[move] = table->nodes[move - 1u];
            table->names[move] = table->names[move - 1u];
            table->constants[move] = table->constants[move - 1u];
        }
        table->nodes[constant_count] = node;
        table->names[constant_count] = name;
        table->constants[constant_count] = true;
        constant_count++;
    }
}

static const char *function_temporary_reciprocal_exp_name(const function_temporary_table_t *table, size_t index)
{
    const expr_t *node;
    const expr_t *argument;
    const expr_t *opposite;
    bool argument_is_negative;

    if (!table || index >= table->count || !(node = table->nodes[index]) ||
        !expr_is_op(node, &ops_exp) || !(argument = node->a))
        return NULL;
    argument_is_negative = expr_is_op(argument, &ops_neg) && argument->a;
    opposite = argument_is_negative ? argument->a : argument;
    for (size_t candidate = 0u; candidate < index; ++candidate) {
        const expr_t *prior = table->nodes[candidate];
        const expr_t *prior_argument;

        if (!prior || !expr_is_op(prior, &ops_exp) || !(prior_argument = prior->a))
            continue;
        if (argument_is_negative) {
            if (expr_struct_eq(prior_argument, opposite))
                return table->names[candidate];
        } else if (expr_is_op(prior_argument, &ops_neg) && prior_argument->a &&
                   expr_struct_eq(prior_argument->a, opposite)) {
            return table->names[candidate];
        }
    }
    return NULL;
}

static void emit_function_temporary_value(sbuf_t *buffer, const function_temporary_table_t *table, size_t index)
{
    const char *reciprocal_exp = function_temporary_reciprocal_exp_name(table, index);

    if (reciprocal_exp) {
        sbuf_puts(buffer, "1/");
        sbuf_puts(buffer, reciprocal_exp);
        return;
    }
    emit_func_with_temporaries(table->nodes[index], buffer, PREC_LOWEST, table->nodes,
                               (const char *const *)table->names, index, table->nodes[index]);
}

static size_t function_count_uncached_occurrences(const expr_t *node, const expr_t *candidate,
                                                  const function_temporary_table_t *temporaries)
{
    if (!node || !candidate)
        return 0u;
    if (node == candidate || expr_struct_eq(node, candidate))
        return 1u;
    if (function_temporary_table_contains(temporaries, node))
        return 0u;
    return function_count_uncached_occurrences(node->a, candidate, temporaries) +
           function_count_uncached_occurrences(node->b, candidate, temporaries);
}

static bool function_temporary_table_caches_exp_of(const function_temporary_table_t *temporaries,
                                                   const expr_t *argument)
{
    if (!temporaries || !argument)
        return false;
    for (size_t index = 0u; index < temporaries->count; ++index) {
        const expr_t *temporary = temporaries->nodes[index];

        if (expr_is_op(temporary, &ops_exp) && temporary->a && expr_struct_eq(temporary->a, argument))
            return true;
    }
    return false;
}

static void function_prune_single_use_temporaries(function_temporary_table_t *table,
                                                  const expr_t *const *roots, size_t count)
{
    for (size_t index = table->count; index-- > 0u;) {
        const expr_t *candidate = table->nodes[index];
        size_t uses = 0u;
        sbuf_t text;

        for (size_t root = 0u; root < count; ++root)
            uses += function_count_uncached_occurrences(roots[root], candidate, table);
        for (size_t other = 0u; other < table->count; ++other) {
            if (other != index) {
                uses += function_count_uncached_occurrences(table->nodes[other]->a, candidate, table);
                uses += function_count_uncached_occurrences(table->nodes[other]->b, candidate, table);
            }
        }
        if (uses >= 2u)
            continue;
        sbuf_init(&text);
        emit_func_with_temporaries(candidate, &text, PREC_LOWEST, table->nodes,
                                   (const char *const *)table->names, table->count, candidate);
        bool short_value = sbuf_len(&text) <= 64u;

        sbuf_free(&text);
        if (uses != 0u && !short_value)
            continue;
        free(table->names[index]);
        for (size_t move = index + 1u; move < table->count; ++move) {
            table->nodes[move - 1u] = table->nodes[move];
            table->names[move - 1u] = table->names[move];
            table->constants[move - 1u] = table->constants[move];
        }
        --table->count;
    }
}

static bool function_small_subtree(const expr_t *node, size_t *budget)
{
    if (!node)
        return true;
    if (*budget == 0u)
        return false;
    --*budget;
    return function_small_subtree(node->a, budget) && function_small_subtree(node->b, budget);
}

static bool function_collect_shared_temporaries(const expr_t *node, const expr_t *root,
                                                const function_dag_table_t *dag,
                                                function_temporary_table_t *temporaries,
                                                const varlist_t *variables, const varlist_t *constants)
{
    const expr_t *first_child;
    size_t dag_index;
    size_t inline_budget = 8u;

    if (!node || expr_is_const(node) || expr_is_var(node) || function_temporary_table_contains(temporaries, node))
        return true;
    dag_index = function_dag_table_find(dag, node);
    if (node != root && dag_index != (size_t)-1 && dag->incoming[dag_index] >= 2u && expr_is_op(node, &ops_exp) &&
        function_small_subtree(node->a, &inline_budget))
        return function_temporary_table_append(temporaries, node, variables, constants);
    if (node != root && dag_index != (size_t)-1 && dag->incoming[dag_index] >= 2u &&
        function_temporary_table_caches_exp_of(temporaries, node) &&
        function_count_uncached_occurrences(root, node, temporaries) < 2u)
        return true;
    if (node != root && dag_index != (size_t)-1 && dag->incoming[dag_index] >= 2u &&
        expr_is_op(node, &ops_neg)) {
        if (node->a && (expr_is_const(node->a) || expr_is_var(node->a)))
            return true;
        return function_temporary_table_append(temporaries, node, variables, constants);
    }
    first_child = expr_is_op(node, &ops_exp) && expr_is_op(node->a, &ops_neg) && node->a->a ? node->a->a : node->a;
    if (!function_collect_shared_temporaries(first_child, root, dag, temporaries, variables, constants) ||
        !function_collect_shared_temporaries(node->b, root, dag, temporaries, variables, constants))
        return false;
    if (node == root)
        return true;
    if (dag_index == (size_t)-1 || dag->incoming[dag_index] < 2u)
        return true;
    /* Packing nodes are an internal representation detail of variadic
     * hypergeometric functions, not expressions in the MARS language. */
    if (expr_is_op(node, &ops_argument_list))
        return true;
    if (node->ops->arity == EXPR_OP_UNARY && node->a && !expr_is_const(node->a) && !expr_is_var(node->a) &&
        !expr_is_op(node->a, &ops_neg) &&
        !function_temporary_table_contains(temporaries, node->a) &&
        !function_temporary_table_append(temporaries, node->a, variables, constants))
        return false;
    return function_temporary_table_append(temporaries, node, variables, constants);
}

static bool function_append_hierarchical_temporary(const expr_t *node, function_temporary_table_t *temporaries,
                                                   const varlist_t *variables, const varlist_t *constants)
{
    sbuf_t rendered;

    if (!node || expr_is_const(node) || expr_is_var(node) || function_temporary_table_contains(temporaries, node))
        return true;

    sbuf_init(&rendered);
    emit_func_with_temporaries(node, &rendered, PREC_LOWEST, temporaries->nodes,
                               (const char *const *)temporaries->names, temporaries->count, node);
    if (sbuf_len(&rendered) + strlen("    const r1 = .") > 120u) {
        if (!function_append_hierarchical_temporary(node->a, temporaries, variables, constants) ||
            !function_append_hierarchical_temporary(node->b, temporaries, variables, constants)) {
            sbuf_free(&rendered);
            return false;
        }
    }
    sbuf_free(&rendered);
    return function_temporary_table_append(temporaries, node, variables, constants);
}

static bool function_append_additive_term_temporaries(const expr_t *node, function_temporary_table_t *temporaries,
                                                      const varlist_t *variables, const varlist_t *constants)
{
    if (!node || expr_is_const(node) || expr_is_var(node))
        return true;
    if (expr_is_op(node, &ops_add) || expr_is_op(node, &ops_sub))
        return function_append_additive_term_temporaries(node->a, temporaries, variables, constants) &&
               function_append_additive_term_temporaries(node->b, temporaries, variables, constants);
    if (expr_is_op(node, &ops_neg) && node->a)
        node = node->a;
    return function_temporary_table_append(temporaries, node, variables, constants);
}

static bool function_append_readable_temporaries(const expr_t *node, function_temporary_table_t *temporaries,
                                                 const varlist_t *variables, const varlist_t *constants)
{
    if (node && (expr_is_op(node, &ops_add) || expr_is_op(node, &ops_sub)))
        return function_append_additive_term_temporaries(node, temporaries, variables, constants);
    if (node && expr_is_mul(node) && node->a && node->b) {
        if (expr_is_op(node->a, &ops_add) || expr_is_op(node->a, &ops_sub))
            return function_append_additive_term_temporaries(node->a, temporaries, variables, constants) &&
                   function_append_hierarchical_temporary(node->b, temporaries, variables, constants);
        if (expr_is_op(node->b, &ops_add) || expr_is_op(node->b, &ops_sub))
            return function_append_hierarchical_temporary(node->a, temporaries, variables, constants) &&
                   function_append_additive_term_temporaries(node->b, temporaries, variables, constants);
    }
    return function_append_hierarchical_temporary(node, temporaries, variables, constants);
}

static bool function_append_root_readable_temporaries(const expr_t *root, function_temporary_table_t *temporaries,
                                                      const varlist_t *variables, const varlist_t *constants)
{
    if (root && (expr_is_op(root, &ops_add) || expr_is_op(root, &ops_sub)))
        return function_append_additive_term_temporaries(root, temporaries, variables, constants);
    return root && function_append_readable_temporaries(root->a, temporaries, variables, constants) &&
           function_append_readable_temporaries(root->b, temporaries, variables, constants);
}

static bool function_root_has_explicit_integral_cartesian_output(const expr_t *root)
{
    expr_t *real = NULL;
    expr_t *imaginary = NULL;
    bool has_imaginary = false;
    bool explicit_output = root && (expr_is_op(root, &ops_Ei) || expr_is_op(root, &ops_Li)) &&
                           expr_cartesian_parts_for_display(root->a, &real, &imaginary, &has_imaginary) &&
                           has_imaginary;

    expr_free(imaginary);
    expr_free(real);
    return explicit_output;
}

/* Index-dependent expressions must stay inside their binding operator, never in outer temporaries. */
static bool function_contains_bound_operator(const expr_t *expr)
{
    return expr && (expr_is_op(expr, &ops_summation) || expr_is_op(expr, &ops_product) ||
                    expr_is_op(expr, &ops_integral) || expr_is_formal_derivative(expr) ||
                    expr_is_integral_transform(expr) || function_contains_bound_operator(expr->a) ||
                    function_contains_bound_operator(expr->b));
}

static void emit_function_body(sbuf_t *b, const expr_t *root, const varlist_t *variables, const varlist_t *constants,
                               bool preserve_operations)
{
    if (!preserve_operations && expr_is_integral_transform(root)) {
        expr_t *result = expr_transform_result(root);
        if (result) {
            emit_function_body(b, result, variables, constants, false);
            expr_free(result);
            return;
        }
    }
    if (expr_is_op(root, &ops_real_domain)) {
        sbuf_puts(b, "    if (");
        size_t line_width = strlen("    if (");
        for (const expr_t *pair = root->b; pair; pair = pair->b->b) {
            sbuf_t condition;
            sbuf_init(&condition);
            const expr_t *nonzero = expr_domain_nonzero_operand(pair);
            if (expr_is_op(pair->a, &ops_real_greater) || expr_is_op(pair->a, &ops_real_at_least)) {
                sbuf_puts(&condition, "realpart(");
                emit_func(pair->a->a, &condition, PREC_LOWEST);
                sbuf_puts(&condition, ") == ");
                emit_func(pair->a->a, &condition, PREC_ADD);
                sbuf_puts(&condition, " && realpart(");
                emit_func(pair->a->b, &condition, PREC_LOWEST);
                sbuf_puts(&condition, ") == ");
                emit_func(pair->a->b, &condition, PREC_ADD);
                sbuf_puts(&condition, " && abs(");
                emit_func(pair->a->a, &condition, PREC_LOWEST);
                sbuf_puts(&condition, ") < @inf && abs(");
                emit_func(pair->a->b, &condition, PREC_LOWEST);
                sbuf_puts(&condition, ") < @inf && ");
                emit_func(pair->a->a, &condition, PREC_ADD);
                sbuf_puts(&condition, expr_is_op(pair->a, &ops_real_at_least) ? " >= " : " > ");
                emit_func(pair->a->b, &condition, PREC_ADD);
            } else if (nonzero) {
                emit_func(nonzero, &condition, PREC_ADD);
                sbuf_puts(&condition, " != 0");
            } else if (expr_is_op(pair->a, &ops_real_parameter)) {
                sbuf_puts(&condition, "realpart(");
                emit_func(pair->a->a, &condition, PREC_LOWEST);
                sbuf_puts(&condition, ") == ");
                emit_func(pair->a->a, &condition, PREC_ADD);
            } else if (expr_is_op(pair->a, &ops_nonnegative_integer)) {
                const expr_t *value = pair->a->a;
                sbuf_puts(&condition, "realpart(");
                emit_func(value, &condition, PREC_LOWEST);
                sbuf_puts(&condition, ") == ");
                emit_func(value, &condition, PREC_ADD);
                sbuf_puts(&condition, " && ");
                emit_func(value, &condition, PREC_ADD);
                sbuf_puts(&condition, " >= 0 && floor(");
                emit_func(value, &condition, PREC_LOWEST);
                sbuf_puts(&condition, ") == ");
                emit_func(value, &condition, PREC_ADD);
            } else {
                sbuf_puts(&condition, "realpart(");
                emit_func(pair->a, &condition, PREC_LOWEST);
                sbuf_puts(&condition, ") > ");
                emit_func(pair->b->a, &condition, PREC_ADD);
                number_t limit = NUM_ZERO;
                bool real_limit = expr_is_op(pair->b->a, &ops_real_bound) ||
                                  (expr_match_const_value(pair->b->a, &limit) &&
                                   num_is_finite(limit) && num_is_real(limit));
                num_destroy(&limit);
                if (!real_limit) {
                    sbuf_puts(&condition, " && realpart(");
                    emit_func(pair->b->a, &condition, PREC_LOWEST);
                    sbuf_puts(&condition, ") == ");
                    emit_func(pair->b->a, &condition, PREC_ADD);
                }
            }
            if (pair != root->b) {
                if (line_width + strlen(" && ") + sbuf_len(&condition) + strlen(") {") > 120u) {
                    sbuf_puts(b, " &&\n        ");
                    line_width = 8u;
                } else {
                    sbuf_puts(b, " && ");
                    line_width += strlen(" && ");
                }
            }
            char *condition_text = sbuf_to_c_string(&condition);
            if (condition_text)
                sbuf_puts(b, condition_text);
            line_width += sbuf_len(&condition);
            free(condition_text);
            sbuf_free(&condition);
        }
        sbuf_puts(b, ") {\n");
        sbuf_t body;
        sbuf_init(&body);
        emit_function_body(&body, root->a, variables, constants, preserve_operations);
        char *text = sbuf_to_c_string(&body);
        if (text) {
            for (char *line = text; *line;) {
                char *newline = strchr(line, '\n');
                if (newline)
                    *newline = '\0';
                if (*line)
                    sbuf_puts(b, "    ");
                sbuf_puts(b, line);
                if (!newline)
                    break;
                sbuf_putc(b, '\n');
                line = newline + 1;
            }
        }
        free(text);
        sbuf_free(&body);
        sbuf_puts(b, "    } else {\n        return @nan.\n    }\n");
        return;
    }
    if (preserve_operations) {
        sbuf_puts(b, "    return ");
        emit_func_operations(root, b, PREC_LOWEST);
        sbuf_puts(b, ".\n");
        return;
    }
    function_dag_table_t dag;
    function_temporary_table_t temporaries;
    sbuf_t direct;
    expr_t *order = NULL;
    expr_t *closed = expr_infinite_power_sum_closed_form(root, &order);

    if (closed && order) {
        expr_t *display_closed = expr_display_simplified(closed);

        sbuf_puts(b, "    if (realpart(");
        emit_func(order, b, PREC_LOWEST);
        sbuf_puts(b, ") > 1) {\n        return ");
        emit_func(display_closed ? display_closed : closed, b, PREC_LOWEST);
        sbuf_puts(b, ".\n    } else {\n        `` No convergent series value outside this domain.\n"
                     "        return @nan.\n    }\n");
        expr_free(closed);
        expr_free(display_closed);
        expr_free(order);
        return;
    }
    expr_free(closed);
    expr_free(order);

    const expr_t *finite_order = NULL;
    const expr_t *finite_endpoint = NULL;
    if (expr_series_zeta_difference_parts(root, &finite_order, &finite_endpoint)) {
        sbuf_puts(b, "    if (");
        emit_func(finite_order, b, PREC_LOWEST);
        sbuf_puts(b, " == 1) {\n        return digamma(");
        emit_func(finite_endpoint, b, PREC_LOWEST);
        sbuf_puts(b, ") + @eulermascheroni.\n    } else {\n        return ");
        emit_func(root, b, PREC_LOWEST);
        sbuf_puts(b, ".\n    }\n");
        return;
    }

    function_dag_table_init(&dag);
    function_temporary_table_init(&temporaries);

    if (function_root_has_explicit_integral_cartesian_output(root)) {
        (void)emit_func_integral_cartesian_body(root, b);
        return;
    }

    if (function_contains_bound_operator(root)) {
        sbuf_puts(b, "    return ");
        emit_func(root, b, PREC_LOWEST);
        sbuf_puts(b, ".\n");
        return;
    }

    if (function_dag_table_register(&dag, root) == (size_t)-1) {
        function_dag_table_free(&dag);
        function_temporary_table_free(&temporaries);
        sbuf_puts(b, "    return ");
        emit_func(root, b, PREC_LOWEST);
        sbuf_puts(b, ".\n");
        return;
    }
    function_dag_table_register_factored_occurrences(&dag, &root, 1u);
    if (!function_collect_shared_temporaries(root, root, &dag, &temporaries, variables, constants)) {
        function_dag_table_free(&dag);
        function_temporary_table_free(&temporaries);
        sbuf_puts(b, "    return ");
        emit_func(root, b, PREC_LOWEST);
        sbuf_puts(b, ".\n");
        return;
    }

    sbuf_init(&direct);
    emit_func_with_temporaries(root, &direct, PREC_LOWEST, temporaries.nodes,
                               (const char *const *)temporaries.names, temporaries.count, root);
    if (sbuf_len(&direct) + strlen("    return .") > 105u &&
        !function_append_root_readable_temporaries(root, &temporaries, variables, constants)) {
        sbuf_free(&direct);
        function_dag_table_free(&dag);
        function_temporary_table_free(&temporaries);
        sbuf_puts(b, "    return ");
        emit_func(root, b, PREC_LOWEST);
        sbuf_puts(b, ".\n");
        return;
    }
    sbuf_free(&direct);

    if (temporaries.count == 0u) {
        function_dag_table_free(&dag);
        function_temporary_table_free(&temporaries);
        sbuf_puts(b, "    return ");
        emit_func(root, b, PREC_LOWEST);
        sbuf_puts(b, ".\n");
        return;
    }

    function_temporary_table_group_constants(&temporaries);
    for (size_t index = 0u; index < temporaries.count; ++index) {
        if (index > 0u && temporaries.constants[index - 1u] && !temporaries.constants[index])
            sbuf_putc(b, '\n');
        sbuf_puts(b, "    ");
        if (temporaries.constants[index])
            sbuf_puts(b, "const ");
        sbuf_puts(b, temporaries.names[index]);
        sbuf_puts(b, " = ");
        emit_function_temporary_value(b, &temporaries, index);
        sbuf_puts(b, ".\n");
    }
    sbuf_putc(b, '\n');
    sbuf_puts(b, "    return ");
    emit_func_with_temporaries(root, b, PREC_LOWEST, temporaries.nodes, (const char *const *)temporaries.names,
                               temporaries.count, root);
    sbuf_puts(b, ".\n");
    function_dag_table_free(&dag);
    function_temporary_table_free(&temporaries);
}

/* Build one temporary plan shared by several function expression roots. */
expr_function_temporaries_t *expr_function_temporaries_new(const expr_t *const *roots, size_t count)
{
    expr_function_temporaries_t *plan = calloc(1u, sizeof(*plan));
    function_dag_table_t dag;
    bool ok = plan != NULL;

    if (!plan)
        return NULL;

    function_temporary_table_init(&plan->temporaries);
    autoname_init(&plan->autonames);
    varlist_init(&plan->variables);
    varlist_init(&plan->constants);
    function_dag_table_init(&dag);

    for (size_t index = 0u; ok && index < count; ++index) {
        if (!roots[index])
            continue;
        assign_unnamed_vars_dfs((expr_t *)roots[index], &plan->autonames);
        find_vars_dfs(roots[index], &plan->variables);
        find_explicit_named_consts_dfs(roots[index], &plan->constants);
        find_named_consts_dfs(roots[index], &plan->constants);
        ok = function_dag_table_register(&dag, roots[index]) != (size_t)-1;
    }

    if (ok)
        function_dag_table_register_factored_occurrences(&dag, roots, count);

    for (size_t index = 0u; ok && index < count; ++index) {
        if (roots[index])
            ok = function_collect_shared_temporaries(roots[index], roots[index], &dag, &plan->temporaries,
                                                     &plan->variables, &plan->constants);
    }

    for (size_t index = 0u; ok && index < count; ++index) {
        size_t occurrences = 0u;

        if (!roots[index] || expr_is_const(roots[index]) || expr_is_var(roots[index]) ||
            function_temporary_table_contains(&plan->temporaries, roots[index]))
            continue;
        for (size_t candidate = 0u; candidate < count; ++candidate) {
            if (roots[candidate] &&
                (roots[candidate] == roots[index] || expr_struct_eq(roots[candidate], roots[index])))
                occurrences++;
        }
        if (occurrences > 1u)
            ok = function_temporary_table_append(&plan->temporaries, roots[index], &plan->variables,
                                                 &plan->constants);
    }

    for (size_t index = 0u; ok && index < count; ++index) {
        sbuf_t direct;

        if (!roots[index])
            continue;
        sbuf_init(&direct);
        emit_func_with_temporaries(roots[index], &direct, PREC_LOWEST, plan->temporaries.nodes,
                                   (const char *const *)plan->temporaries.names, plan->temporaries.count,
                                   roots[index]);
        if (sbuf_len(&direct) + strlen("    return .") > 130u)
            ok = function_append_hierarchical_temporary(roots[index]->a, &plan->temporaries, &plan->variables,
                                                        &plan->constants) &&
                 function_append_hierarchical_temporary(roots[index]->b, &plan->temporaries, &plan->variables,
                                                        &plan->constants);
        sbuf_free(&direct);
    }

    function_dag_table_free(&dag);
    if (!ok) {
        expr_function_temporaries_free(plan);
        return NULL;
    }
    function_prune_single_use_temporaries(&plan->temporaries, roots, count);
    function_temporary_table_group_constants(&plan->temporaries);
    size_t variable_ordinal = 1u;
    size_t constant_ordinal = 1u;
    for (size_t index = 0u; index < plan->temporaries.count; ++index) {
        char name[48];
        bool constant = plan->temporaries.constants[index];
        size_t *ordinal = constant ? &constant_ordinal : &variable_ordinal;

        do {
            snprintf(name, sizeof(name), "%c%zu", constant ? 'c' : 'v', (*ordinal)++);
        } while (!function_temporary_name_is_available(name, &plan->variables, &plan->constants));
        free(plan->temporaries.names[index]);
        plan->temporaries.names[index] = expr_tostring_xstrdup(name);
    }
    return plan;
}

static void function_prune_conjugate_temporaries(function_temporary_table_t *table)
{
    /* An overbar on an existing short binding needs no separate mathematical definition. */
    for (size_t index = table->count; index-- > 0u;) {
        const expr_t *candidate = table->nodes[index];
        if (!expr_is_op(candidate, &ops_conj) || !function_temporary_table_contains(table, candidate->a))
            continue;
        free(table->names[index]);
        for (size_t move = index + 1u; move < table->count; ++move) {
            table->nodes[move - 1u] = table->nodes[move];
            table->names[move - 1u] = table->names[move];
            table->constants[move - 1u] = table->constants[move];
        }
        --table->count;
    }
}

/* Prefer short, parseable names for a bounded mathematical definition block. */
expr_function_temporaries_t *expr_mathematical_temporaries_new(const expr_t *const *roots, size_t count)
{
    expr_function_temporaries_t *plan = expr_function_temporaries_new(roots, count);
    char name[2] = {'A', '\0'};

    if (!plan)
        return NULL;
    function_prune_conjugate_temporaries(&plan->temporaries);
    for (size_t i = 0u; i < plan->temporaries.count; ++i) {
        while (name[0] <= 'Z' && !function_temporary_name_is_available(name, &plan->variables, &plan->constants))
            ++name[0];
        char *copy = name[0] <= 'Z' ? expr_tostring_xstrdup(name) : NULL;
        if (!copy) {
            expr_function_temporaries_free(plan);
            return NULL;
        }
        free(plan->temporaries.names[i]);
        plan->temporaries.names[i] = copy;
        ++name[0];
    }
    return plan;
}

static size_t domain_projection_hash(const void *key)
{
    return expr_struct_hash(*(const expr_t *const *)key);
}

static int domain_projection_compare(const void *left, const void *right)
{
    const expr_t *a = *(const expr_t *const *)left, *b = *(const expr_t *const *)right;
    return expr_struct_eq(a, b) ? 0 : (uintptr_t)a < (uintptr_t)b ? -1 : 1;
}

/* A bounded DAG index identifies projection operands without repeatedly scanning the condition list. */
static bool domain_projection_index(const expr_t *node, dictionary_t *index, unsigned depth, size_t *visited,
                                     size_t *candidates)
{
    if (!node)
        return true;
    if (depth >= 128u)
        return false;
    unsigned char flags = 0u;
    if (dictionary_get(index, &node, &flags) && (flags & 2u))
        return true;
    if (++*visited > 256u)
        return false;
    flags |= 2u;
    if (!dictionary_set(index, &node, &flags))
        return false;
    if (expr_is_op(node, &ops_real_bound) || expr_is_op(node, &ops_imag_coordinate)) {
        const expr_t *operand = node->a;
        flags = 0u;
        dictionary_get(index, &operand, &flags);
        if (!(flags & 1u) && !expr_is_const(operand) && !expr_is_var(operand)) {
            char *text = expr_to_string(operand, style_UNBOUND);
            bool lengthy = text && strlen(text) >= 18u;
            free(text);
            if (lengthy) {
                flags |= 1u;
                ++*candidates;
                if (!dictionary_set(index, &operand, &flags))
                    return false;
            }
        }
    }
    return domain_projection_index(node->a, index, depth + 1u, visited, candidates) &&
           domain_projection_index(node->b, index, depth + 1u, visited, candidates);
}

/* Abbreviate only long repeated coordinates in a small domain, rather than introducing many trivial definitions. */
expr_function_temporaries_t *expr_domain_temporaries_new(const expr_t *expression, const expr_t *reserved)
{
    if (!expr_is_op(expression, &ops_real_domain))
        return NULL;
    dictionary_t *index = dictionary_create(sizeof(expr_t *), sizeof(unsigned char), domain_projection_hash,
        domain_projection_compare, NULL, NULL, NULL, NULL, NULL);
    size_t visited = 0u, candidates = 0u;
    bool ready = index && domain_projection_index(expression, index, 0u, &visited, &candidates) && candidates;
    const expr_t *roots[] = {expression, reserved};
    expr_function_temporaries_t *plan = ready ? expr_mathematical_temporaries_new(roots, 2u) : NULL;
    bool selected[26] = {false};
    size_t count = 0u;
    for (size_t i = 0u; plan && i < plan->temporaries.count; ++i) {
        unsigned char flags = 0u;
        const expr_t *node = plan->temporaries.nodes[i];
        if (!dictionary_get(index, &node, &flags) || !(flags & 1u))
            continue;
        selected[i] = true;
        ++count;
    }
    dictionary_destroy(index);
    if (!plan || !count || count > 2u) {
        expr_function_temporaries_free(plan);
        return NULL;
    }
    size_t next = 0u;
    for (size_t i = 0u; i < plan->temporaries.count; ++i) {
        if (!selected[i]) {
            free(plan->temporaries.names[i]);
            continue;
        }
        plan->temporaries.nodes[next] = plan->temporaries.nodes[i];
        plan->temporaries.names[next] = plan->temporaries.names[i];
        plan->temporaries.constants[next++] = plan->temporaries.constants[i];
    }
    plan->temporaries.count = next;
    expr_bindings_t *bindings = expr_bindings_from_expr_internal(expression);
    expr_bindings_t *reserved_bindings = expr_bindings_from_expr_internal(reserved);
    unsigned ordinal = 0u;
    for (size_t i = 0u; i < next; ++i) {
        char name[2] = {0};
        do {
            name[0] = (char)('a' + (20u + ordinal++) % 26u);
        } while (ordinal <= 26u && (expr_bindings_get(bindings, name) || expr_bindings_get(reserved_bindings, name) ||
                                    name[0] == 'e' || name[0] == 'i'));
        char *copy = ordinal <= 26u ? expr_tostring_xstrdup(name) : NULL;
        if (!copy) {
            expr_bindings_free(bindings);
            expr_bindings_free(reserved_bindings);
            expr_function_temporaries_free(plan);
            return NULL;
        }
        free(plan->temporaries.names[i]);
        plan->temporaries.names[i] = copy;
    }
    expr_bindings_free(bindings);
    expr_bindings_free(reserved_bindings);
    return plan;
}

/* Snapshot all numerical guards while replacing selected expressions by their mathematical display names. */
TeX_context_t *expr_temporaries_result_context(const expr_function_temporaries_t *plan, const expr_t *expression)
{
    return plan ? expr_notation_temporaries_context(expression, plan->temporaries.nodes,
        (const char *const *)plan->temporaries.names, plan->temporaries.count, true) : NULL;
}

/* Render declarations from a shared function-temporary plan. */
string_t *expr_function_temporaries_declarations_text(const expr_function_temporaries_t *plan)
{
    sbuf_t buffer;
    string_t *text;

    if (!plan)
        return NULL;
    sbuf_init(&buffer);
    for (size_t index = 0u; index < plan->temporaries.count; ++index) {
        if (index > 0u && plan->temporaries.constants[index - 1u] && !plan->temporaries.constants[index])
            sbuf_putc(&buffer, '\n');
        sbuf_puts(&buffer, "    ");
        if (plan->temporaries.constants[index])
            sbuf_puts(&buffer, "const ");
        sbuf_puts(&buffer, plan->temporaries.names[index]);
        sbuf_puts(&buffer, " = ");
        emit_function_temporary_value(&buffer, &plan->temporaries, index);
        sbuf_puts(&buffer, ".\n");
    }
    if (plan->temporaries.count > 0u)
        sbuf_putc(&buffer, '\n');
    text = sbuf_to_string(&buffer);
    sbuf_free(&buffer);
    return text;
}

/* Render one expression using a shared function-temporary plan. */
string_t *expr_function_temporaries_expression_text(const expr_function_temporaries_t *plan, const expr_t *expr)
{
    sbuf_t buffer;
    string_t *text;

    if (!plan || !expr)
        return NULL;
    sbuf_init(&buffer);
    emit_func_with_temporaries(expr, &buffer, PREC_LOWEST, plan->temporaries.nodes,
                               (const char *const *)plan->temporaries.names, plan->temporaries.count, NULL);
    text = sbuf_to_string(&buffer);
    sbuf_free(&buffer);
    return text;
}

/* Render exact mathematical definitions in dependency order. */
string_t *expr_temporaries_math_definitions(const expr_function_temporaries_t *plan, style_t style)
{
    if (!plan || (style != style_UNBOUND && style != style_LATEX))
        return NULL;
    if (style == style_LATEX) {
        size_t count = plan->temporaries.count;
        string_t **names = count ? calloc(count, sizeof *names) : NULL;
        TeX_t **values = count ? calloc(count, sizeof *values) : NULL;
        bool ok = !count || (names && values);
        for (size_t i = 0u; ok && i < count; ++i) {
            names[i] = string_new_with(plan->temporaries.names[i]);
            TeX_context_t *context = expr_notation_temporaries_context(plan->temporaries.nodes[i],
                plan->temporaries.nodes, (const char *const *)plan->temporaries.names, i, false);
            values[i] = context ? TeX_from_context(context) : NULL;
            TeX_context_free(context);
            ok = names[i] && values[i];
        }
        string_t *result = ok ? TeX_format_definitions((const string_t *const *)names,
                                                         (const TeX_t *const *)values, count) : NULL;
        for (size_t i = 0u; i < count; ++i) {
            if (names)
                string_free(names[i]);
            if (values)
                TeX_free(values[i]);
        }
        free(values);
        free(names);
        return result;
    }
    sbuf_t buffer;
    sbuf_init(&buffer);
    for (size_t i = 0u; i < plan->temporaries.count; ++i) {
        if (i)
            sbuf_putc(&buffer, '\n');
        emit_name(&buffer, plan->temporaries.names[i]);
        sbuf_puts(&buffer, " = ");
        emit_math_with_temporaries(plan->temporaries.nodes[i], &buffer, plan->temporaries.nodes,
                                   (const char *const *)plan->temporaries.names, i);
    }
    string_t *text = sbuf_to_string(&buffer);
    sbuf_free(&buffer);
    return text;
}

/* Render a mathematical row with shared exact subexpressions abbreviated. */
string_t *expr_temporaries_math_expression(const expr_function_temporaries_t *plan, const expr_t *expr, style_t style)
{
    if (!plan || !expr || (style != style_UNBOUND && style != style_LATEX))
        return NULL;
    if (style == style_LATEX) {
        TeX_context_t *context = expr_notation_temporaries_context(expr, plan->temporaries.nodes,
            (const char *const *)plan->temporaries.names, plan->temporaries.count, false);
        TeX_t *notation = context ? TeX_from_context(context) : NULL;
        string_t *result = notation ? TeX_render(notation) : NULL;
        TeX_free(notation);
        TeX_context_free(context);
        return result;
    }
    sbuf_t buffer;
    sbuf_init(&buffer);
    emit_math_with_temporaries(expr, &buffer, plan->temporaries.nodes,
                               (const char *const *)plan->temporaries.names, plan->temporaries.count);
    string_t *text = sbuf_to_string(&buffer);
    sbuf_free(&buffer);
    return text;
}

/* Release a shared function-temporary plan. */
void expr_function_temporaries_free(expr_function_temporaries_t *plan)
{
    if (!plan)
        return;
    function_temporary_table_free(&plan->temporaries);
    free(plan->variables.vars);
    free(plan->constants.vars);
    autoname_restore(&plan->autonames);
    free(plan);
}

/* Serialise a Cartesian result with explicit real and imaginary coefficient assignments. */
static string_t *expr_to_text_function_cartesian_mode(const expr_t *f, const expr_text_colours_t *colours)
{
    const expr_t *roots[2];
    expr_t *real = NULL;
    expr_t *imaginary = NULL;
    expr_function_temporaries_t *plan = NULL;
    string_t *declarations = NULL;
    string_t *real_text = NULL;
    string_t *imaginary_text = NULL;
    sbuf_t b;
    autoname_table_t vnames;
    varlist_t vl;
    varlist_t cl;
    string_t *out = NULL;
    bool has_imaginary = false;
    char real_name[48] = "p";
    char imaginary_name[48] = "q";

    /* Preserve already separated series instead of re-simplifying their coefficients independently. */
    if (f && expr_is_op(f, &ops_add) && expr_is_op(f->b, &ops_mul) &&
        expr_is_const(f->b->b) && num_eq(f->b->b->c, NUM_I)) {
        real = expr_clone(f->a);
        imaginary = expr_clone(f->b->a);
        has_imaginary = true;
    } else if (!f || !expr_cartesian_parts_for_display(f, &real, &imaginary, &has_imaginary) || !has_imaginary) {
        goto cleanup;
    }

    roots[0] = real;
    roots[1] = imaginary;
    plan = expr_function_temporaries_new(roots, 2u);
    declarations = plan ? expr_function_temporaries_declarations_text(plan) : NULL;
    real_text = plan ? expr_function_temporaries_expression_text(plan, real) : NULL;
    imaginary_text = plan ? expr_function_temporaries_expression_text(plan, imaginary) : NULL;
    if (!declarations || !real_text || !imaginary_text)
        goto cleanup;

    sbuf_init(&b);
    autoname_init(&vnames);
    assign_unnamed_vars_dfs((expr_t *)f, &vnames);
    varlist_init(&vl);
    find_vars_dfs(f, &vl);
    varlist_init(&cl);
    find_explicit_named_consts_dfs(f, &cl);
    find_named_consts_dfs(f, &cl);

    for (size_t index = 1u; !function_temporary_name_is_available(real_name, &vl, &cl); ++index)
        snprintf(real_name, sizeof(real_name), "p%zu", index);
    for (size_t index = 1u; !function_temporary_name_is_available(imaginary_name, &vl, &cl); ++index)
        snprintf(imaginary_name, sizeof(imaginary_name), "q%zu", index);

    sbuf_puts(&b, "expression expr(");
    emit_function_param_list(&b, &vl, &cl, colours);
    sbuf_puts(&b, ") {\n");
    sbuf_puts(&b, string_c_str(declarations));
    sbuf_puts(&b, "    ");
    sbuf_puts(&b, real_name);
    sbuf_puts(&b, " = ");
    sbuf_puts(&b, string_c_str(real_text));
    sbuf_puts(&b, ".\n    ");
    sbuf_puts(&b, imaginary_name);
    sbuf_puts(&b, " = ");
    sbuf_puts(&b, string_c_str(imaginary_text));
    sbuf_puts(&b, ".\n\n    return ");
    sbuf_puts(&b, real_name);
    sbuf_puts(&b, " + ");
    sbuf_puts(&b, imaginary_name);
    sbuf_puts(&b, ".i.\n}\n\n");
    emit_bindings(&b, &vl, false, colours);
    emit_bindings(&b, &cl, true, colours);
    sbuf_puts(&b, "output(expr(");
    emit_function_output_arg_list(&b, &vl, &cl, colours);
    sbuf_puts(&b, ")).");
    out = sbuf_to_string(&b);
    sbuf_free(&b);
    free(vl.vars);
    free(cl.vars);
    autoname_restore(&vnames);

cleanup:
    string_free(imaginary_text);
    string_free(real_text);
    string_free(declarations);
    expr_function_temporaries_free(plan);
    expr_free(imaginary);
    expr_free(real);
    return out;
}

/* Preserve the uncoloured Cartesian Function entry point for ordinary native callers. */
string_t *expr_to_text_function_cartesian(const expr_t *f)
{
    return expr_to_text_function_cartesian_mode(f, NULL);
}

/* Serialise one expression body using the notation accepted in a MARS function. */
string_t *expr_to_function_body_text(const expr_t *expr)
{
    sbuf_t buffer;
    autoname_table_t names;
    string_t *text;

    if (!expr)
        return string_new_with("NULL");

    sbuf_init(&buffer);
    autoname_init(&names);
    assign_unnamed_vars_dfs((expr_t *)expr, &names);
    emit_func(expr, &buffer, PREC_LOWEST);
    text = sbuf_to_string(&buffer);
    autoname_restore(&names);
    sbuf_free(&buffer);
    return text;
}

/* Serialise one expression body to an owned C string in MARS function notation. */
char *expr_to_function_body(const expr_t *expr)
{
    string_t *text = expr_to_function_body_text(expr);
    char *out = text ? expr_tostring_xstrdup(string_c_str(text)) : NULL;

    string_free(text);
    return out;
}

static string_t *expr_to_text_function_mode(const expr_t *f, bool preserve_transform, const expr_t *bindings,
                                            const expr_text_colours_t *colours)
{
    expr_cartesian_composition_t view;
    sbuf_t b;
    autoname_table_t vnames;
    varlist_t vl;
    varlist_t cl;
    const expr_t *g = f;
    expr_t *guarded_operation = NULL;
    const char *fname = "expr";
    string_t *out;

    if (!preserve_transform && !bindings && expr_cartesian_composition_init(f, &view)) {
        out = expr_to_text_function_cartesian_mode(view.expanded, colours);
        expr_cartesian_composition_clear(&view);
        if (out)
            return out;
    }

    sbuf_init(&b);

    if (f && f->binding_expr && !expr_is_const(f) && !expr_binding_expr_is_array(f->binding_expr)) {
        char *rhs = expr_binding_expr_to_function_string(f->binding_expr);

        if (rhs) {
            sbuf_puts(&b, "expression expr() {\n");
            sbuf_puts(&b, "    return ");
            emit_func_fragment(&b, rhs);
            sbuf_puts(&b, ".\n");
            sbuf_puts(&b, "}\n\n");
            sbuf_puts(&b, "output(expr()).");
            free(rhs);

            out = sbuf_to_string(&b);
            sbuf_free(&b);
            return out;
        }
    }

    if (preserve_transform || bindings) {
        const expr_t *operation = f;

        /* The result already combines authored and inferred restrictions. Use those once,
         * with the original operation as the guarded body rather than its evaluated formula. */
        while (expr_is_op(operation, &ops_real_domain))
            operation = operation->a;
        guarded_operation = expr_with_domain_of(operation, bindings);
        if (guarded_operation && guarded_operation->b)
            g = guarded_operation;
    }

    autoname_init(&vnames);
    assign_unnamed_vars_dfs((expr_t *)f, &vnames);

    varlist_init(&vl);
    if (bindings)
        find_vars_dfs(bindings, &vl);
    find_vars_dfs(g, &vl);

    varlist_init(&cl);
    if (bindings)
        find_named_consts_dfs(bindings, &cl);
    find_explicit_named_consts_dfs(f, &cl);
    find_named_consts_dfs(g, &cl);

    sbuf_puts(&b, "expression ");
    sbuf_puts(&b, fname);
    sbuf_putc(&b, '(');
    emit_function_param_list(&b, &vl, &cl, colours);
    sbuf_puts(&b, ") {\n");
    emit_function_body(&b, g, &vl, &cl, preserve_transform || bindings);
    sbuf_puts(&b, "}\n\n");

    emit_bindings(&b, &vl, false, colours);
    emit_bindings(&b, &cl, true, colours);
    sbuf_puts(&b, "output(");
    sbuf_puts(&b, fname);
    sbuf_putc(&b, '(');
    emit_function_output_arg_list(&b, &vl, &cl, colours);
    sbuf_puts(&b, ")).");

    out = sbuf_to_string(&b);
    sbuf_free(&b);
    free(vl.vars);
    free(cl.vars);
    autoname_restore(&vnames);
    expr_free(guarded_operation);
    return out;
}

string_t *expr_to_text_function(const expr_t *f)
{
    return expr_to_text_function_mode(f, false, NULL, NULL);
}

/* Render Function bindings with optional semantic display prefixes. */
string_t *expr_to_text_function_coloured(const expr_t *f, const expr_text_colours_t *colours)
{
    return expr_to_text_function_mode(f, false, NULL, colours);
}

/* Preserve the requested outer transform for execution by a Function programme. */
string_t *expr_to_transform_function_text(const expr_t *expr)
{
    if (!expr_is_integral_transform(expr))
        return NULL;
    expr_t *result = expr_transform_result(expr);
    string_t *text = expr_to_text_function_mode(expr, true, result, NULL);
    expr_free(result);
    return text;
}

/* Inspect authored expression structure for calculus operations without evaluating them. */
bool expr_contains_calculus_request(const expr_t *expr)
{
    return expr && (expr_is_formal_derivative(expr) || expr_is_op(expr, &ops_integral) ||
                    expr_is_integral_transform(expr) || expr_is_op(expr, &ops_summation) ||
                    expr_is_op(expr, &ops_product) ||
                    expr_contains_calculus_request(expr->a) || expr_contains_calculus_request(expr->b));
}

/* Keep calculus executable while retaining the result's generated constant bindings. */
string_t *expr_to_calculus_function_text(const expr_t *request, const expr_t *result)
{
    return expr_contains_calculus_request(request) ? expr_to_text_function_mode(request, false, result, NULL) : NULL;
}
