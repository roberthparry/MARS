/**
 * @file test_calc_replay_model.c
 * @brief Independent integer reference model for long mixed calculator state and precision sequences.
 *
 * Four fixed seeds cover pushes, arithmetic, stack permutations, MS/MR, precision changes, Undo/Redo eviction and
 * AC. The model uses plain integer arrays and sixteen independent snapshots, checking every live register
 * after each action. It does not use the controller's replay code to obtain expected stack or memory values.
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "calc_engine.h"
#include "test_harness.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_test_internal.h"
#include "test_calc_replay_model.h"

typedef struct {
    long stack[64], memory;
    unsigned count;
    bool has_memory;
} replay_model_values_t;

typedef struct {
    replay_model_values_t values, undo[16], redo[16];
    unsigned undo_count, redo_count, bits;
} replay_model_t;

static void model_save(replay_model_t *model)
{
    if (model->undo_count == 16) {
        memmove(model->undo, model->undo + 1, 15 * sizeof *model->undo);
        --model->undo_count;
    }
    model->undo[model->undo_count++] = model->values;
    model->redo_count = 0;
}

static uint32_t model_random(uint32_t *state)
{
    uint32_t value = *state;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    return *state = value;
}

static bool model_number(number_t value, long expected)
{
    number_t target = num_create_from_long(expected);
    bool ok = num_is_finite(value) && num_eq(value, target);
    num_destroy(&target);
    return ok;
}

static bool model_check(const replay_model_t *model, const calc_t *calculator)
{
    const replay_model_values_t *values = &model->values;
    calc_test_state_t actual = calc_test_state(calculator);
    bool ok = calc_depth(calculator) == values->count && actual.undo_count == model->undo_count &&
              actual.redo_count == model->redo_count &&
              calc_precision(calculator) == model->bits && actual.has_memory == values->has_memory &&
              actual.has_result == (values->count != 0);
    for (unsigned i = 0; ok && i < values->count; ++i)
        ok = model_number(actual.stack[i], values->stack[i]);
    if (ok && values->count)
        ok = model_number(actual.result, values->stack[values->count - 1]);
    if (ok && values->has_memory)
        ok = model_number(actual.memory, values->memory);
    return ok;
}

static bool model_reload(calc_t *calculator)
{
    size_t count = calc_replay_count(calc_test_replay(calculator));
    string_t *code = calc_replay_encode(calc_test_replay(calculator));
    calc_replay_t *replay = code ? calc_replay_decode(code) : NULL;
    bool ok = replay && calc_replay_count(replay) == count && calc_test_replace_replay(calculator, replay, true);
    if (!ok)
        calc_replay_free(replay);
    string_free(code);
    return ok;
}

static bool model_step(replay_model_t *model, calc_t *calculator, unsigned action, long literal)
{
    static const char *const actions[] = {"", "+", "-", "swap", "dup", "drop", "ms", "mr", "undo", "clear",
                                          "", "roll_up", "roll_down", "redo"};
    replay_model_values_t *values = &model->values;
    unsigned count = values->count;
    bool expected = true, changed = true, actual = false;
    if (!action) {
        expected = count < 64;
        string_t *input = fmt_string("{literal}", FMT(literal));
        actual = input && calc_enter(calculator, string_c_str(input));
        string_free(input);
        if (expected) {
            model_save(model);
            values->stack[values->count++] = literal;
        }
    } else if (action == 10) {
        static const unsigned bits[] = {53, 106, 256, 512, 1024};
        unsigned precision = bits[(unsigned)labs(literal) % (sizeof bits / sizeof *bits)];
        actual = calc_set_precision(calculator, precision);
        if (precision != model->bits && (count || values->has_memory))
            model_save(model);
        model->bits = precision;
    } else if (action == 8) {
        expected = model->undo_count != 0;
        actual = calc_action(calculator, "undo");
        if (expected) {
            model->redo[model->redo_count++] = model->values;
            model->values = model->undo[--model->undo_count];
        }
    } else if (action == 13) {
        expected = model->redo_count != 0;
        actual = calc_action(calculator, "redo");
        if (expected) {
            model->undo[model->undo_count++] = model->values;
            model->values = model->redo[--model->redo_count];
        }
    } else if (action == 9) {
        actual = calc_action(calculator, "clear");
        model->values = (replay_model_values_t){0};
        model->undo_count = 0;
        model->redo_count = 0;
    } else {
        if (action <= 3)
            expected = count >= 2;
        else if (action == 4)
            expected = count && count < 64;
        else if (action == 7)
            expected = values->has_memory && count < 64;
        else
            expected = count != 0;
        changed = expected && !(action >= 11 && count == 1);
        if (action == 1 || action == 2)
            actual = calc_apply(calculator, actions[action], "");
        else
            actual = calc_action(calculator, actions[action]);
        if (changed) {
            model_save(model);
            if (action == 1 || action == 2) {
                long left = values->stack[count - 2], right = values->stack[count - 1];
                values->stack[count - 2] = action == 1 ? left + right : left - right;
                --values->count;
            } else if (action == 3) {
                long top = values->stack[count - 1];
                values->stack[count - 1] = values->stack[count - 2];
                values->stack[count - 2] = top;
            } else if (action == 4) {
                values->stack[count] = values->stack[count - 1];
                ++values->count;
            } else if (action == 5)
                --values->count;
            else if (action == 6) {
                values->memory = values->stack[count - 1];
                values->has_memory = true;
            } else if (action == 7)
                values->stack[values->count++] = values->memory;
            else if (action == 11) {
                long bottom = values->stack[0];
                memmove(values->stack, values->stack + 1, (count - 1) * sizeof(long));
                values->stack[count - 1] = bottom;
            } else {
                long top = values->stack[count - 1];
                memmove(values->stack + 1, values->stack, (count - 1) * sizeof(long));
                values->stack[0] = top;
            }
        }
    }
    return actual == expected && model_check(model, calculator);
}

static void test_replay_model_sequence(const void *data)
{
    uint32_t state = *(const uint32_t *)data;
    replay_model_t model = {.bits = 256};
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_mode(calculator, CALC_RPN);
    unsigned step = 0, reloads = 0;
    /* Fill to the operand limit and beyond the Undo limit before varying actions. */
    for (; ok && step < 66; ++step)
        ok = model_step(&model, calculator, 0, (long)step);
    for (; ok && step < 2066; ++step) {
        uint32_t random = model_random(&state);
        unsigned action = random % 14;
        long literal = (long)((random >> 8) % 201) - 100;
        ok = model_step(&model, calculator, action, literal);
        if (ok && !(step % 64)) {
            ok = model_reload(calculator) && model_check(&model, calculator);
            ++reloads;
        }
    }
    test_detail_output("seed = %u; checked steps = %u; RPN reloads = %u; stack = %u; Undo = %u; MS = %s",
                        *(const uint32_t *)data, step, reloads, model.values.count, model.undo_count,
                        model.values.has_memory ? "set" : "empty");
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "every stack, answer, MS, Undo and precision state agrees with an independent integer model");
}

/* Fixed seeds make each long action sequence exactly reproducible after a failure. */
void run_calc_replay_model_tests(void)
{
    static const uint32_t seeds[] = {UINT32_C(0x6d617273), UINT32_C(0x13579bdf), UINT32_C(0x2468ace1), UINT32_C(0xfedcba98)};
    for (size_t i = 0; i < sizeof seeds / sizeof *seeds; ++i) {
        string_t *name = fmt_string("sequence_{seed}", FMT(seed, seeds[i]));
        test_run_data_case(__FILE__, __LINE__, string_c_str(name), "tests.run_calc_replay_model_tests",
                            "calculator,replay,model,state", &seeds[i], test_replay_model_sequence);
        string_free(name);
    }
}
