/**
 * @file check_reference_values.c
 * @brief Verify benchmark source transport independently of numerical-function timings.
 *
 * Native and variable-precision Number fixtures retain each requested coordinate bit and both
 * zero signs. This ordinary developer check catches constructor, coercion and export mistakes
 * before any function's performance can be accepted. No candidate arithmetic supplies expected values.
 */
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>

#include "legacy_number-t.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

int main(void)
{
    const unsigned precisions[] = {1, 7, 53, 64, 106, 192, 256, 1024, 6656};
    const double values[] = {0, .125, .5, 1e-100};
    size_t checked = 0;
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        mpc_t source, captured;
        mpc_init2(source, precisions[p]);
        mpc_init2(captured, precisions[p]);
        for (size_t real = 0; real < sizeof(values) / sizeof(*values); ++real)
            for (size_t imaginary = 0; imaginary < sizeof(values) / sizeof(*values); ++imaginary)
                for (unsigned signs = 0; signs < 4; ++signs) {
                    mpfr_set_d(mpc_realref(source), signs & 1 ? -values[real] : values[real], MPFR_RNDN);
                    mpfr_set_d(mpc_imagref(source), signs & 2 ? -values[imaginary] : values[imaginary], MPFR_RNDN);
                    legacy_number_t fixture = bench_number_from_mpc(source, precisions[p]);
                    bool ok = bench_number_to_mpc(fixture, captured) && !mpc_cmp(source, captured) &&
                        legacy_num_get_effective_prec_bits(fixture) == precisions[p] &&
                        (!mpfr_zero_p(mpc_realref(source)) ||
                         !!mpfr_signbit(mpc_realref(source)) == !!mpfr_signbit(mpc_realref(captured))) &&
                        (!mpfr_zero_p(mpc_imagref(source)) ||
                         !!mpfr_signbit(mpc_imagref(source)) == !!mpfr_signbit(mpc_imagref(captured)));
                    if (!ok) {
                        fprintf(stderr, "FAIL reference transport p=%u real=%zu imaginary=%zu signs=%u\n",
                                precisions[p], real, imaginary, signs);
                        abort();
                    }
                    legacy_num_destroy(&fixture);
                    ++checked;
                }
        for (unsigned signs = 0; signs < 4; ++signs) {
            mpc_t wider;
            mpc_init2(wider, precisions[p] + 64);
            mpfr_set_si_2exp(mpc_realref(wider), signs & 1 ? -1 : 1, 20000, MPFR_RNDN);
            mpfr_set_si_2exp(mpc_imagref(wider), signs & 2 ? -1 : 1, -20001, MPFR_RNDN);
            mpc_set(source, wider, MPC_RNDNN);
            legacy_number_t fixture = bench_number_from_mpc(wider, precisions[p] + 64);
            legacy_number_t rounded = legacy_num_const_prec(fixture, precisions[p]);
            bool ok = legacy_num_is_finite(rounded) && legacy_num_get_effective_prec_bits(rounded) == precisions[p] &&
                bench_number_to_mpc(rounded, captured) && !mpc_cmp(source, captured) &&
                !legacy_num_set_prec_bits(&fixture, precisions[p]) &&
                legacy_num_get_effective_prec_bits(fixture) == precisions[p] &&
                bench_number_to_mpc(fixture, captured) && !mpc_cmp(source, captured);
            if (!ok) {
                fprintf(stderr, "FAIL wide exponent reference rounding p=%u signs=%u\n", precisions[p], signs);
                abort();
            }
            legacy_num_destroy(&fixture);
            legacy_num_destroy(&rounded);
            mpc_clear(wider);
            ++checked;
        }
        mpc_clear(captured);
        mpc_clear(source);
    }
    mpfr_free_cache();
    printf("PASS %zu precision-and-sign reference fixtures\n", checked);
    return 0;
}
