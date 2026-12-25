/**
 * @file test_nonfinite.c
 * @brief Persistent ordinary non-finite constructor, classification and ownership checks.
 *
 * Database expectations distinguish invalid handles, finite values, quiet NaNs and independent
 * Cartesian infinity flags. Every host rounding direction retains its selected precision and mode.
 * Ordinary cloning and scope lifetimes are exercised without allocation interception or memory tools.
 * The shared MARS harness reports six preserved database families and the stateful refinement case.
 * Complete stored references replace runtime numerical oracles; optional reference utilities
 * independently verify their classes, signs, finite bits and comparisons from the original SQL inputs.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>
#include <stdint.h>

#include "number-t.h"
#define MARS_NUMBER_DISPATCH_INTERNAL_ACCESS
#include "number_dispatch_internal.h"
#define MARS_NUMBER_COMPLEX_INTERNAL_ACCESS
#include "number_complex_internal.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#define MARS_NUMBER_MATH_INTERNAL_ACCESS
#include "number_math_internal.h"
#include "test_harness.h"
#include "root_capture_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static number_t invalid(const char *real, const char *imaginary)
{
    (void)real; (void)imaginary;
    return (number_t){0};
}

static number_t literal(const char *real, const char *imaginary)
{
    (void)imaginary;
    return num_create_from_string(real);
}

static number_t native(const char *real, const char *imaginary)
{
    (void)imaginary;
    return num_create_from_double(strtod(real, NULL));
}

static number_t pair(const char *real, const char *imaginary)
{
    return num_create_from_qfloat((qfloat_t){strtod(real, NULL), strtod(imaginary, NULL)});
}

static number_t cartesian(const char *real, const char *imaginary)
{
    qcomplex_t value = {.re = {strtod(real, NULL), 0}, .im = {strtod(imaginary, NULL), 0}};
    return num_create_from_qcomplex(value);
}

static number_t parts(const char *real, const char *imaginary)
{
    number_t r = num_create_from_string(real), i = num_create_from_string(imaginary);
    number_t result = num_create_from_parts(r, i);
    num_destroy(&r); num_destroy(&i);
    return result;
}

static number_t constant(const char *real, const char *imaginary)
{
    (void)imaginary;
    number_t result = {0};
    if (!test_assert_true(num_constant_value(real, &result), __FILE__, __LINE__, "constant alias lookup"))
        return (number_t){0};
    return result;
}

typedef number_t (*constructor_fn)(const char *real, const char *imaginary);
static const constructor_fn constructors[] = {
    [0] = invalid,
    [1] = literal,
    [2] = native,
    [3] = pair,
    [4] = cartesian,
    [5] = parts,
    [6] = constant
};

static void check_value(sqlite3 *database, sqlite3_stmt *row)
{
    (void)database;
    unsigned construction = (unsigned)sqlite3_column_int(row, 1);
    const char *real = (const char *)sqlite3_column_text(row, 2);
    const char *imaginary = (const char *)sqlite3_column_text(row, 3);
    size_t bits = (size_t)sqlite3_column_int(row, 4);
    unsigned flags = (unsigned)sqlite3_column_int(row, 5);
    bool finite = sqlite3_column_int(row, 6), is_real = sqlite3_column_int(row, 7);
    bool zero = sqlite3_column_int(row, 8);
    TEST_ASSERT_TRUE(construction < sizeof(constructors) / sizeof(*constructors), "constructor identity");
    TEST_ASSERT_TRUE(!num_set_default_prec_bits(bits), "source precision selection");
    int original_mode = fegetround();
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        NUM_SCOPE(scope);
        TEST_ASSERT_TRUE(scope && !fesetround(modes[mode]), "ordinary owner scope and host rounding selection");
        number_t value = constructors[construction](real, imaginary);
        TEST_ASSERT_TRUE(num_is_valid(value) == (construction != 0), "valid NaN distinct from an invalid handle");
        if (construction) {
            size_t capture_bits = construction == 2 ? 53 : construction == 3 || construction == 4 ? 106 :
                                  num_is_exact(value) ? 0 : bits;
            TEST_ASSERT_TRUE(num_get_prec_bits(value) == capture_bits,
                    "native constructors retain their documented capture precision");
            TEST_ASSERT_TRUE(!num_set_prec_bits(&value, bits), "explicit selected special-value precision");
        }
        errno = ENOSPC;
        TEST_ASSERT_TRUE(num_is_nan(value) == (!construction || (flags & 2) != 0), "Number-compatible NaN classification");
        if (!construction)
            TEST_ASSERT_TRUE(num_is_nan(value), "cleared-handle query retains the established NaN contract");
        TEST_ASSERT_TRUE(num_is_inf(value) == ((flags & 1) != 0), "independent infinity classification");
        TEST_ASSERT_TRUE(num_is_finite(value) == finite, "finite classification excludes invalid handles");
        TEST_ASSERT_TRUE(num_is_real(value) == is_real, "real or Cartesian classification");
        TEST_ASSERT_TRUE(num_is_zero(value) == zero, "special values are never finite zero");
        if (flags) {
            TEST_ASSERT_TRUE(!num_is_integer(value), "special values are not integers");
            TEST_ASSERT_TRUE(!num_is_exact(value), "special values are not exact rationals");
        }
        TEST_ASSERT_TRUE(errno == ENOSPC, "classification preserves errno");
        if (construction) {
            number_t copy = num_clone(value);
            TEST_ASSERT_TRUE(num_is_valid(copy) && num_is_nan(copy) == ((flags & 2) != 0) &&
                    num_is_inf(copy) == ((flags & 1) != 0), "independent clone classification");
            num_destroy(&copy);
            TEST_ASSERT_TRUE(num_is_valid(value), "clone release preserves the original owner");
            if (flags) TEST_ASSERT_TRUE(num_get_prec_bits(value) == bits, "retained special-value precision policy");
            if (is_real && flags) {
                double observed = num_to_double(value);
                TEST_ASSERT_TRUE((flags & 2) ? isnan(observed) : isinf(observed), "native conversion classification");
                char *text = num_to_c_string(value);
                TEST_ASSERT_TRUE(text != NULL, "special round-trip text");
                number_t parsed = num_create_from_string(text);
                if (!num_is_valid(parsed) || num_is_nan(parsed) != ((flags & 2) != 0) ||
                    num_is_inf(parsed) != ((flags & 1) != 0))
                    fprintf(stderr, "round trip '%s': valid=%d nan=%d inf=%d\n", text,
                            num_is_valid(parsed), num_is_nan(parsed), num_is_inf(parsed));
                TEST_ASSERT_TRUE(num_is_valid(parsed) && num_is_nan(parsed) == ((flags & 2) != 0) &&
                        num_is_inf(parsed) == ((flags & 1) != 0), "special text parses independently");
                if (!(flags & 2)) TEST_ASSERT_TRUE(!!signbit(num_to_double(parsed)) == !!signbit(observed),
                                         "infinity sign survives text round trip");
                free(text);
                number_t snapshot = num_const_prec(value, bits + 64);
                TEST_ASSERT_TRUE(num_is_valid(snapshot) && num_get_prec_bits(snapshot) == bits + 64 &&
                        num_is_nan(snapshot) == ((flags & 2) != 0) &&
                        num_is_inf(snapshot) == ((flags & 1) != 0), "independent wider special snapshot");
            }
        }
        TEST_ASSERT_TRUE(num_get_default_prec_bits() == bits && fegetround() == modes[mode], "default and host mode survive");
    }
    TEST_ASSERT_TRUE(!fesetround(original_mode), "restore original host rounding mode");
}

/** @brief Non-owning complete coordinate expectation with independent non-finite classification. */
typedef struct {
    unsigned kind;
    bool zero;
    test_root_dyadic_t value;
} stored_coordinate_t;

static sqlite3_stmt *reference_rows, *comparison_rows;
static uint64_t *reference_words[4][2];
static stored_coordinate_t references[4][2];

static void load_expected(sqlite3 *database, unsigned family, unsigned identity, unsigned shape, size_t precision)
{
    TEST_ASSERT_TRUE(family < 4 && precision, "bounded persisted reference family and precision");
    if (!reference_rows)
        TEST_ASSERT_TRUE(sqlite3_prepare_v2(database, "SELECT component,kind,significand,scale,negative "
                "FROM nonfinite_reference_coordinate WHERE family=?1 AND id=?2 AND shape=?3 AND bits=?4 "
                "ORDER BY component", -1, &reference_rows, NULL) == SQLITE_OK,
                "prepare indexed independent coordinate expectations");
    TEST_ASSERT_TRUE(sqlite3_reset(reference_rows) == SQLITE_OK &&
            sqlite3_bind_int(reference_rows, 1, (int)family) == SQLITE_OK &&
            sqlite3_bind_int64(reference_rows, 2, identity) == SQLITE_OK &&
            sqlite3_bind_int(reference_rows, 3, (int)shape) == SQLITE_OK &&
            sqlite3_bind_int64(reference_rows, 4, (sqlite3_int64)precision) == SQLITE_OK,
            "select complete independently evaluated coordinate answers");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(reference_rows)) == SQLITE_ROW) {
        TEST_ASSERT_TRUE(count < 2 && sqlite3_column_int(reference_rows, 0) == (int)count &&
                sqlite3_column_int(reference_rows, 1) >= 0 && sqlite3_column_int(reference_rows, 1) <= 2 &&
                test_root_dyadic_load_hex(reference_rows, 2, &reference_words[family][count],
                        &references[family][count].value), "complete persisted coordinate class, signed magnitude and scale");
        references[family][count].kind = (unsigned)sqlite3_column_int(reference_rows, 1);
        const test_root_dyadic_t *value = &references[family][count].value;
        references[family][count].zero = !references[family][count].kind && value->count == 1 && !value->words[0];
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (family == 1 ? 1u : 2u), "complete coordinate reference inventory");
}

static bool finite_matches(number_t value, const stored_coordinate_t *expected, size_t precision, bool zero_sign)
{
    numr_t real = num_real_borrow(value);
    numf_t *owned = NULL;
    const numf_t *finite = numr_float_operand(&real, precision, &owned);
    numf_view_t view;
    bool ok = finite && numf_borrow(finite, &view);
    if (ok) {
        test_root_dyadic_t target = expected->value;
        if (!zero_sign && expected->zero)
            target.negative = view.negative;
        ok = test_root_dyadic_equal((test_root_dyadic_t){view.words, view.count, view.scale, view.negative}, target);
    }
    numf_free(owned);
    return ok;
}

static number_t binary_source(sqlite3 *database, unsigned id, bool *is_cartesian)
{
    sqlite3_stmt *row = NULL;
    if (!test_assert_true(sqlite3_prepare_v2(database,
            "SELECT construction,real,imaginary FROM nonfinite_value_case WHERE id=?",
            -1, &row, NULL) == SQLITE_OK && !sqlite3_bind_int(row, 1, (int)id) &&
            sqlite3_step(row) == SQLITE_ROW, __FILE__, __LINE__, "indexed binary original source")) {
        sqlite3_finalize(row);
        return (number_t){0};
    }
    unsigned construction = (unsigned)sqlite3_column_int(row, 0);
    const char *real = (const char *)sqlite3_column_text(row, 1);
    const char *imaginary = (const char *)sqlite3_column_text(row, 2);
    if (!test_assert_true(construction == 1 || construction == 5, __FILE__, __LINE__,
            "explicit reference source family")) {
        sqlite3_finalize(row);
        return (number_t){0};
    }
    number_t value = constructors[construction](real, imaginary);
    *is_cartesian = construction == 5;
    if (!test_assert_true(num_is_valid(value) && sqlite3_step(row) == SQLITE_DONE,
            __FILE__, __LINE__, "one preserved source identity and complete original value")) {
        sqlite3_finalize(row);
        num_destroy(&value);
        return (number_t){0};
    }
    sqlite3_finalize(row);
    return value;
}

static void check_binary(sqlite3 *database, sqlite3_stmt *row)
{
    NUM_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "binary ordinary lifetime scope");
    unsigned identity = (unsigned)sqlite3_column_int(row, 0);
    unsigned source_ids[2] = {(unsigned)sqlite3_column_int(row, 1), (unsigned)sqlite3_column_int(row, 2)};
    unsigned operation = (unsigned)sqlite3_column_int(row, 3);
    size_t precision = (size_t)sqlite3_column_int(row, 4);
    TEST_ASSERT_TRUE(operation < 4 && !num_set_default_prec_bits(precision), "binary operation and precision");
    bool cartesian_flags[2] = {0};
    number_t sources[] = {binary_source(database, source_ids[0], cartesian_flags),
                          binary_source(database, source_ids[1], cartesian_flags + 1)};
    load_expected(database, 0, identity, 0, precision);
    static number_t (*const operations[])(number_t, number_t) = {num_add, num_sub, num_mul, num_div};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "binary host rounding selection");
        number_t result = operations[operation](sources[0], sources[1]);
        if (!num_is_valid(result))
            fprintf(stderr, "binary left=%u right=%u operation=%u bits=%zu\n",
                    source_ids[0], source_ids[1], operation, precision);
        TEST_ASSERT_TRUE(num_is_valid(result), "owning special arithmetic result");
        for (unsigned component = 0; component < 2; ++component) {
            number_t actual = component ? num_imag_part(result) : num_real_part(result);
            const stored_coordinate_t *expected = references[0] + component;
            bool nan = expected->kind == 2, infinite = expected->kind == 1;
            TEST_ASSERT_TRUE(num_is_valid(actual), "complete arithmetic component");
            TEST_ASSERT_TRUE(num_is_nan(actual) == nan && num_is_inf(actual) == infinite, "independent component class");
            if (infinite)
                TEST_ASSERT_TRUE(!!signbit(num_to_double(actual)) == expected->value.negative, "independent infinity sign");
            else if (!nan) {
                TEST_ASSERT_TRUE(finite_matches(actual, expected, precision, !num_is_exact(actual)),
                        "complete finite component rounding");
                if (expected->zero && !num_is_exact(actual))
                    TEST_ASSERT_TRUE(!!signbit(num_to_double(actual)) == expected->value.negative, "independent zero sign");
            }
            if (!num_is_exact(actual) && (!component || cartesian_flags[0] || cartesian_flags[1]))
                TEST_ASSERT_TRUE(num_get_prec_bits(actual) == precision, "physical arithmetic component precision");
            num_destroy(&actual);
        }
        num_destroy(&result);
        TEST_ASSERT_TRUE(fegetround() == modes[mode] && num_get_default_prec_bits() == precision,
                "arithmetic preserves precision default and host mode");
    }
    TEST_ASSERT_TRUE(!fesetround(original_mode), "restore binary host rounding mode");
}

static void check_comparison(sqlite3 *database, sqlite3_stmt *row)
{
    NUM_SCOPE(scope);
    unsigned identity = (unsigned)sqlite3_column_int(row, 0);
    size_t precision = (size_t)sqlite3_column_int(row, 3);
    TEST_ASSERT_TRUE(scope && !num_set_default_prec_bits(precision), "comparison scope and original precision");
    bool cartesian_flags[2];
    number_t left = binary_source(database, (unsigned)sqlite3_column_int(row, 1), cartesian_flags);
    number_t right = binary_source(database, (unsigned)sqlite3_column_int(row, 2), cartesian_flags + 1);
    if (!comparison_rows)
        TEST_ASSERT_TRUE(sqlite3_prepare_v2(database, "SELECT bits,equal_value,ordered,comparison "
                "FROM nonfinite_reference_comparison WHERE id=?1", -1, &comparison_rows, NULL) == SQLITE_OK,
                "prepare independent comparison expectations");
    TEST_ASSERT_TRUE(sqlite3_reset(comparison_rows) == SQLITE_OK &&
            sqlite3_bind_int64(comparison_rows, 1, identity) == SQLITE_OK && sqlite3_step(comparison_rows) == SQLITE_ROW &&
            sqlite3_column_int64(comparison_rows, 0) == (sqlite3_int64)precision,
            "original comparison identity and independently widened expectation");
    bool equal = sqlite3_column_int(comparison_rows, 1), ordered = sqlite3_column_int(comparison_rows, 2);
    int order = sqlite3_column_int(comparison_rows, 3);
    TEST_ASSERT_TRUE(sqlite3_step(comparison_rows) == SQLITE_DONE, "one independent comparison answer");
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "comparison host rounding selection");
        TEST_ASSERT_TRUE(num_eq(left, right) == equal, "independent componentwise equality including infinity");
        TEST_ASSERT_TRUE(num_lt(left, right) == (ordered && order < 0), "independent less-than relation");
        TEST_ASSERT_TRUE(num_le(left, right) == (ordered && order <= 0), "independent less-or-equal relation");
        TEST_ASSERT_TRUE(num_gt(left, right) == (ordered && order > 0), "independent greater-than relation");
        TEST_ASSERT_TRUE(num_ge(left, right) == (ordered && order >= 0), "independent greater-or-equal relation");
        if (ordered) {
            int actual = num_cmp(left, right);
            TEST_ASSERT_TRUE((actual > 0) - (actual < 0) == (order > 0) - (order < 0), "independent real comparison sign");
        }
        TEST_ASSERT_TRUE(fegetround() == modes[mode] && num_get_default_prec_bits() == precision,
                "comparison preserves defaults and host mode");
    }
    TEST_ASSERT_TRUE(!fesetround(original_mode), "restore comparison host rounding mode");
}

typedef struct {
    unsigned calls;
    bool infinity;
    bool scalar;
} refinement_fixture_t;

static numf_t *raw_elementary_input, *raw_elementary_answer;

/* Inspect the original embedded coordinate bits before a named result can be regenerated by cloning. */
static void check_original_limit(number_t value, const stored_coordinate_t *expected, size_t precision)
{
    if (num_backend_of(&value)->kind != NUMBER_COMPLEX)
        return;
    const numc_t *cartesian = num_payload(&value);
    for (unsigned part = 0; part < 2; ++part) {
        const numr_t *coordinate = numc_component(cartesian, (numc_component_t)part);
        if (numr_kind(coordinate) != NUMR_FLOAT || expected[part].kind)
            continue;
        numf_view_t view;
        TEST_ASSERT_TRUE(numr_borrow_float(coordinate, &view) && view.precision == precision,
                "original embedded finite coordinate and physical precision");
        TEST_ASSERT_TRUE(test_root_dyadic_equal(
                (test_root_dyadic_t){view.words, view.count, view.scale, view.negative}, expected[part].value),
                "original embedded complete significand and sign before any named regeneration");
    }
}

static void check_public_elementary(sqlite3 *database, unsigned identity, unsigned operation, double input,
        size_t precision)
{
    static number_t (*const operations[NUMF_MATH_COUNT])(number_t) = {
        [NUMF_EXP] = num_exp,
        [NUMF_EXPM1] = num_expm1,
        [NUMF_EXP2] = num_exp2,
        [NUMF_EXP10] = num_exp10,
        [NUMF_LOG] = num_log,
        [NUMF_LOG1P] = num_log1p,
        [NUMF_LOG2] = num_log2,
        [NUMF_LOG10] = num_log10,
        [NUMF_SIN] = num_sin,
        [NUMF_COS] = num_cos,
        [NUMF_TAN] = num_tan,
        [NUMF_ASIN] = num_asin,
        [NUMF_ACOS] = num_acos,
        [NUMF_ATAN] = num_atan,
        [NUMF_SEC] = num_sec,
        [NUMF_COSEC] = num_cosec,
        [NUMF_COT] = num_cot,
        [NUMF_SINH] = num_sinh,
        [NUMF_COSH] = num_cosh,
        [NUMF_TANH] = num_tanh,
        [NUMF_ASINH] = num_asinh,
        [NUMF_ACOSH] = num_acosh,
        [NUMF_ATANH] = num_atanh,
        [NUMF_SECH] = num_sech,
        [NUMF_COSECH] = num_cosech,
        [NUMF_COTH] = num_coth,
        [NUMF_MATH_SQRT] = num_sqrt,
        [NUMF_CUBRT] = num_cubrt,
        [NUMF_ASEC] = num_asec,
        [NUMF_ACOSEC] = num_acosec,
        [NUMF_ACOT] = num_acot,
        [NUMF_ASECH] = num_asech,
        [NUMF_ACOSECH] = num_acosech,
        [NUMF_ACOTH] = num_acoth,
    };

    for (unsigned shape = 0; shape < 3; ++shape) {
        bool cartesian = shape != 0, negative_side = shape == 2;
        number_t real = num_create_from_double(input);
        number_t imaginary = num_create_from_double(negative_side ? -0.0 : 0.0);
        TEST_ASSERT_TRUE(!num_set_prec_bits(&real, precision) && !num_set_prec_bits(&imaginary, precision),
                "original elementary coordinates explicitly retain the fixture precision");
        number_t value = cartesian ? num_create_from_parts(real, imaginary) : num_clone(real);
        load_expected(database, 2, identity, shape, precision);
        number_t answer = operations[operation](value);
        if (!num_is_valid(answer))
            fprintf(stderr, "public elementary op=%u shape=%u input=%g\n", operation, shape, input);
        TEST_ASSERT_TRUE(num_is_valid(answer), "public elementary non-finite owner");
        check_original_limit(answer, references[2], precision);
        number_t cloned = num_clone(answer);
        TEST_ASSERT_TRUE(num_is_valid(cloned), "public limit clone owns both component snapshots");
        num_destroy(&answer);
        answer = cloned;
        for (unsigned part = 0; part < 2; ++part) {
            number_t coordinate = part ? num_imag_part(answer) : num_real_part(answer);
            const stored_coordinate_t *expected = references[2] + part;
            bool nan = expected->kind == 2, infinite = expected->kind == 1;
            TEST_ASSERT_TRUE(num_is_valid(coordinate) && num_is_nan(coordinate) == nan &&
                    num_is_inf(coordinate) == infinite, "public elementary independent component class");
            if (infinite || (expected->zero && !num_is_exact(coordinate)))
                TEST_ASSERT_TRUE(!!signbit(num_to_double(coordinate)) == expected->value.negative, "public limit sign");
            if (!nan && !infinite)
                TEST_ASSERT_TRUE(finite_matches(coordinate, expected, precision, !num_is_exact(coordinate)),
                        "public limit full finite significand");
            if (!num_is_exact(coordinate))
                TEST_ASSERT_TRUE(num_get_prec_bits(coordinate) == precision, "physical public limit component precision");
            num_destroy(&coordinate);
        }
        num_destroy(&answer);
        num_destroy(&value);
        num_destroy(&real);
        num_destroy(&imaginary);
    }
}

static void check_elementary(sqlite3 *database, sqlite3_stmt *row)
{
    unsigned identity = (unsigned)sqlite3_column_int(row, 0);
    unsigned source_id = (unsigned)sqlite3_column_int(row, 1);
    unsigned operation = (unsigned)sqlite3_column_int(row, 2);
    size_t precision = (size_t)sqlite3_column_int(row, 3);
    bool domain = sqlite3_column_int(row, 4);
    TEST_ASSERT_TRUE(source_id >= 1 && source_id <= 3 && operation < NUMF_MATH_COUNT, "elementary fixture bounds");
    TEST_ASSERT_TRUE(!num_set_default_prec_bits(precision), "elementary default precision");
    static const double inputs[] = {0, NAN, INFINITY, -INFINITY};
    raw_elementary_input = numf_from_qfloat((qfloat_t){inputs[source_id], 0}, precision);
    TEST_ASSERT_TRUE(raw_elementary_input != NULL, "independent non-finite elementary source");
    load_expected(database, 1, identity, 0, precision);
    const stored_coordinate_t *expected = references[1];
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "elementary host mode selection");
        errno = 0;
        raw_elementary_answer = numf_elementary(operation, raw_elementary_input, precision);
        if (!domain)
            TEST_ASSERT_TRUE(!raw_elementary_answer && errno == EDOM, "complex continuation declines the real-only domain");
        else {
            TEST_ASSERT_TRUE(raw_elementary_answer && numf_precision(raw_elementary_answer) == precision,
                    "complete elementary result precision");
            bool nan = expected->kind == 2, infinite = expected->kind == 1;
            TEST_ASSERT_TRUE(numf_classification(raw_elementary_answer) ==
                    (nan ? NUMF_CLASS_NAN : infinite ? NUMF_CLASS_INFINITY : NUMF_CLASS_FINITE),
                    "independent elementary classification");
            if (infinite || expected->zero)
                TEST_ASSERT_TRUE(numf_signbit(raw_elementary_answer) == expected->value.negative,
                        "elementary infinity or zero sign");
            if (!nan && !infinite) {
                numf_view_t view;
                TEST_ASSERT_TRUE(numf_borrow(raw_elementary_answer, &view), "finite elementary coordinate view");
                TEST_ASSERT_TRUE(test_root_dyadic_equal(
                        (test_root_dyadic_t){view.words, view.count, view.scale, view.negative}, expected->value),
                        "full elementary significand agreement");
            }
        }
        numf_free(raw_elementary_answer);
        raw_elementary_answer = NULL;
        check_public_elementary(database, identity, operation, inputs[source_id], precision);
        TEST_ASSERT_TRUE(fegetround() == modes[mode] && num_get_default_prec_bits() == precision,
                "elementary defaults and mode unchanged");
    }
    TEST_ASSERT_TRUE(!fesetround(original_mode), "restore elementary host mode");
    numf_free(raw_elementary_input);
    raw_elementary_input = NULL;
}

static number_t refinement_work(const void *context, size_t precision)
{
    refinement_fixture_t *fixture = (refinement_fixture_t *)context;
    ++fixture->calls;
    number_t special = num_const_prec(fixture->infinity ? NUM_INF : NUM_NAN, precision);
    if (fixture->scalar)
        return special;
    number_t finite = num_create_from_double(fixture->calls == 1 ? 1.0 : 2.0);
    number_t result = num_create_from_parts(special, finite);
    num_destroy(&special);
    num_destroy(&finite);
    return result;
}

/* Stateful callbacks deliberately change a finite coordinate before settling. */
static void check_refinement(void)
{
    for (unsigned infinity = 0; infinity < 2; ++infinity) {
        for (unsigned scalar = 0; scalar < 2; ++scalar) {
            refinement_fixture_t fixture = {.infinity = infinity, .scalar = scalar};
            errno = 0;
            number_t result = num_refine_math(&fixture, 128, refinement_work);
            TEST_ASSERT_TRUE(num_is_valid(result), "non-finite refinement returns a valid owner");
            TEST_ASSERT_TRUE(fixture.calls == (scalar ? 2u : 3u), "finite coordinates require widened agreement");
            TEST_ASSERT_TRUE(infinity ? num_is_inf(result) : num_is_nan(result), "refinement preserves classification");
            if (!scalar) {
                number_t imaginary = num_imag_part(result);
                TEST_ASSERT_TRUE(num_to_double(imaginary) == 2.0, "refinement retains the settled finite coordinate");
                num_destroy(&imaginary);
            }
            num_destroy(&result);
        }
    }
    for (unsigned mixed = 0; mixed < 2; ++mixed) {
        const numf_literal_t recipes[2] = {{0, NUMF_CLASS_INFINITY, true}, {1, NUMF_CLASS_FINITE, true}};
        const uint64_t seven = 7;
        numf_t *finite = mixed ? numf_from_words(&seven, 1, -2, false, 128) : NULL;
        TEST_ASSERT_TRUE(!mixed || finite, "materialised embedded finite source");
        numc_t *value = numc_capture_result(NULL, finite, recipes, 128);
        numf_free(finite);
        TEST_ASSERT_TRUE(value && numc_precision(value) == 128, "embedded pair retains precision after source release");
        TEST_ASSERT_TRUE(numc_negate_owned(value) == value && numc_negate_owned(value) == value,
                "embedded pair supports in-place sign reversal without changing its lifetime");
        number_t parent = num_complex_publish(value);
        TEST_ASSERT_TRUE(num_is_valid(parent), "embedded pair enters ordinary public ownership");
        number_t real = num_real_part(parent), imaginary = num_imag_part(parent);
        num_destroy(&parent);
        TEST_ASSERT_TRUE(num_is_inf(real) && signbit(num_to_double(real)) && num_get_prec_bits(real) == 128,
                "exported infinity outlives its embedded parent");
        TEST_ASSERT_TRUE(num_is_valid(imaginary) && num_to_double(imaginary) == (mixed ? 1.75 : -1.0) &&
                num_get_prec_bits(imaginary) == 128, "exported finite component outlives its embedded parent");
        num_destroy(&real); num_destroy(&imaginary);
    }
}

static void check_literal_coordinate(number_t value, const stored_coordinate_t *expected, bool exact)
{
    size_t precision = num_get_default_prec_bits();
    bool nan = expected->kind == 2, infinite = expected->kind == 1;
    TEST_ASSERT_TRUE(num_is_valid(value) && num_is_nan(value) == nan && num_is_inf(value) == infinite,
            "literal coordinate classification");
    TEST_ASSERT_TRUE(num_is_exact(value) == exact, "literal coordinate retains its independent concrete category");
    if (infinite || expected->zero)
        TEST_ASSERT_TRUE(!!signbit(num_to_double(value)) == expected->value.negative, "literal coordinate sign");
    if (!nan && !infinite)
        TEST_ASSERT_TRUE(finite_matches(value, expected, precision, true), "literal complete finite significand");
    if (!exact)
        TEST_ASSERT_TRUE(num_get_prec_bits(value) == precision, "literal physical coordinate precision");
}

static void check_input(sqlite3 *database, sqlite3_stmt *row)
{
    const char *literal_text = (const char *)sqlite3_column_text(row, 1);
    bool valid = sqlite3_column_int(row, 4);
    static const size_t budgets[] = {53, 128, 512};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    for (unsigned budget = 0; budget < sizeof(budgets) / sizeof(*budgets); ++budget) {
        TEST_ASSERT_TRUE(!num_set_default_prec_bits(budgets[budget]), "literal precision selection");
        if (valid)
            load_expected(database, 3, (unsigned)sqlite3_column_int(row, 0), 0, budgets[budget]);
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            NUM_SCOPE(scope);
            TEST_ASSERT_TRUE(scope && !fesetround(modes[mode]), "literal ordinary scope and host mode");
            number_t direct = num_create_from_string(literal_text), scanned = num_clone(NUM_ONE);
            number_t replaced = num_clone(NUM_ONE);
            bool scan_ok = fmt_scan(literal_text, "{scanned}", SCAN(scanned));
            int replace_status = num_set_from_string(&replaced, literal_text);
            TEST_ASSERT_TRUE(num_is_valid(direct) == valid && scan_ok == valid && (replace_status == 0) == valid,
                    "literal, scanner and setter admit the same grammar");
            if (!valid) {
                TEST_ASSERT_TRUE(num_eq(scanned, NUM_ONE) && num_eq(replaced, NUM_ONE),
                        "failed literal input preserves existing destinations");
                continue;
            }
            string_t *rendered = fmt_string("{direct}", FMT(direct));
            TEST_ASSERT_TRUE(rendered != NULL, "default typed literal output");
            number_t mathematical = num_create_from_string(string_c_str(rendered));
            string_free(rendered);
            for (unsigned part = 0; part < 2; ++part) {
                number_t original = part ? num_imag_part(direct) : num_real_part(direct);
                number_t displayed = part ? num_imag_part(mathematical) : num_real_part(mathematical);
                TEST_ASSERT_TRUE(num_is_valid(displayed) &&
                        (num_is_nan(original) ? num_is_nan(displayed) : num_eq(original, displayed)),
                        "mathematical presentation round trips the value independently of concrete categories");
            }
            char *capture = num_to_c_string(direct);
            number_t roundtrip = capture ? num_create_from_string(capture) : (number_t){0};
            free(capture);
            number_t variants[] = {direct, scanned, replaced, roundtrip};
            for (unsigned variant = 0; variant < sizeof(variants) / sizeof(*variants); ++variant) {
                for (unsigned part = 0; part < 2; ++part) {
                    number_t coordinate = part ? num_imag_part(variants[variant]) : num_real_part(variants[variant]);
                    check_literal_coordinate(coordinate, references[3] + part, sqlite3_column_int(row, 5 + part));
                    num_destroy(&coordinate);
                }
            }
            TEST_ASSERT_TRUE(fegetround() == modes[mode] && num_get_default_prec_bits() == budgets[budget],
                    "literal input preserves precision defaults and host mode");
        }
    }
    TEST_ASSERT_TRUE(!fesetround(original_mode), "restore literal host mode");
}

static void check_format(sqlite3 *database, sqlite3_stmt *row)
{
    (void)database;
    const char *literal_text = (const char *)sqlite3_column_text(row, 1);
    const char *pattern = (const char *)sqlite3_column_text(row, 2);
    const char *expected = (const char *)sqlite3_column_text(row, 3);
    static const size_t budgets[] = {53, 128, 512};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    for (unsigned budget = 0; budget < sizeof(budgets) / sizeof(*budgets); ++budget) {
        TEST_ASSERT_TRUE(!num_set_default_prec_bits(budgets[budget]), "format precision selection");
        number_t value = num_create_from_string(literal_text);
        TEST_ASSERT_TRUE(num_is_valid(value), "classified format source");
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            TEST_ASSERT_TRUE(!fesetround(modes[mode]), "format host mode");
            string_t *text = fmt_string(pattern, FMT(value));
            TEST_ASSERT_TRUE(text && !strcmp(string_c_str(text), expected), "compatible typed special presentation");
            string_free(text);
            if (!strcmp(pattern, "{value:n}") || !strcmp(pattern, "{value:N}")) {
                text = num_sprintf_text(pattern[7] == 'N' ? "%N" : "%n", value);
                TEST_ASSERT_TRUE(text && !strcmp(string_c_str(text), expected),
                        "compatible retained printf special presentation");
                string_free(text);
            }
            TEST_ASSERT_TRUE(fegetround() == modes[mode] && num_get_default_prec_bits() == budgets[budget],
                    "format defaults and host mode unchanged");
        }
        num_destroy(&value);
    }
    TEST_ASSERT_TRUE(!fesetround(original_mode), "restore format host mode");
}

typedef struct {
    const char *filter;
    const char *query;
    void (*check)(sqlite3 *, sqlite3_stmt *);
    const char *name;
} catalogue_t;

/* This six-entry family list is bounded; each filtered fixture uses its indexed primary key. */
static const catalogue_t catalogues[] = {
    {"NUMBER_NONFINITE_CASE", "SELECT id,construction,real,imaginary,bits,class_bits,finite,is_real,is_zero "
                              "FROM nonfinite_value_case", check_value, "check_value"},
    {"NUMBER_NONFINITE_BINARY_CASE", "SELECT id,left_id,right_id,operation,bits FROM nonfinite_binary_case",
                                     check_binary, "check_binary"},
    {"NUMBER_NONFINITE_COMPARE_CASE", "SELECT id,left_id,right_id,bits FROM nonfinite_comparison_case",
                                      check_comparison, "check_comparison"},
    {"NUMBER_NONFINITE_ELEMENTARY_CASE", "SELECT id,source_id,operation,bits,real_domain "
                                        "FROM nonfinite_elementary_case", check_elementary, "check_elementary"},
    {"NUMBER_NONFINITE_INPUT_CASE", "SELECT id,literal,real,imaginary,valid,exact_real,exact_imaginary "
                                   "FROM nonfinite_input_case", check_input, "check_input"},
    {"NUMBER_NONFINITE_FORMAT_CASE", "SELECT id,literal,pattern,expected FROM nonfinite_format_case",
                                     check_format, "check_format"}
};

static size_t active = SIZE_MAX, family, saved;
static int saved_rounding;
static const char *filter;
static sqlite3 *database;
static sqlite3_stmt *rows;

static bool setup_nonfinite(void)
{
    for (size_t index = 0; index < sizeof(catalogues) / sizeof(*catalogues); ++index) {
        const char *candidate = getenv(catalogues[index].filter);
        if (!candidate)
            continue;
        if (!test_assert_true(active == SIZE_MAX, __FILE__, __LINE__, "at most one isolated catalogue filter"))
            return false;
        active = index;
        filter = candidate;
    }
    return true;
}

static bool setup_nonfinite_case(void)
{
    saved = num_get_default_prec_bits();
    saved_rounding = fegetround();
    return test_assert_true(saved_rounding != -1, __FILE__, __LINE__, "capture original host rounding mode");
}

/* Release cursor state and restore caller settings even when a case returns after a failed assertion. */
static bool teardown_nonfinite_case(void)
{
    numf_free(raw_elementary_input);
    numf_free(raw_elementary_answer);
    raw_elementary_input = raw_elementary_answer = NULL;
    for (unsigned kind = 0; kind < 4; ++kind)
        for (unsigned component = 0; component < 2; ++component) {
            free(reference_words[kind][component]);
            reference_words[kind][component] = NULL;
        }
    int reference_status = sqlite3_finalize(reference_rows), comparison_status = sqlite3_finalize(comparison_rows);
    reference_rows = comparison_rows = NULL;
    int cursor_status = sqlite3_finalize(rows);
    rows = NULL;
    int database_status = sqlite3_close(database);
    database = NULL;
    bool precision_restored = test_assert_true(!num_set_default_prec_bits(saved), __FILE__, __LINE__,
            "restore original precision default");
    bool rounding_restored = !fesetround(saved_rounding);
    return test_assert_true(precision_restored && rounding_restored && cursor_status == SQLITE_OK &&
            database_status == SQLITE_OK && reference_status == SQLITE_OK && comparison_status == SQLITE_OK,
            __FILE__, __LINE__, "release fixture and restore caller settings");
}

TEST_SUITE_SETUP(setup_nonfinite);
TEST_FIXTURE_SETUP(setup_nonfinite_case);
TEST_FIXTURE_TEARDOWN(teardown_nonfinite_case);

static void run_catalogue(void)
{
    TEST_ASSERT_TRUE(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "persistent non-finite database");
    char *query = sqlite3_mprintf("%s %s", catalogues[family].query, filter ? "WHERE id=?1" : "ORDER BY id");
    bool prepared = test_assert_true(query && sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK,
            __FILE__, __LINE__, "catalogue query");
    sqlite3_free(query);
    if (!prepared)
        return;
    if (filter)
        TEST_ASSERT_TRUE(sqlite3_bind_int64(rows, 1, (sqlite3_int64)strtoull(filter, NULL, 10)) == SQLITE_OK,
                "isolated primary-key selection");
    unsigned inspected = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
        catalogues[family].check(database, rows);
        ++inspected;
        if (TEST_EXIT_CODE()) {
            fprintf(stderr, "Non-finite catalogue=%s id=%u\n", catalogues[family].name, identity);
            return;
        }
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && inspected, "complete selected catalogue cursor");
}

/* Preserve the six database catalogues and the stateful refinement case in sequential MARS reporting. */
int tests_main(void)
{
    TEST_SECTION("Non-finite numerical values");
    for (family = 0; family < sizeof(catalogues) / sizeof(*catalogues) && !TEST_EXIT_CODE(); ++family) {
        if (active != SIZE_MAX && family != active)
            continue;
        test_run_case(__FILE__, __LINE__, catalogues[family].name, "number,nonfinite,database", run_catalogue);
    }
    if (!filter && !TEST_EXIT_CODE())
        test_run_case(__FILE__, __LINE__, "check_refinement", "number,nonfinite,refinement", check_refinement);
    return TEST_EXIT_CODE();
}
