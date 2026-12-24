/**
 * @file generate_nearest_integer.c
 * @brief Optional reproduction of the original exact-dyadic nearest-even fixture stream.
 *
 * The original seeded magnitude sequence, midpoint substitutions, scale boundaries and signs are
 * retained verbatim. Exact source bits and complete nearest-even integer answers are emitted as
 * SQL using GMP and MPFR independently of Number2. The catalogue is not opened or modified; this
 * utility is never invoked by ordinary tests, builds, installation or application startup.
 */
#include <gmp.h>
#include <mpfr.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static void emit(unsigned identity, size_t budget, unsigned sample, int top, mpz_srcptr magnitude,
        int64_t scale, unsigned negative, size_t bits, mpz_srcptr answer)
{
    char *source_hex = mpz_get_str(NULL, 16, magnitude);
    char *answer_hex = mpz_get_str(NULL, 16, answer);
    char *answer_decimal = mpz_get_str(NULL, 10, answer);
    if (!source_hex || !answer_hex || !answer_decimal)
        exit(1);
    const char *unsigned_hex = answer_hex + (mpz_sgn(answer) < 0);
    printf("INSERT INTO nearest_integer_case VALUES(%u,%zu,%u,%d,'%s',%lld,%u,%zu,'%s',0,%u,'%s');\n",
            identity, budget, sample, top, source_hex, (long long)scale, negative, bits,
            unsigned_hex, mpz_sgn(answer) < 0, answer_decimal);
    free(source_hex);
    free(answer_hex);
    free(answer_decimal);
}

/* Reproduce every original source and expected exact integer without evaluating candidate code. */
int main(void)
{
    const size_t budgets[] = {1, 2, 16, 32, 64, 65, 128, 137, 1024, 6656};
    const int tops[] = {-10000, -4, -1, 0, 1, 15, 16, 31, 32, 63, 64, 65, 127, 128, 137};
    puts("-- Original seeded exact-dyadic stream and independent nearest-even integer answers.");
    puts("CREATE TABLE IF NOT EXISTS nearest_integer_case ("
         "id INTEGER PRIMARY KEY,budget INTEGER NOT NULL,sample INTEGER NOT NULL,top INTEGER NOT NULL,"
         "significand TEXT NOT NULL,scale INTEGER NOT NULL,negative INTEGER NOT NULL,bits INTEGER NOT NULL,"
         "answer_significand TEXT NOT NULL,answer_scale INTEGER NOT NULL CHECK(answer_scale=0),"
         "answer_negative INTEGER NOT NULL,answer_decimal TEXT NOT NULL,UNIQUE(budget,sample,top,negative));");
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 0x5a19f3u);
    mpz_t magnitude, answer;
    mpz_inits(magnitude, answer, (mpz_ptr)0);
    mpfr_t source;
    mpfr_init2(source, 6656);
    unsigned identity = 0;
    for (size_t b = 0; b < sizeof(budgets) / sizeof(*budgets); ++b) {
        size_t precision = budgets[b];
        for (unsigned sample = 0; sample < 24; ++sample) {
            mpz_urandomb(magnitude, random, precision);
            if (sample < 4)
                mpz_set_ui(magnitude, 2 * sample + 1);
            else if (sample < 8) {
                mpz_set_ui(magnitude, 1);
                mpz_mul_2exp(magnitude, magnitude, precision);
                mpz_sub_ui(magnitude, magnitude, 2 * sample - 7);
                if (mpz_sgn(magnitude) < 0)
                    mpz_neg(magnitude, magnitude);
            }
            if (!sample)
                mpz_set_ui(magnitude, 0);
            size_t bits = mpz_sizeinbase(magnitude, 2);
            mpfr_set_prec(source, bits < 2 ? 2 : bits);
            for (size_t t = 0; t < sizeof(tops) / sizeof(*tops); ++t) {
                int64_t scale = tops[t] - (int64_t)bits;
                for (unsigned negative = 0; negative < 2; ++negative) {
                    mpfr_set_z(source, magnitude, MPFR_RNDN);
                    mpfr_mul_2si(source, source, scale, MPFR_RNDN);
                    if (negative)
                        mpfr_neg(source, source, MPFR_RNDN);
                    mpfr_get_z(answer, source, MPFR_RNDN);
                    emit(++identity, precision, sample, tops[t], magnitude, scale, negative, bits, answer);
                }
            }
        }
    }
    mpfr_clear(source);
    mpz_clears(magnitude, answer, (mpz_ptr)0);
    gmp_randclear(random);
    mpfr_free_cache();
    return identity != 7200 || fflush(stdout) == EOF || ferror(stdout);
}
