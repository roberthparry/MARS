/**
 * @file test_number_math_readme.c
 * @brief Runnable elementary-function example for the local Number development guide.
 *
 * This README example runs after ordinary checks. It demonstrates public real functions, their inverses,
 * principal complex promotion and precision-aware mask output. Scoped owners do not escape the example.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "format-t.h"
#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Exercise the documented native real/complex elementary example after ordinary tests. */
static int maths_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128))
        return 1;
    number_t half = num_create_from_string("0.5");
    number_t negative = num_create_from_long(-1);
    number_t root = num_sqrt(half);
    number_t logarithm = num_log(negative);
    number_t inverse = num_asin(half);
    number_t round_trip = num_sin(inverse);
    number_t versine = num_versin(NUM_PI_3), haversine = num_haversin(NUM_PI_3);
    number_t inverse_versine = num_arcversin(NUM_HALF);
    number_t two = num_create_from_long(2);
    number_t asec = num_asec(two), acosec = num_acosec(two), acot = num_acot(two);
    number_t asech = num_asech(half), acosech = num_acosech(two), acoth = num_acoth(two);
    number_t point = num_create_from_parts(negative, NUM_ONE);
    number_t quadrant = num_atan2(NUM_ONE, negative), argument = num_arg(point);
    number_t step = num_step(NUM_ZERO), rectangle = num_rect(NUM_HALF);
    number_t triangle = num_tri(NUM_QUARTER), aperture = num_circ(NUM_ONE);
    number_t degree = num_create_from_long(4);
    number_t root_base = num_create_from_frac(81, 16), fourth_root = num_root(root_base, degree);
    number_t chebyshev_t = num_chebyshev_Tn(degree, NUM_ONE_THIRD);
    number_t chebyshev_u = num_chebyshev_Un(degree, NUM_ONE_THIRD);
    number_t hermite = num_hermite_Hn(degree, NUM_ONE_THIRD);
    number_t harmonic = num_harmonic_poly(degree, NUM_ONE_THIRD);
    number_t polylog = num_polylog1(half), recovered = num_polylog1inv(polylog);
    number_t coefficient = num_binomial(NUM_HALF, two);
    number_t three = num_create_from_long(3), norm = num_hypot(three, degree);
    number_t gamma_half = num_gamma(half), gamma_four = num_gamma(degree), log_gamma_two = num_lgamma(two);
    number_t incomplete_lower = num_gammainc_lower(NUM_ONE, NUM_ONE);
    number_t incomplete_upper = num_gammainc_upper(NUM_ONE, NUM_ONE);
    number_t incomplete_p = num_gammainc_P(NUM_ONE, NUM_ONE);
    number_t incomplete_q = num_gammainc_Q(NUM_ONE, NUM_ONE);
    number_t digamma_one = num_digamma(NUM_ONE), trigamma_one = num_trigamma(NUM_ONE);
    number_t tetragamma_one = num_tetragamma(NUM_ONE), polygamma_three = num_polygamma(3, NUM_ONE);
    number_t beta_half = num_beta(half, half);
    number_t log_beta_half = num_logbeta(half, half);
    number_t beta_density = num_beta_pdf(half, two, three);
    number_t beta_log_density = num_logbeta_pdf(half, two, three);
    number_t error_half = num_erf(half), complement_half = num_erfc(half);
    number_t inverse_half = num_erfinv(half), complement_inverse_half = num_erfcinv(half);
    number_t cumulative_half = num_normal_cdf(half);
    number_t exponential_integral = num_Ei(NUM_ONE), exponential_tail = num_E1(NUM_ONE);
    number_t logarithmic_integral = num_Li(two);
    number_t sinc_half = num_sinc(half);
    number_t inverse_sinc = num_invsinc(NUM_2_PI);
    number_t lambert = num_lambert_W0(NUM_ONE);
    number_t lambert_lower = num_lambert_Wm1(num_neg(NUM_ONE_EIGHTH));
    number_t product_log = num_productlog(NUM_E), lambert_point = num_lambert_Wm1(NUM_NEG_INV_E);
    number_t small_complex = num_create_from_parts(NUM_ONE_EIGHTH, NUM_ONE_EIGHTH);
    number_t complex_lambert = num_lambert_W0(small_complex);
    number_t lambert_real = num_real_part(complex_lambert), lambert_imaginary = num_imag_part(complex_lambert);
    number_t branch_source = num_create_from_parts(NUM_ONE, NUM_ONE);
    number_t complex_gamma = num_gamma(branch_source), complex_log_gamma = num_lgamma(branch_source);
    number_t selected_lambert = num_lambert_Wn(NUM_ONE, branch_source);
    number_t selected_real = num_real_part(selected_lambert), selected_imaginary = num_imag_part(selected_lambert);
    number_t wide_principal = num_lambert_W0(branch_source), wide_lower = num_lambert_Wm1(branch_source);
    number_t wide_product = num_productlog(branch_source);
    number_t dilog_half = num_dilog(half), dilog_two = num_dilog(two), dilog_pair = num_dilog(branch_source);
    number_t dilog_recovered = num_diloginv(dilog_half);
    number_t small_dilog_target = num_div(branch_source, num_create_from_long(8));
    number_t small_dilog_inverse = num_diloginv(small_dilog_target);
    number_t small_dilog_recovered = num_dilog(small_dilog_inverse);
    number_t small_dilog_real = num_real_part(small_dilog_recovered);
    number_t small_dilog_imaginary = num_imag_part(small_dilog_recovered);
    number_t dilog_two_real = num_real_part(dilog_two), dilog_two_imaginary = num_abs(num_imag_part(dilog_two));
    number_t dilog_pair_real = num_real_part(dilog_pair), dilog_pair_imaginary = num_imag_part(dilog_pair);
    number_t clausen_halfturn = num_clausen2(NUM_PI_2), clausen_pair = num_clausen2(branch_source);
    number_t clausen_real = num_real_part(clausen_pair), clausen_imaginary = num_abs(num_imag_part(clausen_pair));
    number_t clausen_inverse = num_clausen2inv(NUM_ONE), clausen_inverse_pair = num_clausen2inv(small_complex);
    number_t clausen_inverse_real = num_real_part(clausen_inverse_pair);
    number_t clausen_inverse_imaginary = num_imag_part(clausen_inverse_pair);
    number_t wide_real = num_real_part(wide_principal), wide_imaginary = num_imag_part(wide_principal);
    number_t lower_real = num_real_part(wide_lower), lower_imaginary = num_abs(num_imag_part(wide_lower));
    number_t density = num_normal_pdf(NUM_ONE), log_density = num_normal_logpdf(NUM_ONE);
    number_t density_inverse = num_normal_pdfinv(density);
    number_t log_density_inverse = num_normal_logpdfinv(log_density);
    number_t inverse_digamma = num_digammainv(digamma_one);
    number_t inverse_trigamma = num_trigammainv(trigamma_one);
    number_t inverse_tetragamma = num_tetragammainv(tetragamma_one);
    number_t inverse_factorial = num_factorialinv(gamma_four);
    number_t explicit_zero = num_new_with_prec_bits(106), random = num_rand();
    size_t explicit_bits = num_get_prec_bits(explicit_zero), random_bits = num_get_prec_bits(random);
    bool random_range = num_is_valid(random) && num_ge(random, NUM_ZERO) && num_lt(random, NUM_ONE);
    number_t normal = num_rand_norm();
    size_t normal_bits = num_get_prec_bits(normal);
    bool normal_real = num_is_valid(normal) && num_is_real(normal);
    number_t gamma_upper = num_gammainv(NUM_ONE), gamma_lower = num_gammainv_m1(NUM_ONE);
    number_t log_gamma_upper = num_lgammainv(NUM_ZERO), log_gamma_lower = num_lgammainv_m1(NUM_ZERO);
    number_t sine = {0}, cosine = {0}, sinh = {0}, cosh = {0};
    if (num_sincos(half, &sine, &cosine) || num_sinhcosh(half, &sinh, &cosh))
        return 1;
    string_t *text = fmt_string("sqrt(0.5): {root:0.0(12)}\n"
                                 "root(81/16,4): {fourth_root:0.0(12)}\n"
                                 "log(-1): {logarithm:0.0(12)}\n"
                                 "sin(asin(0.5)): {round_trip:0.0(12)}\n"
                                 "asec(2): {asec:0.0(12)}\nacosec(2): {acosec:0.0(12)}\n"
                                 "acot(2): {acot:0.0(12)}\nasech(0.5): {asech:0.0(12)}\n"
                                 "acosech(2): {acosech:0.0(12)}\nacoth(2): {acoth:0.0(12)}\n"
                                 "atan2(1,-1): {quadrant:0.0(12)}\narg(-1+i): {argument:0.0(12)}\n"
                                 "sin/cos(0.5): {sine:0.0(12)} / {cosine:0.0(12)}\n"
                                 "sinh/cosh(0.5): {sinh:0.0(12)} / {cosh:0.0(12)}\n"
                                 "Profiles: {step:0.000}; {rectangle:0.000}; {triangle:0.000}; {aperture:0.000}\n"
                                 "T4(1/3): {chebyshev_t:0.0(12)}\nU4(1/3): {chebyshev_u:0.0(12)}\n"
                                 "H4(1/3): {hermite:0.0(12)}\nHarmonic4(1/3): {harmonic:0.0(12)}\n"
                                 "Li1(0.5): {polylog:0.0(12)}\nInverse: {recovered:0.0(12)}\n"
                                 "Li2(0.5): {dilog_half:0.0(12)}\n"
                                 "Li2 inverse: {dilog_recovered:0.0(12)}\n"
                                 "Li2 inverse round trip: {small_dilog_real:0.0(12)} + "
                                 "{small_dilog_imaginary:0.0(12)}i\n"
                                 "Li2(2): {dilog_two_real:0.0(12)} - {dilog_two_imaginary:0.0(12)}i\n"
                                 "Li2(1+i): {dilog_pair_real:0.0(12)} + {dilog_pair_imaginary:0.0(12)}i\n"
                                 "Cl2(pi/2): {clausen_halfturn:0.0(12)}\n"
                                 "Cl2(1+i): {clausen_real:0.0(12)} - {clausen_imaginary:0.0(12)}i\n"
                                 "Cl2 inverse(1): {clausen_inverse:0.0(12)}\n"
                                 "Cl2 inverse((1+i)/8): {clausen_inverse_real:0.0(12)} + "
                                 "{clausen_inverse_imaginary:0.0(12)}i\n"
                                 "C(1/2,2): {coefficient:0.0(12)}\nHypot(3,4): {norm:0.0(12)}\n"
                                 "Gamma(0.5): {gamma_half:0.0(12)}\nGamma(4): {gamma_four:0.0(12)}\n"
                                 "LogGamma(2): {log_gamma_two:0.0(12)}\n"
                                 "Incomplete Gamma(1,1), lower/upper: {incomplete_lower:0.0(12)} / "
                                 "{incomplete_upper:0.0(12)}\n"
                                 "Incomplete Gamma(1,1), P/Q: {incomplete_p:0.0(12)} / {incomplete_q:0.0(12)}\n"
                                 "Gamma(1+i): {complex_gamma:0.0(12)}\n"
                                 "LogGamma(1+i): {complex_log_gamma:0.0(12)}\n"
                                 "Digamma(1): {digamma_one:0.0(12)}\nTrigamma(1): {trigamma_one:0.0(12)}\n"
                                 "Tetragamma(1): {tetragamma_one:0.0(12)}\n"
                                 "Polygamma(3,1): {polygamma_three:0.0(12)}\nBeta(0.5,0.5): {beta_half:0.0(12)}\n"
                                 "Log beta(0.5,0.5): {log_beta_half:0.0(12)}\n"
                                 "Beta density/log density(0.5;2,3): {beta_density:0.0(12)} / "
                                 "{beta_log_density:0.0(12)}\n"
                                 "Erf(0.5): {error_half:0.0(12)}\nErfc(0.5): {complement_half:0.0(12)}\n"
                                 "Inverse error functions(0.5): {inverse_half:0.0(12)} / {complement_inverse_half:0.0(12)}\n"
                                 "Gaussian cumulative(0.5): {cumulative_half:0.0(12)}\n"
                                 "Exponential integral(1): {exponential_integral:0.0(12)}\n"
                                 "Exponential tail(1): {exponential_tail:0.0(12)}\n"
                                 "Logarithmic integral(2): {logarithmic_integral:0.0(12)}\n"
                                 "Sinc(0.5): {sinc_half:0.0(12)}\n"
                                 "Inverse sinc(2/pi): {inverse_sinc:0.0(12)}\n"
                                 "Lambert W0(1)/W-1(-1/8): {lambert:0.0(12)} / {lambert_lower:0.0(12)}\n"
                                 "Product log(e)/W-1(-1/e): {product_log:0.0(12)} / {lambert_point:0.0(12)}\n"
                                 "Lambert W0((1+i)/8): {lambert_real:0.0(12)} + {lambert_imaginary:0.0(12)}i\n"
                                 "Lambert W1(1+i): {selected_real:0.0(12)} + {selected_imaginary:0.0(12)}i\n"
                                 "Lambert W0/W-1(1+i): {wide_real:0.0(12)} + {wide_imaginary:0.0(12)}i / "
                                 "{lower_real:0.0(12)} - {lower_imaginary:0.0(12)}i\n"
                                 "Gaussian density/log density(1): {density:0.0(12)} / {log_density:0.0(12)}\n"
                                 "Gaussian inverses: {density_inverse:0.0(12)} / {log_density_inverse:0.0(12)}\n"
                                 "Versine/haversine(pi/3): {versine:0.0(12)} / {haversine:0.0(12)}\n"
                                 "Inverse versine(0.5): {inverse_versine:0.0(12)}\n"
                                 "Inverse digamma: {inverse_digamma:0.0(12)}\n"
                                 "Inverse trigamma: {inverse_trigamma:0.0(12)}\n"
                                 "Inverse tetragamma: {inverse_tetragamma:0.0(12)}\n"
                                 "Inverse factorial(6): {inverse_factorial:0.0(12)}\n"
                                 "Gamma inverse upper/lower: {gamma_upper:0.0(12)} / {gamma_lower:0.0(12)}\n"
                                 "LogGamma inverse upper/lower: {log_gamma_upper:0.0(12)} / {log_gamma_lower:0.0(12)}\n"
                                 "Zero/random precision: {explicit_bits} / {random_bits} bits\n"
                                 "Random draw inside [0,1): {random_range}\n"
                                 "Normal sample: {normal_bits} bits; finite real: {normal_real}",
                                 FMT(root), FMT(fourth_root), FMT(logarithm), FMT(round_trip), FMT(asec), FMT(acosec),
                                 FMT(acot), FMT(asech), FMT(acosech), FMT(acoth), FMT(quadrant), FMT(argument),
                                 FMT(sine), FMT(cosine), FMT(sinh), FMT(cosh),
                                 FMT(step), FMT(rectangle), FMT(triangle), FMT(aperture),
                                 FMT(chebyshev_t), FMT(chebyshev_u), FMT(hermite), FMT(harmonic),
                                 FMT(polylog), FMT(recovered), FMT(dilog_half), FMT(dilog_recovered),
                                 FMT(small_dilog_real), FMT(small_dilog_imaginary),
                                 FMT(dilog_two_real), FMT(dilog_two_imaginary),
                                 FMT(dilog_pair_real), FMT(dilog_pair_imaginary),
                                 FMT(clausen_halfturn), FMT(clausen_real), FMT(clausen_imaginary),
                                 FMT(clausen_inverse), FMT(clausen_inverse_real), FMT(clausen_inverse_imaginary),
                                 FMT(coefficient), FMT(norm),
                                 FMT(gamma_half), FMT(gamma_four), FMT(log_gamma_two),
                                 FMT(incomplete_lower), FMT(incomplete_upper), FMT(incomplete_p), FMT(incomplete_q),
                                 FMT(complex_gamma), FMT(complex_log_gamma),
                                 FMT(digamma_one), FMT(trigamma_one), FMT(tetragamma_one), FMT(polygamma_three),
                                 FMT(beta_half), FMT(log_beta_half), FMT(beta_density), FMT(beta_log_density),
                                 FMT(error_half), FMT(complement_half),
                                 FMT(inverse_half), FMT(complement_inverse_half),
                                 FMT(cumulative_half), FMT(exponential_integral), FMT(exponential_tail),
                                 FMT(logarithmic_integral), FMT(sinc_half), FMT(inverse_sinc),
                                 FMT(lambert), FMT(lambert_lower), FMT(product_log), FMT(lambert_point),
                                 FMT(lambert_real), FMT(lambert_imaginary), FMT(selected_real), FMT(selected_imaginary),
                                 FMT(wide_real), FMT(wide_imaginary), FMT(lower_real), FMT(lower_imaginary),
                                 FMT(density), FMT(log_density),
                                 FMT(density_inverse), FMT(log_density_inverse),
                                 FMT(versine), FMT(haversine), FMT(inverse_versine),
                                 FMT(inverse_digamma), FMT(inverse_trigamma),
                                 FMT(inverse_tetragamma),
                                 FMT(inverse_factorial),
                                 FMT(gamma_upper), FMT(gamma_lower), FMT(log_gamma_upper), FMT(log_gamma_lower),
                                 FMT(explicit_bits), FMT(random_bits), FMT(random_range),
                                 FMT(normal_bits), FMT(normal_real));
    bool ok = text && !strcmp(string_c_str(text),
                              "sqrt(0.5): 0.707106781187\n"
                              "root(81/16,4): 1.500000000000\n"
                              "log(-1): 0.000000000000 + 3.141592653590i\n"
                              "sin(asin(0.5)): 0.500000000000\n"
                              "asec(2): 1.047197551197\nacosec(2): 0.523598775598\n"
                              "acot(2): 0.463647609001\nasech(0.5): 1.316957896925\n"
                              "acosech(2): 0.481211825060\nacoth(2): 0.549306144334\n"
                              "atan2(1,-1): 2.356194490192\narg(-1+i): 2.356194490192\n"
                              "sin/cos(0.5): 0.479425538604 / 0.877582561890\n"
                              "sinh/cosh(0.5): 0.521095305494 / 1.127625965206\n"
                              "Profiles: 0.500; 0.500; 0.750; 0.500\n"
                              "T4(1/3): 0.209876543210\nU4(1/3): -0.135802469136\nH4(1/3): 6.864197530864\n"
                              "Harmonic4(1/3): 0.404320987654\n"
                              "Li1(0.5): 0.693147180560\nInverse: 0.500000000000\n"
                              "Li2(0.5): 0.582240526465\n"
                              "Li2 inverse: 0.500000000000\n"
                              "Li2 inverse round trip: 0.125000000000 + 0.125000000000i\n"
                              "Li2(2): 2.467401100272 - 2.177586090304i\n"
                              "Li2(1+i): 0.616850275068 + 1.460362116753i\n"
                              "Cl2(pi/2): 0.915965594177\n"
                              "Cl2(1+i): 1.410775493812 - 0.104477862929i\n"
                              "Cl2 inverse(1): 0.868031010918\n"
                              "Cl2 inverse((1+i)/8): 0.021245825173 + 0.034980361085i\n"
                              "C(1/2,2): -0.125000000000\n"
                              "Hypot(3,4): 5.000000000000\nGamma(0.5): 1.772453850906\n"
                              "Gamma(4): 6.000000000000\nLogGamma(2): 0.000000000000\n"
                              "Incomplete Gamma(1,1), lower/upper: 0.632120558829 / 0.367879441171\n"
                              "Incomplete Gamma(1,1), P/Q: 0.632120558829 / 0.367879441171\n"
                              "Gamma(1+i): 0.498015668118 - 0.154949828302i\n"
                              "LogGamma(1+i): -0.650923199302 - 0.301640320468i\n"
                              "Digamma(1): -0.577215664902\nTrigamma(1): 1.644934066848\n"
                              "Tetragamma(1): -2.404113806319\nPolygamma(3,1): 6.493939402267\n"
                              "Beta(0.5,0.5): 3.141592653590\n"
                              "Log beta(0.5,0.5): 1.144729885849\n"
                              "Beta density/log density(0.5;2,3): 1.500000000000 / 0.405465108108\n"
                              "Erf(0.5): 0.520499877813\nErfc(0.5): 0.479500122187\n"
                              "Inverse error functions(0.5): 0.476936276204 / 0.476936276204\n"
                              "Gaussian cumulative(0.5): 0.691462461274\n"
                              "Exponential integral(1): 1.895117816356\n"
                              "Exponential tail(1): 0.219383934396\n"
                              "Logarithmic integral(2): 1.045163780117\n"
                              "Sinc(0.5): 0.636619772368\n"
                              "Inverse sinc(2/pi): 0.500000000000\n"
                              "Lambert W0(1)/W-1(-1/8): 0.567143290410 / -3.261685684576\n"
                              "Product log(e)/W-1(-1/e): 1.000000000000 / -1.000000000000\n"
                              "Lambert W0((1+i)/8): 0.121161226943 + 0.099222241189i\n"
                              "Lambert W1(1+i): -1.342848940701 + 5.247249374291i\n"
                              "Lambert W0/W-1(1+i): 0.656966069230 + 0.325450339413i / "
                              "-0.986969573221 - 3.663857003285i\n"
                              "Gaussian density/log density(1): 0.241970724519 / -1.418938533205\n"
                              "Gaussian inverses: 1.000000000000 / 1.000000000000\n"
                              "Versine/haversine(pi/3): 0.500000000000 / 0.250000000000\n"
                              "Inverse versine(0.5): 1.047197551197\n"
                              "Inverse digamma: 1.000000000000\nInverse trigamma: 1.000000000000\n"
                              "Inverse tetragamma: 1.000000000000\nInverse factorial(6): 3.000000000000\n"
                              "Gamma inverse upper/lower: 2.000000000000 / 1.000000000000\n"
                              "LogGamma inverse upper/lower: 2.000000000000 / 1.000000000000\n"
                              "Zero/random precision: 106 / 128 bits\nRandom draw inside [0,1): true\n"
                              "Normal sample: 128 bits; finite real: true");
    puts("README example: native elementary functions");
    int bytes = text ? fmt_print("{text}\n", FMT(text)) : -1;
    string_free(text);
    return !ok || bytes < 0 || !num_eq(wide_principal, wide_product);
}

static void readme_maths(void)
{
    TEST_ASSERT_INT_EQ(maths_example(), 0);
}

/* Register the documented programme as output, separately from ordinary regression cases. */
int tests_main(void)
{
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_maths, readme_examples, "number,readme,output,maths");
    return TEST_EXIT_CODE();
}
