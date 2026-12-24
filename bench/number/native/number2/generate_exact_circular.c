/**
 * @file generate_exact_circular.c
 * @brief Generate exact circular reference rows, including reciprocal carry boundaries.
 *
 * This optional reference utility evaluates original rational sources at two independently
 * widened precisions. Equal final dyadic answers become persistent native-test fixtures.
 * Additional dyadic angles put reciprocals immediately around an integer-headroom boundary.
 * Odd-offset phase cohorts preserve changing-input cases, including a high-precision
 * cosecant particularly close to a target rounding midpoint.
 * The ordinary numerical library and its tests do not use an external numerical engine.
 */
#include <gmp.h>
#include <mpfr.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static void require(int condition)
{
    if (!condition) {
        fputs("Exact circular fixture generation failed\n", stderr);
        exit(1);
    }
}

static void emit_rows(unsigned source_id, mpq_srcptr fraction, bool focused)
{
    static const size_t budgets[] = {
        53, 106, 256, 1024, 6656, 1, 2, 7, 24, 511, 512, 513, 1185, 1186, 1187, 31, 32, 33, 255, 257
    };
    static int (*const methods[])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {
        mpfr_sin, mpfr_cos, mpfr_tan, mpfr_sec, mpfr_csc, mpfr_cot
    };
    size_t numerator_bits = mpz_sizeinbase(mpq_numref(fraction), 2);
    size_t denominator_bits = mpz_sizeinbase(mpq_denref(fraction), 2);
    size_t source_bits = numerator_bits > denominator_bits ? numerator_bits : denominator_bits;
    char *text = mpq_get_str(NULL, 10, fraction);
    require(text != NULL);
    mpz_t mantissa;
    mpz_init(mantissa);
    for (size_t budget = 0; budget < sizeof(budgets) / sizeof(*budgets); ++budget) {
        size_t bits = budgets[budget];
        if (focused && bits != 53)
            continue;
        /* Retain all original budget identities; boundary extensions use one baseline
         * and the independently identified close-midpoint phase. */
        if (budget >= 9 && source_id != 1 && source_id != 37)
            continue;
        mpfr_t input, work, expected, wider;
        mpfr_init2(input, bits + source_bits + 1024);
        mpfr_init2(work, bits + source_bits + 1024);
        mpfr_init2(expected, bits);
        mpfr_init2(wider, bits);
        for (unsigned operation = 0; operation < 22; ++operation) {
            if (focused && operation >= 6 && operation < 14)
                continue;
            for (unsigned trial = 0; trial < 2; ++trial) {
                mpfr_set_prec(input, bits + source_bits + (trial ? 1024 : 512));
                mpfr_set_prec(work, mpfr_get_prec(input));
                mpfr_set_q(input, fraction, MPFR_RNDN);
                if (operation < sizeof(methods) / sizeof(*methods))
                    methods[operation](work, input, MPFR_RNDN);
                else if (operation < 14) {
                    unsigned profile = operation - 6;
                    bool cosine = (profile & 2) == 0, positive = (profile & 1) != 0;
                    (cosine ? mpfr_cos : mpfr_sin)(work, input, MPFR_RNDN);
                    if (positive)
                        mpfr_add_ui(work, work, 1, MPFR_RNDN);
                    else
                        mpfr_ui_sub(work, 1, work, MPFR_RNDN);
                    if (profile >= 4)
                        mpfr_div_2ui(work, work, 1, MPFR_RNDN);
                } else {
                    unsigned function = (operation - 14) / 2;
                    bool imaginary = (operation & 1) != 0;
                    if (function >= 2) {
                        if (function == 2)
                            mpfr_const_log2(work, MPFR_RNDN);
                        else {
                            mpfr_set_ui(work, 10, MPFR_RNDN);
                            mpfr_log(work, work, MPFR_RNDN);
                        }
                        mpfr_mul(work, work, input, MPFR_RNDN);
                        (imaginary ? mpfr_sin : mpfr_cos)(work, work, MPFR_RNDN);
                    } else
                        (imaginary ? mpfr_sin : mpfr_cos)(work, input, MPFR_RNDN);
                    if (function == 1 && !imaginary)
                        mpfr_sub_ui(work, work, 1, MPFR_RNDN);
                }
                mpfr_set(trial ? wider : expected, work, MPFR_RNDN);
            }
            require(mpfr_equal_p(expected, wider) && mpfr_number_p(expected));
            mpfr_exp_t scale = mpfr_get_z_2exp(mantissa, expected);
            int negative = mpz_sgn(mantissa) < 0;
            mpz_abs(mantissa, mantissa);
            char *hex = mpz_get_str(NULL, 16, mantissa);
            require(hex != NULL);
            size_t identity = source_id * 10000 + budget * 100 + operation;
            printf("INSERT INTO exact_circular_case VALUES(%zu,%u,'%s',%zu,%u,'%s',%ld,%d) "
                   "ON CONFLICT(id) DO UPDATE SET source_id=excluded.source_id,source=excluded.source,"
                   "bits=excluded.bits,operation=excluded.operation,significand=excluded.significand,"
                   "scale=excluded.scale,negative=excluded.negative;\n",
                   identity, source_id, text, bits, operation, hex, (long)scale, negative);
            free(hex);
        }
        mpfr_clears(input, work, expected, wider, (mpfr_ptr)0);
    }
    mpz_clear(mantissa);
    free(text);
}

int main(void)
{
    static const struct {
        unsigned exponent;
        int offset;
        unsigned denominator;
        int negative;
    } sources[] = {
        {200, 1, 1, 0}, {200, 1, 3, 0}, {200, 1, 1024, 0}, {512, 7, 1, 0},
        {2048, 0, 1, 0}, {200, 1, 3, 1}, {200, -1, 1, 0}, {0, 0, 3, 0}, {2048, 1, 1, 0}
    };
    puts("-- Exact original-angle fixtures; independently agreed at two wider MPFR budgets.");
    puts("CREATE TABLE IF NOT EXISTS exact_circular_case ("
         "id INTEGER PRIMARY KEY, source_id INTEGER NOT NULL, source TEXT NOT NULL, bits INTEGER NOT NULL,"
         "operation INTEGER NOT NULL, significand TEXT NOT NULL, scale INTEGER NOT NULL, negative INTEGER NOT NULL);");
    mpq_t fraction;
    mpq_init(fraction);
    for (size_t source = 0; source < sizeof(sources) / sizeof(*sources); ++source) {
        mpz_set_ui(mpq_numref(fraction), 1);
        mpz_mul_2exp(mpq_numref(fraction), mpq_numref(fraction), sources[source].exponent);
        if (sources[source].offset < 0)
            mpz_sub_ui(mpq_numref(fraction), mpq_numref(fraction), (unsigned)-sources[source].offset);
        else
            mpz_add_ui(mpq_numref(fraction), mpq_numref(fraction), (unsigned)sources[source].offset);
        if (sources[source].negative)
            mpz_neg(mpq_numref(fraction), mpq_numref(fraction));
        mpz_set_ui(mpq_denref(fraction), sources[source].denominator);
        mpq_canonicalize(fraction);
        emit_rows((unsigned)source + 1, fraction, false);
    }
    mpfr_t angle, centre, step, shifted;
    mpfr_inits2(2048, angle, centre, step, shifted, (mpfr_ptr)0);
    mpfr_set_ui_2exp(angle, 1, -3, MPFR_RNDN);
    mpfr_acos(angle, angle, MPFR_RNDN);
    mpfr_const_pi(centre, MPFR_RNDN);
    mpfr_mul_2ui(centre, centre, 200, MPFR_RNDN);
    mpfr_add(centre, centre, angle, MPFR_RNDN);
    mpfr_set_ui_2exp(step, 1, -300, MPFR_RNDN);
    for (unsigned side = 0; side < 3; ++side) {
        if (!side)
            mpfr_sub(shifted, centre, step, MPFR_RNDN);
        else if (side == 1)
            mpfr_set(shifted, centre, MPFR_RNDN);
        else
            mpfr_add(shifted, centre, step, MPFR_RNDN);
        mpfr_get_q(fraction, shifted);
        emit_rows(10 + side, fraction, false);
    }
    mpfr_clears(angle, centre, step, shifted, (mpfr_ptr)0);
    for (unsigned sample = 0; sample < 16; ++sample) {
        mpz_set_ui(mpq_numref(fraction), 1);
        mpz_mul_2exp(mpq_numref(fraction), mpq_numref(fraction), 200);
        mpz_add_ui(mpq_numref(fraction), mpq_numref(fraction), 17 * (sample + 1));
        mpz_set_ui(mpq_denref(fraction), 1);
        emit_rows(13 + sample, fraction, true);
    }
    static const unsigned exponents[] = {200, 2048};
    for (unsigned exponent = 0; exponent < sizeof(exponents) / sizeof(*exponents); ++exponent) {
        for (unsigned sample = 1; sample < 8; ++sample) {
            mpz_set_ui(mpq_numref(fraction), 1);
            mpz_mul_2exp(mpq_numref(fraction), mpq_numref(fraction), exponents[exponent]);
            mpz_add_ui(mpq_numref(fraction), mpq_numref(fraction), 2 * sample + 1);
            mpz_set_ui(mpq_denref(fraction), 1);
            emit_rows(29 + 7 * exponent + sample - 1, fraction, false);
        }
    }
    mpq_clear(fraction);
    return fflush(stdout) == EOF || ferror(stdout);
}
