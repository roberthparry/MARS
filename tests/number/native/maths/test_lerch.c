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

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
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

static number_t fixture(sqlite3_stmt *query, unsigned column)
{
    const char *text = (const char *)sqlite3_column_text(query, column);
    number_t value = !strcmp(text, "@pi") ? num_clone(NUM_PI) : num_create_from_string(text);
    if (sqlite3_column_type(query, column + 1) != SQLITE_NULL) {
        number_t ordinate = num_create_from_string((const char *)sqlite3_column_text(query, column + 1));
        number_t pair = num_create_from_parts(value, ordinate);
        num_destroy(&value); num_destroy(&ordinate); value = pair;
    }
    return value;
}

static void exact_reference_transport(void)
{
    legacy_number_t fraction = legacy_num_create_from_frac(4, 3);
    mpq_t exact;
    mpq_init(exact); mpq_set_ui(exact, 4, 3);
    mpfr_t actual, expected;
    mpfr_inits2(128, actual, expected, (mpfr_ptr)0);
    mpfr_set_q(expected, exact, MPFR_RNDN);
    require(bench_number_to_mpfr(fraction, actual) && mpfr_equal_p(actual, expected),
            "exact reference fraction transport preserves its rational value");
    legacy_num_destroy(&fraction); mpq_clear(exact);
    mpfr_clears(actual, expected, (mpfr_ptr)0);
}

/* Held owners and stored budgets survive different work-cache keys and named precision generations. */
static void cache_ownership(void)
{
    selected = 1000;
    NUM_SCOPE(scope);
    require(scope != NULL, "ordinary ownership fixture scope");
    size_t saved = num_get_default_prec_bits();
    require(!num_set_default_prec_bits(512), "cache fixture stored precision");
    number_t z = num_create_from_parts(num_create_from_string("0.3125"), num_create_from_string("0.125"));
    number_t s = num_create_from_parts(NUM_TWO, num_create_from_string("0.125"));
    number_t a = num_create_from_parts(num_create_from_string("1.375"), num_create_from_string("0.125"));
    number_t first = num_lerch_phi(z, s, a), snapshot = num_clone(first);
    require(num_is_valid(first) && num_is_valid(snapshot), "independent held result owners");
    number_t other_z = num_create_from_parts(num_create_from_string("0.25"), num_create_from_string("0.125"));
    number_t other = num_lerch_phi(other_z, s, a);
    require(num_is_valid(other) && num_eq(first, snapshot), "different arguments preserve previously held outputs");
    require(!num_set_default_prec_bits(1024), "unrelated larger process default");
    number_t repeated = num_lerch_phi(z, s, a);
    require(num_is_valid(repeated) && num_get_prec_bits(repeated) == 512 && num_eq(repeated, first),
            "stored sources retain their budget through a larger unrelated default");
    number_t named = num_lerch_phi(z, NUM_PI, a), named_snapshot = num_clone(named);
    require(num_is_valid(named) && num_get_prec_bits(named) == 1024 && num_is_valid(named_snapshot),
            "named argument regenerates at the larger participating precision");
    require(!num_set_default_prec_bits(512), "lower named generation request");
    number_t smaller = num_lerch_phi(z, NUM_PI, a);
    require(num_is_valid(smaller) && num_get_prec_bits(smaller) == 512 &&
            num_get_prec_bits(named) == 1024 && num_eq(named, named_snapshot) && num_eq(first, snapshot),
            "cache replacement and lower defaults preserve independent earlier owners");
    require(!num_set_default_prec_bits(saved), "restore fixture precision");
}

/* Beyond both bounded workspaces, an independently written exact quadratic identity still applies. */
static void wide_polynomial(void)
{
    selected = 1001;
    NUM_SCOPE(scope);
    require(scope != NULL, "wide polynomial fixture scope");
    number_t z = num_create_from_parts(num_create_from_frac(1, 2), num_create_from_frac(1, 8));
    number_t tiny = num_div(NUM_ONE, number_shl_floor(NUM_ONE, 4096));
    number_t a = num_create_from_parts(tiny, num_create_from_frac(1, 8));
    number_t distance = num_sub(NUM_ONE, z), square = num_mul(distance, distance);
    number_t first = num_mul(num_mul(a, a), square);
    number_t second = num_mul_long(num_mul(num_mul(a, z), distance), 2);
    number_t third = num_mul(z, num_add(NUM_ONE, z));
    number_t numerator = num_add(num_add(first, second), third);
    number_t expected = num_div(numerator, num_mul(square, distance));
    number_t actual = num_lerch_phi(z, num_create_from_long(-2), a);
    require(num_is_valid(expected) && num_is_valid(actual) && num_is_exact(actual) && num_eq(actual, expected),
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
    size_t saved = num_get_default_prec_bits(), reference_saved = legacy_num_get_default_prec_bits();
    int original_mode = fegetround(), row;
    while ((row = sqlite3_step(query)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(query, 0);
        const char *only = getenv("NUMBER_LERCH_CASE");
        if (only && selected != strtoul(only, NULL, 10)) continue;
        size_t bits = (size_t)sqlite3_column_int(query, 1);
        require(!num_set_default_prec_bits(bits), "source precision");
        number_t inputs[3], before[3];
        bool cartesian = false;
        for (unsigned k = 0; k < 3; ++k) {
            inputs[k] = fixture(query, 2 + 2 * k); before[k] = num_clone(inputs[k]);
            require(num_is_valid(inputs[k]) && num_is_valid(before[k]), "complete independent original operands");
            cartesian = cartesian || sqlite3_column_type(query, 3 + 2 * k) != SQLITE_NULL;
        }
        unsigned invalid = (unsigned)sqlite3_column_int(query, 8);
        bool exact = sqlite3_column_int(query, 9);
        if (invalid) {
            errno = 0;
            number_t result = num_lerch_phi(inputs[0], inputs[1], inputs[2]);
            require(!num_is_valid(result) && errno == (invalid == 1 ? EDOM : ERANGE), "domain or resource rejection");
            num_destroy(&result);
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
                number_t result = num_lerch_phi(inputs[0], inputs[1], inputs[2]);
                require(num_is_valid(result), "native owning result");
                if (exact) require(num_is_exact(result), "exact generating identity remains exact");
                for (unsigned c = 0; c < 2; ++c) {
                    number_t component = c ? num_imag_part(result) : num_real_part(result);
                    require(test_num_real_to_mpfr(component, actual), "complete final stored component");
                    if (!mpfr_equal_p(actual, expected[c]))
                        mpfr_fprintf(stderr, "component=%u native=%.60Rg expected=%.60Rg\n", c, actual, expected[c]);
                    require(mpfr_equal_p(actual, expected[c]), "independent final rounding");
                    if (!exact && (!c || cartesian || !mpfr_zero_p(expected[c])))
                        require(num_get_prec_bits(component) == bits, "physical component precision");
                    num_destroy(&component);
                }
                require(fegetround() == modes[mode] && num_get_default_prec_bits() == bits,
                        "host rounding and numerical default remain unchanged");
                for (unsigned k = 0; k < 3; ++k)
                    require(num_eq(inputs[k], before[k]), "original source remains unchanged");
                num_destroy(&result);
            }
            require(!fesetround(original_mode), "restore initial host rounding");
            mpfr_clears(expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
        }
        for (unsigned k = 0; k < 3; ++k) { num_destroy(inputs + k); num_destroy(before + k); }
        printf("Passed Lerch case=%u\n", selected);
    }
    require(row == SQLITE_DONE, "complete persistent fixture cursor");
    sqlite3_finalize(query); sqlite3_close(database);
    const char *only = getenv("NUMBER_LERCH_CASE");
    if (!only || strtoul(only, NULL, 10) == 1000) cache_ownership();
    if (!only || strtoul(only, NULL, 10) == 1001) wide_polynomial();
    require(!num_set_default_prec_bits(saved) && !legacy_num_set_default_prec_bits(reference_saved), "restore defaults");
    printf("Lerch: %u ordinary assertions passed\n", assertions);
    return 0;
}
