/**
 * @file test_numf_periodic.c
 * @brief Independent pi-scaled sine/cosine work checks at exact periods and tiny complementary distances.
 *
 * Persistent rational fixtures are constructed independently with Number2 and reference rational
 * arithmetic. MPFR sinpi/cospi supply independent values without multiplying a rounded pi by a large
 * argument. Tests check a guarded work-error allowance, exact zero/unit identities, physical precision,
 * source preservation and all four hardware rounding directions. These are ordinary numerical tests.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpfr.h>
#include <sqlite3.h>

#include "number2-t.h"
#define MARS_NUMBER2_MATH_INTERNAL_ACCESS
#include "number2_math_internal.h"
#define MARS_NUMBER2_REAL_INTERNAL_ACCESS
#include "number2_real_internal.h"

static unsigned selected;
static size_t assertions, precision;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL periodic case=%u p=%zu assertion=%zu errno=%d: %s\n",
                selected, precision, assertions, errno, message);
        abort();
    }
}

static bool capture(const numf_t *source, mpfr_ptr output)
{
    numf_view_t view;
    if (!numf_borrow(source, &view)) return false;
    mpz_t word;
    mpz_init(word);
    mpz_import(word, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
    if (view.negative) mpz_neg(word, word);
    mpfr_set_z_2exp(output, word, view.scale, MPFR_RNDN);
    if (!view.count) mpfr_set_zero(output, view.negative ? -1 : 1);
    mpz_clear(word);
    return true;
}

static void check(sqlite3_stmt *row)
{
    selected = (unsigned)sqlite3_column_int(row, 0);
    const char *base_text = (const char *)sqlite3_column_text(row, 1);
    unsigned bits = (unsigned)sqlite3_column_int(row, 2);
    bool subtract = sqlite3_column_int(row, 3) < 0;
    NUM2_SCOPE(scope);
    require(scope && !num2_set_default_prec_bits(precision), "independent original source scope and precision");
    number2_t base = num2_create_from_string(base_text), delta = bits ? num2_ldexp(NUM2_ONE, -(int)bits) : NUM2_ZERO;
    number2_t exact = subtract ? num2_sub(base, delta) : num2_add(base, delta);
    require(num2_is_valid(exact) && num2_is_exact(exact), "exact dyadic original before floating capture");
    size_t source_precision = bits + 512 > precision + 64 ? bits + 512 : precision + 64;
    numr_t real = numr_from_exact(exact);
    numf_t *source = numr_float_copy(&real, source_precision);
    numr_destroy(&real);
    require(source != NULL, "complete original finite capture");
    mpq_t original, adjustment;
    mpq_inits(original, adjustment, NULL);
    require(!mpq_set_str(original, base_text, 10), "independent rational base");
    if (bits) {
        mpq_set_ui(adjustment, 1, 1); mpq_div_2exp(adjustment, adjustment, bits);
        if (subtract) mpq_sub(original, original, adjustment);
        else mpq_add(original, original, adjustment);
    }
    mpfr_t input, actual, expected, error;
    mpfr_inits2(source_precision + 128, input, actual, expected, error, (mpfr_ptr)0);
    mpfr_set_q(input, original, MPFR_RNDN);
    require(capture(source, actual) && mpfr_equal_p(input, actual), "independently exact original source bits");
    numf_t *reduced = numf_periodic_two(source);
    mpfr_fmod_ui(expected, input, 2, MPFR_RNDN);
    require(reduced && capture(reduced, actual) && mpfr_equal_p(actual, expected) &&
            numf_precision(reduced) == source_precision, "exact original two-period residue and parity");
    numf_free(reduced);
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int previous = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "select host direction");
        numf_t *sine = NULL, *cosine = NULL;
        require(numf_sincos_pi_work(source, precision, &sine, &cosine), "native paired periodic work");
        const numf_t *parts[] = {sine, cosine};
        for (unsigned part = 0; part < 2; ++part) {
            if (part) mpfr_cospi(expected, input, MPFR_RNDN);
            else mpfr_sinpi(expected, input, MPFR_RNDN);
            require(capture(parts[part], actual) && numf_precision(parts[part]) == precision,
                    "independent stored result export and physical precision");
            if (mpfr_zero_p(expected) || mpfr_cmpabs_ui(expected, 1) == 0)
                require(mpfr_equal_p(actual, expected), "exact period zeros and units");
            else {
                mpfr_sub(error, actual, expected, MPFR_RNDN); mpfr_abs(error, error, MPFR_RNDN);
                require(mpfr_cmp_ui_2exp(error, 1, mpfr_get_exp(expected) - (long)precision + 6) <= 0,
                        "independent relative guarded-work error within64 work ulps");
            }
        }
        require(capture(source, actual) && mpfr_equal_p(input, actual) &&
                numf_precision(source) == source_precision && fegetround() == modes[mode] &&
                num2_get_default_prec_bits() == precision, "source, defaults and host direction unchanged");
        numf_free(sine); numf_free(cosine);
    }
    require(!fesetround(previous), "restore host direction");
    mpfr_clears(input, actual, expected, error, (mpfr_ptr)0);
    mpq_clears(original, adjustment, NULL);
    numf_free(source);
}

static void controls(void)
{
    numf_t *source = numf_from_words(NULL, 0, 0, true, 53), *sine = NULL, *cosine = NULL;
    require(source && numf_sincos_pi_work(source, 53, &sine, &cosine) &&
            numf_is_zero(sine) && numf_signbit(sine) && numf_to_double(cosine) == 1.0,
            "negative integer zero has odd sine and positive unit cosine");
    numf_t *saved = sine;
    errno = 0;
    require(!numf_sincos_pi_work(source, 1, &sine, &cosine) && errno == EINVAL && sine == saved,
            "invalid work budget preserves existing destinations");
    errno = 0;
    require(!numf_sincos_pi_work(source, 53, &sine, &sine) && errno == EINVAL && sine == saved,
            "aliased output destinations reject without transfer");
    numf_free(source); numf_free(sine); numf_free(cosine);
}

int main(void)
{
    size_t previous = num2_get_default_prec_bits();
    int mode = fegetround();
    const char *selection = getenv("NUMBER2_PERIODIC_CASE"), *bits = getenv("NUMBER2_PERIODIC_BITS");
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT * FROM periodic_pi_case WHERE ?1=0 OR id=?1 ORDER BY id",
                              -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int(rows, 1, selection ? atoi(selection) : 0) == SQLITE_OK, "persistent period fixtures");
    const size_t budgets[] = {32, 53, 106, 128, 256, 6656};
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        ++count;
        for (unsigned index = 0; index < (bits ? 1 : sizeof(budgets) / sizeof(*budgets)); ++index) {
            precision = bits ? (size_t)strtoul(bits, NULL, 10) : budgets[index];
            check(rows);
        }
    }
    require(status == SQLITE_DONE && count, "complete selected periodic fixture inventory");
    sqlite3_finalize(rows); sqlite3_close(database);
    controls();
    require(!num2_set_default_prec_bits(previous) && !fesetround(mode), "restore calling defaults and host mode");
    printf("PASS pi-scaled periodic work: %u fixtures, %zu assertions\n", count, assertions);
    return 0;
}
