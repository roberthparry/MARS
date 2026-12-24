/**
 * @file test_hurwitz_inverse.c
 * @brief Ordinary original-input accuracy and ownership checks for native inverse Hurwitz branches.
 *
 * Persistent fixtures compare native final results with independently widened established inverses.
 * Sources, host rounding and default precision remain unchanged. This ordinary suite neither wraps
 * allocations nor invokes memory tools, and the candidate's forward round trip is not its reference.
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
#include "hurwitz_reference.h"

static unsigned selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL inverse Hurwitz case=%u assertion=%u errno=%d: %s\n",
                   selected, assertions, errno, message);
        exit(1);
    }
}

static number2_t fixture(const char *text, bool cartesian)
{
    number2_t value = !strcmp(text, "@pi") ? num2_clone(NUM2_PI) :
        !strcmp(text, "-@pi") ? num2_neg(NUM2_PI) : num2_create_from_string(text);
    if (!cartesian) return value;
    number2_t result = num2_create_from_parts(value, NUM2_ZERO);
    num2_destroy(&value);
    return result;
}

static number2_t derivative_inverse(number2_t target, number2_t parameter)
{
    (void)parameter;
    return num2_zetapinv(target);
}

static number2_t (*const inverse_functions[])(number2_t, number2_t) = {
    [0] = num2_invzetah_s,
    [1] = num2_invzetah_a,
    [2] = derivative_inverse,
};

static void mixed_precision(void)
{
    selected = 1000;
    require(!num2_set_default_prec_bits(53), "short stored target precision");
    number2_t target = num2_create_from_string("0.75");
    require(!num2_set_default_prec_bits(128), "wider stored parameter precision");
    number2_t parameter = num2_create_from_string("1.5");
    require(!num2_set_default_prec_bits(512), "unrelated larger default precision");
    number2_t parameters[] = {NUM2_TWO, parameter};
    number2_t values[] = {num2_invzetah_a(target, NUM2_TWO), num2_invzetah_s(target, parameter)};
    const size_t budgets[] = {53, 128};
    for (unsigned k = 0; k < 2; ++k) {
        mpfr_t expected, wider, imaginary, actual;
        mpfr_inits2(budgets[k], expected, wider, imaginary, actual, (mpfr_ptr)0);
        require(num2_is_valid(values[k]) && num2_get_prec_bits(values[k]) == budgets[k],
            "stored operands select result precision without default promotion");
        require(test_hurwitz_inverse_reference(target, parameters[k], k == 0, budgets[k] + 512, expected, imaginary) &&
            test_hurwitz_inverse_reference(target, parameters[k], k == 0, budgets[k] + 1024, wider, imaginary) &&
            mpfr_equal_p(expected, wider) && test_num2_real_to_mpfr(values[k], actual) && mpfr_equal_p(actual, expected),
            "mixed-precision result matches two independent wider references");
        mpfr_clears(expected, wider, imaginary, actual, (mpfr_ptr)0);
        num2_destroy(values + k);
    }
    require(num2_get_prec_bits(target) == 53 && num2_get_prec_bits(parameter) == 128 &&
        num2_get_default_prec_bits() == 512, "mixed stored sources and unrelated default remain unchanged");
    num2_destroy(&target); num2_destroy(&parameter);
}

/* Run persistent ordinary cases serially and restore all process state before returning. */
int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(database, "SELECT id,bits,target,parameter,shift_root,cartesian,domain_error "
            "FROM hurwitz_inverse_case UNION ALL SELECT id+10000,bits,target,'1',2,cartesian,domain_error "
            "FROM zeta_derivative_inverse_case ORDER BY 1", -1, &query, NULL) == SQLITE_OK, "persistent fixtures");
    size_t saved = num2_get_default_prec_bits(), old_saved = num_get_default_prec_bits();
    int host_mode = fegetround(), row;
    while ((row = sqlite3_step(query)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(query, 0);
        const char *only = getenv("NUMBER2_HURWITZ_INVERSE_CASE");
        if (only && selected != strtoul(only, NULL, 10)) continue;
        size_t bits = (size_t)sqlite3_column_int(query, 1);
        unsigned branch = (unsigned)sqlite3_column_int(query, 4);
        bool cartesian = sqlite3_column_int(query, 5);
        bool invalid = sqlite3_column_int(query, 6);
        require(!num2_set_default_prec_bits(bits), "source precision");
        number2_t target = fixture((const char *)sqlite3_column_text(query, 2), cartesian);
        number2_t parameter = fixture((const char *)sqlite3_column_text(query, 3), cartesian);
        number2_t before_target = num2_clone(target), before_parameter = num2_clone(parameter);
        require(num2_is_valid(target) && num2_is_valid(parameter), "live original inputs");
        if (invalid) {
            errno = 0;
            number2_t result = inverse_functions[branch](target, parameter);
            require(!num2_is_valid(result) && errno == EDOM, "finite branch domain rejection");
            num2_destroy(&result);
        } else {
            mpfr_t expected, wider, actual, zero;
            mpfr_inits2(bits, expected, wider, actual, zero, (mpfr_ptr)0);
            require(test_hurwitz_inverse_reference(target, parameter, branch, bits + 512, expected, zero) &&
                test_hurwitz_inverse_reference(target, parameter, branch, bits + 1024, wider, zero) &&
                mpfr_equal_p(expected, wider),
                "two independently widened final reference roundings");
            static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
            for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                require(!fesetround(modes[mode]), "host mode");
                number2_t result = inverse_functions[branch](target, parameter);
                require(num2_is_valid(result), "native inverse owner");
                number2_t real = num2_real_part(result), imaginary = num2_imag_part(result);
                require(test_num2_real_to_mpfr(real, actual), "complete native component");
                if (!mpfr_equal_p(actual, expected))
                    mpfr_fprintf(stderr, "native=%.60Rg expected=%.60Rg\n", actual, expected);
                require(mpfr_equal_p(actual, expected), "independent reference equality");
                if (branch == 0 && num2_eq(parameter, NUM2_ONE)) {
                    number2_t canonical = num2_zetainv(target);
                    number2_t canonical_real = num2_real_part(canonical);
                    require(num2_is_valid(canonical) && test_num2_real_to_mpfr(canonical_real, actual) &&
                        mpfr_equal_p(actual, expected), "canonical real inverse shares the independently checked engine");
                    num2_destroy(&canonical_real); num2_destroy(&canonical);
                }
                require(num2_get_prec_bits(real) == bits && num2_is_zero(imaginary), "physical precision and real root");
                if (cartesian) require(num2_get_prec_bits(imaginary) == bits, "stored Cartesian coordinate precision");
                require(fegetround() == modes[mode] && num2_get_default_prec_bits() == bits, "process state unchanged");
                require(num2_eq(target, before_target) && num2_eq(parameter, before_parameter), "sources unchanged");
                num2_destroy(&real); num2_destroy(&imaginary); num2_destroy(&result);
            }
            require(!fesetround(host_mode), "restore host mode");
            mpfr_clears(expected, wider, actual, zero, (mpfr_ptr)0);
        }
        num2_destroy(&target); num2_destroy(&parameter); num2_destroy(&before_target); num2_destroy(&before_parameter);
        printf("Passed inverse Hurwitz case=%u\n", selected);
    }
    require(row == SQLITE_DONE, "complete fixture read");
    sqlite3_finalize(query); sqlite3_close(database);
    const char *only = getenv("NUMBER2_HURWITZ_INVERSE_CASE");
    if (!only || strtoul(only, NULL, 10) == 1000) mixed_precision();
    require(!num2_set_default_prec_bits(saved) && !num_set_default_prec_bits(old_saved) && !fesetround(host_mode),
        "restore defaults and host rounding");
    printf("Inverse Hurwitz: %u ordinary assertions passed\n", assertions);
    return 0;
}
