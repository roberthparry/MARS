/**
 * @file generate_threaded_gaussian.c
 * @brief Optional independent complete-bit answers for simultaneous first-use Gaussian tests.
 *
 * The original one-eighth source and 106-bit result budget remain fixed. Direct error-function and
 * defining Gaussian-CDF references are restarted at 512 and 768 bits and agree after final rounding.
 * The ordinary concurrency fixture reads these two answers before releasing its first-use workers.
 * This utility writes SQL only, never invokes Number2 and is not run by a build or ordinary test.
 */
#include <gmp.h>
#include <mpfr.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static void require(bool condition)
{
    if (!condition) {
        fputs("Threaded Gaussian reference generation failed\n", stderr);
        exit(1);
    }
}

static void reference(mpfr_ptr output, bool cumulative, size_t work)
{
    mpfr_t value, root;
    mpfr_inits2(work, value, root, (mpfr_ptr)0);
    mpfr_set_ui_2exp(value, 1, -3, MPFR_RNDN);
    if (cumulative) {
        mpfr_sqrt_ui(root, 2, MPFR_RNDN);
        mpfr_div(value, value, root, MPFR_RNDN);
        mpfr_neg(value, value, MPFR_RNDN);
        mpfr_erfc(value, value, MPFR_RNDN);
        mpfr_div_2ui(value, value, 1, MPFR_RNDN);
    } else
        mpfr_erf(value, value, MPFR_RNDN);
    mpfr_set(output, value, MPFR_RNDN);
    mpfr_clears(value, root, (mpfr_ptr)0);
}

/* Persist both independently agreed controls without invoking numerical candidate code. */
int main(void)
{
    puts("-- Independent complete-bit simultaneous first-use Gaussian controls.");
    puts("CREATE TABLE IF NOT EXISTS threaded_gaussian_expected (id INTEGER PRIMARY KEY,bits INTEGER NOT NULL,"
         "significand TEXT NOT NULL,scale INTEGER NOT NULL,negative INTEGER NOT NULL);");
    for (unsigned operation = 0; operation < 2; ++operation) {
        mpfr_t expected, confirmed;
        mpfr_inits2(106, expected, confirmed, (mpfr_ptr)0);
        reference(expected, operation != 0, 512);
        reference(confirmed, operation != 0, 768);
        require(mpfr_number_p(expected) && mpfr_equal_p(expected, confirmed));
        mpz_t magnitude;
        mpz_init(magnitude);
        mpfr_exp_t scale = mpfr_get_z_2exp(magnitude, expected);
        mpz_abs(magnitude, magnitude);
        char *hex = mpz_get_str(NULL, 16, magnitude);
        require(hex != NULL);
        printf("INSERT INTO threaded_gaussian_expected VALUES(%u,106,'%s',%ld,%u) "
               "ON CONFLICT(id) DO UPDATE SET bits=excluded.bits,significand=excluded.significand,"
               "scale=excluded.scale,negative=excluded.negative;\n",
               operation + 1, hex, (long)scale, !!mpfr_signbit(expected));
        free(hex);
        mpz_clear(magnitude);
        mpfr_clears(expected, confirmed, (mpfr_ptr)0);
    }
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
