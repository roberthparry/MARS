/**
 * @file test_complex_root_extreme.c
 * @brief Persistent precision-dependent exponent-boundary checks for principal complex roots.
 *
 * Controlled floating construction supplies compact original dyadics near half the signed scale
 * limits. Independent MPC roots of exactly normalised coordinates are scaled by binary homogeneity;
 * two guard budgets verify both complete output coordinates without overflowing a reference input.
 * This is an ordinary correctness test. Reference exponent limits, host mode and Number2 defaults
 * are restored; no memory instrumentation or private representation layout is used.
 */
#include <fenv.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>
#include <sqlite3.h>

#include "number2-t.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"

static size_t assertions, cases, precision;
static unsigned selected;
static uint64_t state = UINT64_C(0xe6310ca24b1157d9);

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL extreme complex root id=%u p=%zu assertion=%zu mode=%d: %s\n",
                selected, precision, assertions, fegetround(), message);
        exit(1);
    }
}

static uint64_t next_word(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static void check(sqlite3_stmt *row)
{
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    selected = (unsigned)sqlite3_column_int(row, 0);
    /* A filtered case must construct the identical original words as the complete catalogue. */
    state = (UINT64_C(0xe6310ca24b1157d9) ^ (uint64_t)selected * UINT64_C(0x9e3779b97f4a7c15)) | 1;
    precision = (size_t)sqlite3_column_int(row, 1);
    int delta = sqlite3_column_int(row, 2), gap_kind = sqlite3_column_int(row, 3);
    unsigned signs = (unsigned)sqlite3_column_int(row, 4);
    bool upper = sqlite3_column_int(row, 5) != 0;
    int64_t top = upper ? INT64_MAX / 2 - (int64_t)(precision / 2) + delta :
                         INT64_MIN / 2 + (int64_t)(precision / 2) + delta;
    int64_t gap = gap_kind == 0 ? 0 : gap_kind == 1 ? 127 : 2 * (int64_t)precision;
    int64_t scale = top - (int64_t)(precision - 1), parity = (uint64_t)top & 1;
    int64_t root_scale = (top - parity) / 2;
    size_t count = (precision + 63) / 64;
    uint64_t real_words[count], imaginary_words[count];
    for (size_t i = 0; i < count; ++i) {
        real_words[i] = next_word();
        imaginary_words[i] = next_word();
    }
    unsigned high_bits = (unsigned)((precision - 1) % 64 + 1);
    uint64_t mask = high_bits == 64 ? UINT64_MAX : (UINT64_C(1) << high_bits) - 1;
    real_words[count - 1] = (real_words[count - 1] & mask) | (UINT64_C(1) << (high_bits - 1));
    imaginary_words[count - 1] = (imaginary_words[count - 1] & mask) | (UINT64_C(1) << (high_bits - 1));
    real_words[0] |= 1;
    imaginary_words[0] |= 1;
    require(!num2_set_default_prec_bits(precision), "selected original precision");
    number2_t real = num2_float_publish(numf_from_words(real_words, count, scale, signs & 1, precision));
    number2_t imaginary = num2_float_publish(numf_from_words(imaginary_words, count, scale - gap,
                                                            signs & 2, precision));
    number2_t source = num2_create_from_parts(real, imaginary);
    require(num2_is_valid(real) && num2_is_valid(imaginary) && num2_is_valid(source), "compact original dyadics");
    mpz_t r, i;
    mpz_inits(r, i, NULL);
    mpz_import(r, count, -1, sizeof(uint64_t), 0, 0, real_words);
    mpz_import(i, count, -1, sizeof(uint64_t), 0, 0, imaginary_words);
    mpc_t normalised, reference, expected, wider;
    mpc_init2(normalised, precision + 512);
    mpc_init2(reference, precision + 512);
    mpc_init2(expected, precision);
    mpc_init2(wider, precision);
    for (unsigned guard = 0; guard < 2; ++guard) {
        size_t working = precision + (guard ? 512 : 256);
        mpc_set_prec(normalised, working);
        mpc_set_prec(reference, working);
        mpfr_set_z_2exp(mpc_realref(normalised), r, parity - (int64_t)(precision - 1), MPFR_RNDN);
        mpfr_set_z_2exp(mpc_imagref(normalised), i, parity - (int64_t)(precision - 1) - gap, MPFR_RNDN);
        if (signs & 1)
            mpfr_neg(mpc_realref(normalised), mpc_realref(normalised), MPFR_RNDN);
        if (signs & 2)
            mpfr_neg(mpc_imagref(normalised), mpc_imagref(normalised), MPFR_RNDN);
        mpc_sqrt(reference, normalised, MPC_RNDNN);
        mpc_set(guard ? wider : expected, reference, MPC_RNDNN);
    }
    require(mpfr_equal_p(mpc_realref(expected), mpc_realref(wider)) &&
            mpfr_equal_p(mpc_imagref(expected), mpc_imagref(wider)), "two independent guard budgets");
    mpfr_mul_2si(mpc_realref(expected), mpc_realref(expected), root_scale, MPFR_RNDN);
    mpfr_mul_2si(mpc_imagref(expected), mpc_imagref(expected), root_scale, MPFR_RNDN);
    require(mpfr_number_p(mpc_realref(expected)) && mpfr_number_p(mpc_imagref(expected)), "finite homogeneous reference");
    mpfr_t observed;
    mpfr_init2(observed, precision);
    for (unsigned mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "host direction");
        number2_t answer = num2_sqrt(source);
        require(num2_is_valid(answer) && num2_is_finite(answer), "finite principal root");
        for (unsigned part = 0; part < 2; ++part) {
            number2_t component = part ? num2_imag_part(answer) : num2_real_part(answer);
            mpfr_srcptr target = part ? mpc_imagref(expected) : mpc_realref(expected);
            require(num2_get_prec_bits(component) == precision, "physical coordinate precision");
            require(test_num2_real_to_mpfr(component, observed) && mpfr_equal_p(observed, target),
                    "complete scaled coordinate");
            num2_destroy(&component);
        }
        num2_destroy(&answer);
        require(fegetround() == modes[mode], "host mode preserved");
    }
    mpfr_clear(observed);
    mpc_clear(normalised);
    mpc_clear(reference);
    mpc_clear(expected);
    mpc_clear(wider);
    mpz_clears(r, i, NULL);
    num2_destroy(&source);
    num2_destroy(&real);
    num2_destroy(&imaginary);
    ++cases;
}

/* Read persisted boundary identities and restore process-local reference and numerical policies. */
int main(void)
{
    mpfr_exp_t original_min = mpfr_get_emin(), original_max = mpfr_get_emax();
    size_t original_precision = num2_get_default_prec_bits();
    int original_mode = fegetround();
    require(!mpfr_set_emin(mpfr_get_emin_min()) && !mpfr_set_emax(mpfr_get_emax_max()), "reference exponent limits");
    const char *selection = getenv("NUMBER2_EXTREME_ROOT_CASE");
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database,
                           SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,delta,gap_kind,signs,upper_half "
                              "FROM complex_root_extreme_case WHERE ?1=0 OR id=?1 ORDER BY id", -1,
                              &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int(rows, 1, selection ? atoi(selection) : 0) == SQLITE_OK, "persistent boundary catalogue");
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW)
        check(rows);
    require(status == SQLITE_DONE && cases, "complete selected catalogue");
    sqlite3_finalize(rows);
    sqlite3_close(database);
    require(!mpfr_set_emin(original_min) && !mpfr_set_emax(original_max) &&
            !num2_set_default_prec_bits(original_precision) && !fesetround(original_mode), "restore policies");
    printf("PASS extreme complex roots: %zu cases, %zu assertions\n", cases, assertions);
    return 0;
}
