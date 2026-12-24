/**
 * @file test_complex_polygamma.c
 * @brief Persistent complex Gamma-derivative accuracy, alias, precision and owning-scope checks.
 *
 * Ordinary tests retain original source coordinates, compare two independent widened MPC references
 * and exercise every host rounding direction. Explicit stored-dyadic capture is a separate input mode.
 * A controlled composition mode captures wider source coordinates and requests a shorter final result,
 * checking original phase preservation without exposing implementation layouts or changing the public API.
 * No allocation interposition or memory instrumentation is used; the fixture database is read-only.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <sqlite3.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#include "test_numeric_reference.h"
#include "polygamma_complex_reference.h"

static size_t assertions, precision;
static unsigned selected;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex polygamma case=%u p=%zu assertion=%zu errno=%d: %s\n",
                selected, precision, assertions, errno, message);
        abort();
    }
}

static number2_t apply(number2_t source, unsigned order)
{
    if (getenv("NUMBER2_COMPLEX_SOURCE_PRECISION")) {
        number2_t a = num2_real_part(source), b = num2_imag_part(source), result = {0};
        numr_t real = num2_real_borrow(a), imaginary = num2_real_borrow(b);
        numc_t *input = numc_create(&real, &imaginary);
        numc_t *answer = input ? numc_polygamma(input, order, precision) : NULL;
        if (answer) {
            number2_t parts[] = {numr_borrow_number(numc_component(answer, NUMC_REAL)),
                                  numr_borrow_number(numc_component(answer, NUMC_IMAGINARY))};
            result = num2_create_from_parts(parts[0], parts[1]);
        }
        numc_free(answer); numc_free(input); num2_destroy(&a); num2_destroy(&b);
        return result;
    }
    static number2_t (*const functions[])(number2_t) = {num2_digamma, num2_trigamma, num2_tetragamma};
    return order < 3 ? functions[order](source) : num2_polygamma(order, source);
}

static bool capture(number2_t source, mpc_ptr output)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    bool ok = test_num2_snapshot_to_mpfr(real, mpc_realref(output)) &&
              test_num2_snapshot_to_mpfr(imaginary, mpc_imagref(output));
    num2_destroy(&real); num2_destroy(&imaginary);
    return ok;
}

static number2_t argument(const char *real_text, const char *imaginary_text)
{
    number2_t real = num2_create_from_string(real_text), imaginary = num2_create_from_string(imaginary_text);
    const char *source_bits = getenv("NUMBER2_COMPLEX_SOURCE_PRECISION");
    if (getenv("NUMBER2_COMPLEX_STORED_DYADIC") || source_bits) {
        mpfr_t stored;
        mpfr_init2(stored, source_bits ? strtoul(source_bits, NULL, 10) : num2_get_default_prec_bits());
        number2_t *parts[] = {&real, &imaginary};
        for (unsigned index = 0; index < 2; ++index) {
            require(test_num2_snapshot_to_mpfr(*parts[index], stored), "independent stored source capture");
            num2_destroy(parts[index]);
            *parts[index] = test_num2_from_mpfr(stored);
        }
        mpfr_clear(stored);
    }
    number2_t result = num2_is_valid(real) && num2_is_valid(imaginary) ?
        num2_create_from_parts(real, imaginary) : (number2_t){0};
    num2_destroy(&real); num2_destroy(&imaginary);
    return result;
}

static void check(sqlite3_stmt *row)
{
    selected = (unsigned)sqlite3_column_int(row, 0);
    unsigned order = (unsigned)sqlite3_column_int(row, 1);
    bool domain = sqlite3_column_int(row, 4) != 0;
    require(!num2_set_default_prec_bits(precision), "select source budget");
    number2_t source = argument((const char *)sqlite3_column_text(row, 2),
                                (const char *)sqlite3_column_text(row, 3));
    number2_t original = num2_clone(source);
    require(num2_is_valid(source) && num2_is_valid(original), "complete original Cartesian fixture");
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, precision); mpc_init2(confirmed, precision); mpc_init2(actual, precision);
    if (!domain) {
        bool first = test_polygamma_complex_reference(source, order, 160, expected);
        bool second = test_polygamma_complex_reference(source, order, 256, confirmed);
        if (!first || !second || mpc_cmp(expected, confirmed))
            mpfr_fprintf(stderr, "Reference status=%d,%d first=(%.40Rg,%.40Rg) second=(%.40Rg,%.40Rg)\n",
                first, second, mpc_realref(expected), mpc_imagref(expected),
                mpc_realref(confirmed), mpc_imagref(confirmed));
        require(first && second && !mpc_cmp(expected, confirmed),
                "independently widened original-source reference agreement");
    }
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int previous_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "select host rounding direction");
        num2_scope_t *scope = num2_scope_enter();
        require(scope != NULL, "temporary source ownership scope");
        number2_t owner = num2_clone(source);
        errno = 0;
        number2_t result = apply(owner, order);
        if (domain) require(!num2_is_valid(result) && errno == EDOM, "real pole reports EDOM");
        else {
            require(num2_is_valid(result), "finite native derivative");
            if (order < 3 && !getenv("NUMBER2_COMPLEX_SOURCE_PRECISION")) {
                number2_t generic = num2_polygamma(order, owner);
                require(num2_is_valid(generic) && num2_eq(result, generic), "named and ordered public aliases agree");
                num2_destroy(&generic);
            }
            if (!order && !getenv("NUMBER2_COMPLEX_SOURCE_PRECISION")) {
                number2_t unit = num2_create_from_parts(NUM2_ONE, NUM2_ZERO);
                number2_t direct = num2_qdigamma(NUM2_ONE, owner), cartesian = num2_qdigamma(unit, owner);
                require(num2_is_valid(direct) && num2_is_valid(cartesian) && num2_eq(result, direct) &&
                        num2_eq(result, cartesian), "ordinary and Cartesian unity-base q-digamma aliases agree");
                num2_destroy(&direct); num2_destroy(&cartesian); num2_destroy(&unit);
            }
            result = num2_scope_detach(result);
        }
        num2_scope_leave(&scope);
        if (!domain) {
            require(capture(result, actual) && num2_get_prec_bits(result) == precision &&
                    num2_get_effective_prec_bits(result) == precision,
                    "result outlives its source scope and retains physical precision");
            if (mpc_cmp(actual, expected))
                mpfr_fprintf(stderr, "order=%u expected=(%.40Rg,%.40Rg) actual=(%.40Rg,%.40Rg)\n", order,
                    mpc_realref(expected), mpc_imagref(expected), mpc_realref(actual), mpc_imagref(actual));
            require(!mpc_cmp(actual, expected), "independent nearest-even derivative components");
        }
        num2_destroy(&result);
        require(num2_eq(source, original) && fegetround() == modes[mode] &&
                num2_get_default_prec_bits() == precision, "source, default and host direction unchanged");
    }
    require(!fesetround(previous_mode), "restore host direction");
    num2_destroy(&source); num2_destroy(&original);
    mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
    printf("PASS complex polygamma case=%u order=%u p=%zu\n", selected, order, precision);
    fflush(stdout);
}

static void precision_controls(void)
{
    selected = 0;
    numf_t *ratio = numf_small(12, 128);
    require(ratio && numf_polygamma_ratio_advance(&ratio, 3, 1, 128) && numf_to_double(ratio) == 180,
            "normalised coefficient advances without a factorial expansion");
    numf_t *unchanged = ratio;
    errno = 0;
    require(!numf_polygamma_ratio_advance(&ratio, 3, SIZE_MAX, 128) && errno == EOVERFLOW &&
            ratio == unchanged && numf_to_double(ratio) == 180,
            "coefficient-index overflow preserves the existing owner and value");
    errno = 0;
    require(!numf_polygamma_ratio_advance(&ratio, 0, 1, 128) && errno == EINVAL && ratio == unchanged,
            "invalid derivative order preserves the existing coefficient");
    numf_free(ratio);
    mpfr_t real, imaginary;
    mpfr_init2(real, 53); mpfr_init2(imaginary, 128);
    mpfr_set_d(real, .25, MPFR_RNDN); mpfr_set_d(imaginary, .5, MPFR_RNDN);
    number2_t a = test_num2_from_mpfr(real), b = test_num2_from_mpfr(imaginary);
    number2_t source = num2_create_from_parts(a, b);
    require(num2_is_valid(source) && !num2_set_default_prec_bits(256), "change only the calling default");
    mpc_t expected, actual;
    mpc_init2(expected, 128); mpc_init2(actual, 128);
    const unsigned orders[] = {0, 1, 2, 5};
    for (unsigned index = 0; index < sizeof(orders) / sizeof(*orders); ++index) {
        number2_t result = apply(source, orders[index]);
        require(test_polygamma_complex_reference(source, orders[index], 256, expected) &&
                num2_is_valid(result) && capture(result, actual) && !mpc_cmp(actual, expected) &&
                num2_get_prec_bits(result) == 128, "mixed coordinate budgets select128 bits independently of default");
        require(num2_get_prec_bits(a) == 53 && num2_get_prec_bits(b) == 128 &&
                num2_get_default_prec_bits() == 256, "independent source budgets unchanged");
        num2_destroy(&result);
    }
    require(!num2_set_default_prec_bits(53), "explicit composition source budget");
    mpfr_prec_round(imaginary, 53, MPFR_RNDN);
    number2_t short_imaginary = test_num2_from_mpfr(imaginary);
    number2_t short_source = num2_create_from_parts(a, short_imaginary);
    num2_destroy(&short_imaginary);
    require(num2_is_valid(short_source) && !num2_set_default_prec_bits(256),
            "independent composition default");
    number2_t widened = num2_digamma_precision(short_source, 128);
    require(test_polygamma_complex_reference(short_source, 0, 256, expected) &&
            num2_is_valid(widened) && capture(widened, actual) && !mpc_cmp(actual, expected) &&
            num2_get_prec_bits(widened) == 128 && num2_get_prec_bits(short_source) == 53 &&
            num2_get_default_prec_bits() == 256, "composing family honours explicit complex result budget");
    require(!num2_set_default_prec_bits(128), "unity base owns the wider effective budget");
    number2_t unity = num2_create_from_string("1.0");
    require(num2_is_valid(unity) && !num2_set_default_prec_bits(256), "change only unity-base calling default");
    number2_t limit = num2_qdigamma(unity, short_source);
    require(num2_is_valid(limit) && capture(limit, actual) && !mpc_cmp(actual, expected) &&
            num2_get_prec_bits(limit) == 128 && num2_get_prec_bits(unity) == 128 &&
            num2_get_prec_bits(short_source) == 53 && num2_get_default_prec_bits() == 256,
            "unity-base composition retains the wider original operand budget");
    num2_destroy(&limit); num2_destroy(&unity);
    num2_destroy(&widened); num2_destroy(&short_source);
    mpc_clear(expected); mpc_clear(actual); mpfr_clear(real); mpfr_clear(imaginary);
    num2_destroy(&a); num2_destroy(&b); num2_destroy(&source);
}

int main(void)
{
    size_t previous = num2_get_default_prec_bits();
    const char *bits = getenv("NUMBER2_COMPLEX_POLYGAMMA_PRECISION"), *selection = getenv("NUMBER2_COMPLEX_POLYGAMMA_CASE");
    precision = bits ? strtoul(bits, NULL, 10) : 53;
    bool controls_only = getenv("NUMBER2_COMPLEX_POLYGAMMA_CONTROLS_ONLY") != NULL;
    unsigned count = 0;
    if (!controls_only) {
        sqlite3 *database = NULL;
        sqlite3_stmt *row = NULL;
        const char *path = getenv("NUMBER2_COMPLEX_POLYGAMMA_DATABASE");
        require(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
                sqlite3_prepare_v2(database, "SELECT * FROM complex_polygamma_case WHERE ?1=0 OR id=?1 ORDER BY id",
                                  -1, &row, NULL) == SQLITE_OK &&
                sqlite3_bind_int(row, 1, selection ? atoi(selection) : 0) == SQLITE_OK,
                "persistent complex derivative inventory");
        int status;
        while ((status = sqlite3_step(row)) == SQLITE_ROW) { ++count; check(row); }
        require(status == SQLITE_DONE && count, "complete selected derivative inventory");
        sqlite3_finalize(row); sqlite3_close(database);
    }
    if (!selection || controls_only) precision_controls();
    require(!num2_set_default_prec_bits(previous), "restore calling default");
    printf("PASS complex polygamma: %u fixtures, %zu assertions p=%zu\n", count, assertions, precision);
    return 0;
}
