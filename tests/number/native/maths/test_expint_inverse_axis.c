/**
 * @file test_expint_inverse_axis.c
 * @brief Prepared persistent real-axis Cartesian inverse-integral compatibility checks.
 *
 * Independent widened MPFR roots check both imaginary zero signs, exact fractions, named sources
 * and mixed stored budgets. Temporary source scopes expire before result inspection. These ordinary
 * correctness checks use no allocation interposition or memory instrumentation.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>
#include <sqlite3.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_INVEXPINT_REFERENCE_ACCESS
#include "invexpint_reference.h"

static size_t precision, assertions;
static unsigned selected, family;
static number2_t (*const functions[])(number2_t) = {num2_invEi, num2_invE1, num2_invLi};

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL inverse axis case=%u family=%u p=%zu assertion=%zu errno=%d: %s\n",
                selected, family, precision, assertions, errno, message);
        abort();
    }
}

static void reference(mpfr_ptr output, number2_t source, unsigned kind, size_t guard)
{
    size_t working = 2 * precision + guard;
    mpfr_t target, root;
    mpfr_inits2(working, target, root, (mpfr_ptr)0);
    if (kind == 1) mpfr_const_pi(target, MPFR_RNDN);
    else if (kind == 2) mpfr_const_euler(target, MPFR_RNDN);
    else require(test_num2_snapshot_to_mpfr(source, target), "independent original target capture");
    require(invexpint_reference(root, target, family == 1, working), "independent positive real root");
    if (family == 2) mpfr_exp(root, root, MPFR_RNDN);
    mpfr_set(output, root, MPFR_RNDN);
    mpfr_clears(target, root, (mpfr_ptr)0);
}

static void check(number2_t source, unsigned kind, bool domain)
{
    size_t calling = num2_get_default_prec_bits();
    number2_t original = num2_clone(source), real = num2_real_part(source);
    number2_t original_imaginary = num2_imag_part(source);
    bool negative_zero = signbit(num2_to_double(original_imaginary));
    mpfr_t expected, confirmed, actual;
    mpfr_inits2(precision, expected, confirmed, actual, (mpfr_ptr)0);
    if (!domain) {
        reference(expected, real, kind, 512);
        reference(confirmed, real, kind, 1024);
        require(mpfr_equal_p(expected, confirmed), "two independently widened inverse roundings");
    }
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (unsigned mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "select host rounding direction");
        num2_scope_t *scope = num2_scope_enter();
        require(scope != NULL, "temporary original source scope");
        number2_t argument = num2_clone(source);
        errno = 0;
        number2_t result = functions[family](argument);
        if (domain) require(!num2_is_valid(result) && errno == EDOM, "non-positive E1 axis target rejected");
        else {
            require(num2_is_valid(result), "finite Cartesian inverse owner");
            result = num2_scope_detach(result);
        }
        num2_scope_leave(&scope);
        if (!domain) {
            number2_t parts[] = {num2_real_part(result), num2_imag_part(result)};
            require(num2_get_prec_bits(result) == precision && num2_get_effective_prec_bits(result) == precision,
                    "widest source budget survives source scope");
            require(test_num2_to_mpfr(parts[0], actual) && mpfr_equal_p(actual, expected),
                    "independent nearest-even real inverse");
            require(num2_is_zero(parts[1]) && !signbit(num2_to_double(parts[1])),
                    "inverse axis has the positive imaginary zero used by Number");
            require(!test_num2_to_mpfr(result, actual), "Cartesian result retains its independent components");
            num2_destroy(parts); num2_destroy(parts + 1);
        }
        num2_destroy(&result);
        number2_t imaginary = num2_imag_part(source);
        require(num2_eq(source, original) && !!signbit(num2_to_double(imaginary)) == negative_zero &&
                num2_get_default_prec_bits() == calling && fegetround() == modes[mode],
                "original coordinates, zero sign, calling default and host mode unchanged");
        num2_destroy(&imaginary);
    }
    require(!fesetround(saved), "restore host direction");
    mpfr_clears(expected, confirmed, actual, (mpfr_ptr)0);
    num2_destroy(&original); num2_destroy(&real); num2_destroy(&original_imaginary);
}

static void fixture(sqlite3_stmt *row)
{
    selected = (unsigned)sqlite3_column_int(row, 0);
    family = (unsigned)sqlite3_column_int(row, 1);
    unsigned kind = (unsigned)sqlite3_column_int(row, 2);
    bool domain = sqlite3_column_int(row, 4) != 0;
    require(family < 3 && kind < 3 && !num2_set_default_prec_bits(precision), "persistent fixture contract");
    number2_t real = kind == 1 ? num2_clone(NUM2_PI) : kind == 2 ? num2_clone(NUM2_EULER_MASCHERONI) :
        num2_create_from_string((const char *)sqlite3_column_text(row, 3));
    require(num2_is_valid(real), "original real coordinate");
    if (getenv("NUMBER2_INVERSE_AXIS_STORED")) {
        mpfr_t stored;
        mpfr_init2(stored, precision);
        require(test_num2_snapshot_to_mpfr(real, stored), "explicit stored original capture");
        num2_destroy(&real);
        real = test_num2_from_mpfr(stored);
        mpfr_clear(stored);
        kind = 0;
    }
    for (unsigned negative = 0; negative < 2; ++negative) {
        number2_t imaginary = num2_create_from_double(negative ? -0.0 : 0.0);
        number2_t source = num2_create_from_parts(real, imaginary);
        require(num2_is_valid(source) && num2_get_prec_bits(source) == precision, "complete Cartesian axis source");
        check(source, kind, domain);
        num2_destroy(&source); num2_destroy(&imaginary);
    }
    num2_destroy(&real);
    printf("PASS inverse axis case=%u p=%zu\n", selected, precision);
    fflush(stdout);
}

static void precision_controls(void)
{
    size_t saved = precision;
    precision = 128;
    selected = 0;
    require(!num2_set_default_prec_bits(53), "short real coordinate budget");
    number2_t real = num2_create_from_double(.5);
    require(!num2_set_default_prec_bits(128), "independent zero coordinate budget");
    number2_t imaginary = num2_create_from_double(-0.0);
    number2_t source = num2_create_from_parts(real, imaginary);
    require(!num2_set_default_prec_bits(256), "independent calling default");
    for (family = 0; family < 3; ++family) check(source, 0, false);
    require(num2_get_prec_bits(real) == 53 && num2_get_prec_bits(imaginary) == 128 &&
            num2_get_prec_bits(source) == 128 && num2_get_default_prec_bits() == 256,
            "source component budgets remain independent");
    number2_t variants[] = {num2_create_from_frac(17, 43), num2_const_prec(NUM2_PI, 53)};
    require(num2_get_prec_bits(variants[0]) == 0 && num2_get_prec_bits(variants[1]) == 53,
            "exact and independently budgeted named real controls");
    for (unsigned kind = 0; kind < 2; ++kind) {
        number2_t mixed = num2_create_from_parts(variants[kind], imaginary);
        require(num2_is_valid(mixed) && num2_get_prec_bits(mixed) == 128, "zero coordinate retains wider budget");
        for (family = 0; family < 3; ++family) check(mixed, kind, false);
        num2_destroy(&mixed); num2_destroy(variants + kind);
    }
    num2_destroy(&real); num2_destroy(&imaginary); num2_destroy(&source);
    precision = saved;
}

/* Run only explicitly selected persistent cases; never create or mutate fixture storage. */
int main(void)
{
    size_t previous = num2_get_default_prec_bits();
    const char *bits = getenv("NUMBER2_INVERSE_AXIS_PRECISION"), *choice = getenv("NUMBER2_INVERSE_AXIS_CASE");
    precision = bits ? strtoul(bits, NULL, 10) : 53;
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT * FROM inverse_axis_case WHERE ?1=0 OR id=?1 ORDER BY id",
                              -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int(rows, 1, choice ? atoi(choice) : 0) == SQLITE_OK, "persistent inverse-axis inventory");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) { ++count; fixture(rows); }
    require(status == SQLITE_DONE && count, "complete selected inventory");
    sqlite3_finalize(rows); sqlite3_close(database);
    if (!choice) precision_controls();
    require(!num2_set_default_prec_bits(previous), "restore original default");
    mpfr_free_cache();
    printf("PASS inverse axis: %u fixtures, %zu assertions p=%zu\n", count, assertions, precision);
    return 0;
}
