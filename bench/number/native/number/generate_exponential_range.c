/**
 * @file generate_exponential_range.c
 * @brief Optional independent captured source and compact exponential answers across reduction boundaries.
 *
 * The original neighbour stream is reconstructed at each input precision, including the rounded
 * logarithm-of-two half-integer products. Two wider reference exponentials must agree after final
 * rounding. Source and result exponents remain separate from their complete significands, including
 * magnitudes near two to the power sixty. SQL is written only to stdout; no candidate code or
 * catalogue mutation occurs, and ordinary tests never need an MPFR exponent policy.
 */
#include <gmp.h>
#include <mpfr.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned identity, sample;
static size_t precision;

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "Compact exponential reference failed at p=%zu sample=%u\n", precision, sample);
        exit(1);
    }
}

static void emit_value(mpfr_srcptr value)
{
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_exp_t scale = mpfr_get_z_2exp(magnitude, value);
    mpz_abs(magnitude, magnitude);
    char *hex = mpz_get_str(NULL, 16, magnitude);
    require(hex && mpfr_number_p(value) && !mpfr_zero_p(value));
    printf(",'%s',%ld,%u", hex, (long)scale, !!mpfr_signbit(value));
    free(hex);
    mpz_clear(magnitude);
}

static void emit_case(mpfr_srcptr captured)
{
    ++identity;
    ++sample;
    mpfr_t expected, confirmed;
    mpfr_inits2(precision, expected, confirmed, (mpfr_ptr)0);
    for (unsigned trial = 0; trial < 2; ++trial) {
        mpfr_t source, result;
        mpfr_inits2(precision + (trial ? 512 : 256), source, result, (mpfr_ptr)0);
        mpfr_set(source, captured, MPFR_RNDN);
        mpfr_exp(result, source, MPFR_RNDN);
        mpfr_set(trial ? confirmed : expected, result, MPFR_RNDN);
        mpfr_clears(source, result, (mpfr_ptr)0);
    }
    require(mpfr_number_p(expected) && !mpfr_zero_p(expected) && mpfr_equal_p(expected, confirmed));
    printf("INSERT INTO exponential_range_expected VALUES(%u,%zu,%u", identity, precision, sample);
    emit_value(captured);
    emit_value(expected);
    puts(") ON CONFLICT(id) DO UPDATE SET bits=excluded.bits,sample=excluded.sample,"
         "source_significand=excluded.source_significand,source_scale=excluded.source_scale,"
         "source_negative=excluded.source_negative,significand=excluded.significand,"
         "scale=excluded.scale,negative=excluded.negative;");
    mpfr_clears(expected, confirmed, (mpfr_ptr)0);
}

/* Retain every original source neighbour and precision while keeping enormous output exponents compact. */
int main(void)
{
    mpfr_exp_t old_min = mpfr_get_emin(), old_max = mpfr_get_emax();
    require(!mpfr_set_emin(MPFR_EMIN_MIN) && !mpfr_set_emax(MPFR_EMAX_MAX));
    puts("-- Independent complete-bit compact exponential reduction fixtures.");
    puts("CREATE TABLE IF NOT EXISTS exponential_range_expected (id INTEGER PRIMARY KEY,bits INTEGER NOT NULL,"
         "sample INTEGER NOT NULL,source_significand TEXT NOT NULL,source_scale INTEGER NOT NULL,"
         "source_negative INTEGER NOT NULL,significand TEXT NOT NULL,scale INTEGER NOT NULL,"
         "negative INTEGER NOT NULL,UNIQUE(bits,sample));");
    static const size_t budgets[] = {1, 2, 7, 31, 53, 64, 106, 128, 256, 1024, 4096, 8192};
    static const long values[] = {8, 9, 16, 32, 100, 257, 1024};
    static const unsigned exponents[] = {4, 9, 20, 60};
    for (unsigned p = 0; p < sizeof(budgets) / sizeof(*budgets); ++p) {
        precision = budgets[p];
        sample = 0;
        mpfr_t input, ln2, integer;
        mpfr_inits2(precision, input, ln2, integer, (mpfr_ptr)0);
        for (unsigned v = 0; v < sizeof(values) / sizeof(*values); ++v) {
            for (int side = -1; side <= 1; ++side) {
                mpfr_set_si(input, values[v], MPFR_RNDN);
                if (side < 0)
                    mpfr_nextbelow(input);
                else if (side > 0)
                    mpfr_nextabove(input);
                for (unsigned sign = 0; sign < 2; ++sign) {
                    if (sign)
                        mpfr_neg(input, input, MPFR_RNDN);
                    emit_case(input);
                }
            }
        }
        mpfr_const_log2(ln2, MPFR_RNDN);
        for (unsigned e = 0; e < sizeof(exponents) / sizeof(*exponents); ++e) {
            if (exponents[e] == 60 && precision < 64)
                continue;
            mpfr_set_ui_2exp(integer, 1, exponents[e], MPFR_RNDN);
            mpfr_add_d(integer, integer, .5, MPFR_RNDN);
            for (int side = -1; side <= 1; ++side) {
                mpfr_mul(input, integer, ln2, MPFR_RNDN);
                if (side < 0)
                    mpfr_nextbelow(input);
                else if (side > 0)
                    mpfr_nextabove(input);
                for (unsigned sign = 0; sign < 2; ++sign) {
                    if (sign)
                        mpfr_neg(input, input, MPFR_RNDN);
                    emit_case(input);
                }
            }
        }
        require(sample == (precision < 64 ? 60 : 66));
        mpfr_clears(input, ln2, integer, (mpfr_ptr)0);
    }
    require(identity == 762 && !mpfr_set_emin(old_min) && !mpfr_set_emax(old_max));
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
