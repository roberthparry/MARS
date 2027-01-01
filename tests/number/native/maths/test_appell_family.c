/**
 * @file test_appell_family.c
 * @brief Persistent ordinary Appell F2, F3 and F4 accuracy, precision and ownership checks.
 *
 * Independently widened defining-series convolutions determine expected coordinates. Every fixture
 * preserves complete original operands, precision defaults and host rounding. Individual source
 * budgets exercise inactive-axis precision policy. No allocation interception or memory tools are used.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>
#include <mpfr.h>

#include "number-t.h"
#include "test_numeric_reference.h"
#include "appell_family_reference.h"

static unsigned selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL Appell family case=%u assertion=%u errno=%d: %s\n", selected, assertions, errno, message);
        exit(1);
    }
}

static number_t second(const number_t *z)
{
    return num_appell_F2(z[0], z[1], z[2], z[3], z[4], z[5], z[6]);
}

static number_t third(const number_t *z)
{
    return num_appell_F3(z[0], z[1], z[2], z[3], z[4], z[5], z[6]);
}

static number_t fourth(const number_t *z)
{
    return num_appell_F4(z[0], z[1], z[2], z[3], z[4], z[5]);
}

typedef number_t (*evaluate_fn)(const number_t *inputs);
static const evaluate_fn evaluate[5] = {
    [2] = second,
    [3] = third,
    [4] = fourth
};

static number_t fixture(sqlite3_stmt *row, size_t default_bits)
{
    size_t bits = sqlite3_column_type(row, 3) == SQLITE_NULL ? default_bits : (size_t)sqlite3_column_int(row, 3);
    require(bits && !num_set_default_prec_bits(bits), "original source precision");
    const char *text = (const char *)sqlite3_column_text(row, 1);
    number_t result = !strcmp(text, "@pi") ? num_clone(NUM_PI) : num_create_from_string(text);
    if (sqlite3_column_type(row, 2) != SQLITE_NULL) {
        number_t ordinate = num_create_from_string((const char *)sqlite3_column_text(row, 2));
        number_t pair = num_create_from_parts(result, ordinate);
        num_destroy(&result); num_destroy(&ordinate); result = pair;
    }
    require(!num_set_default_prec_bits(default_bits), "restore source-construction default");
    return result;
}

static void check_record(sqlite3 *database, sqlite3_stmt *row)
{
    NUM_SCOPE(scope);
    require(scope != NULL, "ordinary fixture owner scope");
    unsigned family = (unsigned)sqlite3_column_int(row, 1);
    size_t bits = (size_t)sqlite3_column_int(row, 2), target = 0;
    require(family >= 2 && family <= 4 && !num_set_default_prec_bits(bits), "fixture family and precision");
    unsigned count = family == 4 ? 6 : 7, operands = 0;
    bool cartesian = false;
    number_t inputs[7], before[7];
    sqlite3_stmt *sources = NULL;
    require(sqlite3_prepare_v2(database, "SELECT ordinal,real,imaginary,source_bits FROM appell_family_operand "
                              "WHERE case_id=? ORDER BY ordinal", -1, &sources, NULL) == SQLITE_OK &&
            sqlite3_bind_int(sources, 1, (int)selected) == SQLITE_OK, "indexed original-source operands");
    int status;
    while ((status = sqlite3_step(sources)) == SQLITE_ROW) {
        require(operands < count && (unsigned)sqlite3_column_int(sources, 0) == operands,
                "stable contiguous operand identity");
        cartesian = cartesian || sqlite3_column_type(sources, 2) != SQLITE_NULL;
        inputs[operands] = fixture(sources, bits);
        before[operands] = num_clone(inputs[operands]);
        require(num_is_valid(inputs[operands]) && num_is_valid(before[operands]), "complete independent source");
        size_t precision = num_get_prec_bits(inputs[operands]);
        if (precision > target) target = precision;
        ++operands;
    }
    require(status == SQLITE_DONE && operands == count, "complete preserved source selection");
    sqlite3_finalize(sources);
    if (!target) target = bits;
    unsigned invalid = (unsigned)sqlite3_column_int(row, 3);
    bool exact = sqlite3_column_int(row, 4);
    if (invalid) {
        int saved_mode = fegetround();
        static const int invalid_modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
        for (unsigned mode = 0; mode < sizeof(invalid_modes) / sizeof(*invalid_modes); ++mode) {
            require(!fesetround(invalid_modes[mode]), "rejection host rounding selection");
            errno = 0;
            number_t result = evaluate[family](inputs);
            require(!num_is_valid(result) && errno == (invalid == 1 ? EDOM : ERANGE),
                    "required pole or unsupported work");
            require(fegetround() == invalid_modes[mode], "rejection preserves host rounding");
            num_destroy(&result);
        }
        require(!fesetround(saved_mode), "restore rejection host rounding");
        return;
    }
    mpfr_t expected[2], wider[2], actual;
    mpfr_inits2(target, expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
    require(test_appell_family_reference(family, inputs, target + 512, expected[0], expected[1]) &&
            test_appell_family_reference(family, inputs, target + 1024, wider[0], wider[1]) &&
            mpfr_equal_p(expected[0], wider[0]) && mpfr_equal_p(expected[1], wider[1]),
            "two independent widened final reference roundings");
    int original_mode = fegetround();
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "host rounding selection");
        number_t result = evaluate[family](inputs);
        require(num_is_valid(result), "native independent owning result");
        if (exact) require(num_is_exact(result), "exact terminating result");
        for (unsigned c = 0; c < 2; ++c) {
            number_t component = c ? num_imag_part(result) : num_real_part(result);
            require(test_num_real_to_mpfr(component, actual), "complete final stored coordinate");
            if (!mpfr_equal_p(actual, expected[c]))
                mpfr_fprintf(stderr, "family=%u component=%u native=%.60Rg expected=%.60Rg\n",
                             family, c, actual, expected[c]);
            require(mpfr_equal_p(actual, expected[c]), "independent final coordinate rounding");
            if (!exact && (!c || cartesian || !mpfr_zero_p(expected[c])))
                require(num_get_prec_bits(component) == target, "physical component precision");
            num_destroy(&component);
        }
        require(fegetround() == modes[mode] && num_get_default_prec_bits() == bits,
                "host rounding and default precision remain unchanged");
        for (unsigned k = 0; k < count; ++k)
            require(num_eq(inputs[k], before[k]), "complete original source remains unchanged");
        num_destroy(&result);
    }
    require(!fesetround(original_mode), "restore original host mode");
    mpfr_clears(expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
}

/* Read the explicitly synchronised catalogue serially, retaining a single-fixture failure filter. */
int main(void)
{
    const char *only = getenv("NUMBER_APPELL_FAMILY_CASE");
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
            sqlite3_prepare_v2(database, "SELECT id,family,bits,error_kind,exact_result FROM appell_family_case "
                              "ORDER BY id", -1, &rows, NULL) == SQLITE_OK, "persistent original-source catalogue");
    size_t saved = num_get_default_prec_bits();
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(rows, 0);
        if (wanted && wanted != selected) continue;
        check_record(database, rows); ++inspected;
        printf("Passed Appell family case=%u\n", selected);
    }
    require(status == SQLITE_DONE && inspected, "complete selected fixture cursor");
    sqlite3_finalize(rows); sqlite3_close(database);
    require(!num_set_default_prec_bits(saved), "restore original precision default");
    printf("Appell families: %u ordinary assertions passed\n", assertions);
    return 0;
}
