/**
 * @file test_complex_density.c
 * @brief Original-source complex beta-density branch, endpoint and precision checks.
 *
 * Persistent rational and ordinary Cartesian fixtures cover non-real shapes, cut banks, conjugacy,
 * removable endpoints and tiny complementary distances. Independent widened MPC references check
 * both operations under every host rounding direction. Temporary source scopes expire before result
 * inspection; source preservation and stored budgets are ordinary correctness checks, not memory tests.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <sqlite3.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "beta_density_reference.h"

static unsigned selected;
static size_t assertions, precision;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex density case=%u p=%zu assertion=%zu errno=%d: %s\n",
                selected, precision, assertions, errno, message);
        abort();
    }
}

static number2_t argument(const char *real_text, const char *imaginary_text)
{
    number2_t real = num2_create_from_string(real_text), imaginary = num2_create_from_string(imaginary_text);
    if (getenv("NUMBER2_COMPLEX_STORED_DYADIC")) {
        mpfr_t stored;
        mpfr_init2(stored, num2_get_default_prec_bits());
        number2_t *parts[] = {&real, &imaginary};
        for (unsigned index = 0; index < 2; ++index) {
            require(test_num2_snapshot_to_mpfr(*parts[index], stored), "independent stored dyadic capture");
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

static bool capture(number2_t source, mpc_ptr output)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    bool ok = test_num2_snapshot_to_mpfr(real, mpc_realref(output)) &&
              test_num2_snapshot_to_mpfr(imaginary, mpc_imagref(output));
    num2_destroy(&real); num2_destroy(&imaginary);
    return ok;
}

static void check(sqlite3_stmt *row)
{
    selected = (unsigned)sqlite3_column_int(row, 0);
    int domain = sqlite3_column_int(row, 7);
    require(!num2_set_default_prec_bits(precision), "selected source budget");
    number2_t sources[3], originals[3];
    for (unsigned index = 0; index < 3; ++index) {
        sources[index] = argument((const char *)sqlite3_column_text(row, 1 + 2 * index),
                                   (const char *)sqlite3_column_text(row, 2 + 2 * index));
        originals[index] = num2_clone(sources[index]);
        require(num2_is_valid(sources[index]) && num2_is_valid(originals[index]), "complete original fixture");
    }
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, precision); mpc_init2(confirmed, precision); mpc_init2(actual, precision);
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
        bool singular = domain == 1 || (domain == 2 && logarithmic);
        if (!singular)
            require(test_beta_density_complex_reference(sources, logarithmic, 160, expected) &&
                    test_beta_density_complex_reference(sources, logarithmic, 256, confirmed) &&
                    !mpc_cmp(expected, confirmed), "independently widened original-input agreement");
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "select host direction");
            num2_scope_t *scope = num2_scope_enter();
            require(scope != NULL, "temporary original-source scope");
            number2_t owners[] = {num2_clone(sources[0]), num2_clone(sources[1]), num2_clone(sources[2])};
            errno = 0;
            number2_t result = logarithmic ? num2_logbeta_pdf(owners[0], owners[1], owners[2]) :
                                              num2_beta_pdf(owners[0], owners[1], owners[2]);
            if (singular) require(!num2_is_valid(result) && errno == EDOM, "non-removable singularity reports EDOM");
            else {
                require(num2_is_valid(result), "finite native complex density");
                result = num2_scope_detach(result);
            }
            num2_scope_leave(&scope);
            if (!singular) {
                require(capture(result, actual) && num2_get_effective_prec_bits(result) == precision,
                        "independent result survives original scope with its budget");
                if (mpc_cmp(actual, expected))
                    mpfr_fprintf(stderr, "log=%u expected=(%.40Rg,%.40Rg) actual=(%.40Rg,%.40Rg)\n",
                                 logarithmic, mpc_realref(expected), mpc_imagref(expected),
                                 mpc_realref(actual), mpc_imagref(actual));
                require(!mpc_cmp(actual, expected), "independent nearest-even final components");
            }
            num2_destroy(&result);
            for (unsigned index = 0; index < 3; ++index)
                require(num2_eq(sources[index], originals[index]), "original operand unchanged");
            require(fegetround() == modes[mode] && num2_get_default_prec_bits() == precision,
                    "calling host mode and default unchanged");
        }
    }
    require(!fesetround(original_mode), "restore calling direction");
    for (unsigned index = 0; index < 3; ++index) {
        num2_destroy(sources + index); num2_destroy(originals + index);
    }
    mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
    printf("PASS complex density case=%u p=%zu\n", selected, precision);
    fflush(stdout);
}

static void precision_controls(void)
{
    size_t saved = precision;
    precision = 128;
    NUM2_SCOPE(scope);
    require(scope && !num2_set_default_prec_bits(53), "mixed-budget coordinate setup");
    number2_t sources[3] = {argument("0.5", "0.125")};
    require(!num2_set_default_prec_bits(106), "independent first shape budget");
    sources[1] = argument("1.0", "0.5");
    require(!num2_set_default_prec_bits(128), "independent second shape budget");
    sources[2] = argument("0.75", "-0.25");
    require(!num2_set_default_prec_bits(256), "change only the calling default");
    mpc_t expected, actual;
    mpc_init2(expected, 128); mpc_init2(actual, 128);
    for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
        require(test_beta_density_complex_reference(sources, logarithmic, 160, expected),
                "mixed-budget independent reference");
        number2_t result = logarithmic ? num2_logbeta_pdf(sources[0], sources[1], sources[2]) :
                                          num2_beta_pdf(sources[0], sources[1], sources[2]);
        require(num2_is_valid(result) && capture(result, actual) && !mpc_cmp(expected, actual) &&
                num2_get_prec_bits(result) == 128, "greatest stored operand budget controls the result");
        require(num2_get_prec_bits(sources[0]) == 53 && num2_get_prec_bits(sources[1]) == 106 &&
                num2_get_prec_bits(sources[2]) == 128 && num2_get_default_prec_bits() == 256,
                "original budgets and changed default remain independent");
        num2_destroy(&result);
    }
    mpc_clear(expected); mpc_clear(actual);
    precision = saved;
}

int main(void)
{
    size_t previous = num2_get_default_prec_bits();
    const char *bits = getenv("NUMBER2_COMPLEX_DENSITY_PRECISION"), *selection = getenv("NUMBER2_COMPLEX_DENSITY_CASE");
    precision = bits ? strtoul(bits, NULL, 10) : 53;
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT * FROM complex_density_case WHERE ?1=0 OR id=?1 ORDER BY id",
                              -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int(rows, 1, selection ? atoi(selection) : 0) == SQLITE_OK,
            "persistent complex-density inventory");
    int status;
    unsigned count = 0;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) { ++count; check(rows); }
    require(status == SQLITE_DONE && count, "complete selected inventory");
    sqlite3_finalize(rows); sqlite3_close(database);
    if (!selection) precision_controls();
    require(!num2_set_default_prec_bits(previous), "restore original default");
    printf("PASS complex densities: %u fixtures, %zu assertions p=%zu\n", count, assertions, precision);
    return 0;
}
