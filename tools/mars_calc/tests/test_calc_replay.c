/**
 * @file test_calc_replay.c
 * @brief Calculator replay accuracy, linear storage, atomic failures and persisted calculation boundaries.
 *
 * SQL supplies independent high-precision numerical references. Stateful fixtures verify that both entry
 * modes share source instructions, earlier answers and memory retain their origins, random draws are frozen,
 * worker copies are isolated and AC releases the entire calculation. Session tests use disposable native files.
 */
#include <stdlib.h>
#include <sodium.h>
#include <string.h>
#include <time.h>

#include "computation-t.h"
#include "file-t.h"
#include "format-t.h"
#define MARS_SHARED_NUMBER_STORAGE_INTERNAL_ACCESS
#include "internal/number_storage_internal.h"
#include "calc_engine.h"
#include "calc_session.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_core_internal.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_annotations_internal.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_replay_internal.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_storage_internal.h"
#include "test_harness.h"
#include "test_database.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_test_internal.h"
#include "test_calc_replay.h"

static bool replay_same(number_t left, number_t right)
{
    return num_is_finite(left) && num_is_finite(right) && num_eq(left, right);
}

static file_t *replay_test_directory(void)
{
    string_t *parent = string_new_with("/tmp");
    file_t *root = file_create_temp_directory(parent);
    string_free(parent);
    return root;
}

static void test_replay_reference(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_precision(calculator, 53) &&
              calc_set_mode(calculator, !strcmp(string_c_str(row->operation), "rpn") ? CALC_RPN : CALC_INFIX) &&
              calc_enter(calculator, string_c_str(row->input));
    number_t low = calc_result(calculator);
    ok = calc_set_precision(calculator, 1024) && ok;
    number_t high = calc_result(calculator);
    num_set_default_prec_bits(1056);
    number_t expected = num_create_from_text(row->expected);
    number_t tolerance = num_create_from_string("1e-49");
    number_t low_error = num_abs(num_sub(low, expected)), high_error = num_abs(num_sub(high, expected));
    ok = num_le(high_error, tolerance) && num_gt(low_error, tolerance) && num_get_prec_bits(high) == 1056 && ok;
    test_detail_output("source = %s; replay = 53 -> 1024 bits", string_c_str(row->input));
    test_detail_output("stored precision=%zu/%zu; errors=%.12g/%.12g", num_get_prec_bits(low), num_get_prec_bits(high),
                       num_to_double(low_error), num_to_double(high_error));
    calc_free(calculator);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "replay improves a stored approximation to the independent SQL reference");
}

static void test_replay_annotation(const void *data)
{
    const test_database_case_t *row = data;
    bool valid = calc_annotations_valid(row->input, row->operation);
    TEST_ASSERT_TRUE(valid == !strcmp(string_c_str(row->expected), "valid"),
                     "constant draft identities and code-point ranges reject malformed, overlapping or excessive metadata");
}

static void test_replay_angle(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(scope);
    const char *kind = string_c_str(row->operation);
    static const unsigned precisions[] = {53, 192, 1024};
    bool exact = !strcmp(kind, "exact"), rejected = !strcmp(kind, "reject"), nonzero = !strcmp(kind, "nonzero");
    bool rounded = !strcmp(kind, "rounded");
    const char *error = NULL;
    number_t expected = rejected || nonzero ? NUM_NAN : calc_parse(string_c_str(row->expected), NUM_NAN,
                                                                   &error, CALC_RADIANS);
    number_t tolerance = num_create_from_string("1e-18");
    bool ok = rejected || nonzero || (!error && num_is_finite(expected));
    for (unsigned mode = CALC_INFIX; ok && mode <= CALC_RPN; ++mode) {
        for (unsigned p = 0; ok && p < sizeof precisions / sizeof *precisions; ++p) {
            calc_t *calculator = calc_new();
            ok = calculator && calc_set_mode(calculator, mode) && calc_set_precision(calculator, precisions[p]);
            size_t saved = num_get_default_prec_bits();
            num_set_default_prec_bits(precisions[p] + CALC_GUARD_BITS);
            number_t native = calc_parse(string_c_str(row->input), NUM_NAN, &error, CALC_RADIANS);
            num_set_default_prec_bits(saved);
            bool entered = ok && calc_enter(calculator, string_c_str(row->input));
            number_t value = calc_result(calculator);
            if (rejected) ok = !entered && ok;
            else if (nonzero) ok = entered && num_is_finite(value) && !num_is_zero(value) && ok;
            else if (exact) ok = entered && num_is_exact(value) && num_eq(value, expected) && ok;
            else if (rounded) {
                number_t error_bound = num_ldexp(NUM_ONE, -(int)precisions[p]);
                ok = entered && num_lt(num_abs(num_sub(value, expected)), error_bound) && ok;
            } else if (precisions[p] < 768 && strstr(string_c_str(row->input), "1e-100") &&
                     strstr(string_c_str(row->input), "pi")) {
                ok = entered && num_is_finite(native) && num_eq(value, native) && ok;
            } else {
                number_t difference = num_abs(num_sub(value, expected));
                number_t relative = num_div(difference, num_abs(expected));
                ok = entered && num_is_finite(relative) && num_lt(relative, tolerance) && !num_is_zero(value) && ok;
            }
            if (ok && !rejected) {
                ok = calc_set_precision(calculator, 1536);
                number_t replayed = calc_result(calculator);
                if (exact) ok = num_is_exact(replayed) && num_eq(replayed, expected) && ok;
                else if (rounded) ok = num_lt(num_abs(num_sub(replayed, expected)), num_ldexp(NUM_ONE, -1536)) && ok;
                else if (nonzero) ok = !num_is_zero(replayed) && ok;
                else ok = num_lt(num_abs(num_div(num_sub(replayed, expected), expected)), tolerance) && ok;
            }
            test_detail_output("%s; mode=%u; selected=%u bits; native/replay=%s", string_c_str(row->input), mode,
                                precisions[p], ok ? "valid" : "failed");
            calc_free(calculator);
        }
    }
    TEST_ASSERT_TRUE(ok, "native identities survive replay; resolvable offsets stay numerical and poles reject in both modes");
}

static void test_replay_angle_state(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new(), *loaded = calc_new();
    bool ok = calculator && loaded && calc_set_mode(calculator, CALC_RPN) && calc_push(calculator, "pi", "") &&
              calc_action(calculator, "ms") && calc_apply(calculator, "sin", "") && num_is_zero(calc_result(calculator)) &&
              calc_action(calculator, "mr") && calc_apply(calculator, "cos", "") &&
              num_eq(calc_result(calculator), NUM_NEG_ONE) && calc_action(calculator, "undo") &&
              calc_apply(calculator, "sin", "") && num_is_zero(calc_result(calculator)) &&
              calc_set_mode(calculator, CALC_INFIX) && calc_enter(calculator, "pi/2") &&
              calc_apply_answer(calculator, "cos", 1) && num_is_zero(calc_result(calculator));
    file_t *root = replay_test_directory();
    string_t *path = root ? fmt_string("{root}/angle.session", FMT(root, file_path(root))) : NULL;
    calc_session_view_t view = {0}, restored = {0};
    bool found = false;
    ok = path && calc_session_save(path, calculator, &view) &&
         calc_session_load(path, &loaded, &restored, &found) && found && calc_set_precision(loaded, 1536) &&
         num_is_zero(calc_result(loaded)) && ok;
    file_t *saved = path ? file_new(path) : NULL;
    if (saved && file_exists(saved)) ok = file_delete(saved) && ok;
    if (root) ok = file_remove_directory(root) && ok;
    file_free(saved); file_free(root); string_free(path);
    calc_session_view_clear(&restored);
    calc_free(loaded); calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "exact angle origins survive RPN operations, MS/MR, Undo, Infix answer functions and reopening");
}

static void test_replay_all_values(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new(), *reference = calc_new();
    bool ok = calculator && reference && calc_set_mode(calculator, CALC_RPN) &&
              calc_set_precision(calculator, 53) && calc_enter(calculator, "sqrt(2)") &&
              calc_action(calculator, "ms") && calc_enter(calculator, "π") &&
              calc_set_mode(calculator, CALC_INFIX) && calc_enter(calculator, "e") &&
              calc_set_precision(calculator, 1024) && calc_set_precision(reference, 1024);
    number_t parked = calc_result(calculator);
    ok = calc_enter(reference, "e") && replay_same(parked, calc_result(reference)) && ok;
    number_t lower = calc_stack_value(calculator, 0), upper = calc_stack_value(calculator, 1);
    ok = calc_enter(reference, "sqrt(2)") && replay_same(lower, calc_result(reference)) &&
         calc_enter(reference, "π") && replay_same(upper, calc_result(reference)) &&
         calc_set_mode(calculator, CALC_RPN) && calc_depth(calculator) == 3 &&
         replay_same(parked, calc_result(calculator)) && replay_same(upper, calc_stack_value(calculator, 1)) &&
         calc_action(calculator, "mr") &&
         replay_same(lower, calc_result(calculator)) && calc_set_mode(calculator, CALC_INFIX) &&
         replay_same(parked, calc_result(calculator)) && ok;
    for (unsigned i = 0; i < 4; ++i)
        ok = calc_set_mode(calculator, CALC_RPN) && calc_depth(calculator) == 4 &&
             calc_set_mode(calculator, CALC_INFIX) && replay_same(parked, calc_result(calculator)) && ok;
    calc_free(reference);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "precision refreshes every operand, MS and parked Infix answer; mode switches preserve the stack");
}

static void test_replay_sources(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new(), *reference = calc_new();
    bool ok = calculator && reference && calc_set_precision(calculator, 53) &&
              calc_set_angle_mode(calculator, CALC_DEGREES) && calc_enter(calculator, "sin(45)") &&
              calc_action(calculator, "ms") && calc_enter(calculator, "ans+1") &&
              calc_set_angle_mode(calculator, CALC_RADIANS) && calc_set_precision(calculator, 1024) &&
              calc_set_precision(reference, 1024) && calc_set_angle_mode(reference, CALC_DEGREES) &&
              calc_enter(reference, "sin(45)+1") && replay_same(calc_result(calculator), calc_result(reference));
    ok = calc_enter(reference, "sin(45)") && calc_action(calculator, "mr") &&
         replay_same(calc_result(calculator), calc_result(reference)) && ok;
    ok = calc_enter(calculator, "3.14159") && calc_set_precision(calculator, 53) &&
         calc_set_precision(calculator, 1024) && calc_enter(reference, "3.14159") &&
         replay_same(calc_result(calculator), calc_result(reference)) && ok;
    calc_test_instruction_t last = calc_test_result_instruction(calculator);
    ok = last.literal && last.text && !strcmp(string_c_str(last.text), "3.14159") && ok;
    calc_free(reference);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "calls capture angle conventions; ans and memory capture earlier results; decimals remain literals");
}

static void test_replay_answer_duplicate(void)
{
    static const char *const inputs[] = {"sqrt(2)", "π", "γ", "rand()", "1/3+2/7i"};
    bool ok = true;
    for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
        calc_t *answer = calc_new();
        ok = answer && calc_set_mode(answer, CALC_RPN) && calc_enter(answer, inputs[i]) && ok;
        calc_t *duplicate = calc_clone(answer);
        size_t count = calc_replay_count(calc_test_replay(answer));
        ok = duplicate && calc_enter(answer, "ans") && calc_action(duplicate, "dup") &&
             calc_replay_count(calc_test_replay(answer)) == count && calc_replay_count(calc_test_replay(duplicate)) == count &&
             calc_depth(answer) == 2 && calc_depth(duplicate) == 2 &&
             calc_test_state(answer).result_position == calc_test_state(duplicate).result_position &&
             calc_set_precision(answer, 1024) && calc_set_precision(duplicate, 1024) && ok;
        number_t first = calc_result(answer), second = calc_result(duplicate);
        ok = replay_same(first, second) && ok;
        num_destroy(&second);
        num_destroy(&first);
        calc_free(duplicate);
        calc_free(answer);
    }
    NUM_SCOPE(scope);
    calc_t *infix = calc_new();
    ok = infix && calc_enter(infix, "3") && calc_enter(infix, "2+ans") &&
         replay_same(calc_result(infix), num_create_from_long(5)) && calc_set_precision(infix, 1024) &&
         replay_same(calc_result(infix), num_create_from_long(5)) && ok;
    calc_free(infix);
    TEST_ASSERT_TRUE(ok, "ans and DUP share the recorded value, including frozen draws; Infix ans captures the preceding answer");
}

static void test_replay_legacy_exact_answer(void)
{
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(4096);
    string_t *literal = string_new_with("1/1");
    bool ok = literal != NULL;
    for (unsigned i = 0; ok && i < 300; ++i)
        ok = string_append_char(literal, '0') == 0;
    ok = string_append_char(literal, '1') == 0 && ok;
    number_t exact = num_create_from_text(literal);
    test_detail_output("legacy source: exact=%d; finite=%d; bytes=%zu", num_is_exact(exact), num_is_finite(exact),
                        string_byte_length(literal));
    calc_t *answer = calc_new();
    ok = num_is_exact(exact) && answer && calc_set_mode(answer, CALC_RPN) && calc_set_precision(answer, 53) && ok;
    /* Reproduce a legacy session whose exact cached fraction exceeds its current precision selection. */
    ok = calc_test_seed_legacy(answer, exact) && ok;
    calc_t *duplicate = calc_clone(answer);
    num_set_default_prec_bits(53);
    bool entered = duplicate && calc_enter(answer, "ans"), duplicated = duplicate && calc_action(duplicate, "dup");
    ok = entered && duplicated && ok;
    number_t first = calc_result(answer), second = calc_result(duplicate);
    ok = num_is_exact(first) && num_is_exact(second) && replay_same(first, exact) && replay_same(second, exact) &&
         calc_set_precision(answer, 106) && calc_set_precision(duplicate, 106) && ok;
    number_t raised = calc_result(answer);
    test_detail_output("ans=%d; DUP=%d; exact copies=%d,%d; equal copies=%d,%d; raised exact=%d; context=%zu; errors=%s / %s",
                        entered, duplicated, num_is_exact(first), num_is_exact(second), num_eq(first, exact),
                        num_eq(second, exact), num_is_exact(raised), num_get_default_prec_bits(),
                        calc_error(answer), calc_error(duplicate));
    ok = num_is_exact(raised) && replay_same(raised, exact) && num_get_default_prec_bits() == 53 && ok;
    num_destroy(&raised);
    num_destroy(&second);
    num_destroy(&first);
    calc_free(duplicate);
    calc_free(answer);
    string_free(literal);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "ans and DUP preserve legacy exact fractions even when caller and selected precision are smaller");
}

static void test_replay_frozen(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_precision(calculator, 106) && calc_enter(calculator, "rand()");
    number_t original = calc_result(calculator);
    ok = calc_set_precision(calculator, 1024) && replay_same(original, calc_result(calculator)) &&
         num_get_prec_bits(calc_result(calculator)) == 138 && calc_set_precision(calculator, 53) &&
         num_get_prec_bits(calc_result(calculator)) == 85 && calc_set_precision(calculator, 2048) &&
         replay_same(original, calc_result(calculator)) && ok;
    calc_test_instruction_t first = calc_test_result_instruction(calculator);
    ok = first.frozen && ok;
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "random draws never repeat during replay and recover their original captured precision");
}

static void test_replay_mode_undo(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "2") &&
              calc_enter(calculator, "3") && calc_set_mode(calculator, CALC_INFIX) &&
              calc_enter(calculator, "6") && calc_enter(calculator, "7") &&
              !calc_action(calculator, "drop") && !calc_action(calculator, "dup") &&
              !calc_action(calculator, "swap") && !calc_action(calculator, "roll_down") &&
              calc_set_mode(calculator, CALC_RPN) && calc_depth(calculator) == 3 &&
              replay_same(calc_result(calculator), num_create_from_long(7)) && calc_action(calculator, "undo") &&
              replay_same(calc_result(calculator), num_create_from_long(6)) && calc_depth(calculator) == 3 &&
              calc_set_mode(calculator, CALC_INFIX) && replay_same(calc_result(calculator), num_create_from_long(6)) &&
              calc_set_mode(calculator, CALC_RPN) && calc_apply(calculator, "+", "") &&
              calc_set_mode(calculator, CALC_INFIX) && calc_action(calculator, "undo") &&
              replay_same(calc_result(calculator), num_create_from_long(6)) && calc_depth(calculator) == 3 &&
              calc_set_mode(calculator, CALC_RPN) && replay_same(calc_result(calculator), num_create_from_long(6));
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "Undo across mode changes keeps RPN X and the parked Infix answer separate; "
                         "Infix cannot mutate the stack");
}

static void test_replay_infix_transfer(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "11") &&
              calc_enter(calculator, "22") && calc_set_mode(calculator, CALC_INFIX) &&
              calc_enter(calculator, "2+3*4") && calc_set_mode(calculator, CALC_RPN) &&
              calc_depth(calculator) == 3 && replay_same(calc_result(calculator), num_create_from_long(14)) &&
              replay_same(calc_stack_value(calculator, 0), num_create_from_long(11)) &&
              replay_same(calc_stack_value(calculator, 1), num_create_from_long(22));
    for (unsigned i = 0; ok && i < 4; ++i)
        ok = calc_set_mode(calculator, CALC_INFIX) && calc_set_mode(calculator, CALC_RPN) && calc_depth(calculator) == 3;
    ok = calc_set_mode(calculator, CALC_INFIX) && calc_enter(calculator, "1") && calc_enter(calculator, "2") &&
         calc_set_mode(calculator, CALC_RPN) && calc_depth(calculator) == 4 &&
         replay_same(calc_result(calculator), num_create_from_long(2)) && calc_action(calculator, "undo") &&
         calc_depth(calculator) == 4 && replay_same(calc_result(calculator), num_create_from_long(1)) &&
         calc_set_precision(calculator, 1024) && calc_depth(calculator) == 4 && ok;
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "a committed Infix answer becomes X above the preserved stack exactly once, including after Undo");
}

static void test_replay_transfer_full_stack(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_mode(calculator, CALC_RPN);
    for (unsigned i = 0; ok && i < CALC_STACK_LIMIT; ++i) {
        string_t *input = fmt_string("{i}", FMT(i));
        ok = input && calc_enter(calculator, string_c_str(input));
        string_free(input);
    }
    ok = calc_set_mode(calculator, CALC_INFIX) && calc_enter(calculator, "14") &&
         !calc_set_mode(calculator, CALC_RPN) && calc_mode(calculator) == CALC_INFIX &&
         calc_depth(calculator) == CALC_STACK_LIMIT && replay_same(calc_result(calculator), num_create_from_long(14)) &&
         calc_action(calculator, "undo") && calc_set_mode(calculator, CALC_RPN) && calc_action(calculator, "drop") &&
         calc_set_mode(calculator, CALC_INFIX) && calc_enter(calculator, "14") &&
         calc_set_mode(calculator, CALC_RPN) && calc_depth(calculator) == CALC_STACK_LIMIT &&
         replay_same(calc_result(calculator), num_create_from_long(14)) &&
         replay_same(calc_stack_value(calculator, CALC_STACK_LIMIT - 2), num_create_from_long(CALC_STACK_LIMIT - 2)) && ok;
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "a full stack rejects Infix transfer atomically; Undo and Drop free space without losing operands");
}

static void test_replay_clear(void)
{
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "π") &&
              calc_action(calculator, "ms") && calc_set_mode(calculator, CALC_INFIX) &&
              calc_enter(calculator, "e") && calc_action(calculator, "clear");
    number_t result = calc_result(calculator);
    ok = !num_is_finite(result) && !calc_depth(calculator) && !calc_test_state(calculator).undo_count &&
         !calc_test_state(calculator).has_memory && !calc_test_state(calculator).has_infix &&
         !calc_replay_count(calc_test_replay(calculator)) && !calc_action(calculator, "mr") &&
         !calc_action(calculator, "undo") && calc_set_mode(calculator, CALC_RPN) && !calc_depth(calculator) &&
         calc_set_precision(calculator, 1024) && calc_enter(calculator, "γ") && ok;
    num_destroy(&result);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "AC discards MS, Undo, both answers, the stack and all old replay instructions");
}

static void test_replay_isolation(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "1");
    for (unsigned i = 0; i < 140; ++i)
        ok = calc_action(calculator, "dup") && calc_apply(calculator, "+", "") && ok;
    size_t count = calc_replay_count(calc_test_replay(calculator));
    ok = count == 141 && calc_depth(calculator) == 1 && ok;
    calc_t *copy = calc_clone(calculator);
    ok = copy && calc_enter(copy, "sqrt(2)") && calc_set_precision(copy, 1024) &&
         calc_replay_count(calc_test_replay(calculator)) == count && calc_depth(calculator) == 1 && ok;
    number_t before = calc_result(calculator);
    unsigned undo = calc_test_state(calculator).undo_count;
    ok = !calc_enter(calculator, "sqrt(2)+") && !calc_apply(calculator, "/", "0") &&
         calc_replay_count(calc_test_replay(calculator)) == count && calc_test_state(calculator).undo_count == undo &&
         replay_same(before, calc_result(calculator)) && ok;
    calc_free(copy);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "duplicate operands share result positions; worker copies and failed transactions remain isolated");
}

static bool replay_cancelled(void *data)
{
    return calc_set_precision(data, 1024);
}

typedef struct {
    calc_t *calculator;
    const char *input, *action;
    unsigned bits;
} replay_budget_t;

static bool replay_budget_execute(void *data)
{
    replay_budget_t *job = data;
    if (job->input) return calc_enter(job->calculator, job->input);
    if (job->action) return calc_action(job->calculator, job->action);
    return calc_set_precision(job->calculator, job->bits);
}

static void test_replay_budget(const void *data)
{
    const test_database_case_t *row = data;
    unsigned repeats = 0;
    uint64_t single_operation_work = 0;
    calc_t *calculator = calc_new();
    bool infix = !strcmp(string_c_str(row->operation), "infix");
    bool ok = calculator && fmt_scan(row->expected, "{repeats}", SCAN(repeats)) && repeats && repeats <= 64 &&
              calc_set_mode(calculator, infix ? CALC_INFIX : CALC_RPN) && calc_set_precision(calculator, 320);
    for (unsigned i = 0; ok && i < repeats; ++i) {
        string_t *input = infix && i ? fmt_string("ans+({input})", FMT(input, row->input)) : string_clone(row->input);
        replay_budget_t entry = {.calculator = calculator, .input = input ? string_c_str(input) : NULL};
        computation_options_t options = {.work_limit = calc_work_limit(calculator, false), .timeout_ms = 10000};
        computation_t *control = computation_new(&options);
        ok = input && control && computation_run(control, replay_budget_execute, &entry) &&
             computation_complete(control);
        uint64_t used = computation_work_used(control);
        if (used > single_operation_work)
            single_operation_work = used;
        computation_free(control);
        string_free(input);
    }
    ok = ok && single_operation_work > 0 && calc_action(calculator, "ms");
    ok = calc_work_limit(calculator, false) == CALC_OPERATION_WORK_LIMIT &&
         calc_work_limit(NULL, true) == CALC_OPERATION_WORK_LIMIT && ok;
    number_t before = calc_result(calculator);
    size_t depth = calc_depth(calculator), instructions = calc_replay_count(calc_test_replay(calculator));
    unsigned undo = calc_test_state(calculator).undo_count;
    replay_budget_t job = {.calculator = calculator, .bits = row->precision};
    computation_options_t options = {.work_limit = single_operation_work, .timeout_ms = 10000};
    computation_t *control = computation_new(&options);
    ok = ok && control && !computation_run(control, replay_budget_execute, &job) &&
         computation_status(control) == COMPUTATION_BUDGET_EXHAUSTED && calc_precision(calculator) == 320 &&
         calc_depth(calculator) == depth && calc_test_state(calculator).undo_count == undo &&
         calc_replay_count(calc_test_replay(calculator)) == instructions &&
         replay_same(before, calc_test_state(calculator).result);
    test_detail_output("ordinary replay: accepted state=%d; status=%d; work=%llu; limit=%llu", ok,
                       computation_status(control), (unsigned long long)computation_work_used(control),
                       (unsigned long long)options.work_limit);
    computation_free(control);
    options.work_limit = calc_work_limit(calculator, true);
    control = computation_new(&options);
    ok = ok && options.work_limit > CALC_OPERATION_WORK_LIMIT && control &&
         computation_run(control, replay_budget_execute, &job) && computation_complete(control) &&
         computation_work_used(control) > single_operation_work && calc_precision(calculator) == row->precision &&
         calc_depth(calculator) == depth && replay_same(before, calc_test_state(calculator).result) &&
         replay_same(before, calc_test_state(calculator).memory);
    test_detail_output("mode=%s; target=%u bits; work=%llu; single operation=%llu; replay allowance=%llu",
                       string_c_str(row->operation), row->precision,
                       (unsigned long long)computation_work_used(control), (unsigned long long)single_operation_work,
                       (unsigned long long)options.work_limit);
    computation_free(control);
    for (unsigned i = 0; ok && i < 2; ++i) {
        job.action = i ? "redo" : "undo";
        control = computation_new(&options);
        ok = control && computation_run(control, replay_budget_execute, &job) && computation_complete(control) &&
             replay_same(before, calc_test_state(calculator).result) && calc_depth(calculator) == depth;
        computation_free(control);
    }
    job.action = NULL;
    job.bits = row->precision == 640 ? 448 : 256;
    control = computation_new(&options);
    computation_cancel(control);
    ok = ok && control && !computation_run(control, replay_budget_execute, &job) &&
         computation_status(control) == COMPUTATION_CANCELLED && calc_precision(calculator) == row->precision &&
         replay_same(before, calc_test_state(calculator).result);
    computation_free(control);
    options.timeout_ms = 1;
    control = computation_new(&options);
    struct timespec pause = {.tv_nsec = 3000000};
    while (control && computation_status(control) == COMPUTATION_ACTIVE)
        nanosleep(&pause, NULL);
    ok = ok && control && !computation_run(control, replay_budget_execute, &job) &&
         computation_status(control) == COMPUTATION_TIMED_OUT && calc_precision(calculator) == row->precision &&
         replay_same(before, calc_test_state(calculator).result);
    computation_free(control);
    num_destroy(&before);
    ok = calc_action(calculator, "clear") && calc_work_limit(calculator, true) == CALC_OPERATION_WORK_LIMIT && ok;
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "accepted calculations replay together in both modes, preserving values, Cancel, deadline and history");
}

static void test_replay_cancellation(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_precision(calculator, 53) && calc_enter(calculator, "sqrt(2)+π");
    number_t before = calc_result(calculator);
    size_t count = calc_replay_count(calc_test_replay(calculator));
    unsigned undo = calc_test_state(calculator).undo_count;
    computation_t *control = computation_new(NULL);
    computation_cancel(control);
    ok = control && !computation_run(control, replay_cancelled, calculator) &&
         calc_precision(calculator) == 53 && replay_same(before, calc_result(calculator)) &&
         calc_test_state(calculator).undo_count == undo && calc_replay_count(calc_test_replay(calculator)) == count && ok;
    computation_free(control);
    computation_options_t options = {.work_limit = 1};
    control = computation_new(&options);
    ok = control && !computation_run(control, replay_cancelled, calculator) &&
         calc_precision(calculator) == 53 && replay_same(before, calc_result(calculator)) &&
         calc_test_state(calculator).undo_count == undo && calc_replay_count(calc_test_replay(calculator)) == count && ok;
    computation_free(control);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "cancelled precision replay preserves selected precision, values, Undo and instructions");
}

static void test_replay_compaction(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new();
    bool ok = calculator != NULL;
    for (unsigned i = 0; ok && i < 4100; ++i)
        ok = calc_enter(calculator, "sqrt(2)");
    size_t retained = calc_replay_count(calc_test_replay(calculator));
    ok = retained < 256 && calc_set_precision(calculator, 1024) &&
         num_get_prec_bits(calc_result(calculator)) == 1056 && calc_action(calculator, "undo") &&
         num_get_prec_bits(calc_result(calculator)) == 1056 && ok;
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "periodic compaction removes discarded calculations while preserving every live Undo recipe");
}

static void test_replay_pages(void)
{
    static const size_t boundaries[] = {1, 2, 62, 63, 64, 65, 66, 127, 128, 129};
    bool ok = true;
    for (size_t i = 0; i < sizeof boundaries / sizeof *boundaries; ++i) {
        calc_replay_t *first = calc_replay_new();
        size_t count = boundaries[i];
        for (size_t j = 0; ok && j < count; ++j)
            ok = calc_replay_source(first, "1.25", false) == j + 1;
        calc_replay_t *second = calc_replay_clone(first), *third = calc_replay_clone(first);
        string_t *before = calc_replay_encode(second);
        calc_replay_truncate(first, count - 1);
        ok = calc_replay_source(first, "2.5", false) == count && ok;
        for (size_t j = 0; ok && j < 66; ++j)
            ok = calc_replay_source(third, "3.75", false) == count + j + 1;
        calc_replay_truncate(third, count);
        string_t *unchanged = calc_replay_encode(second), *rolled_back = calc_replay_encode(third);
        ok = before && unchanged && rolled_back && !string_compare(before, unchanged) &&
             !string_compare(before, rolled_back) && ok;
        number_t result[1] = {0}, expected = num_create_from_string("2.5");
        ok = calc_replay_evaluate(first, &count, 1, result, 256) && num_eq(result[0], expected) && ok;
        num_destroy(&expected);
        num_destroy(&result[0]);
        string_free(rolled_back);
        string_free(unchanged);
        string_free(before);
        calc_replay_free(third);
        calc_replay_free(second);
        calc_replay_free(first);
    }
    calc_replay_t *full = calc_replay_new();
    for (size_t i = 0; ok && i < CALC_REPLAY_LIMIT; ++i)
        ok = calc_replay_source(full, "1", false) == i + 1;
    ok = !calc_replay_source(full, "2", false) && calc_replay_count(full) == CALC_REPLAY_LIMIT && ok;
    calc_replay_free(full);
    TEST_ASSERT_TRUE(ok, "shared pages survive append, rollback and truncation at every boundary; "
                         "full lists reject further writes");
}

static void test_replay_session(void)
{
    NUM_SCOPE(scope);
    file_t *directory = replay_test_directory();
    string_t *path = directory ? fmt_string("{directory}/session", FMT(directory, file_path(directory))) : NULL;
    file_t *file = path ? file_new(path) : NULL;
    calc_t *calculator = calc_new(), *loaded = calc_new(), *reference = calc_new();
    calc_session_view_t view = {0}, restored = {0};
    bool found = false;
    bool ok = file && calculator && loaded && reference &&
              calc_set_mode(calculator, CALC_RPN) && calc_set_precision(calculator, 53) &&
              calc_enter(calculator, "sqrt(2)") && calc_action(calculator, "ms") &&
              calc_enter(calculator, "π") && calc_set_mode(calculator, CALC_INFIX) &&
              calc_enter(calculator, "γ") && calc_session_save(path, calculator, &view) &&
              calc_session_load(path, &loaded, &restored, &found) && found &&
              calc_set_precision(loaded, 1024) && calc_set_precision(reference, 1024) &&
              calc_enter(reference, "γ") && replay_same(calc_result(loaded), calc_result(reference)) &&
              calc_set_mode(loaded, CALC_RPN) && calc_depth(loaded) == 3 &&
              replay_same(calc_result(loaded), calc_result(reference)) &&
              calc_enter(reference, "π") && replay_same(calc_stack_value(loaded, 1), calc_result(reference)) &&
              calc_action(loaded, "mr") && calc_enter(reference, "sqrt(2)") &&
              replay_same(calc_result(loaded), calc_result(reference));
    ok = calc_session_save(path, loaded, &view) && calc_session_load(path, &calculator, &restored, &found) && found &&
         calc_set_mode(calculator, CALC_INFIX) && calc_set_mode(calculator, CALC_RPN) && calc_depth(calculator) == 4 && ok;
    ok = calc_action(loaded, "clear") && calc_session_save(path, loaded, &view) &&
         calc_session_load(path, &calculator, &restored, &found) && found &&
         !calc_depth(calculator) && !calc_action(calculator, "mr") &&
         !calc_action(calculator, "undo") && !calc_replay_count(calc_test_replay(calculator)) && ok;
    calc_session_view_clear(&restored);
    calc_free(reference);
    calc_free(loaded);
    calc_free(calculator);
    ok = file && file_delete(file) && directory && file_remove_directory(directory) && ok;
    file_free(file);
    file_free(directory);
    string_free(path);
    TEST_ASSERT_TRUE(ok, "sessions restore sources and parked stacks for higher precision; saved AC cannot resurrect memory");
}

static void test_replay_legacy(void)
{
    NUM_SCOPE(scope);
    file_t *directory = replay_test_directory();
    string_t *path = directory ? fmt_string("{directory}/legacy", FMT(directory, file_path(directory))) : NULL;
    file_t *file = path ? file_new(path) : NULL;
    calc_t *source = calc_new(), *loaded = calc_new();
    bool ok = file && source && loaded && calc_set_precision(source, 53) && calc_enter(source, "sqrt(2)");
    number_t original = calc_result(source);
    string_t *number = number_storage_encode(original);
    /* Version-one records may set the now-reserved fourth view flag; it must not invalidate the session. */
    string_t *payload = number ? string_sprintf("53 0 0 0\n0 1 0\n%zu\n%s0 0 0 1 0 0 0 0\n0\n0\n0\n",
                                                string_byte_length(number), string_c_str(number)) : NULL;
    unsigned char digest[crypto_hash_sha256_BYTES];
    char hex[crypto_hash_sha256_BYTES * 2 + 1];
    if (payload) {
        crypto_hash_sha256(digest, (const unsigned char *)string_c_str(payload), string_byte_length(payload));
        sodium_bin2hex(hex, sizeof hex, digest, sizeof digest);
    }
    string_t *record = payload ? string_sprintf("MARS-CALC-SESSION 1 %s\n%s", hex, string_c_str(payload)) : NULL;
    calc_session_view_t view = {0};
    bool found = false;
    ok = record && calc_storage_write(path, record) && calc_session_load(path, &loaded, &view, &found) && found &&
         !calc_replay_count(calc_test_replay(loaded)) && replay_same(original, calc_result(loaded)) &&
         calc_set_precision(loaded, 1024) && replay_same(original, calc_result(loaded)) &&
         num_get_prec_bits(calc_result(loaded)) == 85 && calc_set_mode(loaded, CALC_RPN) &&
         calc_depth(loaded) == 1 && calc_action(loaded, "clear") && !calc_action(loaded, "undo") && ok;
    calc_session_view_clear(&view);
    calc_free(loaded);
    calc_free(source);
    string_free(record);
    string_free(payload);
    string_free(number);
    ok = file && file_delete(file) && directory && file_remove_directory(directory) && ok;
    file_free(file);
    file_free(directory);
    string_free(path);
    TEST_ASSERT_TRUE(ok, "version-one cached values load without fabricated provenance or precision "
                         "and can seed a fresh RPN stack");
}

static void test_replay_decode(void)
{
    static const char *const invalid[] = {
        "RPN 1 1\nr 1\nop 1 0 4\nsqrt\ns 1\n", /* Self reference. */
        "RPN 1 1\nr 2\nop 1 0 4\nsqrt\ns 1\n", /* Forward reference. */
        "RPN 1 1\nop 0 0 4\nrand\ns 1\n", /* A saved call cannot generate a fresh random draw. */
        "RPN 1 1\nk 7\nunknown\ns 1\n", "RPN 1 1\nn 1\n?\ns 1\n",
        "RPN 1 0\ntrailing", "RPN 1 65537\n", "RPN 1 1\nn 1\n2\ns 0\n",
        "RPN 1 2\nn 1\n2\ns 1\nr 1\nop 2 0 1\n+\ns 2\n", /* Operand underflow. */
        "RPN 1 2\nn 1\n2\ns 1\nr 1\nn 1\n3\ns 2\n", /* Unconsumed recalled operand. */
        "RPN 1 1\nn 1\n2\ns 1\nr 1\n" /* Leftover replay stack. */
    };
    bool ok = true;
    for (size_t i = 0; i < sizeof invalid / sizeof *invalid; ++i) {
        string_t *text = string_new_with(invalid[i]);
        calc_replay_t *replay = calc_replay_decode(text);
        ok = !replay && ok;
        calc_replay_free(replay);
        string_free(text);
    }
    calc_replay_t *replay = calc_replay_new();
    size_t position = calc_replay_source(replay, "π", true);
    string_t *text = calc_replay_encode(replay);
    calc_replay_t *copy = calc_replay_decode(text);
    ok = position == 1 && copy && calc_replay_count(copy) == 1 && ok;
    calc_replay_free(copy);
    calc_replay_free(replay);
    string_free(text);
    TEST_ASSERT_TRUE(ok, "decoder rejects invalid references, constants, random calls, counts and trailing data");
}

/* Register numerical cases and then stateful replay fixtures before README examples. */
void run_calc_replay_tests(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.replay_budget", "tests.run_calc_replay_tests.budget",
                            test_replay_budget);
    test_run_database_cases(__FILE__, __LINE__, "calculator.replay_angles", "tests.run_calc_replay_tests.angles",
                            test_replay_angle);
    TEST_RUN_IN_GROUP(test_replay_angle_state, tests, "calculator,replay,angles,session,memory,undo");
    test_run_database_cases(__FILE__, __LINE__, "calculator.replay", "tests.run_calc_replay_tests.reference",
                            test_replay_reference);
    test_run_database_cases(__FILE__, __LINE__, "calculator.annotations", "tests.run_calc_replay_tests.annotations",
                            test_replay_annotation);
    TEST_RUN_IN_GROUP(test_replay_all_values, tests, "calculator,replay,precision,stack,memory,modes");
    TEST_RUN_IN_GROUP(test_replay_sources, tests, "calculator,replay,angles,constants");
    TEST_RUN_IN_GROUP(test_replay_answer_duplicate, tests, "calculator,replay,answer,duplicate,random");
    TEST_RUN_IN_GROUP(test_replay_legacy_exact_answer, tests, "calculator,replay,answer,duplicate,exact,legacy");
    TEST_RUN_IN_GROUP(test_replay_frozen, tests, "calculator,replay,random");
    TEST_RUN_IN_GROUP(test_replay_mode_undo, tests, "calculator,replay,modes,undo");
    TEST_RUN_IN_GROUP(test_replay_infix_transfer, tests, "calculator,replay,modes,transfer");
    TEST_RUN_IN_GROUP(test_replay_transfer_full_stack, tests, "calculator,replay,modes,transfer,bounds");
    TEST_RUN_IN_GROUP(test_replay_clear, tests, "calculator,replay,clear,memory");
    TEST_RUN_IN_GROUP(test_replay_isolation, tests, "calculator,replay,transactions");
    TEST_RUN_IN_GROUP(test_replay_cancellation, tests, "calculator,replay,cancel");
    TEST_RUN_IN_GROUP(test_replay_compaction, tests, "calculator,replay,bounds");
    TEST_RUN_IN_GROUP(test_replay_pages, tests, "calculator,replay,pages,bounds");
    TEST_RUN_IN_GROUP(test_replay_session, tests, "calculator,replay,session");
    TEST_RUN_IN_GROUP(test_replay_legacy, tests, "calculator,replay,session,legacy");
    TEST_RUN_IN_GROUP(test_replay_decode, tests, "calculator,replay,validation");
}

static void readme_calculator_precision_replay(void)
{
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_mode(calculator, CALC_RPN) && calc_set_precision(calculator, 53) &&
              calc_enter(calculator, "2") && calc_apply(calculator, "sqrt", "");
    string_t *before = calc_result_text(calculator);
    ok = calc_set_precision(calculator, 128) && ok;
    string_t *after = calc_result_text(calculator);
    int bytes = fmt_print("Before: {before}\nAfter: {after}\n", FMT(before), FMT(after));
    ok = before && after && bytes > 0 && !strcmp(string_c_str(before), "1.414213562373095") &&
         !strcmp(string_c_str(after), "1.41421356237309504880168872420969807857") && ok;
    string_free(after);
    string_free(before);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "documented higher precision recomputes the stored square root without re-entering its source");
}

/* Keep the guide's executable replay example after the ordinary calculator and persistence checks. */
void run_calc_replay_readme_examples(void)
{
    TEST_RUN_IN_GROUP(readme_calculator_precision_replay, readme_examples, "calculator,readme,replay,precision,output");
}
