/**
 * @file test_qdigamma.c
 * @brief Sequential original-input q-digamma checks against independently widened real references.
 *
 * Persistent pairs cover source storage, real recurrence, reciprocal bases, poles and precision changes.
 * Ordinary mathematical assertions do not run memory instrumentation or change the persistent catalogue.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <sqlite3.h>

#include "number2-t.h"
#include "qdigamma_reference.h"

static size_t assertions;
static unsigned selected;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL qdigamma case=%u assertion=%zu errno=%d: %s\n", selected, assertions, errno, message);
        abort();
    }
}

static void check(unsigned id)
{
    selected = id;
    test_qdigamma_fixture_t fixture = {0};
    require(test_qdigamma_fixture_load(id, &fixture), "persistent original pair");
    number2_t before[] = {num2_clone(fixture.source[0]), num2_clone(fixture.source[1])};
    if (fixture.domain_error) {
        errno = 0;
        number2_t answer = num2_qdigamma(fixture.source[0], fixture.source[1]);
        require(!num2_is_valid(answer) && errno == EDOM, "original real pole or invalid base");
        num2_destroy(&answer);
    } else {
        mpc_t expected, wider, actual;
        mpc_init2(expected, fixture.precision); mpc_init2(wider, fixture.precision); mpc_init2(actual, fixture.precision);
        require(test_qdigamma_pair_reference(fixture.source, 384, expected) &&
                test_qdigamma_pair_reference(fixture.source, 768, wider) && !mpc_cmp(expected, wider),
                "independent reference roundings agree");
        number2_t answer = num2_qdigamma(fixture.source[0], fixture.source[1]);
        require(num2_is_valid(answer), "native finite q-digamma");
        require(test_qdigamma_complex_capture(answer, actual), "candidate capture");
        if (mpc_cmp(expected, actual)) mpfr_fprintf(stderr,
            "expected=(%.55Rg,%.55Rg)\nactual=(%.55Rg,%.55Rg)\n", mpc_realref(expected), mpc_imagref(expected),
            mpc_realref(actual), mpc_imagref(actual));
        require(!mpc_cmp(expected, actual), "independent final rounding");
        require(num2_get_prec_bits(answer) == fixture.precision, "effective final precision");
        num2_destroy(&answer);
        mpc_clear(expected); mpc_clear(wider); mpc_clear(actual);
    }
    for (unsigned i = 0; i < 2; ++i) {
        require(num2_is_valid(before[i]) && num2_eq(before[i], fixture.source[i]), "original source unchanged");
        num2_destroy(before + i); num2_destroy(fixture.source + i);
    }
    require(num2_get_default_prec_bits() == fixture.precision, "default unchanged");
    printf("PASS qdigamma case %u\n", id); fflush(stdout);
}

static void source_policy(void)
{
    const size_t budgets[] = {53, 256};
    for (unsigned direction = 0; direction < 2; ++direction) {
        for (unsigned ordinary = 0; ordinary < 2; ++ordinary) {
            NUM2_SCOPE(scope);
            require(scope != NULL, "mixed-source lifetime scope");
            size_t stored = budgets[direction], standard = budgets[1 - direction];
            require(!num2_set_default_prec_bits(stored), "ordinary construction budget");
            number2_t inputs[] = {num2_create_from_string("1/2"), num2_create_from_string("1/3")};
            num2_destroy(inputs + ordinary);
            inputs[ordinary] = num2_create_from_string(ordinary ? "0.375" : "0.75");
            number2_t before = num2_clone(inputs[ordinary]);
            require(!num2_set_default_prec_bits(standard), "change only exact-source default");
            size_t precision = stored > standard ? stored : standard;
            mpc_t expected, wider, actual;
            mpc_init2(expected, precision); mpc_init2(wider, precision); mpc_init2(actual, precision);
            require(test_qdigamma_pair_reference(inputs, 384, expected) &&
                    test_qdigamma_pair_reference(inputs, 768, wider) && !mpc_cmp(expected, wider),
                    "independent mixed-source references");
            number2_t answer = num2_qdigamma(inputs[0], inputs[1]);
            require(num2_is_valid(answer) && test_qdigamma_complex_capture(answer, actual) && !mpc_cmp(expected, actual),
                    "mixed-source final coordinates");
            require(num2_get_prec_bits(answer) == precision && num2_get_prec_bits(inputs[ordinary]) == stored &&
                    num2_eq(before, inputs[ordinary]) && num2_get_default_prec_bits() == standard,
                    "original ordinary digits and new exact-source budget stay distinct");
            mpc_clear(expected); mpc_clear(wider); mpc_clear(actual);
        }
    }
}

/* Persistent selection can be mirrored in tests/test_config.json when isolating a functional failure. */
int main(void)
{
    size_t initial = num2_get_default_prec_bits();
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK, "catalogue open");
    require(sqlite3_prepare_v2(database, "SELECT id FROM qdigamma_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK,
            "persistent case selection");
    const char *selection = getenv("NUMBER2_QDIGAMMA_CASE");
    unsigned only = selection ? (unsigned)strtoul(selection, NULL, 10) : 0;
    while (sqlite3_step(rows) == SQLITE_ROW) {
        unsigned id = (unsigned)sqlite3_column_int64(rows, 0);
        if (!only || only == id) check(id);
    }
    sqlite3_finalize(rows); sqlite3_close(database);
    if (!only) {
        source_policy();
        int original_mode = fegetround();
        const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
        const unsigned controls[] = {4, 5, 13, 16, 22, 36, 46, 53, 56, 65, 69, 70, 73, 77};
        for (unsigned mode = 0; mode < 4; ++mode) {
            require(!fesetround(modes[mode]), "set independent host rounding mode");
            for (unsigned i = 0; i < sizeof(controls) / sizeof(*controls); ++i) check(controls[i]);
            require(fegetround() == modes[mode], "native work preserves host rounding");
        }
        require(!fesetround(original_mode), "restore original host rounding");
    }
    require(!num2_set_default_prec_bits(initial), "restore initial default");
    printf("PASS qdigamma: %zu assertions\n", assertions);
    mpfr_free_cache();
    return 0;
}
