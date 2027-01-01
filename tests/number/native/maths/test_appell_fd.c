/**
 * @file test_appell_fd.c
 * @brief Ordinary persistent Appell and Lauricella accuracy, precision and ownership checks.
 *
 * Independent wider reference work supplies expected final coordinates. Both public entries
 * preserve original sources, host rounding and default precision. These tests use normal ownership
 * assertions, with no allocation interception, memory instrumentation or memory tools.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#include "appell_reference.h"

static unsigned selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL Appell case=%u assertion=%u errno=%d: %s\n", selected, assertions, errno, message);
        exit(1);
    }
}

static number_t fixture(sqlite3_stmt *row, unsigned column)
{
    const char *text = (const char *)sqlite3_column_text(row, column);
    number_t result = !strcmp(text, "@pi") ? num_clone(NUM_PI) : num_create_from_string(text);
    if (sqlite3_column_type(row, column + 1) != SQLITE_NULL) {
        number_t ordinate = num_create_from_string((const char *)sqlite3_column_text(row, column + 1));
        number_t pair = num_create_from_parts(result, ordinate);
        num_destroy(&result); num_destroy(&ordinate); result = pair;
    }
    return result;
}

static number_t evaluate(const number_t *inputs, size_t variables, bool appell)
{
    if (appell) return num_appell_F1(inputs[0], inputs[2], inputs[4], inputs[1], inputs[3], inputs[5]);
    number_t b[16], x[16];
    for (size_t k = 0; k < variables; ++k) { b[k] = inputs[2 + 2 * k]; x[k] = inputs[3 + 2 * k]; }
    return num_lauricella_F(inputs[0], b, inputs[1], x, variables);
}

static void check_record(sqlite3 *database, sqlite3_stmt *row)
{
    NUM_SCOPE(scope);
    require(scope != NULL, "ordinary fixture owner scope");
    size_t bits = (size_t)sqlite3_column_int(row, 1), variables = (size_t)sqlite3_column_int(row, 6);
    require(variables <= 16 && !num_set_default_prec_bits(bits), "fixture shape and source precision");
    number_t inputs[34], before[34];
    bool cartesian = sqlite3_column_type(row, 3) != SQLITE_NULL || sqlite3_column_type(row, 5) != SQLITE_NULL;
    inputs[0] = fixture(row, 2); inputs[1] = fixture(row, 4);
    sqlite3_stmt *axes = NULL;
    require(sqlite3_prepare_v2(database, "SELECT ordinal,b_real,b_imag,x_real,x_imag FROM appell_fd_axis "
                              "WHERE case_id=? ORDER BY ordinal", -1, &axes, NULL) == SQLITE_OK &&
            sqlite3_bind_int(axes, 1, (int)selected) == SQLITE_OK, "indexed persistent variable rows");
    size_t axis = 0;
    int status;
    while ((status = sqlite3_step(axes)) == SQLITE_ROW) {
        require(axis < variables && (size_t)sqlite3_column_int(axes, 0) == axis, "stable contiguous variable identity");
        cartesian = cartesian || sqlite3_column_type(axes, 2) != SQLITE_NULL ||
                                 sqlite3_column_type(axes, 4) != SQLITE_NULL;
        inputs[2 + 2 * axis] = fixture(axes, 1); inputs[3 + 2 * axis] = fixture(axes, 3); ++axis;
    }
    require(status == SQLITE_DONE && axis == variables, "complete preserved variable selection");
    sqlite3_finalize(axes);
    for (size_t k = 0; k < 2 + 2 * variables; ++k) {
        before[k] = num_clone(inputs[k]);
        require(num_is_valid(inputs[k]) && num_is_valid(before[k]), "complete independent original operands");
    }
    unsigned invalid = (unsigned)sqlite3_column_int(row, 7);
    bool exact = sqlite3_column_int(row, 8);
    unsigned entries = variables == 2 ? 2 : 1;
    if (invalid) {
        int saved_mode = fegetround();
        static const int invalid_modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
        for (unsigned mode = 0; mode < sizeof(invalid_modes) / sizeof(*invalid_modes); ++mode) {
            require(!fesetround(invalid_modes[mode]), "rejection host rounding selection");
            for (unsigned entry = 0; entry < entries; ++entry) {
                errno = 0;
                number_t result = evaluate(inputs, variables, entry != 0);
                require(!num_is_valid(result) && errno == (invalid == 1 ? EDOM : ERANGE), "pole or unsupported range");
                require(fegetround() == invalid_modes[mode], "rejection preserves host rounding");
                num_destroy(&result);
            }
        }
        require(!fesetround(saved_mode), "restore rejection host rounding");
        return;
    }
    mpfr_t expected[2], wider[2], actual;
    mpfr_inits2(bits, expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
    require(test_appell_reference(inputs, variables, bits + 512, expected[0], expected[1]) &&
            test_appell_reference(inputs, variables, bits + 1024, wider[0], wider[1]) &&
            mpfr_equal_p(expected[0], wider[0]) && mpfr_equal_p(expected[1], wider[1]),
            "two independently widened final reference roundings");
    int original_mode = fegetround();
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "host rounding selection");
        for (unsigned entry = 0; entry < entries; ++entry) {
            number_t result = evaluate(inputs, variables, entry != 0);
            require(num_is_valid(result), "native independent owning result");
            if (exact) require(num_is_exact(result), "exact terminating or constant result");
            for (unsigned c = 0; c < 2; ++c) {
                number_t component = c ? num_imag_part(result) : num_real_part(result);
                require(test_num_real_to_mpfr(component, actual), "complete final stored component");
                if (!mpfr_equal_p(actual, expected[c]))
                    mpfr_fprintf(stderr, "component=%u native=%.60Rg expected=%.60Rg\n", c, actual, expected[c]);
                require(mpfr_equal_p(actual, expected[c]), "independent final coordinate rounding");
                if (!exact && (!c || cartesian || !mpfr_zero_p(expected[c])))
                    require(num_get_prec_bits(component) == bits, "physical component precision");
                num_destroy(&component);
            }
            require(fegetround() == modes[mode] && num_get_default_prec_bits() == bits,
                    "host rounding and default precision remain unchanged");
            for (size_t k = 0; k < 2 + 2 * variables; ++k)
                require(num_eq(inputs[k], before[k]), "original source remains unchanged");
            num_destroy(&result);
        }
    }
    require(!fesetround(original_mode), "restore original host rounding");
    mpfr_clears(expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
}

/* Run the explicitly synchronised catalogue serially; a case filter also supports failure isolation. */
int main(void)
{
    const char *only = getenv("NUMBER_APPELL_CASE");
    unsigned wanted = 0, inspected = 0;
    if (only) {
        char *end;
        unsigned long parsed = strtoul(only, &end, 10);
        require(*only && !*end && parsed && parsed <= UINT_MAX, "valid isolated fixture identity");
        wanted = (unsigned)parsed;
    }
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,a_real,a_imag,c_real,c_imag,variables,error_kind,"
                              "exact_result FROM appell_fd_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK,
            "persistent original-source catalogue");
    size_t saved = num_get_default_prec_bits(), reference_saved = legacy_num_get_default_prec_bits();
    int row;
    while ((row = sqlite3_step(rows)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(rows, 0);
        if (wanted && wanted != selected) continue;
        check_record(database, rows); ++inspected;
        printf("Passed Appell case=%u\n", selected);
    }
    require(row == SQLITE_DONE && inspected, "complete selected fixture cursor");
    sqlite3_finalize(rows); sqlite3_close(database);
    require(!num_set_default_prec_bits(saved) && !legacy_num_set_default_prec_bits(reference_saved), "restore defaults");
    printf("Appell: %u ordinary assertions passed\n", assertions);
    return 0;
}
