/**
 * @file test_root_publication.c
 * @brief Ordinary IEEE, precision and ownership checks for direct floating square-root publication.
 *
 * Persisted binary64 boundary fixtures and reproducible stateful samples are rounded independently
 * through MPFR/MPC. Sources expire before their results are inspected. Every host rounding direction,
 * separate calling defaults and presentation rows are exercised without memory instrumentation.
 * Both exact and floating presentation rows retain the source's complete captured value.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpc.h>
#include <sqlite3.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"
#include "test_numeric_reference.h"

static size_t assertions, cases, precision;
static uint64_t encoded;
static unsigned selected;
static const int directions[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL native root case=%u bits=%016llx p=%zu errno=%d: %s\n",
                selected, (unsigned long long)encoded, precision, errno, message);
        exit(1);
    }
}

static bool same(mpfr_srcptr left, mpfr_srcptr right)
{
    if (mpfr_nan_p(left) || mpfr_nan_p(right)) return mpfr_nan_p(left) && mpfr_nan_p(right);
    if (mpfr_inf_p(left) || mpfr_inf_p(right))
        return mpfr_inf_p(left) && mpfr_inf_p(right) && mpfr_signbit(left) == mpfr_signbit(right);
    return mpfr_equal_p(left, right) &&
           (!mpfr_zero_p(left) || mpfr_signbit(left) == mpfr_signbit(right));
}

static bool export_real(number2_t value, mpfr_ptr output)
{
    if (num2_is_finite(value)) return test_num2_real_to_mpfr(value, output);
    mpfr_set_d(output, num2_to_double(value), MPFR_RNDN);
    return num2_is_valid(value);
}

static bool export_value(number2_t value, mpc_ptr output)
{
    number2_t real = num2_real_part(value), imaginary = num2_imag_part(value);
    bool ok = export_real(real, mpc_realref(output)) && export_real(imaginary, mpc_imagref(output));
    num2_destroy(&real); num2_destroy(&imaginary);
    return ok;
}

static void check_bits(uint64_t bits, size_t budget)
{
    encoded = bits; precision = budget;
    double point;
    memcpy(&point, &bits, sizeof(point));
    mpc_t input, expected, actual;
    mpc_init2(input, budget); mpc_init2(expected, budget); mpc_init2(actual, budget);
    mpfr_set_d(mpc_realref(input), point, MPFR_RNDN); mpfr_set_zero(mpc_imagref(input), 1);
    if (!mpfr_nan_p(mpc_realref(input)) && mpfr_sgn(mpc_realref(input)) < 0)
        mpc_sqrt(expected, input, MPC_RNDNN);
    else {
        mpfr_sqrt(mpc_realref(expected), mpc_realref(input), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(expected), 1);
    }
    for (unsigned direction = 0; direction < 4; ++direction) {
        require(!fesetround(FE_TONEAREST) && !num2_set_default_prec_bits(budget), "source construction policy");
        num2_scope_t *scope = num2_scope_enter();
        require(scope != NULL, "temporary source scope");
        number2_t source = num2_create_from_double(point);
        num2_display_t display = direction & 1 ? NUM2_DISPLAY_EXACT : NUM2_DISPLAY_FLOATING;
        source = num2_with_display(source, display);
        require(num2_is_valid(source) && export_value(source, actual) &&
                same(mpc_realref(actual), mpc_realref(input)), "complete rounded source and presentation row");
        number2_t copy = num2_clone(source);
        require(!num2_set_default_prec_bits(budget + 17) && !fesetround(directions[direction]),
                "independent calling precision and host direction");
        number2_t result = num2_sqrt(source);
        require(num2_is_valid(result), "independent square-root owner");
        require(num2_get_default_prec_bits() == budget + 17 && fegetround() == directions[direction] &&
                num2_display_kind(source) == display &&
                (isnan(point) || num2_eq(source, copy)), "source and calling policies preserved");
        result = num2_scope_detach(result);
        num2_scope_leave(&scope);
        require(num2_get_prec_bits(result) == budget && export_value(result, actual),
                "result precision and lifetime survive source expiry");
        if (!same(mpc_realref(actual), mpc_realref(expected)) ||
            !same(mpc_imagref(actual), mpc_imagref(expected)))
            mpfr_fprintf(stderr, "expected=(%Ra,%Ra) actual=(%Ra,%Ra)\n", mpc_realref(expected),
                mpc_imagref(expected), mpc_realref(actual), mpc_imagref(actual));
        require(same(mpc_realref(actual), mpc_realref(expected)) && same(mpc_imagref(actual), mpc_imagref(expected)),
                "independent nearest-even coordinates and zero signs");
        num2_destroy(&result);
    }
    mpc_clear(input); mpc_clear(expected); mpc_clear(actual);
    ++cases;
}

/* Persistent boundaries precede stateful sampling; the caller's default and host mode are restored. */
int main(void)
{
    size_t saved_precision = num2_get_default_prec_bits();
    int saved_direction = fegetround();
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    const char *path = getenv("NUMBER2_ROOT_DATABASE"), *selection = getenv("NUMBER2_ROOT_CASE");
    require(sqlite3_open_v2(path ? path : "tests/tests.db", &database,
                          SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits FROM native_square_root_case WHERE ?1=0 OR id=?1 ORDER BY id",
                              -1, &row, NULL) == SQLITE_OK &&
            sqlite3_bind_int(row, 1, selection ? atoi(selection) : 0) == SQLITE_OK, "persisted source catalogue");
    const size_t budgets[] = {1, 2, 24, 52, 53, 54, 106, 256};
    int status;
    while ((status = sqlite3_step(row)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(row, 0);
        const char *text = (const char *)sqlite3_column_text(row, 1);
        char *end;
        uint64_t bits = strtoull(text, &end, 16);
        require(*text && !*end, "exact binary64 fixture encoding");
        for (size_t budget = 0; budget < sizeof budgets / sizeof *budgets; ++budget)
            check_bits(bits, budgets[budget]);
    }
    require(status == SQLITE_DONE && cases, "complete selected boundary catalogue");
    sqlite3_finalize(row); sqlite3_close(database);
    if (!selection) {
        uint64_t state = UINT64_C(0x42591ee5638ac07d);
        for (unsigned sample = 0; sample < 4096; ++sample) {
            state ^= state >> 12; state ^= state << 25; state ^= state >> 27;
            selected = 1000000 + sample;
            uint64_t bits = state * UINT64_C(0x2545f4914f6cdd1d);
            if (((bits >> 52) & 2047) == 2047) bits ^= UINT64_C(1) << 52;
            check_bits(bits, 53);
        }
    }
    require(!num2_set_default_prec_bits(saved_precision) && !fesetround(saved_direction), "restore caller state");
    printf("PASS native root publication: %zu cases, %zu assertions\n", cases, assertions);
    mpfr_free_cache();
    return 0;
}
