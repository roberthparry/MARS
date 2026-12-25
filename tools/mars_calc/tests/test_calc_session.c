/**
 * @file test_calc_session.c
 * @brief Lossless session storage, bounded replacement and calculator continuation regressions.
 *
 * SQL owns numeric backend samples and rejected storage records. C retains file-failure, undo, register,
 * mixed-precision and unfinished-entry fixtures. Private temporary directories isolate all persistence
 * from the user's preferences and calculation. These ordinary tests require no GTK or memory tooling.
 */
#include <complex.h>
#include <math.h>
#ifdef MARS_BENCHMARK_REFERENCES
#include <mpfr.h>
#endif

#include <sodium.h>
#include <stdlib.h>
#include <string.h>

#include "file-t.h"
#include "format-t.h"
#define MARS_SHARED_NUMBER_STORAGE_INTERNAL_ACCESS
#include "number_storage_internal.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "number_internal.h"
#include "calc_session.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_storage_internal.h"
#include "test_harness.h"
#include "test_database.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_test_internal.h"
#include "test_calc_session.h"

static file_t *session_test_root(void)
{
    const char *temporary = getenv("TMPDIR");
    string_t *parent = string_new_with(temporary && *temporary ? temporary : "/tmp");
    file_t *root = parent ? file_create_temp_directory(parent) : NULL;
    string_free(parent);
    return root;
}

static bool session_same_number(number_t first, number_t second)
{
    string_t *a = number_storage_encode(first), *b = number_storage_encode(second);
    bool same = a && b && !string_compare(a, b) && num_eq(first, second) &&
                num_get_prec_bits(first) == num_get_prec_bits(second);
    if (!same)
        test_detail_output("numeric record prefixes: %.160s / %.160s; precision=%zu/%zu; equal=%d",
                            a ? string_c_str(a) : "unavailable", b ? string_c_str(b) : "unavailable",
                            num_get_prec_bits(first), num_get_prec_bits(second), num_eq(first, second));
    string_free(b);
    string_free(a);
    return same;
}

static void test_session_numeric_case(const void *data)
{
    const test_database_case_t *row = data;
    const char *operation = string_c_str(row->operation);
    if (!strcmp(operation, "reject")) {
        number_t value = number_storage_decode(row->input);
        bool rejected = !num_is_finite(value);
        num_destroy(&value);
        TEST_ASSERT_TRUE(rejected, "malformed numeric storage is rejected without evaluating an expression");
        return;
    }
    NUM_SCOPE(scope);
    size_t precision = num_get_default_prec_bits();
    unsigned bits = row->precision;
    if (strcmp(string_c_str(row->expected), "unchanged")) {
        if (!fmt_scan(row->expected, "{bits}", SCAN(bits)) || bits < 53 || bits > 262144) {
            TEST_ASSERT_TRUE(false, "session fixture declares a valid expected binary precision");
            return;
        }
    }
    num_set_default_prec_bits(bits);
    number_t value = NUM_NAN;
    bool encoded = !strcmp(operation, "encoded");
    bool constant = !strcmp(operation, "constant");
    bool factorial = !strcmp(operation, "factorial");
    unsigned tag = factorial ? 5 : constant ? 5 : encoded ? (unsigned)(string_c_str(row->input)[0] - '0') :
                                          (unsigned)(operation[0] - '0');
    calc_t *source = calc_new();
    bool ok = source && calc_set_precision(source, bits);
    if (encoded) {
        value = number_storage_decode(row->input);
    } else if (factorial) {
        ok = ok && calc_set_mode(source, CALC_RPN) && calc_enter(source, string_c_str(row->input)) &&
             calc_apply(source, "factorial", "");
        value = calc_result(source);
        ok = num_is_finite(value) && !num_is_exact(value) && ok;
    } else if (tag == 5 || tag == 7) {
        ok = calc_enter(source, string_c_str(row->input)) && ok;
        value = calc_result(source);
    } else if (tag == 1) {
        value = num_create_from_qfloat(qf_from_text(row->input));
    } else if (tag == 2) {
        value = num_create_from_qcomplex(qc_from_text(row->input));
    } else {
        number_t parsed = num_create_from_text(row->input);
        if (tag == 0)
            value = num_create_from_double(qf_to_double(qf_from_text(row->input)));
        else if (tag == 6)
            value = num_create_from_cdouble(CMPLX(num_to_double(num_real_part(parsed)),
                                                num_to_double(num_imag_part(parsed))));
        else
            value = num_clone(parsed);
    }
    calc_free(source);
    string_t *record = number_storage_encode(value);
    num_set_default_prec_bits(53);
    number_t restored = record ? number_storage_decode(record) : NUM_NAN;
    static const unsigned canonical_tags[] = {5, 5, 7, 3, 4, 5, 7, 7, 8, 9};
    ok = record && tag < sizeof canonical_tags / sizeof *canonical_tags &&
         (unsigned)(string_c_str(record)[0] - '0') == canonical_tags[tag] && session_same_number(value, restored) && ok;
    ok = num_get_default_prec_bits() == 53 && ok;
    num_set_default_prec_bits(bits);
    if (tag == 0 && num_is_zero(value))
        ok = !!signbit(num_to_double(value)) == !!signbit(num_to_double(restored)) && ok;
    if (constant) {
        number_t before = num_clone(value), after = num_clone(restored);
        ok = !num_set_prec_bits(&before, bits + 256) && !num_set_prec_bits(&after, bits + 256) &&
             session_same_number(before, after) && num_eq(num_sin(before), num_sin(after)) && ok;
    }
    test_detail_output("backend=%u; precision=%zu bits; record=%zu bytes", tag, num_get_prec_bits(restored),
                        record ? string_byte_length(record) : 0);
    num_destroy(&restored);
    string_free(record);
    num_set_default_prec_bits(precision);
    TEST_ASSERT_TRUE(ok, "canonical numeric storage retains complete binary values, exact values and original precision");
}

static void test_session_numeric_records(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.session_numbers",
                            "tests.run_calc_session_tests.test_session_numeric_records", test_session_numeric_case);
}

static bool session_equal(calc_t *first, calc_t *second)
{
    calc_test_state_t a = calc_test_state(first), b = calc_test_state(second);
    if (calc_mode(first) != calc_mode(second) || calc_precision(first) != calc_precision(second) ||
        calc_angle_mode(first) != calc_angle_mode(second) || a.has_result != b.has_result ||
        a.has_memory != b.has_memory || a.has_infix != b.has_infix || a.infix_pending != b.infix_pending ||
        calc_depth(first) != calc_depth(second) || a.undo_count != b.undo_count || a.redo_count != b.redo_count)
        return false;
    if (a.has_result && !session_same_number(a.result, b.result))
        return false;
    if (a.has_memory && !session_same_number(a.memory, b.memory))
        return false;
    if (a.has_infix && !session_same_number(a.infix, b.infix))
        return false;
    for (size_t i = 0; i < calc_depth(first); ++i) {
        if (!session_same_number(a.stack[i], b.stack[i]))
            return false;
    }
    return true;
}

static bool session_factorial_rounded(number_t value, unsigned long n, unsigned bits)
{
    size_t saved = num_get_default_prec_bits();
#ifdef MARS_BENCHMARK_REFERENCES
    mpfr_t expected;
    mpfr_init2(expected, bits);
    mpfr_fac_ui(expected, n, MPFR_RNDN);
    mpfr_exp_t exponent;
    char *digits = mpfr_get_str(NULL, &exponent, 10, 0, expected, MPFR_RNDN);
    long shift = digits ? (long)exponent - (long)strlen(digits) : 0;
    string_t *literal = digits ? fmt_string("{digits}e{shift}", FMT(digits), FMT(shift)) : NULL;
    num_set_default_prec_bits(bits);
    number_t reference = literal ? num_create_from_text(literal) : NUM_NAN;
#else
    num_set_default_prec_bits(bits);
    number_t exact = num_factorial(n);
    number_t reference = num_as_inexact_real_prec(exact, bits);
    num_destroy(&exact);
#endif
    bool ok = num_is_finite(value) && !num_is_exact(value) && num_get_prec_bits(value) == bits && num_eq(value, reference);
    num_destroy(&reference);
    num_set_default_prec_bits(saved);
#ifdef MARS_BENCHMARK_REFERENCES
    string_free(literal);
    mpfr_free_str(digits);
    mpfr_clear(expected);
#endif
    return ok;
}

static void test_session_large_integer_rounding(void)
{
    file_t *root = session_test_root();
    string_t *path = root ? fmt_string("{root}/session", FMT(root, file_path(root))) : NULL;
    calc_t *first = calc_new(), *second = calc_new();
    bool ok = path && first && second && calc_set_mode(first, CALC_RPN) && calc_set_precision(first, 320);
    const char *inputs[] = {"fibonacci(1000000)", "factorial(10000)", "factorial(100000)", "factorial(1000000)"};
    for (size_t i = 0; ok && i < sizeof inputs / sizeof *inputs; ++i)
        ok = calc_enter(first, inputs[i]);
    number_t answer = first ? calc_result(first) : NUM_NAN;
    string_t *encoded = number_storage_encode(answer);
    ok = ok && encoded && string_byte_length(encoded) < 2048 && session_factorial_rounded(answer, 1000000, 6656) &&
         calc_action(first, "ms") && calc_action(first, "dup") && calc_action(first, "undo") &&
         calc_set_mode(first, CALC_INFIX);
    calc_session_view_t view = {.input = string_new_with("5/"), .editing = true, .stack = true,
                                .presentation = CALC_DECIMAL, .cursor = 2, .anchor = 2};
    calc_session_view_t restored = {0};
    bool found = false;
    ok = ok && calc_session_save(path, first, &view) &&
         calc_session_load(path, &second, &restored, &found) && found && session_equal(first, second) &&
         restored.editing && restored.stack && !string_compare(view.input, restored.input) &&
         session_factorial_rounded(calc_test_state(second).result, 1000000, 6656);
    string_t *before = NULL, *after = NULL;
    ok = ok && calc_storage_read(path, 131072, &before) && before &&
         calc_session_save(path, second, &restored) && calc_storage_read(path, 131072, &after) &&
         after && !string_compare(before, after);
    test_detail_output("maximum factorial: %zu-byte numeric record; %zu-byte session with stack, MS and Undo/Redo",
                       encoded ? string_byte_length(encoded) : 0, before ? string_byte_length(before) : 0);
    for (unsigned i = 0; ok && i < 2; ++i) {
        const char *action = i ? "undo" : "redo";
        ok = calc_action(first, action) && calc_action(second, action) && session_equal(first, second);
    }
    ok = ok && calc_set_mode(first, CALC_RPN) && calc_set_mode(second, CALC_RPN) &&
         calc_action(first, "mr") && calc_action(second, "mr") && session_equal(first, second) &&
         calc_set_precision(second, 640);
    number_t refined = calc_result(second);
    ok = ok && session_factorial_rounded(refined, 1000000, 6656) && calc_set_precision(second, 190);
    num_destroy(&refined);
    refined = calc_result(second);
    ok = ok && session_factorial_rounded(refined, 1000000, 6656) && calc_set_precision(second, 8192);
    num_destroy(&refined);
    refined = calc_result(second);
    ok = ok && session_factorial_rounded(refined, 1000000, 8192);
    num_destroy(&refined);
    calc_free(first);
    first = calc_new();
    number_t exact = num_factorial(100000);
    ok = ok && calc_set_mode(first, CALC_RPN) && calc_set_precision(first, 320) &&
         calc_test_seed_legacy(first, exact) && calc_session_save(path, first, &view) &&
         calc_session_load(path, &second, &restored, &found) && found &&
         session_factorial_rounded(calc_test_state(second).result, 100000, 6656);
    num_destroy(&exact);
    file_t *file = path ? file_new(path) : NULL;
    if (file && file_exists(file))
        ok = file_delete(file) && ok;
    file_free(file);
    ok = root && file_remove_directory(root) && ok;
    file_free(root);
    string_free(after);
    string_free(before);
    string_free(encoded);
    num_destroy(&answer);
    calc_session_view_clear(&restored);
    calc_session_view_clear(&view);
    calc_free(second);
    calc_free(first);
    string_free(path);
    TEST_ASSERT_TRUE(ok, "large integers retain slider-maximum precision, save compactly and honour higher custom precision");
}

static void test_session_continuation(void)
{
    file_t *root = session_test_root();
    string_t *path = root ? fmt_string("{root}/session", FMT(root, file_path(root))) : NULL;
    calc_t *first = calc_new(), *second = calc_new();
    bool ok = path && first && second && calc_set_mode(first, CALC_RPN) && calc_set_angle_mode(first, CALC_DEGREES) &&
              calc_set_precision(first, 2304) && calc_enter(first, "rand()") && calc_action(first, "ms") &&
              calc_enter(first, "1/24024") && calc_set_precision(first, 777) && calc_enter(first, "3+4i") &&
              calc_set_precision(first, 256);
    calc_session_view_t view = {.input = string_new_with("1e-"),
        .drafts = {string_new_with("sgn(3+4i)+π"), string_new_with("7")}, .editing = true,
        .presentation = CALC_DECIMAL, .stack = true, .inverse = true,
        .hyperbolic = true, .cursor = 3, .anchor = 1};
    ok = calc_session_save(path, first, &view) && ok;
    calc_session_view_t restored = {0};
    bool found = false;
    ok = calc_session_load(path, &second, &restored, &found) && found && session_equal(first, second) &&
         calc_test_state(first).undo_count == calc_test_state(second).undo_count &&
         restored.editing && restored.stack &&
         restored.inverse && restored.hyperbolic && restored.cursor == 3 && restored.anchor == 1 &&
         !string_compare(view.input, restored.input) && !string_compare(view.drafts[0], restored.drafts[0]) &&
         !string_compare(view.drafts[1], restored.drafts[1]) && ok;
    string_t *before = NULL, *after = NULL;
    ok = calc_storage_read(path, 256 * 1024 * 1024, &before) && ok;
    for (unsigned i = 0; ok && i < 8; ++i)
        ok = calc_session_save(path, second, &restored);
    ok = calc_storage_read(path, 256 * 1024 * 1024, &after) && before && after &&
         !string_compare(before, after) && ok;
    ok = calc_action(first, "mr") && calc_action(second, "mr") && session_equal(first, second) && ok;
    ok = calc_apply(first, "+", "2") && calc_apply(second, "+", "2") && session_equal(first, second) && ok;
    for (unsigned i = 0; i < 20; ++i) {
        bool a = calc_action(first, "undo"), b = calc_action(second, "undo");
        ok = a == b && session_equal(first, second) && ok;
        if (!a || !b)
            break;
    }
    for (unsigned i = 0; ok && i < CALC_STACK_LIMIT; ++i) {
        string_t *entry = fmt_string("{value}", FMT(value, i + 1));
        ok = entry && calc_enter(first, string_c_str(entry));
        string_free(entry);
    }
    ok = calc_session_save(path, first, &view) && calc_session_load(path, &second, &restored, &found) && found &&
         calc_depth(second) == CALC_STACK_LIMIT && calc_test_state(second).undo_count == calc_test_undo_limit() &&
         !calc_enter(second, "65") && session_equal(first, second) && ok;
    file_t *file = path ? file_new(path) : NULL;
    ok = file && file_delete(file) && ok;
    file_free(file);
    ok = root && file_remove_directory(root) && ok;
    file_free(root);
    string_free(after);
    string_free(before);
    calc_session_view_clear(&restored);
    calc_session_view_clear(&view);
    calc_free(second);
    calc_free(first);
    string_free(path);
    TEST_ASSERT_TRUE(ok, "reopening preserves precision, random sample, memory, drafts, all 64 operands and 16 Undo snapshots");
}

static string_t *session_record(const string_t *payload, unsigned version)
{
    unsigned char digest[crypto_hash_sha256_BYTES];
    char hex[65];
    if (payload) {
        crypto_hash_sha256(digest, (const unsigned char *)string_c_str(payload), string_byte_length(payload));
        sodium_bin2hex(hex, sizeof hex, digest, sizeof digest);
    }
    string_t *out = payload ? string_sprintf("MARS-CALC-SESSION %u %s\n%s", version, hex, string_c_str(payload)) : NULL;
    return out;
}

static string_t *session_bad_header(const string_t *record, const char *metadata, unsigned version)
{
    const char *body = record ? strchr(string_c_str(record), '\n') : NULL;
    const char *rest = body ? strchr(body + 1, '\n') : NULL;
    string_t *payload = rest ? string_sprintf("%s\n%s", metadata, rest + 1) : NULL;
    string_t *out = session_record(payload, version);
    string_free(payload);
    return out;
}

static void test_session_legacy_versions(void)
{
    file_t *root = session_test_root();
    string_t *path = root ? fmt_string("{root}/session", FMT(root, file_path(root))) : NULL;
    file_t *file = path ? file_new(path) : NULL;
    string_t *number = number_storage_encode(NUM_TWO);
    calc_t *empty = calc_new(), *loaded = NULL;
    string_t *code = empty ? calc_replay_encode(calc_test_replay(empty)) : NULL;
    calc_session_view_t view = {0};
    bool ok = file && number && code, found = false;
    /* Construct each historical format explicitly; the current writer cannot silently change these fixtures. */
    for (unsigned version = 1; ok && version <= 2; ++version) {
        string_t *payload = fmt_string("256 1 0 1\n{current}\n{length}\n{number}{length}\n{number}"
                                       "{previous}\n0 0 0 0 0 0 0 0\n0\n0\n0\n",
            FMT(current, version == 1 ? "1 1 0" : "1 1 0 0 0"),
            FMT(previous, version == 1 ? "0 0 0" : "0 0 0 0 0"),
            FMT(length, string_byte_length(number)), FMT(number));
        if (payload && version == 2)
            ok = string_append_format(payload, "0\n0\n0\n%zu\n%s2\n0\n0\n",
                                      string_byte_length(code), string_c_str(code)) >= 0;
        string_t *record = session_record(payload, version);
        ok = ok && record && file_write_all_text(file, record) &&
             calc_session_load(path, &loaded, &view, &found) && found && calc_depth(loaded) == 1 &&
             calc_test_state(loaded).undo_count == 1 && !calc_test_state(loaded).redo_count &&
             calc_action(loaded, "undo") && !calc_depth(loaded) && !calc_test_state(loaded).has_result &&
             calc_session_save(path, loaded, &view) && calc_session_load(path, &loaded, &view, &found) && found &&
             calc_action(loaded, "redo") && calc_depth(loaded) == 1;
        number_t result = calc_result(loaded);
        ok = num_eq(result, NUM_TWO) && ok;
        num_destroy(&result);
        string_free(record);
        string_free(payload);
    }
    calc_session_view_clear(&view);
    calc_free(loaded);
    calc_free(empty);
    string_free(code);
    string_free(number);
    if (file && file_exists(file)) ok = file_delete(file) && ok;
    file_free(file);
    if (root) ok = file_remove_directory(root) && ok;
    file_free(root);
    string_free(path);
    TEST_ASSERT_TRUE(ok, "version 1 and 2 sessions retain Undo and upgrade to version 3 with persistent Redo");
}

static void test_session_failure_atomicity(void)
{
    file_t *root = session_test_root();
    string_t *path = root ? fmt_string("{root}/session", FMT(root, file_path(root))) : NULL;
    file_t *file = path ? file_new(path) : NULL;
    calc_t *calculator = calc_new(), *identity = calculator;
    calc_session_view_t view = {.input = string_new_with("2+")};
    bool found = true;
    bool ok = file && calc_enter(calculator, "42") && calc_session_load(path, &calculator, &view, &found) &&
              !found && calculator == identity && !file_exists(file) && calc_enter(calculator, "43") &&
              calc_action(calculator, "undo") && calc_session_save(path, calculator, &view);
    string_t *record = NULL;
    ok = calc_storage_read(path, 256 * 1024 * 1024, &record) && record && ok;
    const char *bad[] = {"", "MARS-CALC-SESSION 999\n", "MARS-CALC-SESSION 1 deadbeef\n"};
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
        string_t *text = string_new_with(bad[i]);
        ok = file_write_all_text(file, text) && !calc_session_load(path, &calculator, &view, &found) &&
             !found && calculator == identity && !strcmp(string_c_str(view.input), "2+") && ok;
        string_free(text);
    }
    const char *metadata[] = {"52 0 0 1 1", "262145 0 0 1 1", "256 2 0 1 1", "256 1 0 1 1", "256 0 2 1 1",
                               "256 0 0 17 0", "4294967552 0 0 1 1", "256 0 0 4294967297 0"};
    for (unsigned i = 0; i < sizeof metadata / sizeof *metadata; ++i) {
        string_t *text = session_bad_header(record, metadata[i], 3);
        ok = text && file_write_all_text(file, text) && !calc_session_load(path, &calculator, &view, &found) &&
             calculator == identity && !strcmp(string_c_str(view.input), "2+") && ok;
        string_free(text);
    }
    const char *bad_redo[] = {"256 0 0 17 0", "256 0 0 0 17", "256 0 0 16 1", "256 0 0 1 4294967295"};
    for (unsigned i = 0; i < sizeof bad_redo / sizeof *bad_redo; ++i) {
        string_t *text = session_bad_header(record, bad_redo[i], 3);
        ok = text && file_write_all_text(file, text) && !calc_session_load(path, &calculator, &view, &found) &&
             !found && calculator == identity && calc_test_state(calculator).redo_count == 1 && ok;
        string_free(text);
    }
    string_t *truncated = record ? string_substr(record, 0, string_byte_length(record) - 1) : NULL;
    ok = truncated && file_write_all_text(file, truncated) && !calc_session_load(path, &calculator, &view, &found) &&
         calculator == identity && ok;
    string_free(truncated);
    string_t *block_path = root ? fmt_string("{root}/blocked", FMT(root, file_path(root))) : NULL;
    file_t *block = block_path ? file_new(block_path) : NULL;
    string_t *contents = string_new_with("preserve");
    string_t *unwritable = block_path ? fmt_string("{block_path}/session", FMT(block_path)) : NULL;
    ok = block && file_write_all_text(block, contents) && !calc_session_save(unwritable, calculator, &view) &&
         file_write_all_text(file, record) && calc_session_load(path, &calculator, &view, &found) && found &&
         calc_action(calculator, "redo") && calc_action(calculator, "undo") && ok;
    string_t *directory_path = root ? string_new_with(file_path(root)) : NULL;
    file_t *directory = directory_path ? file_new(directory_path) : NULL;
    ok = directory && !calc_session_save(directory_path, calculator, &view) && ok;
    file_free(directory);
    string_free(directory_path);
    if (block)
        ok = file_delete(block) && ok;
    if (file)
        ok = file_delete(file) && ok;
    ok = root && file_remove_directory(root) && ok;
    file_free(block);
    file_free(file);
    file_free(root);
    string_free(unwritable);
    string_free(contents);
    string_free(block_path);
    string_free(record);
    string_free(path);
    calc_session_view_clear(&view);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "missing, corrupt, truncated and unwritable sessions preserve live state and clean staging files");
}

/* Keep all persistence fixtures ahead of the calculator's README group. */
void run_calc_session_tests(void)
{
    TEST_RUN_SUBTEST(test_session_legacy_versions, "calculator,session,legacy,undo,redo");
    TEST_RUN_SUBTEST(test_session_numeric_records, "calculator,session,precision,storage");
    TEST_RUN_SUBTEST(test_session_continuation, "calculator,session,stack,undo");
    TEST_RUN_SUBTEST(test_session_large_integer_rounding, "calculator,session,factorial,precision,redo");
    TEST_RUN_SUBTEST(test_session_failure_atomicity, "calculator,session,storage,failure");
}
