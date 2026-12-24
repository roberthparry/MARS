/**
 * @file test_complex_error_inverse.c
 * @brief Independent branch, rounding and source-lifetime checks for public complex inverse errors.
 *
 * MPC supplies a separate Newton continuation reference using the alternating entire erf series.
 * Two wider restarts must agree after rounding. The implementation instead uses native cubic work,
 * a global residual certificate and integer endpoint rounding; no reference enters its implementation.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>
#include <sqlite3.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"

#define MARS_COMPLEX_ERROR_INVERSE_REFERENCE_ACCESS
#include "complex_error_inverse_reference.h"

#include "test_numeric_reference.h"

static size_t assertions, selected_precision, selected_case;
static mpc_srcptr full_source;
static unsigned exact_kind;

/* Independent controls inspect a bounded work point without exposing a concrete storage layout. */
static number2_t inverse_trial(number2_t source, bool complement, size_t working, __int128 *error)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    numr_t r = num2_real_borrow(real), i = num2_real_borrow(imaginary);
    numc_t *work = numr_kind(&r) && numr_kind(&i) ?
        numc_error_inverse_work(&r, &i, complement, num2_get_effective_prec_bits(source), working, error) : NULL;
    num2_destroy(&real);
    num2_destroy(&imaginary);
    return num2_complex_publish(work);
}

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex inverse p=%zu case=%zu: %s errno=%d\n",
                selected_precision, selected_case, message, errno);
        abort();
    }
}

/* The optional durable fixture was generated explicitly with two wider independent restarts.
 * Opening it is strictly read-only; an incomplete or mismatched fixture is an error, not a fallback. */
static bool reference(mpc_ptr output, mpc_srcptr input, bool complement, unsigned extra)
{
    const char *fixture = getenv("NUMBER2_COMPLEX_TAIL_FIXTURE");
    if (exact_kind != 5 || !fixture)
        return complex_inverse_reference(output, input, complement, extra);
    sqlite3 *database = NULL;
    sqlite3_stmt *statement = NULL;
    require(sqlite3_open_v2(fixture, &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "open independently generated tail fixture read-only");
    const char *query = "SELECT precision,real,imaginary FROM tail_fixture WHERE id=1 "
                        "AND probability='1e-1000' AND imaginary_probability='-1e-1000' "
                        "AND first_extra=512 AND second_extra=1024 AND method='alternating-erf-newton';";
    require(sqlite3_prepare_v2(database, query, -1, &statement, NULL) == SQLITE_OK &&
            sqlite3_step(statement) == SQLITE_ROW, "find the verified exact probability and branch");
    require(sqlite3_column_int64(statement, 0) >= mpfr_get_prec(mpc_realref(output)) + 128,
            "fixture has independent rounding headroom");
    require(mpfr_set_str(mpc_realref(output), (const char *)sqlite3_column_text(statement, 1), 0, MPFR_RNDN) == 0 &&
            mpfr_set_str(mpc_imagref(output), (const char *)sqlite3_column_text(statement, 2), 0, MPFR_RNDN) == 0,
            "parse independently stored hexadecimal root");
    if (complement)
        mpfr_neg(mpc_imagref(output), mpc_imagref(output), MPFR_RNDN);
    require(sqlite3_step(statement) == SQLITE_DONE, "one exact-tail fixture row");
    sqlite3_finalize(statement);
    require(sqlite3_close(database) == SQLITE_OK, "close read-only fixture");
    return true;
}

static number2_t near_domain_source(bool complement)
{
    mpq_t source, offset;
    mpq_inits(source, offset, (mpq_ptr)0);
    mpq_set_ui(source, complement ? 1 : 3, 4);
    mpq_set_ui(offset, 1, 1);
    mpz_ui_pow_ui(mpq_denref(offset), 2, 512);
    if (complement)
        mpq_add(source, source, offset);
    else
        mpq_sub(source, source, offset);
    number2_t value = test_num2_from_q(source);
    mpq_clears(source, offset, (mpq_ptr)0);
    return value;
}

static number2_t tail_source(bool canonical)
{
    mpq_t value;
    mpq_init(value);
    mpq_set_ui(value, 1, 1);
    mpz_ui_pow_ui(mpq_denref(value), 10, 1000);
    if (canonical)
        mpz_sub_ui(mpq_numref(value), mpq_denref(value), 1);
    number2_t result = test_num2_from_q(value);
    mpq_clear(value);
    return result;
}

static void check_case(double real, double imaginary, bool complement)
{
    require(!num2_set_default_prec_bits(selected_precision), "set precision");
    number2_t r = exact_kind == 5 ? tail_source(!complement) : exact_kind == 4 ? near_domain_source(complement) :
                     exact_kind == 3 ? num2_clone(complement ? NUM2_ONE : NUM2_ZERO) :
                     exact_kind == 1 ? num2_create_from_frac(1, 3) : exact_kind == 2 ? num2_clone(NUM2_INV_E) :
                     full_source ? test_num2_from_mpfr(mpc_realref(full_source)) : num2_create_from_double(real);
    number2_t i = exact_kind == 5 ? tail_source(false) : exact_kind == 4 ? num2_clone(NUM2_ZERO) :
                     exact_kind == 3 ? num2_clone(NUM2_ONE) :
                     exact_kind ? num2_create_from_frac(1, 7) : full_source ?
                     test_num2_from_mpfr(mpc_imagref(full_source)) : num2_create_from_double(imaginary);
    number2_t source = exact_kind == 3 && !complement ? num2_clone(NUM2_I) : num2_create_from_parts(r, i);
    number2_t snapshot = num2_clone(source);
    mpc_t input, expected, confirmed, actual;
    mpc_init2(input, selected_precision + (exact_kind == 5 ? 4096 : exact_kind ? 2048 : 0));
    mpc_init2(expected, selected_precision);
    mpc_init2(confirmed, selected_precision);
    mpc_init2(actual, selected_precision);
    if (exact_kind) {
        mpfr_set_ui(mpc_realref(input), 1, MPFR_RNDN);
        if (exact_kind == 5) {
            require(!mpfr_set_str(mpc_realref(input), "1e-1000", 10, MPFR_RNDN), "read exact decimal tail");
            mpfr_set(mpc_imagref(input), mpc_realref(input), MPFR_RNDN);
            if (!complement)
                mpfr_ui_sub(mpc_realref(input), 1, mpc_realref(input), MPFR_RNDN);
        } else if (exact_kind == 4) {
            mpfr_set_ui(mpc_realref(input), complement ? 1 : 3, MPFR_RNDN);
            mpfr_div_2ui(mpc_realref(input), mpc_realref(input), 2, MPFR_RNDN);
            mpfr_t offset;
            mpfr_init2(offset, mpfr_get_prec(mpc_realref(input)));
            mpfr_set_ui_2exp(offset, 1, -512, MPFR_RNDN);
            if (complement)
                mpfr_add(mpc_realref(input), mpc_realref(input), offset, MPFR_RNDN);
            else
                mpfr_sub(mpc_realref(input), mpc_realref(input), offset, MPFR_RNDN);
            mpfr_clear(offset);
        } else if (exact_kind == 3)
            mpfr_set_ui(mpc_realref(input), complement ? 1 : 0, MPFR_RNDN);
        else if (exact_kind == 1)
            mpfr_div_ui(mpc_realref(input), mpc_realref(input), 3, MPFR_RNDN);
        else {
            mpfr_neg(mpc_realref(input), mpc_realref(input), MPFR_RNDN);
            mpfr_exp(mpc_realref(input), mpc_realref(input), MPFR_RNDN);
        }
        if (exact_kind != 5)
            mpfr_set_ui(mpc_imagref(input), exact_kind == 4 ? 0 : 1, MPFR_RNDN);
        if (exact_kind != 3 && exact_kind != 4 && exact_kind != 5)
            mpfr_div_ui(mpc_imagref(input), mpc_imagref(input), 7, MPFR_RNDN);
        require(num2_is_valid(source), "capture exact or growing named Cartesian source");
    } else
        require(num2_is_valid(source) && test_num2_to_mpfr(r, mpc_realref(input)) &&
                test_num2_to_mpfr(i, mpc_imagref(input)), "capture exact stored Cartesian source");
    require(reference(expected, input, complement, 512), "independent Newton continuation converged");
    require(reference(confirmed, input, complement, 1024), "independent Newton continuation converged");
    require(mpc_cmp(expected, confirmed) == 0, "independent wider reference roundings agree");
    if (selected_case < 300) {
        size_t working = selected_precision + 320;
        if (exact_kind == 4 && working < 768)
            working = 768;
        __int128 error;
        number2_t work = inverse_trial(source, complement, working, &error);
        number2_t wr = num2_real_part(work), wi = num2_imag_part(work);
        mpc_t wide_actual, wide_expected;
        mpc_init2(wide_actual, working + 256);
        mpc_init2(wide_expected, working + 256);
        require(num2_is_valid(work) && test_num2_to_mpfr(wr, mpc_realref(wide_actual)) &&
                test_num2_to_mpfr(wi, mpc_imagref(wide_actual)), "read guarded native root point");
        require(reference(wide_expected, input, complement, 512), "wider independent root");
        require(error > LONG_MIN && error < LONG_MAX, "bounded error exponent");
        mpfr_t difference, radius;
        mpfr_inits2(working + 256, difference, radius, (mpfr_ptr)0);
        mpfr_set_ui_2exp(radius, 1, (long)error, MPFR_RNDU);
        mpfr_sub(difference, mpc_realref(wide_actual), mpc_realref(wide_expected), MPFR_RNDA);
        mpfr_abs(difference, difference, MPFR_RNDU);
        require(mpfr_lessequal_p(difference, radius), "independent real root lies in proposed enclosure");
        mpfr_sub(difference, mpc_imagref(wide_actual), mpc_imagref(wide_expected), MPFR_RNDA);
        mpfr_abs(difference, difference, MPFR_RNDU);
        require(mpfr_lessequal_p(difference, radius), "independent imaginary root lies in proposed enclosure");
        mpfr_clears(difference, radius, (mpfr_ptr)0);
        mpc_clear(wide_actual);
        mpc_clear(wide_expected);
        num2_destroy(&wr);
        num2_destroy(&wi);
        num2_destroy(&work);
    }
    static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "set host mode");
        number2_t result = complement ? num2_erfcinv(source) : num2_erfinv(source);
        number2_t a = num2_real_part(result), b = num2_imag_part(result);
        require(num2_is_valid(result) && test_num2_to_mpfr(a, mpc_realref(actual)) &&
                test_num2_to_mpfr(b, mpc_imagref(actual)), "read native owning result");
        require(mpc_cmp(actual, expected) == 0, "both component endpoint roundings agree with reference");
        for (unsigned c = 0; c < 2; ++c) {
            mpfr_srcptr observed = c ? mpc_imagref(actual) : mpc_realref(actual);
            mpfr_srcptr wanted = c ? mpc_imagref(expected) : mpc_realref(expected);
            if (mpfr_zero_p(wanted))
                require(mpfr_zero_p(observed) && mpfr_signbit(observed) == mpfr_signbit(wanted),
                        "algebraic axis retains its signed zero");
        }
        require(num2_get_effective_prec_bits(a) == selected_precision &&
                num2_get_effective_prec_bits(b) == selected_precision, "independent component precisions");
        if (mpfr_zero_p(mpc_imagref(input)) && !mpfr_signbit(mpc_imagref(input))) {
            number2_t scalar = num2_real_part(source);
            number2_t inverse = complement ? num2_erfcinv(scalar) : num2_erfinv(scalar);
            number2_t x = num2_real_part(inverse), y = num2_imag_part(inverse);
            bool imaginary_ok;
            if (num2_is_valid(y) && !num2_get_prec_bits(y) && num2_is_zero(y)) {
                mpfr_set_zero(mpc_imagref(actual), 1);
                imaginary_ok = true;
            } else
                imaginary_ok = test_num2_to_mpfr(y, mpc_imagref(actual));
            bool matches = num2_is_valid(inverse) && test_num2_to_mpfr(x, mpc_realref(actual)) &&
                           imaginary_ok && !mpc_cmp(actual, expected);
            if (!matches) {
                fprintf(stderr, "scalar complement=%u mode=%u valid=%u parts=%u,%u errno=%d\n",
                        complement, mode, num2_is_valid(inverse), num2_is_valid(x), num2_is_valid(y), errno);
                mpfr_fprintf(stderr, "input=(%Ra,%Ra) actual=(%Ra,%Ra) expected=(%Ra,%Ra)\n",
                             mpc_realref(input), mpc_imagref(input), mpc_realref(actual), mpc_imagref(actual),
                             mpc_realref(expected), mpc_imagref(expected));
            }
            require(matches,
                    "scalar real branch and principal complex promotion agree");
            num2_destroy(&x);
            num2_destroy(&y);
            num2_destroy(&inverse);
            num2_destroy(&scalar);
        }
        require(num2_eq(source, snapshot) && fegetround() == modes[mode] &&
                num2_get_default_prec_bits() == selected_precision, "unchanged source, mode and defaults");
        num2_destroy(&a);
        num2_destroy(&b);
        num2_destroy(&result);
    }
    require(!fesetround(saved), "restore host mode");
    num2_destroy(&r);
    num2_destroy(&i);
    num2_destroy(&source);
    num2_destroy(&snapshot);
    mpc_clear(input);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
}

int main(void)
{
    static const size_t precisions[] = {1, 7, 32, 53, 64, 65, 106, 107, 128, 256, 512, 1024, 4096, 6656};
    static const double inputs[][2] = {{1, .5}, {1, -.5}, {-1, .5}, {-1, -.5}, {2, 1}, {2, -1},
                                      {0, 2}, {0, -10}, {10, 3}, {50, 5}, {.99, 1e-30}, {.99, 0},
                                      {2, 0}, {2, -0.0}, {-2, 0}, {-2, -0.0}};
    size_t saved = num2_get_default_prec_bits(), executed = 0;
    const char *precision_filter = getenv("NUMBER2_COMPLEX_INVERSE_PRECISION");
    const char *case_filter = getenv("NUMBER2_COMPLEX_INVERSE_CASE");
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        selected_precision = precisions[p];
        if (precision_filter && strtoul(precision_filter, NULL, 10) != selected_precision)
            continue;
        for (unsigned complement = 0; complement < 2; ++complement) {
            for (selected_case = 0; selected_case < sizeof(inputs) / sizeof(*inputs); ++selected_case) {
                if (case_filter && strtoul(case_filter, NULL, 10) != selected_case)
                    continue;
                /* At one bit, .99 rounds to the known unimplemented infinite endpoint1. */
                if (selected_precision == 1 && selected_case == 11)
                    continue;
                double real = complement ? 1 - inputs[selected_case][0] : inputs[selected_case][0];
                check_case(real, inputs[selected_case][1], complement);
                ++executed;
            }
            if (getenv("NUMBER2_COMPLEX_INVERSE_RANDOM") &&
                (!case_filter || (strtoul(case_filter, NULL, 10) >= 100 &&
                                 strtoul(case_filter, NULL, 10) < 108))) {
                gmp_randstate_t random;
                gmp_randinit_default(random);
                gmp_randseed_ui(random, 1973001 + complement);
                mpc_t input;
                mpc_init2(input, selected_precision);
                for (unsigned n = 0; n < 8; ++n) {
                    mpfr_urandomb(mpc_realref(input), random);
                    mpfr_urandomb(mpc_imagref(input), random);
                    mpfr_div_2ui(mpc_realref(input), mpc_realref(input), 2, MPFR_RNDN);
                    mpfr_div_2ui(mpc_imagref(input), mpc_imagref(input), 2, MPFR_RNDN);
                    if (n & 1)
                        mpfr_neg(mpc_realref(input), mpc_realref(input), MPFR_RNDN);
                    if (n & 2)
                        mpfr_neg(mpc_imagref(input), mpc_imagref(input), MPFR_RNDN);
                    if (complement)
                        mpfr_ui_sub(mpc_realref(input), 1, mpc_realref(input), MPFR_RNDN);
                    selected_case = 100 + n;
                    if (case_filter && strtoul(case_filter, NULL, 10) != selected_case)
                        continue;
                    full_source = input;
                    check_case(0, 0, complement);
                    full_source = NULL;
                    ++executed;
                }
                mpc_clear(input);
                gmp_randclear(random);
            }
            for (exact_kind = 1; exact_kind <= 5; ++exact_kind) {
                selected_case = 199 + exact_kind;
                if (case_filter && strtoul(case_filter, NULL, 10) != selected_case)
                    continue;
                check_case(0, 0, complement);
                ++executed;
            }
            exact_kind = 0;
            if (!case_filter || (strtoul(case_filter, NULL, 10) >= 300 && strtoul(case_filter, NULL, 10) < 308)) {
                mpc_t input;
                mpc_init2(input, selected_precision);
                for (unsigned n = 0; n < 8; ++n) {
                    selected_case = 300 + n;
                    if ((case_filter && strtoul(case_filter, NULL, 10) != selected_case) ||
                        (selected_precision == 1 && (n == 0 || n == 1)))
                        continue;
                    long shift = n == 5 || n == 6 ? -(long)((selected_precision + 192) / 3 + 16) +
                                                        (n == 5 ? -48 : 8) : -4000;
                    mpfr_set_d(mpc_realref(input), n == 4 ? 2 : n == 1 ? -.99 : .99, MPFR_RNDN);
                    mpfr_set_ui_2exp(mpc_imagref(input), 1, shift, MPFR_RNDN);
                    if (n == 1)
                        mpfr_neg(mpc_imagref(input), mpc_imagref(input), MPFR_RNDN);
                    if (n == 2 || n == 3) {
                        mpfr_swap(mpc_realref(input), mpc_imagref(input));
                        mpfr_set_d(mpc_imagref(input), n == 3 ? -.5 : .5, MPFR_RNDN);
                        if (n == 3)
                            mpfr_neg(mpc_realref(input), mpc_realref(input), MPFR_RNDN);
                    } else if (n == 7) {
                        mpfr_set_ui_2exp(mpc_realref(input), 1, -1000, MPFR_RNDN);
                        mpfr_set_ui_2exp(mpc_imagref(input), 1, -5000, MPFR_RNDN);
                    }
                    if (complement)
                        mpfr_ui_sub(mpc_realref(input), 1, mpc_realref(input), MPFR_RNDN);
                    full_source = input;
                    check_case(0, 0, complement);
                    full_source = NULL;
                    ++executed;
                }
                mpc_clear(input);
            }
        }
        printf("PASS public complex inverse errors p=%zu\n", selected_precision);
        fflush(stdout);
    }
    require(executed != 0, "non-empty selection");
    require(!num2_set_default_prec_bits(saved), "restore default precision");
    printf("PASS %zu assertions\n", assertions);
    return 0;
}
