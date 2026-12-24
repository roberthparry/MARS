/**
 * @file test_lerch.c
 * @brief Persistent ordinary original-source Lerch accuracy, precision and ownership checks.
 *
 * Independently widened established results supply final reference roundings. Every host rounding
 * mode must preserve sources, defaults and each final physical component budget. These ordinary
 * tests neither intercept allocation nor invoke memory tools. Exact polynomial identities retain
 * exact storage and are checked against independent reference evaluation, not candidate round trips.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>
#include <mpfr.h>

#include "number-t.h"
#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#include "lerch_reference.h"

static unsigned selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL Lerch case=%u assertion=%u errno=%d: %s\n", selected, assertions, errno, message);
        exit(1);
    }
}

static number2_t fixture(sqlite3_stmt *query, unsigned column)
{
    const char *text = (const char *)sqlite3_column_text(query, column);
    number2_t value = !strcmp(text, "@pi") ? num2_clone(NUM2_PI) : num2_create_from_string(text);
    if (sqlite3_column_type(query, column + 1) != SQLITE_NULL) {
        number2_t ordinate = num2_create_from_string((const char *)sqlite3_column_text(query, column + 1));
        number2_t pair = num2_create_from_parts(value, ordinate);
        num2_destroy(&value); num2_destroy(&ordinate); value = pair;
    }
    return value;
}

static void exact_reference_transport(void)
{
    number_t fraction = num_create_from_frac(4, 3);
    mpq_t exact;
    mpq_init(exact); mpq_set_ui(exact, 4, 3);
    mpfr_t actual, expected;
    mpfr_inits2(128, actual, expected, (mpfr_ptr)0);
    mpfr_set_q(expected, exact, MPFR_RNDN);
    require(bench_number_to_mpfr(fraction, actual) && mpfr_equal_p(actual, expected),
            "exact reference fraction transport preserves its rational value");
    num_destroy(&fraction); mpq_clear(exact);
    mpfr_clears(actual, expected, (mpfr_ptr)0);
}

/* Held owners and stored budgets survive different work-cache keys and named precision generations. */
static void cache_ownership(void)
{
    selected = 1000;
    NUM2_SCOPE(scope);
    require(scope != NULL, "ordinary ownership fixture scope");
    size_t saved = num2_get_default_prec_bits();
    require(!num2_set_default_prec_bits(512), "cache fixture stored precision");
    number2_t z = num2_create_from_parts(num2_create_from_string("0.3125"), num2_create_from_string("0.125"));
    number2_t s = num2_create_from_parts(NUM2_TWO, num2_create_from_string("0.125"));
    number2_t a = num2_create_from_parts(num2_create_from_string("1.375"), num2_create_from_string("0.125"));
    number2_t first = num2_lerch_phi(z, s, a), snapshot = num2_clone(first);
    require(num2_is_valid(first) && num2_is_valid(snapshot), "independent held result owners");
    number2_t other_z = num2_create_from_parts(num2_create_from_string("0.25"), num2_create_from_string("0.125"));
    number2_t other = num2_lerch_phi(other_z, s, a);
    require(num2_is_valid(other) && num2_eq(first, snapshot), "different arguments preserve previously held outputs");
    require(!num2_set_default_prec_bits(1024), "unrelated larger process default");
    number2_t repeated = num2_lerch_phi(z, s, a);
    require(num2_is_valid(repeated) && num2_get_prec_bits(repeated) == 512 && num2_eq(repeated, first),
            "stored sources retain their budget through a larger unrelated default");
    number2_t named = num2_lerch_phi(z, NUM2_PI, a), named_snapshot = num2_clone(named);
    require(num2_is_valid(named) && num2_get_prec_bits(named) == 1024 && num2_is_valid(named_snapshot),
            "named argument regenerates at the larger participating precision");
    require(!num2_set_default_prec_bits(512), "lower named generation request");
    number2_t smaller = num2_lerch_phi(z, NUM2_PI, a);
    require(num2_is_valid(smaller) && num2_get_prec_bits(smaller) == 512 &&
            num2_get_prec_bits(named) == 1024 && num2_eq(named, named_snapshot) && num2_eq(first, snapshot),
            "cache replacement and lower defaults preserve independent earlier owners");
    require(!num2_set_default_prec_bits(saved), "restore fixture precision");
}

/* Beyond both bounded workspaces, an independently written exact quadratic identity still applies. */
static void wide_polynomial(void)
{
    selected = 1001;
    NUM2_SCOPE(scope);
    require(scope != NULL, "wide polynomial fixture scope");
    number2_t z = num2_create_from_parts(num2_create_from_frac(1, 2), num2_create_from_frac(1, 8));
    number2_t tiny = num2_div(NUM2_ONE, num2_shl(NUM2_ONE, 4096));
    number2_t a = num2_create_from_parts(tiny, num2_create_from_frac(1, 8));
    number2_t distance = num2_sub(NUM2_ONE, z), square = num2_mul(distance, distance);
    number2_t first = num2_mul(num2_mul(a, a), square);
    number2_t second = num2_mul_long(num2_mul(num2_mul(a, z), distance), 2);
    number2_t third = num2_mul(z, num2_add(NUM2_ONE, z));
    number2_t numerator = num2_add(num2_add(first, second), third);
    number2_t expected = num2_div(numerator, num2_mul(square, distance));
    number2_t actual = num2_lerch_phi(z, num2_create_from_long(-2), a);
    require(num2_is_valid(expected) && num2_is_valid(actual) && num2_is_exact(actual) && num2_eq(actual, expected),
            "arbitrary-width fallback agrees with the independent exact quadratic identity");
}

/* Run only the explicitly selected persistent fixture when isolating a failure. */
int main(void)
{
    exact_reference_transport();
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,z_real,z_imag,s_real,s_imag,a_real,a_imag,"
                              "error_kind,exact_result FROM lerch_case ORDER BY id", -1, &query, NULL) == SQLITE_OK,
            "persistent original-source fixtures");
    size_t saved = num2_get_default_prec_bits(), reference_saved = num_get_default_prec_bits();
    int original_mode = fegetround(), row;
    while ((row = sqlite3_step(query)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(query, 0);
        const char *only = getenv("NUMBER2_LERCH_CASE");
        if (only && selected != strtoul(only, NULL, 10)) continue;
        size_t bits = (size_t)sqlite3_column_int(query, 1);
        require(!num2_set_default_prec_bits(bits), "source precision");
        number2_t inputs[3], before[3];
        bool cartesian = false;
        for (unsigned k = 0; k < 3; ++k) {
            inputs[k] = fixture(query, 2 + 2 * k); before[k] = num2_clone(inputs[k]);
            require(num2_is_valid(inputs[k]) && num2_is_valid(before[k]), "complete independent original operands");
            cartesian = cartesian || sqlite3_column_type(query, 3 + 2 * k) != SQLITE_NULL;
        }
        unsigned invalid = (unsigned)sqlite3_column_int(query, 8);
        bool exact = sqlite3_column_int(query, 9);
        if (invalid) {
            errno = 0;
            number2_t result = num2_lerch_phi(inputs[0], inputs[1], inputs[2]);
            require(!num2_is_valid(result) && errno == (invalid == 1 ? EDOM : ERANGE), "domain or resource rejection");
            num2_destroy(&result);
        } else {
            mpfr_t expected[2], wider[2], actual;
            mpfr_inits2(bits, expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
            require(test_lerch_reference(inputs, bits + 512, expected[0], expected[1]) &&
                    test_lerch_reference(inputs, bits + 1024, wider[0], wider[1]) &&
                    mpfr_equal_p(expected[0], wider[0]) && mpfr_equal_p(expected[1], wider[1]),
                    "two independently widened final reference roundings");
            static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
            for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                require(!fesetround(modes[mode]), "host rounding selection");
                number2_t result = num2_lerch_phi(inputs[0], inputs[1], inputs[2]);
                require(num2_is_valid(result), "native owning result");
                if (exact) require(num2_is_exact(result), "exact generating identity remains exact");
                for (unsigned c = 0; c < 2; ++c) {
                    number2_t component = c ? num2_imag_part(result) : num2_real_part(result);
                    require(test_num2_real_to_mpfr(component, actual), "complete final stored component");
                    if (!mpfr_equal_p(actual, expected[c]))
                        mpfr_fprintf(stderr, "component=%u native=%.60Rg expected=%.60Rg\n", c, actual, expected[c]);
                    require(mpfr_equal_p(actual, expected[c]), "independent final rounding");
                    if (!exact && (!c || cartesian || !mpfr_zero_p(expected[c])))
                        require(num2_get_prec_bits(component) == bits, "physical component precision");
                    num2_destroy(&component);
                }
                require(fegetround() == modes[mode] && num2_get_default_prec_bits() == bits,
                        "host rounding and numerical default remain unchanged");
                for (unsigned k = 0; k < 3; ++k)
                    require(num2_eq(inputs[k], before[k]), "original source remains unchanged");
                num2_destroy(&result);
            }
            require(!fesetround(original_mode), "restore initial host rounding");
            mpfr_clears(expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
        }
        for (unsigned k = 0; k < 3; ++k) { num2_destroy(inputs + k); num2_destroy(before + k); }
        printf("Passed Lerch case=%u\n", selected);
    }
    require(row == SQLITE_DONE, "complete persistent fixture cursor");
    sqlite3_finalize(query); sqlite3_close(database);
    const char *only = getenv("NUMBER2_LERCH_CASE");
    if (!only || strtoul(only, NULL, 10) == 1000) cache_ownership();
    if (!only || strtoul(only, NULL, 10) == 1001) wide_polynomial();
    require(!num2_set_default_prec_bits(saved) && !num_set_default_prec_bits(reference_saved), "restore defaults");
    printf("Lerch: %u ordinary assertions passed\n", assertions);
    return 0;
}
