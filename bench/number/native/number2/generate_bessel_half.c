/**
 * @file generate_bessel_half.c
 * @brief Persist independently widened closed-cylinder answers for large exact arguments.
 *
 * This optional reference utility retains original rational coordinates and signed cut-bank zeros.
 * Two wider MPC evaluations must agree after final rounding before a native-test row is emitted.
 * Its external numerical libraries are never needed by the ordinary fixture consumer.
 */
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "bessel_half_reference.h"

static void require(bool condition)
{
    if (!condition) {
        fputs("Closed-cylinder fixture generation failed\n", stderr);
        exit(1);
    }
}

static void print_component(mpfr_srcptr value)
{
    mpz_t significand;
    mpz_init(significand);
    mpfr_exp_t scale = mpfr_zero_p(value) ? 0 : mpfr_get_z_2exp(significand, value);
    bool negative = mpfr_signbit(value) != 0;
    mpz_abs(significand, significand);
    char *hex = mpz_get_str(NULL, 16, significand);
    require(hex != NULL);
    printf(",'%s',%ld,%u", hex, (long)scale, negative);
    free(hex);
    mpz_clear(significand);
}

static void emit(unsigned source_id, unsigned family, long twice, unsigned ordinal,
                   mpq_srcptr real, mpq_srcptr imaginary, bool cartesian, bool negative_zero)
{
    static const size_t budgets[] = {1, 2, 53, 106, 256, 1024, 6656};
    char *real_text = mpq_get_str(NULL, 10, real), *imaginary_text = mpq_get_str(NULL, 10, imaginary);
    require(real_text && imaginary_text);
    size_t real_width = mpz_sizeinbase(mpq_numref(real), 2) + mpz_sizeinbase(mpq_denref(real), 2);
    size_t imaginary_width = mpz_sizeinbase(mpq_numref(imaginary), 2) + mpz_sizeinbase(mpq_denref(imaginary), 2);
    size_t width = real_width > imaginary_width ? real_width : imaginary_width;
    for (size_t budget = 0; budget < sizeof(budgets) / sizeof(*budgets); ++budget) {
        size_t bits = budgets[budget];
        mpc_t argument, work, expected, confirmed;
        mpc_init2(argument, bits + width + 1024); mpc_init2(work, bits + width + 1024);
        mpc_init2(expected, bits); mpc_init2(confirmed, bits);
        for (unsigned trial = 0; trial < 2; ++trial) {
            size_t working = bits + width + (trial ? 1024 : 512);
            mpc_set_prec(argument, working); mpc_set_prec(work, working);
            mpfr_set_q(mpc_realref(argument), real, MPFR_RNDN);
            mpfr_set_q(mpc_imagref(argument), imaginary, MPFR_RNDN);
            if (negative_zero)
                mpfr_set_zero(mpc_imagref(argument), -1);
            require(bessel_half_reference(family, twice, argument, work));
            mpc_set(trial ? confirmed : expected, work, MPC_RNDNN);
        }
        require(!mpc_cmp(expected, confirmed));
        size_t identity = source_id * 100000 + budget * 1000 + family * 100 + ordinal;
        printf("INSERT INTO bessel_half_case VALUES(%zu,%u,%ld,'%s','%s',%u,%u,%zu",
                identity, family, twice, real_text, imaginary_text, negative_zero, cartesian, bits);
        print_component(mpc_realref(expected));
        print_component(mpc_imagref(expected));
        puts(") ON CONFLICT(id) DO UPDATE SET family=excluded.family,twice_order=excluded.twice_order,"
             "real_source=excluded.real_source,imaginary_source=excluded.imaginary_source,"
             "imaginary_negative_zero=excluded.imaginary_negative_zero,cartesian=excluded.cartesian,bits=excluded.bits,"
             "real_significand=excluded.real_significand,real_scale=excluded.real_scale,real_negative=excluded.real_negative,"
             "imaginary_significand=excluded.imaginary_significand,imaginary_scale=excluded.imaginary_scale,"
             "imaginary_negative=excluded.imaginary_negative;");
        mpc_clear(argument); mpc_clear(work); mpc_clear(expected); mpc_clear(confirmed);
    }
    free(real_text); free(imaginary_text);
}

int main(void)
{
    static const struct {
        const char *real;
        const char *imaginary;
        unsigned exponent;
        bool wide_imaginary;
        bool thirds;
        bool cartesian;
        bool negative_zero;
        unsigned families;
    } sources[] = {
        {"1001",  "0",   0,    false, false, false, false, 0x3f},
        {"-1001", "0",   0,    false, false, false, false, 0x3f},
        {"-1001", "0",   0,    false, false, true,  false, 0x3f},
        {"-1001", "0",   0,    false, false, true,  true,  0x3f},
        {"0",     "1001",0,    false, false, true,  false, 0x3f},
        {"1001",  "1/4", 0,    false, false, true,  false, 0x3f},
        {"0",     "0",   200,  false, false, false, false, 0x15},
        {"0",     "0",   200,  false, true,  false, false, 0x15},
        {"1/4",   "0",   200,  true,  false, true,  false, 0x2a},
        {"1/4",   "0",   2048, true,  false, true,  false, 0x2a},
    };
    static const long orders[] = {-11, -5, -3, -1, 1, 3, 5, 11};
    puts("-- Independent closed-cylinder references; both widened roundings agree.");
    puts("CREATE TABLE IF NOT EXISTS bessel_half_case ("
         "id INTEGER PRIMARY KEY,family INTEGER NOT NULL,twice_order INTEGER NOT NULL,"
         "real_source TEXT NOT NULL,imaginary_source TEXT NOT NULL,imaginary_negative_zero INTEGER NOT NULL,"
         "cartesian INTEGER NOT NULL,bits INTEGER NOT NULL,"
         "real_significand TEXT NOT NULL,real_scale INTEGER NOT NULL,real_negative INTEGER NOT NULL,"
         "imaginary_significand TEXT NOT NULL,imaginary_scale INTEGER NOT NULL,imaginary_negative INTEGER NOT NULL);");
    mpq_t real, imaginary;
    mpq_inits(real, imaginary, NULL);
    for (unsigned source = 0; source < sizeof(sources) / sizeof(*sources); ++source) {
        require(!mpq_set_str(real, sources[source].real, 10) &&
                !mpq_set_str(imaginary, sources[source].imaginary, 10));
        if (sources[source].exponent) {
            mpq_ptr wide = sources[source].wide_imaginary ? imaginary : real;
            mpz_set_ui(mpq_numref(wide), 1);
            mpz_mul_2exp(mpq_numref(wide), mpq_numref(wide), sources[source].exponent);
            mpz_add_ui(mpq_numref(wide), mpq_numref(wide), 1);
            mpz_set_ui(mpq_denref(wide), sources[source].thirds ? 3 : 1);
        }
        mpq_canonicalize(real); mpq_canonicalize(imaginary);
        for (unsigned family = 0; family < 6; ++family) {
            if (!(sources[source].families & (1u << family)))
                continue;
            for (unsigned order = 0; order < sizeof(orders) / sizeof(*orders); ++order) {
                long twice = orders[order];
                if (family != 5 && (twice < -3 || twice > 3))
                    continue;
                if ((family == 2 || family == 3) && twice > 1)
                    continue;
                emit(source + 1, family, twice, order, real, imaginary,
                        sources[source].cartesian, sources[source].negative_zero);
            }
        }
    }
    mpq_clears(real, imaginary, NULL);
    return fflush(stdout) == EOF || ferror(stdout);
}
