/**
 * @file test_number_constants.c
 * @brief Shared lifetime, precision growth, independent constant values and allocation-failure regressions.
 *
 * Stateful public-API cases verify shallow aliases, clone/destruction, scope escape and named components.
 * Number's separately implemented/certified constants supply independent high-precision reference digits,
 * rounded by MPFR for comparison. Exact physical definitions are checked as integer ratios. Allocator
 * injection checks failure transactions without running a memory-analysis tool. Concurrent readers are
 * one explicit cache-publication fixture inside this otherwise sequential executable.
 */
#include <errno.h>
#include <stdio.h>
#include <gmp.h>
#include <mpfr.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core_internal.h"
#define MARS_NUMBER_DISPATCH_INTERNAL_ACCESS
#include "number_dispatch_internal.h"
#define MARS_NUMBER_FLOAT_INTERNAL_ACCESS
#include "number_float_internal.h"
#define MARS_NUMBER_MATH_INTERNAL_ACCESS
#include "number_math_internal.h"
#define MARS_NUMBER_SCOPE_INTERNAL_ACCESS
#include "number_scope_internal.h"

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);
void *__real_realloc(void *value, size_t size);

static _Thread_local size_t fail_at = SIZE_MAX, allocation_requests;
static size_t assertions;
static const char *context;

static bool allocation_failure(void)
{
    if (allocation_requests++ != fail_at)
        return false;
    errno = ENOMEM;
    return true;
}

void *__wrap_malloc(size_t size)
{
    return allocation_failure() ? NULL : __real_malloc(size);
}

void *__wrap_calloc(size_t count, size_t size)
{
    return allocation_failure() ? NULL : __real_calloc(count, size);
}

void *__wrap_realloc(void *value, size_t size)
{
    return allocation_failure() ? NULL : __real_realloc(value, size);
}

static void require(bool ok, const char *message)
{
    ++assertions;
    if (!ok) {
        fprintf(stderr, "FAIL %s: %s (errno %d)\n", context ? context : "", message, errno);
        exit(1);
    }
}

typedef struct {
    const char *name;
    const number_t *value;
    const legacy_number_t *reference;
    bool floating;
    bool complex;
} constant_case_t;

static const constant_case_t cases[] = {
    {"ZERO", &NUM_ZERO, &LEGACY_NUM_ZERO, false, false},
    {"ONE", &NUM_ONE, &LEGACY_NUM_ONE, false, false},
    {"NEG_ONE", &NUM_NEG_ONE, &LEGACY_NUM_NEG_ONE, false, false},
    {"HALF", &NUM_HALF, &LEGACY_NUM_HALF, false, false},
    {"ONE_AND_HALF", &NUM_ONE_AND_HALF, &LEGACY_NUM_ONE_AND_HALF, false, false},
    {"ONE_THIRD", &NUM_ONE_THIRD, &LEGACY_NUM_ONE_THIRD, false, false},
    {"QUARTER", &NUM_QUARTER, &LEGACY_NUM_QUARTER, false, false},
    {"ONE_SIXTH", &NUM_ONE_SIXTH, &LEGACY_NUM_ONE_SIXTH, false, false},
    {"ONE_EIGHTH", &NUM_ONE_EIGHTH, &LEGACY_NUM_ONE_EIGHTH, false, false},
    {"ONE_TENTH", &NUM_ONE_TENTH, &LEGACY_NUM_ONE_TENTH, false, false},
    {"TWO", &NUM_TWO, &LEGACY_NUM_TWO, false, false},
    {"TEN", &NUM_TEN, &LEGACY_NUM_TEN, false, false},
    {"PI", &NUM_PI, &LEGACY_NUM_PI, true, false},
    {"LN2", &NUM_LN2, &LEGACY_NUM_LN2, true, false},
    {"LN10", &NUM_LN10, &LEGACY_NUM_LN10, true, false},
    {"E", &NUM_E, &LEGACY_NUM_E, true, false},
    {"2PI", &NUM_2PI, &LEGACY_NUM_2PI, true, false},
    {"PI_2", &NUM_PI_2, &LEGACY_NUM_PI_2, true, false},
    {"NEG_PI_2", &NUM_NEG_PI_2, &LEGACY_NUM_NEG_PI_2, true, false},
    {"PI_4", &NUM_PI_4, &LEGACY_NUM_PI_4, true, false},
    {"3PI_4", &NUM_3PI_4, &LEGACY_NUM_3PI_4, true, false},
    {"PI_6", &NUM_PI_6, &LEGACY_NUM_PI_6, true, false},
    {"PI_3", &NUM_PI_3, &LEGACY_NUM_PI_3, true, false},
    {"2_PI", &NUM_2_PI, &LEGACY_NUM_2_PI, true, false},
    {"INV_E", &NUM_INV_E, &LEGACY_NUM_INV_E, true, false},
    {"NEG_INV_E", &NUM_NEG_INV_E, &LEGACY_NUM_NEG_INV_E, true, false},
    {"INVLN2", &NUM_INVLN2, &LEGACY_NUM_INVLN2, true, false},
    {"EULER_MASCHERONI", &NUM_EULER_MASCHERONI, &LEGACY_NUM_EULER_MASCHERONI, true, false},
    {"PHI", &NUM_PHI, &LEGACY_NUM_PHI, true, false},
    {"CATALAN", &NUM_CATALAN, &LEGACY_NUM_CATALAN, true, false},
    {"APERY", &NUM_APERY, &LEGACY_NUM_APERY, true, false},
    {"SQRT_HALF", &NUM_SQRT_HALF, &LEGACY_NUM_SQRT_HALF, true, false},
    {"SQRT2", &NUM_SQRT2, &LEGACY_NUM_SQRT2, true, false},
    {"SQRT3", &NUM_SQRT3, &LEGACY_NUM_SQRT3, true, false},
    {"SQRT2_OVER_TWO", &NUM_SQRT2_OVER_TWO, &LEGACY_NUM_SQRT2_OVER_TWO, true, false},
    {"SQRT3_OVER_TWO", &NUM_SQRT3_OVER_TWO, &LEGACY_NUM_SQRT3_OVER_TWO, true, false},
    {"SQRT_2PI", &NUM_SQRT_2PI, &LEGACY_NUM_SQRT_2PI, true, false},
    {"SQRT_PI", &NUM_SQRT_PI, &LEGACY_NUM_SQRT_PI, true, false},
    {"SQRT_PI_OVER_TWO", &NUM_SQRT_PI_OVER_TWO, &LEGACY_NUM_SQRT_PI_OVER_TWO, true, false},
    {"SQRT1ONPI", &NUM_SQRT1ONPI, &LEGACY_NUM_SQRT1ONPI, true, false},
    {"2_SQRTPI", &NUM_2_SQRTPI, &LEGACY_NUM_2_SQRTPI, true, false},
    {"NEG_TWO_OVER_SQRT_PI", &NUM_NEG_TWO_OVER_SQRT_PI, &LEGACY_NUM_NEG_TWO_OVER_SQRT_PI, true, false},
    {"INV_SQRT_2PI", &NUM_INV_SQRT_2PI, &LEGACY_NUM_INV_SQRT_2PI, true, false},
    {"LOG_SQRT_2PI", &NUM_LOG_SQRT_2PI, &LEGACY_NUM_LOG_SQRT_2PI, true, false},
    {"LN_2PI", &NUM_LN_2PI, &LEGACY_NUM_LN_2PI, true, false},
    {"PI_SQUARED", &NUM_PI_SQUARED, &LEGACY_NUM_PI_SQUARED, true, false},
    {"2PI_CUBED", &NUM_2PI_CUBED, &LEGACY_NUM_2PI_CUBED, true, false},
    {"I", &NUM_I, &LEGACY_NUM_I, false, true},
    {"NEG_I", &NUM_NEG_I, &LEGACY_NUM_NEG_I, false, true},
    {"SPEED_OF_LIGHT", &NUM_SPEED_OF_LIGHT, &LEGACY_NUM_SPEED_OF_LIGHT, false, false},
    {"ELEMENTARY_CHARGE", &NUM_ELEMENTARY_CHARGE, &LEGACY_NUM_ELEMENTARY_CHARGE, false, false},
    {"PLANCK", &NUM_PLANCK, &LEGACY_NUM_PLANCK, false, false},
    {"BOLTZMANN", &NUM_BOLTZMANN, &LEGACY_NUM_BOLTZMANN, false, false},
    {"AVOGADRO", &NUM_AVOGADRO, &LEGACY_NUM_AVOGADRO, false, false},
    {"STANDARD_GRAVITY", &NUM_STANDARD_GRAVITY, &LEGACY_NUM_STANDARD_GRAVITY, false, false},
    {"ASTRONOMICAL_UNIT", &NUM_ASTRONOMICAL_UNIT, &LEGACY_NUM_ASTRONOMICAL_UNIT, false, false},
    {"JULIAN_YEAR", &NUM_JULIAN_YEAR, &LEGACY_NUM_JULIAN_YEAR, false, false},
};

static const struct {
    const char *name;
    const number_t *value;
} aliases[] = {
    {"1/e", &NUM_INV_E},
    {"1/ln(2)", &NUM_INVLN2},
    {"2*pi", &NUM_2PI},
    {"log(sqrt(2@pi))", &NUM_LOG_SQRT_2PI},
    {"-pi/2", &NUM_NEG_PI_2},
    {"π²", &NUM_PI_SQUARED},
    {"ln(2*pi)", &NUM_LN_2PI},
    {"(2pi)^3", &NUM_2PI_CUBED},
    {"sqrt(@pi)", &NUM_SQRT_PI},
    {"-π/2", &NUM_NEG_PI_2},
    {"1/sqrt(pi)", &NUM_SQRT1ONPI},
    {"10", &NUM_TEN},
    {"2/sqrt(pi)", &NUM_2_SQRTPI},
    {"π/2", &NUM_PI_2},
    {"π/3", &NUM_PI_3},
    {"π/6", &NUM_PI_6},
    {"π/4", &NUM_PI_4},
    {"pi", &NUM_PI},
    {"1/√(2π)", &NUM_INV_SQRT_2PI},
    {"sqrt(2)/2", &NUM_SQRT2_OVER_TWO},
    {"pi^2", &NUM_PI_SQUARED},
    {"2/@pi", &NUM_2_PI},
    {"0", &NUM_ZERO},
    {"1", &NUM_ONE},
    {"2", &NUM_TWO},
    {"sqrt2/2", &NUM_SQRT2_OVER_TWO},
    {"√2", &NUM_SQRT2},
    {"√3", &NUM_SQRT3},
    {"log(sqrt(2*pi))", &NUM_LOG_SQRT_2PI},
    {"-1", &NUM_NEG_ONE},
    {"-@pi/2", &NUM_NEG_PI_2},
    {"ln10", &NUM_LN10},
    {"sqrt_pi_over_two", &NUM_SQRT_PI_OVER_TWO},
    {"@pi^2", &NUM_PI_SQUARED},
    {"sqrt(@pi/2)", &NUM_SQRT_PI_OVER_TWO},
    {"3π/4", &NUM_3PI_4},
    {"i", &NUM_I},
    {"1/ln2", &NUM_INVLN2},
    {"3*pi/4", &NUM_3PI_4},
    {"e", &NUM_E},
    {"-i", &NUM_NEG_I},
    {"sqrt(2@pi)", &NUM_SQRT_2PI},
    {"√π", &NUM_SQRT_PI},
    {"-2/√π", &NUM_NEG_TWO_OVER_SQRT_PI},
    {"-2/sqrt(@pi)", &NUM_NEG_TWO_OVER_SQRT_PI},
    {"1/sqrt(@pi)", &NUM_SQRT1ONPI},
    {"2π", &NUM_2PI},
    {"(2@pi)^3", &NUM_2PI_CUBED},
    {"(2*pi)^3", &NUM_2PI_CUBED},
    {"1/sqrt_pi", &NUM_SQRT1ONPI},
    {"phi", &NUM_PHI},
    {"sqrt(3)/2", &NUM_SQRT3_OVER_TWO},
    {"@pi/6", &NUM_PI_6},
    {"@pi/4", &NUM_PI_4},
    {"-1/e", &NUM_NEG_INV_E},
    {"@pi/2", &NUM_PI_2},
    {"@pi/3", &NUM_PI_3},
    {"√(2π)", &NUM_SQRT_2PI},
    {"log(√(2π))", &NUM_LOG_SQRT_2PI},
    {"1/sqrt(2*pi)", &NUM_INV_SQRT_2PI},
    {"2pi", &NUM_2PI},
    {"sqrt3/2", &NUM_SQRT3_OVER_TWO},
    {"3/2", &NUM_ONE_AND_HALF},
    {"ln(2π)", &NUM_LN_2PI},
    {"sqrt_pi", &NUM_SQRT_PI},
    {"2/pi", &NUM_2_PI},
    {"gamma", &NUM_EULER_MASCHERONI},
    {"1/sqrt(2@pi)", &NUM_INV_SQRT_2PI},
    {"√3/2", &NUM_SQRT3_OVER_TWO},
    {"-2/sqrt(pi)", &NUM_NEG_TWO_OVER_SQRT_PI},
    {"√2/2", &NUM_SQRT2_OVER_TWO},
    {"2/sqrt(@pi)", &NUM_2_SQRTPI},
    {"(2π)³", &NUM_2PI_CUBED},
    {"2/π", &NUM_2_PI},
    {"@phi", &NUM_PHI},
    {"ln2", &NUM_LN2},
    {"2/sqrt_pi", &NUM_2_SQRTPI},
    {"ln(2pi)", &NUM_LN_2PI},
    {"-2/sqrt_pi", &NUM_NEG_TWO_OVER_SQRT_PI},
    {"ln(2)", &NUM_LN2},
    {"3@pi/4", &NUM_3PI_4},
    {"@pi", &NUM_PI},
    {"√(π/2)", &NUM_SQRT_PI_OVER_TWO},
    {"sqrt(2pi)", &NUM_SQRT_2PI},
    {"@gamma", &NUM_EULER_MASCHERONI},
    {"sqrt(1/2)", &NUM_SQRT_HALF},
    {"1/√π", &NUM_SQRT1ONPI},
    {"ln(2@pi)", &NUM_LN_2PI},
    {"1/10", &NUM_ONE_TENTH},
    {"log(sqrt_2pi)", &NUM_LOG_SQRT_2PI},
    {"3pi/4", &NUM_3PI_4},
    {"invln2", &NUM_INVLN2},
    {"sqrt_2pi", &NUM_SQRT_2PI},
    {"sqrt(2*pi)", &NUM_SQRT_2PI},
    {"sqrt(pi/2)", &NUM_SQRT_PI_OVER_TWO},
    {"2@pi", &NUM_2PI},
    {"sqrt(2)", &NUM_SQRT2},
    {"sqrt(pi)", &NUM_SQRT_PI},
    {"2/√π", &NUM_2_SQRTPI},
    {"ln(10)", &NUM_LN10},
    {"1/sqrt_2pi", &NUM_INV_SQRT_2PI},
    {"sqrt(3)", &NUM_SQRT3},
    {"log(sqrt(2pi))", &NUM_LOG_SQRT_2PI},
    {"1/3", &NUM_ONE_THIRD},
    {"1/2", &NUM_HALF},
    {"1/4", &NUM_QUARTER},
    {"1/6", &NUM_ONE_SIXTH},
    {"1/8", &NUM_ONE_EIGHTH},
    {"sqrt2", &NUM_SQRT2},
    {"sqrt3", &NUM_SQRT3},
    {"pi/4", &NUM_PI_4},
    {"pi/6", &NUM_PI_6},
    {"pi/2", &NUM_PI_2},
    {"pi/3", &NUM_PI_3},
    {"sqrt_half", &NUM_SQRT_HALF},
    {"1/sqrt(2pi)", &NUM_INV_SQRT_2PI},
    {"φ", &NUM_PHI},
    {"π", &NUM_PI},
    {"γ", &NUM_EULER_MASCHERONI},
    {"√(1/2)", &NUM_SQRT_HALF},
    {"G", &NUM_CATALAN},
    {"catalan", &NUM_CATALAN},
    {"ζ(3)", &NUM_APERY},
    {"apery", &NUM_APERY},
    {"speed_of_light", &NUM_SPEED_OF_LIGHT},
    {"elementary_charge", &NUM_ELEMENTARY_CHARGE},
    {"planck", &NUM_PLANCK},
    {"boltzmann", &NUM_BOLTZMANN},
    {"avogadro", &NUM_AVOGADRO},
    {"standard_gravity", &NUM_STANDARD_GRAVITY},
    {"astronomical_unit", &NUM_ASTRONOMICAL_UNIT},
    {"julian_year", &NUM_JULIAN_YEAR},
};

static bool same_handle(number_t a, number_t b)
{
    return !memcmp(&a, &b, sizeof(a));
}

static void value_as_mpfr(mpfr_ptr out, number_t value)
{
    numf_view_t view;
    require(numf_borrow(num_payload(&value), &view), "finite view");
    mpz_t integer;
    mpz_init(integer);
    mpz_import(integer, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
    if (view.negative)
        mpz_neg(integer, integer);
    mpfr_set_z_2exp(out, integer, view.scale, MPFR_RNDN);
    mpz_clear(integer);
}

static void aliases_and_lifetime(void)
{
    context = "cold lifetime";
    require(!num_is_immortal((number_t){0}) && !num_is_immortal(num_new()), "ordinary values are unnamed");
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        context = cases[i].name;
        number_t original = *cases[i].value;
        allocation_requests = 0;
        fail_at = 0;
        number_t first = num_clone(original), second = num_clone(first);
        require(num_is_immortal(original) && same_handle(first, original) && same_handle(second, original),
                "clone aliases permanent identity");
        num_destroy(&first);
        num_destroy(&second);
        require(!allocation_requests && !num_is_valid(first) && !num_is_valid(second),
                "clone and destruction allocate nothing");
        fail_at = SIZE_MAX;
        require(same_handle(original, *cases[i].value), "global survives local destruction");
        const char *name = num_constant_name(original);
        number_t found = {0};
        require(name && num_constant_value(name, &found) && same_handle(found, original), "canonical name round trip");
        require(num_set_prec_bits(&found, 192) == -1 && same_handle(found, original), "precision mutation rejected");
    }
    context = "constant aliases";
    for (size_t i = 0; i < sizeof(aliases) / sizeof(*aliases); ++i) {
        number_t found = {0};
        require(num_constant_value(aliases[i].name, &found) && same_handle(found, *aliases[i].value),
                aliases[i].name);
    }
    const char *invalid[] = {"", "not_a_constant", "pi ", "PI", "pi/0", "speed_of_light?"};
    number_t unchanged = num_create_from_long(17), saved = unchanged;
    for (size_t i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i)
        require(!num_constant_value(invalid[i], &unchanged) && same_handle(unchanged, saved), "unknown name preserves output");
    require(!num_constant_value(NULL, &unchanged) && !num_constant_value("pi", NULL), "NULL lookup rejected");
    num_destroy(&unchanged);
    require(num_is_immortal(num_pi()) && num_is_immortal(num_e()), "convenience functions share globals");
    number_t default_value = num_const_prec(NUM_PI, 0), decimal = num_const_prec_digits(NUM_E, 24);
    require(num_get_prec_bits(default_value) == num_get_default_prec_bits() &&
            num_get_prec_bits(decimal) == 80, "binary default and decimal snapshot budgets");
    num_destroy(&default_value);
    num_destroy(&decimal);
}

static void snapshots_and_precision(void)
{
    const size_t precisions[] = {1, 2, 16, 53, 64, 106, 128, 256, 512};
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        context = cases[i].name;
        for (size_t j = 0; j < sizeof(precisions) / sizeof(*precisions); ++j) {
            size_t p = precisions[j];
            require(!num_set_default_prec_bits(p), "set default");
            number_t snapshot = num_const_prec(*cases[i].value, p);
            require(num_is_valid(snapshot) && !num_is_immortal(snapshot), "owned materialisation");
            require(num_is_exact(snapshot) == !cases[i].floating, "exactness retained");
            if (cases[i].floating) {
                require(num_constant_name(snapshot) &&
                        !strcmp(num_constant_name(snapshot), num_constant_name(*cases[i].value)),
                        "floating snapshot retains its mathematical identity");
                require(num_get_prec_bits(*cases[i].value) == p && num_get_prec_bits(snapshot) == p,
                        "shared effective precision follows default");
                legacy_number_t reference = legacy_num_const_prec(*cases[i].reference, p + 192);
                string_t *text = fmt_string("{reference:0.#(*)}", FMT(reference));
                require(text != NULL, "independent reference rendering");
                mpfr_t actual, expected;
                mpfr_init2(actual, p);
                mpfr_init2(expected, p);
                require(!mpfr_set_str(expected, string_c_str(text), 10, MPFR_RNDN), "parse independent reference");
                value_as_mpfr(actual, snapshot);
                if (!mpfr_equal_p(actual, expected)) {
                    mpfr_fprintf(stderr, "%s at %zu bits: actual %.80Rg expected %.80Rg\n",
                                 cases[i].name, p, actual, expected);
                    require(false, "correctly rounded reference mismatch");
                }
                mpfr_clear(actual);
                mpfr_clear(expected);
                string_free(text);
                legacy_num_destroy(&reference);
            } else
                require(num_eq(snapshot, *cases[i].value), "exact snapshot equals shared value");
            require(!num_set_default_prec_bits(p + 37), "change default after snapshot");
            require(!cases[i].floating || num_get_prec_bits(snapshot) == p, "snapshot keeps selected precision");
            num_destroy(&snapshot);
        }
    }
    context = "precision reuse";
    num_set_default_prec_bits(53);
    number_t saved = num_const(NUM_PI);
    number_t precise = num_const_prec(NUM_PI, 256), raised = num_const_prec(NUM_PI, 16);
    require(!num_set_prec_bits(&raised, 256) && num_eq(raised, precise),
            "owned constant regenerates when precision rises");
    num_destroy(&raised);
    num_destroy(&precise);
    numf_view_t before, after;
    require(numf_borrow(num_payload(&NUM_PI), &before), "borrow before growth");
    uint64_t first_word = before.words[0];
    number_t grown = num_const_prec(NUM_PI, 2048);
    require(num_get_prec_bits(grown) == 2048 && before.words[0] == first_word, "old borrowed generation remains valid");
    num_set_default_prec_bits(16);
    require(numf_borrow(num_payload(&NUM_PI), &after) && after.precision == 16 &&
            num_get_prec_bits(NUM_PI) == 16 && num_get_prec_bits(saved) == 53,
            "precision decrease does not expose retained cache precision");
    number_t ordinary = num_create_from_string("1.25");
    require(num_constant_name(ordinary) == NULL, "ordinary floats have no constant name");
    num_destroy(&ordinary);
    num_destroy(&saved);
    num_destroy(&grown);
}

static void mixed_precision(void)
{
    context = "higher-precision participant";
    num_set_default_prec_bits(4096);
    number_t high = num_create_from_string("0.125");
    num_set_default_prec_bits(16);
    number_t sum = num_add(NUM_PI, high);
    number_t pi = num_const_prec(NUM_PI, 4096), expected = num_add(pi, high);
    require(num_get_prec_bits(sum) == 4096 && num_eq(sum, expected),
            "shared operand regenerates for higher-precision scalar arithmetic");
    num_destroy(&sum);
    num_destroy(&expected);
    number_t pair = num_create_from_parts(NUM_LN2, high);
    number_t third = num_create_from_frac(1, 3), result = num_mul(pair, third);
    number_t ln2 = num_const_prec(NUM_LN2, 4352), explicit_pair = num_create_from_parts(ln2, high);
    expected = num_mul(explicit_pair, third);
    require(!num_set_prec_bits(&expected, 4096), "round independent guarded component result");
    require(num_eq(result, expected), "named complex component regenerates before exact-fraction arithmetic");
    num_destroy(&high);
    num_destroy(&pi);
    num_destroy(&pair);
    num_destroy(&third);
    num_destroy(&result);
    num_destroy(&ln2);
    num_destroy(&explicit_pair);
    num_destroy(&expected);
}

static void exact_definitions(void)
{
    static const struct {const number_t *constant; const char *ratio;} definitions[] = {
        {&NUM_HALF, "1/2"},
        {&NUM_ONE_AND_HALF, "3/2"},
        {&NUM_ONE_THIRD, "1/3"},
        {&NUM_QUARTER, "1/4"},
        {&NUM_ONE_SIXTH, "1/6"},
        {&NUM_ONE_EIGHTH, "1/8"},
        {&NUM_ONE_TENTH, "1/10"},
        {&NUM_SPEED_OF_LIGHT, "299792458/1"},
        {&NUM_ELEMENTARY_CHARGE, "1602176634/10000000000000000000000000000"},
        {&NUM_PLANCK, "662607015/1000000000000000000000000000000000000000000"},
        {&NUM_BOLTZMANN, "1380649/100000000000000000000000000000"},
        {&NUM_AVOGADRO, "602214076000000000000000/1"},
        {&NUM_STANDARD_GRAVITY, "196133/20000"},
        {&NUM_ASTRONOMICAL_UNIT, "149597870700/1"},
        {&NUM_JULIAN_YEAR, "31557600/1"},
    };
    context = "exact definitions";
    for (size_t i = 0; i < sizeof(definitions) / sizeof(*definitions); ++i) {
        number_t expected = num_create_from_string(definitions[i].ratio);
        require(num_is_valid(expected) && num_is_exact(*definitions[i].constant) &&
                num_eq(expected, *definitions[i].constant), "exact physical/rational identity");
        require(num_is_integer(expected) == num_is_integer(*definitions[i].constant),
                "integer-valued physical definitions participate in the integer family");
        number_t sum = num_add(*definitions[i].constant, expected);
        number_t doubled = num_mul(expected, NUM_TWO);
        require(num_eq(sum, doubled), "exact constant arithmetic");
        num_destroy(&expected);
        num_destroy(&sum);
        num_destroy(&doubled);
    }
    number_t square = num_sqr(NUM_I);
    require(num_is_exact(NUM_I) && num_eq(square, NUM_NEG_ONE), "imaginary unit has exact components");
    num_destroy(&square);
    number_t gcd = num_gcd(NUM_SPEED_OF_LIGHT, NUM_TEN), two = num_create_from_long(2);
    require(num_eq(gcd, two), "integer-valued physical constant supports integer-only operations");
    num_destroy(&gcd);
    num_destroy(&two);
}

static void scopes_components_and_mutation(void)
{
    context = "scope and components";
    number_t escaped = {0}, component = {0};
    {
        NUM_SCOPE(scope);
        require(scope != NULL, "scope entry");
        num_scope_view_t before, after;
        num_scope_inspect(scope, &before);
        escaped = num_clone(NUM_PI);
        number_t half = num_clone(NUM_HALF), unit = num_clone(NUM_I);
        num_scope_inspect(scope, &after);
        require(before.owned_values == after.owned_values && before.record_blocks == after.record_blocks,
                "shared roots never enter scope ownership");
        number_t pair = num_create_from_parts(NUM_PI, NUM_HALF);
        require(num_is_valid(pair), "construct constant components");
        component = num_real_part(pair);
        require(num_is_immortal(component) && same_handle(component, NUM_PI), "component retains constant identity");
        num_destroy(&half);
        num_destroy(&unit);
        num_destroy(&pair);
    }
    require(same_handle(escaped, NUM_PI) && num_is_valid(component), "shared handles outlive scope");
    number_t alias = NUM_HALF;
    require(!num_set_long(&alias, 17) && num_to_double(alias) == 17.0 &&
            num_to_double(NUM_HALF) == .5, "exact setter replaces local alias");
    require(num_copy(&alias, &NUM_PI) && same_handle(alias, NUM_PI), "copy shares source identity");
    number_t ordinary = num_create_from_string("1.25");
    require(num_copy(&alias, &ordinary) && !num_is_immortal(alias) && num_eq(alias, ordinary),
            "copy into local constant alias leaves global untouched");
    string_t *name = string_new_with("pi");
    number_t found = {0};
    require(name && num_constant_value_text(name, &found) && same_handle(found, NUM_PI), "string name lookup");
    string_free(name);
    string_t *text = fmt_string("{value:0.0(12)}", FMT(value, NUM_PI));
    require(text && !strcmp(string_c_str(text), "3.141592653590"), "constant mask output");
    string_free(text);
    number_t scanned = NUM_PI;
    require(!fmt_scan("invalid", "{scanned}", SCAN(scanned)) && same_handle(scanned, NUM_PI),
            "failed scan preserves constant alias");
    require(fmt_scan("0.125", "{scanned}", SCAN(scanned)) && !num_is_immortal(scanned) &&
            num_to_double(scanned) == .125, "successful scan replaces only the local alias");
    num_destroy(&scanned);
    num_destroy(&alias);
    num_destroy(&ordinary);
    num_destroy(&escaped);
    num_destroy(&component);
}

static void allocation_failures(void)
{
    context = "allocation failure";
    num_set_default_prec_bits(128);
    const number_t constants[] = {NUM_PI, NUM_HALF, NUM_I, NUM_PLANCK};
    for (size_t i = 0; i < sizeof(constants) / sizeof(*constants); ++i) {
        bool succeeded = false;
        for (size_t fault = 0; fault < 128 && !succeeded; ++fault) {
            allocation_requests = 0;
            fail_at = fault;
            number_t snapshot = num_const_prec(constants[i], 128);
            fail_at = SIZE_MAX;
            succeeded = num_is_valid(snapshot);
            require(same_handle(constants[i], num_clone(constants[i])), "failure preserves immortal identity");
            if (succeeded)
                require(!num_is_immortal(snapshot), "successful retry owns independent snapshot");
            num_destroy(&snapshot);
        }
        require(succeeded, "all snapshot allocation points terminate in success");
    }
    allocation_requests = 0;
    fail_at = 0;
    number_t failed = num_const_prec(NUM_LN10, 8192);
    fail_at = SIZE_MAX;
    require(!num_is_valid(failed) && num_is_immortal(NUM_LN10), "failed cache growth preserves named descriptor");
}

typedef struct {size_t bits; bool ok;} thread_case_t;

static void *cache_reader(void *data)
{
    thread_case_t *row = data;
    row->ok = true;
    for (size_t i = 0; i < 12; ++i) {
        number_t snapshot = num_const_prec(NUM_PHI, row->bits + i * 17);
        row->ok = row->ok && num_is_valid(snapshot) && !num_is_immortal(snapshot) &&
                  num_get_prec_bits(snapshot) == row->bits + i * 17;
        num_destroy(&snapshot);
    }
    return NULL;
}

static void concurrent_cache_growth(void)
{
    context = "concurrent cache readers";
    pthread_t threads[4];
    thread_case_t rows[4] = {{600, false}, {760, false}, {920, false}, {1080, false}};
    for (size_t i = 0; i < 4; ++i)
        require(!pthread_create(threads + i, NULL, cache_reader, rows + i), "create cache reader");
    for (size_t i = 0; i < 4; ++i)
        require(!pthread_join(threads[i], NULL) && rows[i].ok, "immutable cache survives concurrent growth");
}

static void *workspace_root(void *context)
{
    size_t precision = *(const size_t *)context;
    numf_t *value = numf_constant_work(NUMF_CONST_SQRT2, precision);
    if (!value || !numf_escape(&value)) {
        numf_free(value);
        return NULL;
    }
    return value;
}

static void *overwrite_workspace(void *context)
{
    for (uint64_t word = 1; word <= 1000; ++word) {
        numf_t *value = numf_from_words(&word, 1, 0, true, 128);
        if (!value)
            return NULL;
        numf_free(value);
    }
    return context;
}

static void workspace_cache_lifetime(void)
{
    context = "cache publication and escaped results survive automatic workspace reuse";
    const size_t precisions[] = {65, 256, 1024};
    for (size_t i = 0; i < sizeof(precisions) / sizeof(*precisions); ++i) {
        size_t precision = precisions[i];
        numf_t *escaped = numf_workspace_run(workspace_root, &precision);
        require(escaped != NULL, "create named root inside workspace");
        require(numf_workspace_run(overwrite_workspace, &precision) == &precision, "reuse expired workspace storage");
        number_t snapshot = num_const_prec(NUM_SQRT2, precision);
        require(num_is_valid(snapshot), "read persistent cached generation after workspace reuse");
        mpfr_t actual, expected;
        mpfr_init2(actual, precision);
        mpfr_init2(expected, precision);
        mpfr_set_ui(expected, 2, MPFR_RNDN);
        mpfr_sqrt(expected, expected, MPFR_RNDN);
        value_as_mpfr(actual, snapshot);
        require(mpfr_equal_p(actual, expected), "cached root remains correctly rounded");
        /* This unregistered handle is a read-only view; escaped retains the sole release obligation. */
        value_as_mpfr(actual, num_wrap(escaped, &number_numf_backend));
        require(mpfr_equal_p(actual, expected), "escaped result owns independent persistent digits");
        mpfr_clear(actual);
        mpfr_clear(expected);
        num_destroy(&snapshot);
        numf_free(escaped);
    }
}

static void named_root_branches(void)
{
    context = "named negative roots retain principal complex promotion";
    const number_t values[] = {NUM_NEG_PI_2, NUM_NEG_INV_E, NUM_NEG_TWO_OVER_SQRT_PI};
    const size_t precisions[] = {1, 24, 53, 65, 106, 128, 256};
    size_t previous_precision = num_get_default_prec_bits();
    for (size_t i = 0; i < sizeof(precisions) / sizeof(*precisions); ++i) {
        size_t precision = precisions[i];
        require(!num_set_default_prec_bits(precision), "set root precision");
        for (size_t j = 0; j < sizeof(values) / sizeof(*values); ++j) {
            number_t snapshot = num_const_prec(values[j], precision);
            require(num_is_valid(snapshot), "create named negative snapshot");
            const number_t inputs[] = {values[j], snapshot};
            for (size_t k = 0; k < sizeof(inputs) / sizeof(*inputs); ++k) {
                numf_view_t view;
                require(numf_borrow(num_payload(inputs + k), &view), "borrow exact source generation");
                mpfr_t source, expected, actual;
                mpfr_init2(source, view.count * 64);
                mpfr_init2(expected, precision);
                mpfr_init2(actual, precision);
                value_as_mpfr(source, inputs[k]);
                mpfr_neg(source, source, MPFR_RNDN);
                mpfr_sqrt(expected, source, MPFR_RNDN);
                number_t root = num_sqrt(inputs[k]);
                require(num_is_valid(root), "negative named root has a complex result");
                number_t real = num_real_part(root), imaginary = num_imag_part(root);
                require(num_is_valid(real) && num_is_valid(imaginary) && !num_sign(real),
                        "principal root has a zero real component");
                value_as_mpfr(actual, imaginary);
                if (!mpfr_equal_p(actual, expected))
                    mpfr_fprintf(stderr, "Named root p=%zu value=%zu snapshot=%zu source_bits=%zu: "
                                         "actual %.90Rg expected %.90Rg\n", precision, j, k, view.count * 64,
                                 actual, expected);
                require(mpfr_equal_p(actual, expected), "principal imaginary root matches independent rounding");
                num_destroy(&real);
                num_destroy(&imaginary);
                num_destroy(&root);
                mpfr_clears(source, expected, actual, (mpfr_ptr)0);
            }
            num_destroy(&snapshot);
        }
    }
    require(!num_set_default_prec_bits(previous_precision), "restore root precision");
}

int main(int argc, char **argv)
{
    const char *selected = argc > 1 ? argv[1] : NULL;
    if (!selected || !strcmp(selected, "workspace"))
        workspace_cache_lifetime();
    if (!selected || !strcmp(selected, "lifetime"))
        aliases_and_lifetime();
    if (!selected || !strcmp(selected, "mixed"))
        mixed_precision();
    if (!selected || !strcmp(selected, "values"))
        snapshots_and_precision();
    if (!selected || !strcmp(selected, "exact"))
        exact_definitions();
    if (!selected || !strcmp(selected, "scopes"))
        scopes_components_and_mutation();
    if (!selected || !strcmp(selected, "failures"))
        allocation_failures();
    if (!selected || !strcmp(selected, "threads"))
        concurrent_cache_growth();
    if (!selected || !strcmp(selected, "roots"))
        named_root_branches();
    printf("PASS immortal constants: %zu assertions\n", assertions);
    return 0;
}
