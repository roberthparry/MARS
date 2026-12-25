/**
 * @file test_sinc_original.c
 * @brief Check sinc recapture of exact fractional and growing named Cartesian components.
 *
 * Each independently widened reference regenerates the mathematical inputs before evaluating the selected family.
 * All host modes, original owners, defaults and final component precision are checked through the
 * public API. The reference implementation remains outside the numerical archive.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number-t.h"
#include "test_numeric_reference.h"

static size_t assertions, precision, result_precision;
static unsigned selected_case, selected_mode;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL original %s p=%zu case=%u mode=%u: %s errno=%d\n",
                "sinc", precision, selected_case, selected_mode, message, errno);
        abort();
    }
}

static bool capture(number_t source, mpfr_ptr output)
{
    if (!num_is_exact(source))
        return test_num_to_mpfr(source, output);
    mpq_t exact;
    mpq_init(exact);
    bool ok = test_num_to_q(source, exact);
    if (ok)
        mpfr_set_q(output, exact, MPFR_RNDN);
    mpq_clear(exact);
    return ok;
}

static void reference(mpc_ptr output, unsigned extra)
{
    mpc_t source;
    mpc_init2(source, result_precision + extra);
    if (selected_case == 0) {
        mpfr_set_ui(mpc_realref(source), 17, MPFR_RNDN);
        mpfr_div_ui(mpc_realref(source), mpc_realref(source), 43, MPFR_RNDN);
        mpfr_set_ui(mpc_imagref(source), 19, MPFR_RNDN);
        mpfr_div_ui(mpc_imagref(source), mpc_imagref(source), 47, MPFR_RNDN);
    } else if (selected_case == 1) {
        mpfr_const_euler(mpc_realref(source), MPFR_RNDN);
        mpfr_set_ui(mpc_imagref(source), 1, MPFR_RNDN);
        mpfr_div_ui(mpc_imagref(source), mpc_imagref(source), 3, MPFR_RNDN);
    } else if (selected_case == 2) {
        mpfr_const_euler(mpc_realref(source), MPFR_RNDN);
        mpfr_set_si(mpc_imagref(source), -1, MPFR_RNDN);
        mpfr_div_ui(mpc_imagref(source), mpc_imagref(source), 7, MPFR_RNDN);
    } else if (selected_case == 3) {
        mpfr_set_si(mpc_realref(source), -1, MPFR_RNDN);
        mpfr_set_ui(mpc_imagref(source), 1, MPFR_RNDN);
        mpfr_div_ui(mpc_imagref(source), mpc_imagref(source), 8, MPFR_RNDN);
    } else if (selected_case == 5) {
        mpfr_set_zero(mpc_realref(source), 1);
        mpfr_const_pi(mpc_imagref(source), MPFR_RNDN);
    } else {
        mpfr_set_ui(mpc_realref(source), 4097, MPFR_RNDN);
        mpfr_div_ui(mpc_realref(source), mpc_realref(source), 4096, MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(source), -1);
    }
    mpc_t value;
    mpfr_t pi;
    mpc_init2(value, result_precision + extra);
    mpfr_init2(pi, result_precision + extra);
    mpfr_const_pi(pi, MPFR_RNDN);
    mpc_mul_fr(source, source, pi, MPC_RNDNN);
    mpc_sin(value, source, MPC_RNDNN);
    mpc_div(output, value, source, MPC_RNDNN);
    mpfr_clear(pi);
    mpc_clear(value);
    mpc_clear(source);
}

int main(void)
{
    NUM_SCOPE(scope);
    require(scope != NULL, "active caller scope");
    const char *choice = getenv("NUMBER_SINC_PRECISION");
    precision = choice ? strtoul(choice, NULL, 10) : 53;
    require(!num_set_default_prec_bits(precision), "selected precision");
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, precision);
    mpc_init2(confirmed, precision);
    mpc_init2(actual, precision);
    int saved = fegetround();
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    const char *selected = getenv("NUMBER_SINC_CASE");
    for (selected_case = 0; selected_case < 6; ++selected_case) {
        if (selected && selected_case != strtoul(selected, NULL, 10))
            continue;
        number_t r = selected_case == 0 ? num_create_from_frac(17, 43) :
                      selected_case == 1 ? num_clone(NUM_EULER_MASCHERONI) :
                      selected_case == 2 ? num_clone(NUM_EULER_MASCHERONI) :
                      selected_case == 3 ? num_create_from_long(-1) :
                      selected_case == 5 ? num_clone(NUM_ZERO) : num_create_from_frac(4097, 4096);
        number_t i = selected_case == 0 ? num_create_from_frac(19, 47) :
                      selected_case == 1 ? num_create_from_frac(1, 3) :
                      selected_case == 2 ? num_create_from_frac(-1, 7) :
                      selected_case == 3 ? num_create_from_frac(1, 8) :
                      selected_case == 5 ? num_clone(NUM_PI) : num_create_from_double(-0.0);
        if (selected_case == 4)
            require(!num_set_prec_bits(&i, precision + 64), "higher-precision zero coordinate");
        number_t source = num_create_from_parts(r, i), snapshot = num_clone(source);
        require(num_is_valid(source) && num_is_valid(snapshot), "original exact/named components");
        result_precision = num_get_effective_prec_bits(source);
        require(result_precision == precision + (selected_case == 4 ? 64 : 0), "enclosing component precision");
        mpc_set_prec(expected, result_precision);
        mpc_set_prec(confirmed, result_precision);
        mpc_set_prec(actual, result_precision);
        reference(expected, 512);
        reference(confirmed, 1024);
        require(!mpc_cmp(expected, confirmed), "two independently widened final roundings");
        for (selected_mode = 0; selected_mode < 4; ++selected_mode) {
            require(!fesetround(modes[selected_mode]), "select host mode");
            number_t result = num_sinc(source);
            require(num_is_valid(result), "owning native result");
            number_t real = num_real_part(result), imaginary = num_imag_part(result);
            require(capture(real, mpc_realref(actual)) &&
                    capture(imaginary, mpc_imagref(actual)) &&
                    !mpc_cmp(actual, expected), "regenerated original coordinates and final rounding");
            require((num_is_exact(real) || num_get_prec_bits(real) == result_precision) &&
                    (num_is_exact(imaginary) || num_get_prec_bits(imaginary) == result_precision) &&
                    num_eq(source, snapshot) && num_get_default_prec_bits() == precision &&
                    fegetround() == modes[selected_mode], "precision, source, default and mode unchanged");
            num_destroy(&imaginary);
            num_destroy(&real);
            num_destroy(&result);
        }
        require(!fesetround(saved), "restore host mode");
        num_destroy(&snapshot);
        num_destroy(&source);
        num_destroy(&i);
        num_destroy(&r);
    }
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
    mpfr_free_cache();
    printf("PASS %zu original-source sinc assertions p=%zu\n", assertions, precision);
    return 0;
}
