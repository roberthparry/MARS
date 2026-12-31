/**
 * @file generate_lerch_precision.c
 * @brief Generate an independent full-precision Lerch regression from two wider MPC finite sums.
 *
 * This optional oracle utility emits SQL for the ordinary Number suite; it is never linked into MARS.
 * Exact dyadic operands, a conservative geometric tail bound and agreeing independently widened sums
 * provide a stored 8192-bit fixture without requiring an oracle library when ordinary tests run.
 */
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>
#include <mpc.h>

static void reference(mpc_t result, unsigned bits, unsigned extra)
{
    mpfr_prec_t working = bits + extra;
    mpc_t z, negative_order, shift, base, power, weight, term, sum;
    mpc_init2(z, working); mpc_init2(negative_order, working); mpc_init2(shift, working);
    mpc_init2(base, working); mpc_init2(power, working); mpc_init2(weight, working);
    mpc_init2(term, working); mpc_init2(sum, working);
    mpc_set_d_d(z, .3125, .125, MPC_RNDNN);
    mpc_set_d_d(negative_order, 15, -.125, MPC_RNDNN);
    mpc_set_d_d(shift, .375, .125, MPC_RNDNN);
    mpc_set_ui(weight, 1, MPC_RNDNN); mpc_set_ui(sum, 0, MPC_RNDNN);
    unsigned count = (bits + 1024) * 3 / 4, logarithm = 0;
    for (unsigned n = count + 1; n; n >>= 1) ++logarithm;
    /* |z|<3/8, |a|<1 and |s|<16. Beyond n=64 successive magnitudes decrease by
     * less than1/2. The omitted tail is below4*(N+1)^16*(3/8)^N; (3/8)^5<2^-7. */
    long bound = 2 + 16 * (long)logarithm - (long)(7 * count / 5);
    if (count < 64 || bound >= -(long)bits - 512) { fputs("Insufficient tail bound\n", stderr); exit(1); }
    for (unsigned n = 0; n < count; ++n) {
        mpc_add_ui(base, shift, n, MPC_RNDNN);
        mpc_pow(power, base, negative_order, MPC_RNDNN);
        mpc_mul(term, weight, power, MPC_RNDNN);
        mpc_add(sum, sum, term, MPC_RNDNN);
        mpc_mul(weight, weight, z, MPC_RNDNN);
    }
    mpc_set(result, sum, MPC_RNDNN);
    mpc_clear(z); mpc_clear(negative_order); mpc_clear(shift); mpc_clear(base);
    mpc_clear(power); mpc_clear(weight); mpc_clear(term); mpc_clear(sum);
}

int main(void)
{
    enum { bits = 8192, digits = 2476 };
    mpc_t first, second;
    mpc_init2(first, bits); mpc_init2(second, bits);
    reference(first, bits, 512); reference(second, bits, 768);
    if (!mpfr_equal_p(mpc_realref(first), mpc_realref(second)) ||
        !mpfr_equal_p(mpc_imagref(first), mpc_imagref(second))) {
        fputs("Independent reference roundings disagree\n", stderr); return 1;
    }
    puts("\n-- MPC finite Lerch sums at 8704 and 8960 bits agree after rounding both coordinates to 8192 bits.");
    puts("INSERT INTO number_guard_precision_cases(name,operation,input,expected,precision) VALUES");
    fputs("('lerch_retained_negative_complex_8192','10','0.3125+0.125i;-15+0.125i;0.375+0.125i','", stdout);
    mpfr_printf("%.*Rg%+.*Rgi", digits, mpc_realref(first), digits, mpc_imagref(first));
    puts("',8192) ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,"
         "expected=excluded.expected,precision=excluded.precision;");
    mpc_clear(first); mpc_clear(second);
    mpfr_free_cache();
    return ferror(stdout) ? 1 : 0;
}
