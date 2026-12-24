/**
 * @file test_lommel.c
 * @brief Persistent principal Lommel triples checked against independently widened MPC recurrence work.
 *
 * Original parameter offsets, singularities, branch banks, named constants and precision changes
 * are checked before performance measurements. Tests run sequentially and leave the catalogue unchanged.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <sqlite3.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "lommel_reference.h"

static size_t assertions;
static unsigned selected;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL Lommel case=%u assertion=%zu errno=%d: %s\n", selected, assertions, errno, message);
        abort();
    }
}

static void check(unsigned id)
{
    selected = id;
    lommel_fixture_t fixture = {0};
    require(test_lommel_fixture_load(id, &fixture), "persistent original input triple");
    number2_t before[3];
    for (unsigned i = 0; i < 3; ++i) before[i] = num2_clone(fixture.source[i]);
    if (fixture.domain_error) {
        errno = 0;
        number2_t value = num2_lommel_S(fixture.source[0], fixture.source[1], fixture.source[2]);
        require(!num2_is_valid(value) && errno == EDOM, "original denominator pole or undefined zero limit");
        num2_destroy(&value);
    } else {
        mpc_t expected, wider, actual;
        mpc_init2(expected, fixture.precision); mpc_init2(wider, fixture.precision); mpc_init2(actual, fixture.precision);
        require(test_lommel_reference(fixture.source, 384, expected) &&
                test_lommel_reference(fixture.source, 768, wider), "independent widened direct recurrences");
        require(!mpc_cmp(expected, wider), "reference rounding agrees before candidate evaluation");
        errno = 0;
        number2_t value = num2_lommel_S(fixture.source[0], fixture.source[1], fixture.source[2]);
        require(num2_is_valid(value), "finite native Lommel result");
        require(test_lommel_capture(value, actual), "candidate exported after independent reference qualification");
        if (mpc_cmp(expected, actual))
            mpfr_fprintf(stderr, "expected=(%.50Rg,%.50Rg)\nactual=(%.50Rg,%.50Rg)\n",
                         mpc_realref(expected), mpc_imagref(expected), mpc_realref(actual), mpc_imagref(actual));
        require(!mpc_cmp(expected, actual), "independent final coordinate rounding");
        require(!num2_get_prec_bits(value) || num2_get_prec_bits(value) == fixture.precision,
                "widest effective input precision");
        if (fixture.cartesian[0] || fixture.cartesian[1] || fixture.cartesian[2])
            require(num2_backend_of(&value)->kind == NUMBER2_COMPLEX, "explicit Cartesian container preserved");
        num2_destroy(&value);
        mpc_clear(expected); mpc_clear(wider); mpc_clear(actual);
    }
    for (unsigned i = 0; i < 3; ++i) {
        require(num2_is_valid(before[i]) && num2_eq(before[i], fixture.source[i]), "original operand unchanged");
        num2_destroy(before + i); num2_destroy(fixture.source + i);
    }
    require(num2_get_default_prec_bits() == fixture.precision, "default precision unchanged");
    printf("PASS Lommel case %u\n", id);
    fflush(stdout);
}

/* Every ordinary operand keeps its captured digits when another exact operand adopts the new default. */
static void precision_policy(void)
{
    const size_t budgets[] = {53, 128};
    const char *const operands[] = {"0.125", "0.375", "0.75"};
    for (unsigned direction = 0; direction < 2; ++direction) {
        for (unsigned floating = 0; floating < 3; ++floating) {
            NUM2_SCOPE(scope);
            require(scope != NULL, "mixed-precision ordinary lifetime scope");
            size_t stored = budgets[direction], standard = budgets[1 - direction];
            require(!num2_set_default_prec_bits(stored), "original ordinary precision");
            number2_t source[3] = {num2_clone(NUM2_ZERO), num2_clone(NUM2_ZERO), num2_clone(NUM2_ONE)};
            num2_destroy(source + floating);
            source[floating] = num2_create_from_string(operands[floating]);
            number2_t before = num2_clone(source[floating]);
            require(!num2_set_default_prec_bits(standard), "change only the default for exact operands");
            size_t precision = stored > standard ? stored : standard;
            mpc_t expected, wider, actual;
            mpc_init2(expected, precision); mpc_init2(wider, precision); mpc_init2(actual, precision);
            require(test_lommel_reference(source, 384, expected) && test_lommel_reference(source, 768, wider) &&
                    !mpc_cmp(expected, wider), "independent mixed-precision reference");
            number2_t answer = num2_lommel_S(source[0], source[1], source[2]);
            require(num2_is_valid(answer) && test_lommel_capture(answer, actual) && !mpc_cmp(expected, actual),
                    "mixed-precision final coordinate rounding");
            require(num2_get_prec_bits(answer) == precision && num2_get_prec_bits(source[floating]) == stored &&
                    num2_eq(source[floating], before) && num2_get_default_prec_bits() == standard,
                    "stored digits, default and selected result budget remain distinct");
            mpc_clear(expected); mpc_clear(wider); mpc_clear(actual);
        }
    }
}

/* Enclosing Cartesian refinement may request a larger real budget than the final public precision. */
static void resource_boundary(void)
{
    numr_t sources[] = {num2_real_borrow(NUM2_ZERO), num2_real_borrow(NUM2_ZERO), num2_real_borrow(NUM2_ONE)};
    errno = 0;
    numf_t *value = numf_lommel_real(sources, NULL, 0, 63769);
    require(!value && errno == EOVERFLOW, "excess real work budget rejects before unsigned guard subtraction");
    numf_free(value);
}

/* Integral exponents keep the polynomial branch regardless of their finite or Cartesian representation. */
static void integer_power_controls(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,base,exponent,cartesian FROM integer_power_case ORDER BY id",
                              -1, &rows, NULL) == SQLITE_OK, "read-only power regression catalogue");
    const size_t precisions[] = {1, 7, 53, 106, 256, 1024};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        require(!num2_set_default_prec_bits(precision), "power regression precision");
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "power regression host mode");
            require(sqlite3_reset(rows) == SQLITE_OK, "restart persistent power cases");
            int status;
            while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
                selected = (unsigned)sqlite3_column_int(rows, 0);
                NUM2_SCOPE(scope);
                require(scope != NULL, "power ordinary lifetime scope");
                number2_t base = num2_create_from_string((const char *)sqlite3_column_text(rows, 1));
                number2_t exponent = num2_create_from_string((const char *)sqlite3_column_text(rows, 2));
                int cartesian = sqlite3_column_int(rows, 3);
                if (cartesian) exponent = num2_create_from_parts(exponent,
                    num2_create_from_string(cartesian < 0 ? "-0.0" : "0.0"));
                number2_t before_base = num2_clone(base), before_exponent = num2_clone(exponent);
                mpc_t captured, actual;
                mpc_init2(captured, precision + 512); mpc_init2(actual, precision);
                mpfr_t source, first, second, expected, confirm;
                mpfr_init2(source, precision + 512); mpfr_init2(first, precision + 256);
                mpfr_init2(second, precision + 512); mpfr_init2(expected, precision); mpfr_init2(confirm, precision);
                require(test_lommel_capture(base, captured), "independent original power base");
                mpfr_set(source, mpc_realref(captured), MPFR_RNDN);
                require(test_lommel_capture(exponent, captured) && mpfr_zero_p(mpc_imagref(captured)) &&
                        mpfr_integer_p(mpc_realref(captured)), "original exponent is a real integer");
                long index = mpfr_get_si(mpc_realref(captured), MPFR_RNDN);
                mpfr_pow_si(first, source, index, MPFR_RNDN); mpfr_pow_si(second, source, index, MPFR_RNDN);
                mpfr_set(expected, first, MPFR_RNDN); mpfr_set(confirm, second, MPFR_RNDN);
                require(mpfr_equal_p(expected, confirm), "independently widened integer power");
                number2_t answer = num2_pow(base, exponent);
                require(num2_is_valid(answer) && test_lommel_capture(answer, actual) &&
                        mpfr_equal_p(mpc_realref(actual), expected) && mpfr_zero_p(mpc_imagref(actual)),
                        "finite integral exponents preserve the exact real branch");
                if (cartesian) require(num2_backend_of(&answer)->kind == NUMBER2_COMPLEX,
                                       "Cartesian exponent retains the answer container");
                require(num2_eq(base, before_base) && num2_eq(exponent, before_exponent) &&
                        num2_get_default_prec_bits() == precision && fegetround() == modes[mode],
                        "power inputs, default precision and host mode unchanged");
                mpc_clear(captured); mpc_clear(actual);
                mpfr_clears(source, first, second, expected, confirm, (mpfr_ptr)0);
            }
            require(status == SQLITE_DONE, "complete persistent power inventory");
        }
    }
    sqlite3_finalize(rows); sqlite3_close(database);
}

/* NUMBER2_LOMMEL_CASE mirrors an explicitly isolated root test-config selection when diagnosing failures. */
int main(void)
{
    size_t previous = num2_get_default_prec_bits();
    int original_mode = fegetround();
    const char *selection = getenv("NUMBER2_LOMMEL_CASE");
    unsigned wanted = selection ? (unsigned)strtoul(selection, NULL, 10) : 0;
    if (wanted) check(wanted);
    else {
        sqlite3 *database = NULL;
        sqlite3_stmt *rows = NULL;
        require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
                sqlite3_prepare_v2(database, "SELECT id FROM lommel_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK,
                "read-only persistent fixture inventory");
        int status;
        while ((status = sqlite3_step(rows)) == SQLITE_ROW) check((unsigned)sqlite3_column_int64(rows, 0));
        require(status == SQLITE_DONE, "complete persistent fixture inventory");
        sqlite3_finalize(rows); sqlite3_close(database);
        const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
        const unsigned cases[] = {1, 5, 6, 9, 10, 21, 22, 23, 25, 26, 31, 32, 34,
                                  39, 41, 43, 46, 48, 49, 50, 56, 57, 58, 62, 64, 65, 66, 68, 69};
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "select host rounding mode");
            for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
                check(cases[i]);
                require(fegetround() == modes[mode], "caller host rounding mode preserved");
            }
        }
        require(!fesetround(original_mode), "restore host mode before mixed-precision controls");
        precision_policy();
        integer_power_controls();
        resource_boundary();
    }
    require(!fesetround(original_mode), "restore original host mode");
    require(!num2_set_default_prec_bits(previous), "restore original precision default");
    printf("PASS %zu Lommel assertions\n", assertions);
    return 0;
}
