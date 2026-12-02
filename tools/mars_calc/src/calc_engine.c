/**
 * @file calc_engine.c
 * @brief Typed calculator values, atomic RPN operations and bounded undo ownership.
 *
 * Retains at most 64 operands and sixteen snapshots, with separate owning result and memory values.
 * Parsing and arithmetic complete before state is committed. Snapshots are independent numeric clones;
 * Formatting never reconstructs operands. Lower precision rounds the current approximate answer directly,
 * retaining a reversible snapshot without resampling rand() or changing exact integers and fractions.
 */
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "computation-t.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_internal.h"

enum { CALC_UNDO_LIMIT = 16 };

typedef struct {
    number_t stack[CALC_STACK_LIMIT], result, memory;
    size_t count;
    bool has_result, has_memory;
} calc_values_t;

struct _calc_t {
    calc_values_t values;
    calc_values_t *undo[CALC_UNDO_LIMIT];
    unsigned undo_count, precision;
    calc_mode_t mode;
    calc_angle_mode_t angles;
    const char *error;
};

static void calc_values_clear(calc_values_t *values)
{
    for (size_t i = 0; i < values->count; ++i)
        num_destroy(&values->stack[i]);
    if (values->has_result)
        num_destroy(&values->result);
    if (values->has_memory)
        num_destroy(&values->memory);
    *values = (calc_values_t){0};
}

static bool calc_values_copy(calc_values_t *copy, const calc_values_t *source)
{
    *copy = (calc_values_t){0};
    if (source->has_result) {
        copy->result = num_clone(source->result);
        if (!(copy->has_result = num_is_finite(copy->result)))
            return false;
    }
    if (source->has_memory) {
        copy->memory = num_clone(source->memory);
        if (!(copy->has_memory = num_is_finite(copy->memory)))
            return false;
    }
    for (size_t i = 0; i < source->count; ++i) {
        copy->stack[i] = num_clone(source->stack[i]);
        if (!num_is_finite(copy->stack[i]))
            return false;
        ++copy->count;
    }
    return true;
}

static bool calc_fail(calc_t *calculator, const char *error)
{
    if (calculator)
        calculator->error = error;
    return false;
}

static bool calc_checkpoint(calc_t *calculator)
{
    computation_t *control = computation_current();
    return !control || computation_checkpoint(control, 0) || calc_fail(calculator, "Calculation stopped");
}

static bool calc_save(calc_t *calculator)
{
    calc_values_t *snapshot = calloc(1, sizeof *snapshot);
    if (!snapshot || !calc_values_copy(snapshot, &calculator->values)) {
        if (snapshot)
            calc_values_clear(snapshot);
        free(snapshot);
        return calc_fail(calculator, "Cannot allocate an undo snapshot");
    }
    if (!calc_checkpoint(calculator)) {
        calc_values_clear(snapshot);
        free(snapshot);
        return false;
    }
    if (calculator->undo_count == CALC_UNDO_LIMIT) {
        calc_values_clear(calculator->undo[0]);
        free(calculator->undo[0]);
        memmove(calculator->undo, calculator->undo + 1, (CALC_UNDO_LIMIT - 1) * sizeof *calculator->undo);
        --calculator->undo_count;
    }
    calculator->undo[calculator->undo_count++] = snapshot;
    calculator->error = "";
    return true;
}

static number_t calc_parse_entry(calc_t *calculator, const char *input)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(calculator->precision);
    const char *error = NULL;
    number_t previous = calculator->values.has_result ? calculator->values.result : NUM_NAN;
    number_t result = calc_parse(input, previous, &error, calculator->angles);
    num_set_default_prec_bits(saved);
    calculator->error = error ? error : "";
    return result;
}

static bool calc_set_result(calc_t *calculator, number_t value, bool stack, size_t remove)
{
    number_t result = stack ? num_clone(value) : value;
    bool ok = num_is_finite(result) && calc_save(calculator);
    if (!ok) {
        if (!num_is_finite(result))
            calc_fail(calculator, "Cannot allocate a numeric result");
        if (stack)
            num_destroy(&result);
        num_destroy(&value);
        return false;
    }
    calc_values_t *values = &calculator->values;
    if (stack) {
        while (remove--)
            num_destroy(&values->stack[--values->count]);
        values->stack[values->count++] = value;
    }
    if (values->has_result)
        num_destroy(&values->result);
    values->result = result;
    values->has_result = true;
    return true;
}

/* Construct an isolated calculator without changing global precision or creating storage. */
calc_t *calc_new(void)
{
    calc_t *calculator = calloc(1, sizeof *calculator);
    if (calculator) {
        calculator->precision = 256;
        calculator->error = "";
    }
    return calculator;
}

/* Copy the complete bounded state for a worker transaction or independent session. */
calc_t *calc_clone(const calc_t *calculator)
{
    if (!calculator)
        return NULL;
    calc_t *copy = calc_new();
    if (!copy)
        return NULL;
    copy->precision = calculator->precision;
    copy->mode = calculator->mode;
    copy->angles = calculator->angles;
    bool ok = calc_values_copy(&copy->values, &calculator->values);
    for (unsigned i = 0; ok && i < calculator->undo_count; ++i) {
        copy->undo[i] = calloc(1, sizeof *copy->undo[i]);
        if (copy->undo[i])
            ++copy->undo_count;
        ok = copy->undo[i] && calc_values_copy(copy->undo[i], calculator->undo[i]);
    }
    if (!ok) {
        calc_free(copy);
        return NULL;
    }
    return copy;
}

/* Release every owning value, including evictable undo snapshots. */
void calc_free(calc_t *calculator)
{
    if (!calculator)
        return;
    calc_values_clear(&calculator->values);
    for (unsigned i = 0; i < calculator->undo_count; ++i) {
        calc_values_clear(calculator->undo[i]);
        free(calculator->undo[i]);
    }
    free(calculator);
}

/* Mode changes preserve both the answer and the complete RPN stack. */
bool calc_set_mode(calc_t *calculator, calc_mode_t mode)
{
    if (!calculator || (mode != CALC_INFIX && mode != CALC_RPN))
        return false;
    calculator->mode = mode;
    return true;
}

/* Read the selected convention. */
calc_mode_t calc_mode(const calc_t *calculator)
{
    return calculator ? calculator->mode : CALC_INFIX;
}

/* Angular conventions affect future function calls, without changing existing values. */
bool calc_set_angle_mode(calc_t *calculator, calc_angle_mode_t mode)
{
    if (!calculator || (unsigned)mode > CALC_DEGREES)
        return false;
    calculator->angles = mode;
    return true;
}

/* Borrow the calculator's angular convention. */
calc_angle_mode_t calc_angle_mode(const calc_t *calculator)
{
    return calculator ? calculator->angles : CALC_RADIANS;
}

/* Lower precision rounds the current approximate answer and its RPN operand in one reversible transaction. */
bool calc_set_precision(calc_t *calculator, unsigned bits)
{
    if (!calculator || bits < 53 || bits > 262144)
        return false;
    calc_values_t *values = &calculator->values;
    if (bits < calculator->precision && values->has_result && !num_is_exact(values->result) &&
        num_get_prec_bits(values->result) > bits) {
        number_t rounded = num_clone(values->result), operand = NUM_NAN;
        bool stack = calculator->mode == CALC_RPN && values->count > 0;
        bool ok = num_is_finite(rounded) && num_set_prec_bits(&rounded, bits) == 0 && num_is_finite(rounded);
        if (ok && stack) {
            operand = num_clone(rounded);
            ok = num_is_finite(operand);
        }
        if (!ok || !calc_save(calculator)) {
            num_destroy(&operand);
            num_destroy(&rounded);
            return ok ? false : calc_fail(calculator, "Cannot round the current answer to this precision");
        }
        num_destroy(&values->result);
        values->result = rounded;
        if (stack) {
            num_destroy(&values->stack[values->count - 1]);
            values->stack[values->count - 1] = operand;
        }
    }
    calculator->precision = bits;
    return true;
}

/* Read the working precision without inspecting a numerical value. */
unsigned calc_precision(const calc_t *calculator)
{
    return calculator ? calculator->precision : 0;
}

/* Evaluate and commit an answer, or push one owning RPN operand. */
bool calc_enter(calc_t *calculator, const char *input)
{
    if (!calculator || !input)
        return false;
    if (calculator->mode == CALC_RPN && !*input)
        return calc_action(calculator, "dup");
    if (calculator->mode == CALC_RPN && calculator->values.count == CALC_STACK_LIMIT)
        return calc_fail(calculator, "Stack is full (64 operands)");
    number_t value = calc_parse_entry(calculator, input);
    if (!num_is_finite(value)) {
        num_destroy(&value);
        return false;
    }
    return calc_set_result(calculator, value, calculator->mode == CALC_RPN, 0);
}

static bool calc_push_values(calc_t *calculator, number_t value, number_t entry, bool entered)
{
    if (!entered)
        return calc_set_result(calculator, value, true, 0);
    number_t result = num_clone(value);
    if (!num_is_finite(result) || !calc_save(calculator)) {
        if (!num_is_finite(result))
            calc_fail(calculator, "Cannot allocate a numeric result");
        num_destroy(&result);
        num_destroy(&value);
        num_destroy(&entry);
        return false;
    }
    calculator->values.stack[calculator->values.count++] = entry;
    calculator->values.stack[calculator->values.count++] = value;
    if (calculator->values.has_result)
        num_destroy(&calculator->values.result);
    calculator->values.result = result;
    calculator->values.has_result = true;
    return true;
}

/* Commit a constant or expression above pending input without converting either value through display text. */
bool calc_push(calc_t *calculator, const char *input, const char *pending)
{
    if (!calculator || calculator->mode != CALC_RPN || !input || !*input || !pending)
        return calc_fail(calculator, "Pushing values requires RPN mode and a non-empty input");
    bool entered = *pending != 0;
    if (calculator->values.count + entered + 1 > CALC_STACK_LIMIT)
        return calc_fail(calculator, "Stack is full (64 operands)");
    number_t entry = entered ? calc_parse_entry(calculator, pending) : NUM_NAN;
    if (entered && !num_is_finite(entry)) {
        num_destroy(&entry);
        return false;
    }
    number_t value = calc_parse_entry(calculator, input);
    if (!num_is_finite(value)) {
        num_destroy(&value);
        num_destroy(&entry);
        return false;
    }
    return calc_push_values(calculator, value, entry, entered);
}

/* Operate on the owning native answer directly; Infix continuation never reparses its displayed representation. */
bool calc_apply_answer(calc_t *calculator, const char *operation, unsigned argument_count)
{
    if (!calculator || calculator->mode != CALC_INFIX)
        return calc_fail(calculator, "Answer operations require Infix mode");
    const calc_operation_t *descriptor = calc_operation_find(operation);
    if (!descriptor || argument_count > 1 || argument_count < descriptor->info.minimum_arity ||
        argument_count > descriptor->info.maximum_arity)
        return calc_fail(calculator, "Unknown function or wrong answer argument count");
    if (argument_count && !calculator->values.has_result)
        return calc_fail(calculator, "There is no answer to operate on");
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(calculator->precision);
    number_t value = calc_operation_run(descriptor, &calculator->values.result, argument_count, calculator->angles);
    num_set_default_prec_bits(saved);
    if (!num_is_finite(value)) {
        num_destroy(&value);
        return calc_fail(calculator, "Operation has no finite result, exceeds its work limit or was cancelled");
    }
    return calc_set_result(calculator, value, false, 0);
}

/* Apply y operation x, admitting a pending operand only when the entire operation succeeds. */
bool calc_apply(calc_t *calculator, const char *operation, const char *pending)
{
    const calc_operation_t *descriptor = calc_operation_find(operation);
    if (!descriptor)
        return calc_fail(calculator, "Unknown numeric operation");
    if (descriptor->info.minimum_arity != descriptor->info.maximum_arity)
        return calc_fail(calculator, "Select an explicit argument count for this function");
    return calc_apply_n(calculator, operation, descriptor->info.minimum_arity, pending);
}

/* Apply fixed or explicitly counted variable-argument functions without partial stack commits. */
bool calc_apply_n(calc_t *calculator, const char *operation, unsigned argument_count, const char *pending)
{
    if (!calculator || calculator->mode != CALC_RPN || !pending)
        return calc_fail(calculator, "Numeric stack operations require RPN mode");
    const calc_operation_t *descriptor = calc_operation_find(operation);
    size_t count = calculator->values.count, entered = *pending ? 1 : 0;
    if (!descriptor)
        return calc_fail(calculator, "Unknown numeric operation");
    if (argument_count < descriptor->info.minimum_arity || argument_count > descriptor->info.maximum_arity)
        return calc_fail(calculator, "Wrong function argument count");
    if (count + entered < argument_count)
        return calc_fail(calculator, "Not enough operands");
    if (count + entered - argument_count + 1 > CALC_STACK_LIMIT)
        return calc_fail(calculator, "Stack is full (64 operands)");
    number_t entry = entered ? calc_parse_entry(calculator, pending) : NUM_NAN;
    if (entered && !num_is_finite(entry))
        return false;
    number_t arguments[CALC_STACK_LIMIT];
    for (unsigned i = 0; i < argument_count; ++i) {
        size_t index = count + entered - argument_count + i;
        arguments[i] = index == count ? entry : calculator->values.stack[index];
    }
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(calculator->precision);
    number_t value = calc_operation_run(descriptor, arguments, argument_count, calculator->angles);
    num_set_default_prec_bits(saved);
    if (!num_is_finite(value)) {
        num_destroy(&value);
        num_destroy(&entry);
        return calc_fail(calculator, "Operation has no finite result, exceeds its work limit or was cancelled");
    }
    /* A nullary operation keeps a pending operand beneath the newly generated result. */
    if (entered && !argument_count)
        return calc_push_values(calculator, value, entry, true);
    num_destroy(&entry);
    return calc_set_result(calculator, value, true, argument_count - entered);
}

static bool calc_swap(calc_t *calculator)
{
    if (calculator->values.count < 2)
        return calc_fail(calculator, "Swap needs two operands");
    number_t result = num_clone(calculator->values.stack[calculator->values.count - 2]);
    if (!num_is_finite(result))
        return calc_fail(calculator, "Cannot allocate a numeric result");
    if (!calc_save(calculator)) {
        num_destroy(&result);
        return false;
    }
    size_t top = calculator->values.count - 1;
    number_t value = calculator->values.stack[top];
    calculator->values.stack[top] = calculator->values.stack[top - 1];
    calculator->values.stack[top - 1] = value;
    if (calculator->values.has_result)
        num_destroy(&calculator->values.result);
    calculator->values.result = result;
    calculator->values.has_result = true;
    return true;
}

static bool calc_duplicate(calc_t *calculator)
{
    if (!calculator->values.count)
        return calc_fail(calculator, "Stack is empty");
    if (calculator->values.count == CALC_STACK_LIMIT)
        return calc_fail(calculator, "Stack is full (64 operands)");
    return calc_set_result(calculator, num_clone(calculator->values.stack[calculator->values.count - 1]), true, 0);
}

static bool calc_roll(calc_t *calculator, bool up)
{
    if (calculator->mode != CALC_RPN)
        return calc_fail(calculator, "Roll requires RPN mode");
    size_t count = calculator->values.count;
    if (!count)
        return calc_fail(calculator, "Stack is empty");
    if (count == 1) {
        calculator->error = "";
        return true;
    }
    number_t result = num_clone(calculator->values.stack[up ? 0 : count - 2]);
    if (!num_is_finite(result))
        return calc_fail(calculator, "Cannot allocate a numeric result");
    if (!calc_save(calculator)) {
        num_destroy(&result);
        return false;
    }
    number_t edge = calculator->values.stack[up ? 0 : count - 1];
    if (up) {
        memmove(calculator->values.stack, calculator->values.stack + 1, (count - 1) * sizeof edge);
        calculator->values.stack[count - 1] = edge;
    } else {
        memmove(calculator->values.stack + 1, calculator->values.stack, (count - 1) * sizeof edge);
        calculator->values.stack[0] = edge;
    }
    if (calculator->values.has_result)
        num_destroy(&calculator->values.result);
    calculator->values.result = result;
    calculator->values.has_result = true;
    return true;
}

static bool calc_roll_up(calc_t *calculator)
{
    return calc_roll(calculator, true);
}

static bool calc_roll_down(calc_t *calculator)
{
    return calc_roll(calculator, false);
}

static bool calc_drop(calc_t *calculator)
{
    if (!calculator->values.count)
        return calc_fail(calculator, "Stack is empty");
    bool retained = calculator->values.count > 1;
    number_t result = retained ? num_clone(calculator->values.stack[calculator->values.count - 2]) : NUM_NAN;
    if (retained && !num_is_finite(result))
        return calc_fail(calculator, "Cannot allocate a numeric result");
    if (!calc_save(calculator)) {
        num_destroy(&result);
        return false;
    }
    num_destroy(&calculator->values.stack[--calculator->values.count]);
    if (calculator->values.has_result)
        num_destroy(&calculator->values.result);
    calculator->values.has_result = calculator->values.count != 0;
    if (calculator->values.has_result)
        calculator->values.result = result;
    return true;
}

static bool calc_clear(calc_t *calculator)
{
    if (!calc_save(calculator))
        return false;
    for (size_t i = 0; i < calculator->values.count; ++i)
        num_destroy(&calculator->values.stack[i]);
    calculator->values.count = 0;
    if (calculator->values.has_result)
        num_destroy(&calculator->values.result);
    calculator->values.has_result = false;
    return true;
}

static bool calc_memory_store(calc_t *calculator)
{
    if (!calculator->values.has_result)
        return calc_fail(calculator, "There is no result to store");
    number_t memory = num_clone(calculator->values.result);
    if (!num_is_finite(memory) || !calc_save(calculator)) {
        num_destroy(&memory);
        return false;
    }
    if (calculator->values.has_memory)
        num_destroy(&calculator->values.memory);
    calculator->values.memory = memory;
    calculator->values.has_memory = true;
    return true;
}

static bool calc_memory_recall(calc_t *calculator)
{
    if (!calculator->values.has_memory)
        return calc_fail(calculator, "Memory is empty");
    if (calculator->mode == CALC_RPN && calculator->values.count == CALC_STACK_LIMIT)
        return calc_fail(calculator, "Stack is full (64 operands)");
    return calc_set_result(calculator, num_clone(calculator->values.memory), calculator->mode == CALC_RPN, 0);
}

static bool calc_undo(calc_t *calculator)
{
    if (!calculator->undo_count)
        return calc_fail(calculator, "Nothing to undo");
    calc_values_t *snapshot = calculator->undo[--calculator->undo_count];
    calc_values_clear(&calculator->values);
    calculator->values = *snapshot;
    free(snapshot);
    calculator->error = "";
    return true;
}

/* Dispatch the nine bounded state actions through a fully occupied perfect hash. */
bool calc_action(calc_t *calculator, const char *action)
{
    if (!calculator || !action)
        return false;
    static const struct {
        const char *name;
        bool (*run)(calc_t *);
    } actions[] = {
        [0] = {"roll_down", calc_roll_down},
        [1] = {"mr",        calc_memory_recall},
        [2] = {"ms",        calc_memory_store},
        [3] = {"drop",      calc_drop},
        [4] = {"clear",     calc_clear},
        [5] = {"roll_up",   calc_roll_up},
        [6] = {"dup",       calc_duplicate},
        [7] = {"swap",      calc_swap},
        [8] = {"undo",      calc_undo}
    };
    uint32_t hash = UINT32_C(2166136261) ^ 369;
    for (const unsigned char *p = (const unsigned char *)action; *p; ++p)
        hash = (hash ^ *p) * UINT32_C(16777619);
    unsigned slot = hash % (sizeof actions / sizeof *actions);
    return !strcmp(action, actions[slot].name) ? actions[slot].run(calculator) :
           calc_fail(calculator, "Unknown calculator action");
}

/* Inspect retained depth. */
size_t calc_depth(const calc_t *calculator)
{
    return calculator ? calculator->values.count : 0;
}

/* Return an owning stack copy without a display-string conversion. */
number_t calc_stack_value(const calc_t *calculator, size_t index)
{
    return calculator && index < calculator->values.count ? num_clone(calculator->values.stack[index]) : NUM_NAN;
}

/* Return an owning copy of the last answer. */
number_t calc_result(const calc_t *calculator)
{
    return calculator && calculator->values.has_result ? num_clone(calculator->values.result) : NUM_NAN;
}

/* Borrow a value only for module-owned formatting; callers must never destroy the shallow handle. */
number_t calc_borrow_result(const calc_t *calculator)
{
    return calculator && calculator->values.has_result ? calculator->values.result : NUM_NAN;
}

/* Diagnostics are static borrowed messages and require no allocation on failure. */
const char *calc_error(const calc_t *calculator)
{
    return calculator ? calculator->error : "Calculator allocation failed";
}
