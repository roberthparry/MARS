/**
 * @file test_complex_invexpint.c
 * @brief Persistent non-real inverse-integral germ, branch, precision and scope checks.
 *
 * Two independently widened MPC references check original rational, named and stored coordinates.
 * Both conjugate targets and all host rounding directions are exercised. Source scopes expire before
 * result inspection. These ordinary numerical checks use no memory tools or allocation interposition.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <sqlite3.h>

#include "number-t.h"
#include "test_numeric_reference.h"
#include "invexpint_complex_reference.h"

static size_t precision, assertions;
static unsigned selected, family;
static number_t (*const functions[])(number_t) = {num_invEi, num_invE1, num_invLi};

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex inverse case=%u family=%u p=%zu assertion=%zu errno=%d: %s\n",
                selected, family, precision, assertions, errno, message);
        abort();
    }
}

static bool capture(number_t source, mpc_ptr output)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    bool ok = test_num_to_mpfr(real, mpc_realref(output)) && test_num_to_mpfr(imaginary, mpc_imagref(output));
    num_destroy(&real); num_destroy(&imaginary);
    return ok;
}

static void check(number_t source, bool unsupported)
{
    number_t original = num_clone(source);
    size_t calling = num_get_default_prec_bits();
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, precision); mpc_init2(confirmed, precision); mpc_init2(actual, precision);
    if (!unsupported) {
        bool first = test_invexpint_complex_reference(source, family, 256, expected);
        bool second = test_invexpint_complex_reference(source, family, 512, confirmed);
        if (!first || !second || mpc_cmp(expected, confirmed))
            fprintf(stderr, "oracle guard256=%u guard512=%u same=%u\n", first, second,
                    first && second && !mpc_cmp(expected, confirmed));
        require(first && second && !mpc_cmp(expected, confirmed),
                "two independently widened original-source inverse roundings");
    }
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (unsigned mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "select host direction");
        num_scope_t *scope = num_scope_enter();
        require(scope != NULL, "original temporary source scope");
        number_t argument = num_clone(source);
        errno = 0;
        number_t result = functions[family](argument);
        if (unsupported)
            require(!num_is_valid(result) && errno == EDOM, "target outside admitted real-germ neighbourhood");
        else {
            require(num_is_valid(result), "finite non-real inverse owner");
            result = num_scope_detach(result);
        }
        num_scope_leave(&scope);
        if (!unsupported) {
            require(num_get_prec_bits(result) == precision && num_get_effective_prec_bits(result) == precision &&
                    capture(result, actual), "independent Cartesian result survives original source scope");
            if (mpc_cmp(actual, expected))
                mpfr_fprintf(stderr, "expected=(%Ra,%Ra) actual=(%Ra,%Ra)\n", mpc_realref(expected),
                    mpc_imagref(expected), mpc_realref(actual), mpc_imagref(actual));
            require(!mpc_cmp(actual, expected), "independent nearest-even component rounding");
        }
        num_destroy(&result);
        require(num_eq(source, original) && num_get_default_prec_bits() == calling && fegetround() == modes[mode],
                "source, calling default and host mode unchanged");
    }
    require(!fesetround(saved), "restore calling direction");
    num_destroy(&original); mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
}

static void fixture(sqlite3_stmt *row)
{
    selected = (unsigned)sqlite3_column_int(row, 0); family = (unsigned)sqlite3_column_int(row, 1);
    unsigned kind = (unsigned)sqlite3_column_int(row, 2);
    bool unsupported = sqlite3_column_int(row, 5) != 0;
    require(family < 3 && kind < 3 && !num_set_default_prec_bits(precision), "persistent input policy");
    number_t parts[] = {kind == 1 ? num_clone(NUM_PI) : kind == 2 ? num_clone(NUM_EULER_MASCHERONI) :
        num_create_from_string((const char *)sqlite3_column_text(row, 3)),
        num_create_from_string((const char *)sqlite3_column_text(row, 4))};
    require(num_is_valid(parts[0]) && num_is_valid(parts[1]), "original Cartesian coordinates");
    if (getenv("NUMBER_COMPLEX_INVERSE_STORED")) {
        mpfr_t stored;
        mpfr_init2(stored, precision);
        for (unsigned part = 0; part < 2; ++part) {
            require(test_num_snapshot_to_mpfr(parts[part], stored), "explicit stored coordinate capture");
            num_destroy(parts + part); parts[part] = test_num_from_mpfr(stored);
        }
        mpfr_clear(stored);
    }
    for (unsigned conjugate = 0; conjugate < 2; ++conjugate) {
        number_t imaginary = conjugate ? num_neg(parts[1]) : num_clone(parts[1]);
        number_t source = num_create_from_parts(parts[0], imaginary);
        require(num_is_valid(source), "complete Cartesian original");
        check(source, unsupported);
        num_destroy(&imaginary); num_destroy(&source);
    }
    num_destroy(parts); num_destroy(parts + 1);
    printf("PASS complex inverse case=%u p=%zu\n", selected, precision);
    fflush(stdout);
}

static void precision_controls(void)
{
    size_t saved = precision;
    precision = 128; selected = 0;
    require(!num_set_default_prec_bits(53), "short real coordinate budget");
    number_t real = num_create_from_double(.5);
    require(!num_set_default_prec_bits(128), "independent imaginary coordinate budget");
    number_t original_imaginary = num_create_from_double(1.0 / 1024);
    number_t imaginary = num_const_prec(original_imaginary, 128);
    num_destroy(&original_imaginary);
    number_t source = num_create_from_parts(real, imaginary);
    require(!num_set_default_prec_bits(256), "independent calling default");
    for (family = 0; family < 3; ++family) check(source, false);
    require(num_get_prec_bits(real) == 53 && num_get_prec_bits(imaginary) == 128 &&
            num_get_prec_bits(source) == 128 && num_get_default_prec_bits() == 256,
            "widest original component controls result without changing originals");
    require(!num_set_default_prec_bits(128), "tiny independent imaginary budget");
    number_t tiny = num_create_from_string("1e-1000"), named = num_const_prec(NUM_PI, 53);
    require(num_is_valid(tiny) && num_is_valid(named) && !num_set_default_prec_bits(256),
            "prepare exact and named Taylor controls without changing their budgets");
    number_t exact = num_create_from_frac(1, 3);
    const number_t variants[] = {real, named, exact};
    for (unsigned kind = 0; kind < 3; ++kind) {
        number_t mixed = num_create_from_parts(variants[kind], tiny);
        require(num_is_valid(mixed) && num_get_prec_bits(mixed) == 128, "independent tiny component controls budget");
        for (family = 0; family < 3; ++family) check(mixed, false);
        num_destroy(&mixed);
    }
    require(num_get_prec_bits(named) == 53 && num_get_prec_bits(tiny) == 128 &&
            num_get_default_prec_bits() == 256, "Taylor work preserves named and tiny original budgets");
    num_destroy(&tiny); num_destroy(&named); num_destroy(&exact);
    num_destroy(&real); num_destroy(&imaginary); num_destroy(&source);
    precision = saved;
}

/* Read existing persistent fixtures only; builds and tests never create or replace their database. */
int main(void)
{
    size_t previous = num_get_default_prec_bits();
    const char *bits = getenv("NUMBER_COMPLEX_INVERSE_PRECISION"), *choice = getenv("NUMBER_COMPLEX_INVERSE_CASE");
    precision = bits ? strtoul(bits, NULL, 10) : 53;
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(database, "SELECT * FROM complex_inverse_integral_case WHERE ?1=0 OR id=?1 ORDER BY id",
                          -1, &rows, NULL) == SQLITE_OK &&
        sqlite3_bind_int(rows, 1, choice ? atoi(choice) : 0) == SQLITE_OK, "persistent inverse-germ inventory");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) { ++count; fixture(rows); }
    require(status == SQLITE_DONE && count, "complete selected inverse-germ inventory");
    sqlite3_finalize(rows); sqlite3_close(database);
    if (!choice) precision_controls();
    require(!num_set_default_prec_bits(previous), "restore calling default");
    mpfr_free_cache();
    printf("PASS complex inverse: %u fixtures, %zu assertions p=%zu\n", count, assertions, precision);
    return 0;
}
