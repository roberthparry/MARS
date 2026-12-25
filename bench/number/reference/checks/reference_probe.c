/**
 * @file reference_probe.c
 * @brief Compile, link and run the external numerical benchmark dependencies.
 *
 * This standalone developer probe is built only when reference benchmarks are requested. It exercises one
 * integer, real and complex operation to verify the installed headers and libraries agree. Production builds
 * and ordinary regression suites neither compile this source nor require its development packages.
 */
#include <gmp.h>
#include <mpfr.h>
#include <mpc.h>

int main(void)
{
    mpz_t integer;
    mpfr_t real;
    mpc_t complex_value;
    mpz_init_set_ui(integer, 1);
    mpfr_init2(real, 128);
    mpc_init2(complex_value, 128);
    mpfr_set_z(real, integer, MPFR_RNDN);
    mpc_set_fr(complex_value, real, MPC_RNDNN);
    int failed = mpc_cmp_si_si(complex_value, 1, 0) != 0;
    mpc_clear(complex_value);
    mpfr_clear(real);
    mpz_clear(integer);
    return failed;
}
