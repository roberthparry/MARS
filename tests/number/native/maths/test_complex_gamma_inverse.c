/**
 * @file test_complex_gamma_inverse.c
 * @brief Persistent original-target checks for native complex Gamma, log-Gamma and factorial inverses.
 *
 * Two independently widened Number inverses establish final Cartesian roundings. An independent MPC
 * Gamma composition checks the original-target forward residual. Exact and captured targets exercise
 * all host rounding directions, independent source/default budgets and ordinary source-scope escape.
 * Identical exact targets share their already independently checked oracle digits within one fixture;
 * native calls, source storage, host directions and scope checks still run for each representation.
 * Reference numerical libraries and the SQL catalogue belong only to this sequential test executable.
 */
#include <errno.h>
#include <fenv.h>
#include <mpc.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string.h>

#include "number-t.h"
#include "number2-t.h"
#include "test_numeric_reference.h"
#include "gamma_complex_reference.h"
#include "polygamma_complex_reference.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

static const struct {
    const char *name;
    number2_t (*function)(number2_t);
    number_t (*reference)(number_t);
} operations[] = {
    [0] = {"gammainv",     num2_gammainv,     num_gammainv},
    [1] = {"lgammainv",    num2_lgammainv,    num_lgammainv},
    [2] = {"factorialinv", num2_factorialinv, num_factorialinv},
    [3] = {"gammainv_m1", num2_gammainv_m1, num_gammainv_m1},
    [4] = {"lgammainv_m1", num2_lgammainv_m1, num_lgammainv_m1},
    [5] = {"digammainv", num2_digammainv, num_digammainv},
    [6] = {"trigammainv", num2_trigammainv, num_trigammainv},
    [7] = {"tetragammainv", num2_tetragammainv, num_tetragammainv},
};

static unsigned selected, operation, representation;
static size_t precision, assertions, runs, range_checks;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex Gamma inverse id=%u op=%u stored=%u p=%zu: %s (errno=%d)\n",
                selected, operation, representation, precision, message, errno);
        exit(1);
    }
}

static int reference_e(mpfr_ptr output, mpfr_rnd_t rounding)
{
    mpfr_set_ui(output, 1, rounding);
    return mpfr_exp(output, output, rounding);
}

/* Only the three explicit named fixtures enter this bounded test-only constant catalogue. */
static bool reference_component(number2_t source, mpfr_ptr output)
{
    const char *name = num2_constant_name(source);
    if (!name || num2_is_exact(source)) return test_num2_real_to_mpfr(source, output);
    static const struct {
        const char *name;
        int (*evaluate)(mpfr_ptr, mpfr_rnd_t);
    } constants[] = {{"π", mpfr_const_pi}, {"e", reference_e}, {"ln(2)", mpfr_const_log2}};
    for (size_t index = 0; index < sizeof constants / sizeof *constants; ++index)
        if (!strcmp(name, constants[index].name)) {
            constants[index].evaluate(output, MPFR_RNDN);
            return true;
        }
    fprintf(stderr, "Unsupported independent named target: %s\n", name);
    errno = EINVAL;
    return false;
}

static bool exported(number2_t source, mpc_ptr output)
{
    number2_t a = num2_real_part(source), b = num2_imag_part(source);
    bool ok = reference_component(a, mpc_realref(output)) && reference_component(b, mpc_imagref(output));
    num2_destroy(&a); num2_destroy(&b);
    return ok;
}

/* Reuse expected digits only when both stored representations denote the identical exact target. */
static bool identical_target(number2_t left, number2_t right)
{
    number2_t a[] = {num2_real_part(left), num2_imag_part(left)};
    number2_t b[] = {num2_real_part(right), num2_imag_part(right)};
    mpq_t first, second;
    mpq_inits(first, second, NULL);
    bool same = true;
    for (unsigned part = 0; part < 2; ++part) {
        bool fixed_a = num2_is_exact(a[part]) || !num2_constant_name(a[part]);
        bool fixed_b = num2_is_exact(b[part]) || !num2_constant_name(b[part]);
        same = same && fixed_a && fixed_b && test_num2_to_q(a[part], first) && test_num2_to_q(b[part], second) &&
            mpq_equal(first, second);
        num2_destroy(a + part); num2_destroy(b + part);
    }
    mpq_clears(first, second, NULL);
    return same;
}

/* Explicit named operands use the public perfect hash; ordinary literals keep their existing parser. */
static number2_t original_operand(const char *text)
{
    number2_t result = {0};
    if (text && text[0] == '@') return num2_constant_value(text + 1, &result) ? result : (number2_t){0};
    return num2_create_from_string(text);
}

/* Widen original exact or stored coordinates afresh; never solve from an already shortened target. */
static void reference(number2_t source, size_t extra, mpc_ptr result)
{
    mpc_t wide;
    mpc_init2(wide, precision + extra);
    require(exported(source, wide), "independent original-source capture");
    NUM_SCOPE(scope);
    number_t input = bench_number_from_mpc(wide, precision + extra);
    number_t root = operations[operation].reference(input);
    require(num_is_finite(root) && bench_number_to_mpc(root, result), "independent widened inverse");
    mpc_clear(wide);
}

static void forward_residual(number2_t source, number2_t root)
{
    require(num2_is_valid(root), "native inverse converges before independent forward check");
    mpc_t target, value;
    mpc_init2(target, precision + 128); mpc_init2(value, precision + 128);
    number2_t point = operation == 2 ? num2_add(root, NUM2_ONE) : num2_clone(root);
    bool evaluated = operation >= 5 ? test_polygamma_complex_reference(point, operation - 5, 256, value) :
        test_gamma_complex_reference(point, operation == 1 || operation == 4, 256, value);
    require(exported(source, target) && evaluated,
            "independent original-target forward composition");
    num2_destroy(&point);
    mpc_sub(value, value, target, MPC_RNDNN);
    mpfr_t distance, scale;
    mpfr_inits2(precision + 128, distance, scale, (mpfr_ptr)0);
    mpc_abs(distance, value, MPFR_RNDU); mpc_abs(scale, target, MPFR_RNDU);
    if (mpfr_cmp_ui(scale, 1) < 0) mpfr_set_ui(scale, 1, MPFR_RNDN);
    mpfr_mul_2si(scale, scale, 16 - (long)precision, MPFR_RNDU);
    require(mpfr_lessequal_p(distance, scale), "independent forward residual bound");
    mpfr_clears(distance, scale, (mpfr_ptr)0); mpc_clear(target); mpc_clear(value);
}

static void check(sqlite3_stmt *row)
{
    selected = (unsigned)sqlite3_column_int(row, 0);
    const char *real = (const char *)sqlite3_column_text(row, 1);
    const char *imaginary = (const char *)sqlite3_column_text(row, 2);
    unsigned range_mask = (unsigned)sqlite3_column_int(row, 3);
    unsigned exhausted_mask = (unsigned)sqlite3_column_int(row, 4);
    unsigned operation_mask = (unsigned)sqlite3_column_int(row, 5);
    NUM2_SCOPE(scope);
    require(!num2_set_default_prec_bits(precision), "fixture default precision");
    number2_t exact = num2_create_from_parts(original_operand(real), original_operand(imaginary));
    require(num2_is_valid(exact) && !num2_is_real(exact), "persistent non-real original target");
    mpc_t captured, expected, confirmed, actual;
    mpc_init2(captured, precision); mpc_init2(expected, precision);
    mpc_init2(confirmed, precision); mpc_init2(actual, precision);
    number2_t components[] = {num2_real_part(exact), num2_imag_part(exact)};
    require(test_num2_snapshot_to_mpfr(components[0], mpc_realref(captured)) &&
            test_num2_snapshot_to_mpfr(components[1], mpc_imagref(captured)), "original stored-target observation");
    num2_destroy(components); num2_destroy(components + 1);
    number2_t stored = num2_create_from_parts(test_num2_from_mpfr(mpc_realref(captured)),
        test_num2_from_mpfr(mpc_imagref(captured)));
    bool same_target = identical_target(exact, stored);
    mpc_t checked[sizeof operations / sizeof *operations];
    bool available[sizeof operations / sizeof *operations] = {false};
    for (unsigned index = 0; index < sizeof operations / sizeof *operations; ++index)
        mpc_init2(checked[index], precision);
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    const char *family = getenv("NUMBER2_GAMMA_INVERSE_OPERATION");
    for (representation = 0; representation < 2; ++representation) {
        number2_t input = representation ? stored : exact;
        number2_t copy = num2_clone(input);
        for (operation = 0; operation < sizeof operations / sizeof *operations; ++operation) {
            if (family && operation != (unsigned)strtoul(family, NULL, 10)) continue;
            if (!(operation_mask & (1u << operation))) continue;
            if ((range_mask | exhausted_mask) & (1u << operation)) {
                for (unsigned mode = 0; mode < sizeof modes / sizeof *modes; ++mode) {
                    require(!num2_set_default_prec_bits(precision) && !fesetround(modes[mode]), "range-check setup");
                    errno = 0;
                    number2_t answer = operations[operation].function(input);
                    int expected_error = range_mask & (1u << operation) ? EOVERFLOW : ERANGE;
                    require(!num2_is_valid(answer) && errno == expected_error, "inverse range boundary reports its error");
                    require(num2_eq(input, copy) && num2_get_default_prec_bits() == precision &&
                            fegetround() == modes[mode], "range rejection preserves source and environment");
                    ++range_checks;
                }
                continue;
            }
            require(!num2_set_default_prec_bits(precision) && !fesetround(FE_TONEAREST), "reference setup");
            if (same_target && available[operation]) {
                mpc_set(expected, checked[operation], MPC_RNDNN);
                require(representation == 1, "reference reuse requires the identical original target");
            } else {
                reference(input, 160, expected); reference(input, 288, confirmed);
                require(!mpc_cmp(expected, confirmed), "independent final inverse roundings agree");
                mpc_set(checked[operation], expected, MPC_RNDNN);
                available[operation] = true;
            }
            forward_residual(input, operations[operation].function(input));
            for (unsigned mode = 0; mode < sizeof modes / sizeof *modes; ++mode) {
                size_t selected_default = representation ? precision + 17 : precision;
                require(!num2_set_default_prec_bits(selected_default) && !fesetround(modes[mode]),
                        "independent default and host direction");
                num2_scope_t *temporary = num2_scope_enter();
                require(temporary != NULL, "ordinary source scope");
                number2_t borrowed = num2_clone(input);
                number2_t result = operations[operation].function(borrowed);
                require(num2_is_valid(result), "native inverse converges");
                result = num2_scope_detach(result);
                num2_scope_leave(&temporary);
                require(num2_is_valid(result) && num2_get_prec_bits(result) == precision &&
                        num2_get_effective_prec_bits(result) == precision, "independent result survives source scope");
                require(exported(result, actual) && !mpc_cmp(actual, expected), "exact independent final rounding");
                require(num2_eq(input, copy) && num2_get_default_prec_bits() == selected_default &&
                        fegetround() == modes[mode], "original source, default and host mode preserved");
                num2_destroy(&result);
            }
            ++runs;
        }
    }
    require(!fesetround(saved_mode), "restore host mode");
    for (unsigned index = 0; index < sizeof operations / sizeof *operations; ++index)
        mpc_clear(checked[index]);
    mpc_clear(captured); mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
}

/* Read only an explicitly synchronised catalogue; optional selectors isolate one failing fixture. */
int main(void)
{
    const size_t budgets[] = {53, 106, 256};
    const char *bits = getenv("NUMBER2_GAMMA_INVERSE_BITS");
    const char *selection = getenv("NUMBER2_GAMMA_INVERSE_CASE");
    const char *path = getenv("NUMBER2_FIXTURE_DB");
    size_t original = num2_get_default_prec_bits(), reference_original = num_get_default_prec_bits();
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    require(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database,
                "SELECT c.*,COALESCE((SELECT SUM(1<<r.operation) FROM complex_gamma_inverse_range r "
                "WHERE r.id=c.id AND r.expected_error='overflow'),0),"
                "COALESCE((SELECT SUM(1<<r.operation) FROM complex_gamma_inverse_range r "
                "WHERE r.id=c.id AND r.expected_error='range'),0),"
                "COALESCE((SELECT f.operations FROM complex_gamma_inverse_family_case f WHERE f.id=c.id),31) "
                "FROM complex_gamma_inverse_case c "
                "WHERE ?1=0 OR c.id=?1 ORDER BY c.id",
                -1, &row, NULL) == SQLITE_OK && sqlite3_bind_int(row, 1, selection ? atoi(selection) : 0) == SQLITE_OK,
            "persistent inverse-Gamma catalogue");
    size_t passes = bits ? 1 : sizeof budgets / sizeof *budgets;
    for (size_t pass = 0; pass < passes; ++pass) {
        precision = bits ? strtoul(bits, NULL, 10) : budgets[pass];
        require(precision > 0, "nonzero selected budget");
        int status;
        while ((status = sqlite3_step(row)) == SQLITE_ROW) check(row);
        require(status == SQLITE_DONE && (runs > 0 || range_checks > 0), "complete fixture inventory");
        require(sqlite3_reset(row) == SQLITE_OK, "reset fixture cursor");
    }
    sqlite3_finalize(row); sqlite3_close(database);
    require(!num2_set_default_prec_bits(original) && !num_set_default_prec_bits(reference_original), "restore defaults");
    printf("PASS complex Gamma inverse: %zu numerical fixture-operation-representation runs, %zu range checks, %zu assertions\n",
            runs, range_checks, assertions);
    return 0;
}
