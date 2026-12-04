/**
 * @file test_calc_history.c
 * @brief Stateful Undo/Redo checks for mode changes, bounded ownership and saved-session restoration.
 *
 * Exercises histories through all combinations of RPN/Infix entry, undo and redo modes, as well as memory,
 * random draws, precision, failed transactions and cancellation. Session fixtures use a private directory
 * and verify that saving preserves both directions without changing the live calculator's ability to redo.
 */
#include <stdlib.h>
#include <string.h>

#include "computation-t.h"
#include "file-t.h"
#include "format-t.h"
#include "calc_engine.h"
#include "calc_session.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_core_internal.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_test_internal.h"
#include "test_harness.h"
#include "test_calc_history.h"

static bool history_answer(calc_t *calculator, const char *expected)
{
    number_t value = calc_result(calculator), target = num_create_from_string(expected);
    bool ok = num_is_finite(value) && num_eq(value, target);
    num_destroy(&target);
    num_destroy(&value);
    return ok;
}

static bool history_mode(calc_t *calculator, calc_mode_t mode)
{
    calc_test_state_t before = calc_test_state(calculator);
    return calc_set_mode(calculator, mode) && calc_test_state(calculator).undo_count == before.undo_count &&
           calc_test_state(calculator).redo_count == before.redo_count;
}

static void test_history_modes(void)
{
    NUM_SCOPE(scope);
    bool ok = true;
    for (unsigned origin = 0; origin < 2; ++origin)
        for (unsigned undo_mode = 0; undo_mode < 2; ++undo_mode)
            for (unsigned redo_mode = 0; redo_mode < 2; ++redo_mode) {
                calc_t *calculator = calc_new();
                bool rpn = origin == CALC_RPN;
                bool ready = calculator && calc_set_mode(calculator, origin) &&
                             (rpn ? calc_enter(calculator, "2") && calc_enter(calculator, "3") &&
                                    calc_apply(calculator, "+", "") :
                                    calc_enter(calculator, "2+3") && calc_enter(calculator, "6*7"));
                unsigned count = calc_test_state(calculator).undo_count;
                ready = ready && history_mode(calculator, undo_mode) && calc_action(calculator, "undo") &&
                        history_answer(calculator, rpn ? "3" : "5") && calc_mode(calculator) == undo_mode &&
                        history_mode(calculator, 1 - undo_mode) && history_mode(calculator, redo_mode) &&
                        calc_action(calculator, "redo") && history_answer(calculator, rpn ? "5" : "42") &&
                        calc_mode(calculator) == redo_mode && calc_test_state(calculator).undo_count == count &&
                        !calc_test_state(calculator).redo_count && !calc_action(calculator, "redo");
                /* A brief switch in either direction must not create an extra undoable transaction. */
                ready = ready && history_mode(calculator, 1 - redo_mode) && history_mode(calculator, redo_mode) &&
                        calc_action(calculator, "undo") && history_answer(calculator, rpn ? "3" : "5") &&
                        calc_action(calculator, "redo") && history_answer(calculator, rpn ? "5" : "42");
                test_detail_output("entry=%s; Undo=%s; Redo=%s; result=%s", rpn ? "RPN" : "Infix",
                                   undo_mode ? "RPN" : "Infix", redo_mode ? "RPN" : "Infix", ready ? "pass" : "fail");
                ok = ready && ok;
                calc_free(calculator);
            }
    TEST_ASSERT_TRUE(ok, "all entry/Undo/Redo mode combinations preserve histories and never undo mode switches");
}

static void test_history_bounds_and_branch(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_mode(calculator, CALC_RPN) && !calc_action(calculator, "redo");
    for (unsigned i = 0; ok && i < CALC_STACK_LIMIT; ++i) {
        string_t *input = fmt_string("{i}", FMT(i));
        ok = input && calc_enter(calculator, string_c_str(input));
        string_free(input);
    }
    for (unsigned i = 0; ok && i < calc_test_undo_limit(); ++i)
        ok = calc_action(calculator, "undo");
    ok = ok && !calc_action(calculator, "undo") && calc_depth(calculator) == 48 &&
         calc_test_state(calculator).redo_count == 16;
    calc_t *clone = calc_clone(calculator);
    for (unsigned i = 0; ok && i < calc_test_undo_limit(); ++i)
        ok = calc_action(calculator, "redo");
    ok = ok && calc_depth(calculator) == 64 && history_answer(calculator, "63") &&
         !calc_action(calculator, "redo") && !calc_enter(calculator, "99") &&
         calc_action(calculator, "undo") && !calc_enter(calculator, "1+") &&
         !calc_apply(calculator, "/", "0") && !calc_action(calculator, "unknown") &&
         calc_test_state(calculator).redo_count == 1 && calc_action(calculator, "redo");
    ok = clone && calc_depth(clone) == 48 && calc_test_state(clone).redo_count == 16 &&
         calc_action(clone, "redo") && calc_action(clone, "undo") && calc_enter(clone, "99") &&
         !calc_action(clone, "redo") && history_answer(clone, "99") && calc_depth(calculator) == 64 && ok;
    ok = calc_action(calculator, "undo") && calc_action(calculator, "clear") &&
         !calc_action(calculator, "redo") && !calc_action(calculator, "undo") &&
         !calc_depth(calculator) && !calc_test_state(calculator).has_memory && ok;
    calc_free(clone);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "bounded Undo/Redo survives failed actions and worker clones; new transactions and AC clear Redo");
}

static void test_history_memory_and_random(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "1/3+2i") &&
              calc_action(calculator, "ms") && calc_enter(calculator, "7") && calc_apply(calculator, "+", "");
    number_t result = calc_result(calculator);
    ok = ok && calc_action(calculator, "undo") && calc_action(calculator, "undo") &&
         calc_action(calculator, "undo") && !calc_test_state(calculator).has_memory &&
         calc_action(calculator, "redo") && calc_test_state(calculator).has_memory &&
         calc_action(calculator, "redo") && calc_action(calculator, "redo");
    number_t restored = calc_result(calculator);
    ok = num_eq(result, restored) && calc_depth(calculator) == 1 && ok;
    num_destroy(&restored);
    num_destroy(&result);
    ok = calc_action(calculator, "clear") && calc_enter(calculator, "rand()") && ok;
    result = calc_result(calculator);
    ok = calc_action(calculator, "undo") && history_mode(calculator, CALC_INFIX) &&
         history_mode(calculator, CALC_RPN) && calc_action(calculator, "redo") && ok;
    restored = calc_result(calculator);
    ok = num_eq(result, restored) && num_get_prec_bits(result) == num_get_prec_bits(restored) && ok;
    num_destroy(&restored);
    num_destroy(&result);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "Redo restores complex fractions and MS, and never draws a new random number");
}

static bool history_cancel_redo(void *data)
{
    return calc_action(data, "redo");
}

static void test_history_precision_and_cancel(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_precision(calculator, 53) && calc_enter(calculator, "2") &&
              calc_enter(calculator, "sqrt(2)") && calc_set_precision(calculator, 1024) &&
              calc_action(calculator, "undo") && calc_action(calculator, "undo") &&
              history_answer(calculator, "2") && calc_test_state(calculator).redo_count == 2;
    computation_t *control = computation_new(NULL);
    computation_cancel(control);
    ok = control && !computation_run(control, history_cancel_redo, calculator) &&
         calc_test_state(calculator).redo_count == 2 && history_answer(calculator, "2") && ok;
    computation_free(control);
    ok = calc_action(calculator, "redo") && calc_precision(calculator) == 1024 && ok;
    number_t actual = calc_result(calculator);
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(1024 + CALC_GUARD_BITS);
    number_t reference = num_sqrt(NUM_TWO);
    ok = num_eq(actual, reference) && num_get_prec_bits(actual) == 1024 + CALC_GUARD_BITS &&
         calc_action(calculator, "redo") && ok;
    num_set_default_prec_bits(saved);
    num_destroy(&reference);
    num_destroy(&actual);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "Redo replays original sources at current precision; cancellation preserves both directions");
}

static void test_history_session(void)
{
    NUM_SCOPE(scope);
    string_t *parent = string_new_with(getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp");
    file_t *directory = parent ? file_create_temp_directory(parent) : NULL;
    string_t *path = directory ? fmt_string("{directory}/session", FMT(directory, file_path(directory))) : NULL;
    calc_t *calculator = calc_new(), *loaded = NULL;
    calc_session_view_t view = {0}, restored = {0};
    bool found = false;
    bool ok = path && calculator && calc_set_precision(calculator, 1024) &&
              calc_enter(calculator, "1") && calc_enter(calculator, "π") &&
              calc_action(calculator, "undo") && calc_session_save(path, calculator, &view) &&
              calc_test_state(calculator).redo_count == 1 &&
              calc_session_load(path, &loaded, &restored, &found) && found && history_answer(loaded, "1") &&
              calc_test_state(loaded).redo_count == 1 && calc_test_state(loaded).undo_count == 1 &&
              calc_replay_count(calc_test_replay(loaded)) == 2;
    for (unsigned mode = 0; ok && mode < 2; ++mode) {
        ok = calc_session_load(path, &loaded, &restored, &found) && found &&
             history_mode(loaded, mode) && history_mode(loaded, 1 - mode) && history_mode(loaded, mode) &&
             calc_action(loaded, "redo") && calc_mode(loaded) == mode;
        number_t value = calc_result(loaded), expected = num_const_prec(NUM_PI, 1024 + CALC_GUARD_BITS);
        ok = num_eq(value, expected) && num_get_prec_bits(value) == 1024 + CALC_GUARD_BITS &&
             calc_action(loaded, "undo") && history_answer(loaded, "1") && ok;
        num_destroy(&expected);
        num_destroy(&value);
    }
    ok = calc_action(calculator, "redo") && calc_action(loaded, "undo") &&
         !calc_test_state(loaded).has_result && calc_test_state(loaded).redo_count == 2 &&
         calc_session_save(path, loaded, &restored) &&
         calc_session_load(path, &loaded, &restored, &found) && found &&
         !calc_test_state(loaded).undo_count && calc_test_state(loaded).redo_count == 2 &&
         calc_action(loaded, "redo") && history_answer(loaded, "1") && calc_action(loaded, "redo") && ok;
    /* Persist the full retained history, including when every transaction has been undone. */
    ok = calc_action(loaded, "clear") && history_mode(loaded, CALC_RPN) && ok;
    for (unsigned i = 0; ok && i < 16; ++i) ok = calc_enter(loaded, "2");
    for (unsigned i = 0; ok && i < 16; ++i) ok = calc_action(loaded, "undo");
    ok = calc_session_save(path, loaded, &restored) &&
         calc_session_load(path, &loaded, &restored, &found) && found &&
         calc_test_state(loaded).redo_count == 16 && !calc_depth(loaded) && ok;
    for (unsigned i = 0; ok && i < 16; ++i) ok = calc_action(loaded, "redo");
    ok = calc_depth(loaded) == 16 && !calc_action(loaded, "redo") && ok;
    calc_session_view_clear(&restored);
    calc_free(loaded);
    calc_free(calculator);
    file_t *saved = path ? file_new(path) : NULL;
    if (saved && file_exists(saved)) file_delete(saved);
    file_free(saved);
    if (directory) file_remove_directory(directory);
    string_free(path);
    file_free(directory);
    string_free(parent);
    TEST_ASSERT_TRUE(ok, "reopening preserves Undo and Redo, named constants, guarded precision, mode changes "
                         "and all sixteen snapshots");
}

/* Keep stateful transaction fixtures in C and run them before the calculator README examples. */
void run_calc_history_tests(void)
{
    TEST_RUN_IN_GROUP(test_history_modes, tests, "calculator,undo,redo,modes");
    TEST_RUN_IN_GROUP(test_history_bounds_and_branch, tests, "calculator,undo,redo,bounds,clone");
    TEST_RUN_IN_GROUP(test_history_memory_and_random, tests, "calculator,undo,redo,memory,random");
    TEST_RUN_IN_GROUP(test_history_precision_and_cancel, tests, "calculator,undo,redo,precision,cancel");
    TEST_RUN_IN_GROUP(test_history_session, tests, "calculator,undo,redo,session");
}
