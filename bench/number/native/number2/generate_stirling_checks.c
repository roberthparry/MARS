/**
 * @file generate_stirling_checks.c
 * @brief Optional independent exact rational and finite Stirling coefficient expectations.
 *
 * The original triangular rational recurrence reconstructs the first 128 coefficients without
 * using the candidate's recovery algorithms. Higher orders retain the independent factorial/zeta
 * formula and agreement at two wider MPFR budgets. SQL contains exact canonical ratios and every
 * complete rounded finite coefficient. This utility never calls Number2, supplies implementation
 * coefficients, changes catalogue storage or runs merely as part of building an ordinary test.
 */
#include <gmp.h>
#include <mpfr.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static size_t order;

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "Stirling reference generation failed at order %zu\n", order);
        exit(1);
    }
}

static void emit_finite(mpfr_srcptr value)
{
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_exp_t scale = mpfr_get_z_2exp(magnitude, value);
    mpz_abs(magnitude, magnitude);
    char *hex = mpz_get_str(NULL, 16, magnitude);
    require(hex && mpfr_number_p(value));
    printf("INSERT INTO stirling_expected VALUES(%zu,%ld,'%s',%ld,%u) ON CONFLICT(coefficient_order,bits) "
           "DO UPDATE SET significand=excluded.significand,scale=excluded.scale,negative=excluded.negative;\n",
           order, (long)mpfr_get_prec(value), hex, (long)scale, !!mpfr_signbit(value));
    free(hex);
    mpz_clear(magnitude);
}

static void triangular(void)
{
    mpq_t table[257], expected;
    mpq_init(expected);
    for (size_t i = 0; i < 257; ++i)
        mpq_init(table[i]);
    static const size_t precisions[] = {1, 7, 53, 106, 256, 1024};
    for (size_t degree = 0; degree < 257; ++degree) {
        mpq_set_ui(table[degree], 1, degree + 1);
        for (size_t j = degree; j; --j) {
            mpq_sub(table[j - 1], table[j - 1], table[j]);
            mpz_mul_ui(mpq_numref(table[j - 1]), mpq_numref(table[j - 1]), j);
            mpq_canonicalize(table[j - 1]);
        }
        if (!degree || degree & 1)
            continue;
        order = degree / 2;
        mpq_set(expected, table[0]);
        mpz_mul_ui(mpq_denref(expected), mpq_denref(expected), degree * (degree - 1));
        mpq_canonicalize(expected);
        char *numerator = mpz_get_str(NULL, 10, mpq_numref(expected));
        char *denominator = mpz_get_str(NULL, 10, mpq_denref(expected));
        require(numerator && denominator);
        printf("INSERT INTO stirling_exact_expected VALUES(%zu,'%s','%s') ON CONFLICT(coefficient_order) "
               "DO UPDATE SET numerator=excluded.numerator,denominator=excluded.denominator;\n",
               order, numerator, denominator);
        free(numerator);
        free(denominator);
        for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            mpfr_t rounded;
            mpfr_init2(rounded, precisions[p]);
            mpfr_set_q(rounded, expected, MPFR_RNDN);
            emit_finite(rounded);
            mpfr_clear(rounded);
        }
    }
    for (size_t i = 0; i < 257; ++i)
        mpq_clear(table[i]);
    mpq_clear(expected);
}

static void wider(void)
{
    static const size_t orders[] = {193, 256, 511, 512, 1024};
    static const size_t precisions[] = {7, 53, 106, 256, 1024, 2048};
    for (unsigned n = 0; n < sizeof(orders) / sizeof(*orders); ++n) {
        order = orders[n];
        for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            mpfr_t expected, confirmed;
            mpfr_inits2(precisions[p], expected, confirmed, (mpfr_ptr)0);
            for (unsigned trial = 0; trial < 2; ++trial) {
                mpfr_t pi, zeta, power, factorial;
                mpfr_inits2(precisions[p] + (trial ? 512 : 256), pi, zeta, power, factorial, (mpfr_ptr)0);
                mpfr_const_pi(pi, MPFR_RNDN);
                mpfr_mul_2ui(pi, pi, 1, MPFR_RNDN);
                mpfr_pow_ui(power, pi, 2 * order, MPFR_RNDN);
                mpfr_zeta_ui(zeta, 2 * order, MPFR_RNDN);
                mpfr_fac_ui(factorial, 2 * order - 2, MPFR_RNDN);
                mpfr_mul(zeta, zeta, factorial, MPFR_RNDN);
                mpfr_mul_2ui(zeta, zeta, 1, MPFR_RNDN);
                mpfr_div(zeta, zeta, power, MPFR_RNDN);
                if (!(order & 1))
                    mpfr_neg(zeta, zeta, MPFR_RNDN);
                mpfr_set(trial ? confirmed : expected, zeta, MPFR_RNDN);
                mpfr_clears(pi, zeta, power, factorial, (mpfr_ptr)0);
            }
            require(mpfr_equal_p(expected, confirmed) && mpfr_signbit(expected) == mpfr_signbit(confirmed));
            emit_finite(expected);
            mpfr_clears(expected, confirmed, (mpfr_ptr)0);
        }
    }
}

/* Emit the retained exact recurrence and separately widened higher-order formula expectations. */
int main(void)
{
    puts("-- Exact independent recurrence and complete finite Stirling expectations.");
    puts("CREATE TABLE IF NOT EXISTS stirling_exact_expected (coefficient_order INTEGER PRIMARY KEY,"
         "numerator TEXT NOT NULL,denominator TEXT NOT NULL);");
    puts("CREATE TABLE IF NOT EXISTS stirling_expected (coefficient_order INTEGER NOT NULL,bits INTEGER NOT NULL,"
         "significand TEXT NOT NULL,scale INTEGER NOT NULL,negative INTEGER NOT NULL,PRIMARY KEY(coefficient_order,bits));");
    triangular();
    wider();
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
