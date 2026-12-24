/**
 * @file test_zeta_pair.c
 * @brief Ordinary accuracy and ownership regressions for jointly evaluated native zeta and slope.
 *
 * Persistent real, Cartesian, exact and named inputs are compared with independently widened
 * reference calculations. Stateful checks cover optional output, nested result lifetimes, unchanged
 * sources/defaults and host rounding. No allocation instrumentation or memory-tool execution occurs.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sqlite3.h>

#include "number2-t.h"
#include "zeta_pair_reference.h"

static unsigned selected, assertions;

static void trace(const char *stage)
{
    if (!getenv("NUMBER2_ZETA_PAIR_TRACE")) return;
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    fprintf(stderr, "TRACE zeta_pair case=%u stage=%s t=%lld.%09ld\n", selected, stage,
            (long long)now.tv_sec, now.tv_nsec);
    fflush(stderr);
}

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL zeta_pair case=%u assertion=%u errno=%d: %s\n", selected, assertions, errno, message);
        abort();
    }
}

static void check(unsigned id)
{
    selected = id;
    NUM2_SCOPE(scope);
    require(scope != NULL, "fixture lifetime scope");
    test_zeta_pair_fixture_t fixture = {0};
    require(test_zeta_pair_fixture_load(id, &fixture), "persistent original fixture");
    number2_t before = num2_clone(fixture.source), slope = {0};
    if (fixture.domain_error) {
        errno = 0;
        number2_t answer = num2_zeta_pair(fixture.source, &slope);
        require(!num2_is_valid(answer) && !num2_is_valid(slope) && errno == EDOM, "paired pole failure");
    } else {
        mpc_t expected[2], wider[2], actual[2];
        for (unsigned i = 0; i < 2; ++i) {
            mpc_init2(expected[i], fixture.precision); mpc_init2(wider[i], fixture.precision);
            mpc_init2(actual[i], fixture.precision);
        }
        trace("first-reference-start");
        require(test_zeta_pair_reference(fixture.source, 384, expected[0], expected[1]), "first independent reference");
        trace("wider-reference-start");
        require(test_zeta_pair_reference(fixture.source, 768, wider[0], wider[1]) &&
                !mpc_cmp(expected[0], wider[0]) && !mpc_cmp(expected[1], wider[1]),
                "independently widened reference roundings");
        trace("native-value-first-start");
        number2_t plain = num2_zeta(fixture.source);
        require(num2_is_valid(plain) && test_zeta_pair_capture(plain, actual[0]) &&
                !mpc_cmp(expected[0], actual[0]), "value-only evaluation before the paired derivative");
        trace("native-pair-start");
        number2_t answer = num2_zeta_pair(fixture.source, &slope);
        trace("native-pair-complete");
        require(num2_is_valid(answer) && num2_is_valid(slope), "two independently owning finite answers");
        require(test_zeta_pair_capture(answer, actual[0]) && test_zeta_pair_capture(slope, actual[1]),
                "capture both stored results");
        if (mpc_cmp(expected[0], actual[0]) || mpc_cmp(expected[1], actual[1])) {
            for (unsigned i = 0; i < 2; ++i) mpfr_fprintf(stderr,
                "result%u expected=(%.48Rg,%.48Rg) actual=(%.48Rg,%.48Rg)\n", i,
                mpc_realref(expected[i]), mpc_imagref(expected[i]), mpc_realref(actual[i]), mpc_imagref(actual[i]));
        }
        require(!mpc_cmp(expected[0], actual[0]) && !mpc_cmp(expected[1], actual[1]), "both final roundings");
        require(num2_get_prec_bits(answer) == fixture.precision && num2_get_prec_bits(slope) == fixture.precision,
                "both results retain the effective input budget");
        trace("separate-forward-start");
        number2_t analytic = num2_zetap(fixture.source);
        require(num2_is_valid(plain) && num2_is_valid(analytic) &&
                test_zeta_pair_capture(plain, actual[0]) && test_zeta_pair_capture(analytic, actual[1]) &&
                !mpc_cmp(expected[0], actual[0]) && !mpc_cmp(expected[1], actual[1]),
                "separate value and slope retain independently rounded original inputs");
        require(num2_get_prec_bits(plain) == fixture.precision && num2_get_prec_bits(analytic) == fixture.precision,
                "separate forward results retain physical precision");
        num2_destroy(&plain); num2_destroy(&analytic);
        if (id == 2 || id == 20 || id == 22) {
            number2_t optional = num2_zeta_pair(fixture.source, NULL);
            require(num2_is_valid(optional) && num2_eq(optional, answer), "NULL slope requests the ordinary value");
        }
        number2_t retained = num2_clone(slope);
        num2_destroy(&answer);
        require(num2_is_valid(slope) && num2_eq(slope, retained), "releasing the value preserves the independent slope");
        for (unsigned i = 0; i < 2; ++i) {
            mpc_clear(expected[i]); mpc_clear(wider[i]); mpc_clear(actual[i]);
        }
    }
    require(num2_is_valid(before) && num2_eq(before, fixture.source), "original source unchanged");
    require(num2_get_default_prec_bits() == fixture.precision, "default budget unchanged by paired evaluation");
    printf("PASS zeta_pair case %u\n", id); fflush(stdout);
}

static void ownership_controls(void)
{
    selected = 0;
    require(!num2_set_default_prec_bits(128), "ownership control precision");
    number2_t prior = num2_sqrt(NUM2_TWO), old = prior;
    number2_t value = num2_zeta_pair(NUM2_TWO, &prior);
    require(num2_is_valid(value) && num2_is_valid(prior) && num2_is_valid(old), "previous output owner is not consumed");
    number2_t square = num2_mul(old, old);
    require(num2_is_valid(square) && num2_to_double(square) == 2.0, "previous output owner remains independently usable");
    num2_destroy(&value); num2_destroy(&prior); num2_destroy(&old); num2_destroy(&square);
    number2_t slope = NUM2_ONE;
    errno = 0;
    value = num2_zeta_pair((number2_t){0}, &slope);
    require(!num2_is_valid(value) && !num2_is_valid(slope) && errno == EINVAL, "invalid source clears both fresh results");

    require(!num2_set_default_prec_bits(53), "ordinary source construction budget");
    number2_t ordinary = num2_create_from_double(.375), unchanged = num2_clone(ordinary);
    require(!num2_set_default_prec_bits(256), "change only the exact-source default");
    value = num2_zeta_pair(ordinary, &slope);
    require(num2_is_valid(value) && num2_is_valid(slope) && num2_get_prec_bits(value) == 53 &&
            num2_get_prec_bits(slope) == 53, "stored ordinary precision selects both outputs");
    require(num2_eq(ordinary, unchanged) && num2_get_prec_bits(ordinary) == 53 &&
            num2_get_default_prec_bits() == 256, "ordinary digits and caller default remain unchanged");
    num2_destroy(&value); num2_destroy(&slope); num2_destroy(&ordinary); num2_destroy(&unchanged);
}

/* Run only ordinary tests; the separate README executable follows all mathematical checks. */
int main(void)
{
    size_t saved = num2_get_default_prec_bits();
    int saved_mode = fegetround();
    const char *selection = getenv("NUMBER2_ZETA_PAIR_CASE");
    if (selection) check((unsigned)strtoul(selection, NULL, 10));
    else {
        sqlite3 *database = NULL;
        sqlite3_stmt *rows = NULL;
        require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
                sqlite3_prepare_v2(database, "SELECT id FROM zeta_pair_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK,
                "read-only persistent fixture selection");
        int status;
        while ((status = sqlite3_step(rows)) == SQLITE_ROW) check((unsigned)sqlite3_column_int64(rows, 0));
        require(status == SQLITE_DONE, "complete persistent selection");
        sqlite3_finalize(rows); sqlite3_close(database);
        ownership_controls();
        const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
        for (unsigned i = 0; i < sizeof(modes) / sizeof(*modes); ++i) {
            require(!fesetround(modes[i]), "select host rounding control");
            check(2);
            check(36);
            check(49);
            require(fegetround() == modes[i], "paired evaluation preserves host rounding mode");
        }
    }
    require(!fesetround(saved_mode) && !num2_set_default_prec_bits(saved), "restore caller environment");
    mpfr_free_cache();
    printf("PASS zeta_pair: %u assertions\n", assertions);
    return 0;
}
