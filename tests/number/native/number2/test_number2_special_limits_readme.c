/**
 * @file test_number2_special_limits_readme.c
 * @brief Runnable guide example for native mathematical endpoint infinities.
 *
 * This public-API programme mirrors the development guide's input, ownership and output exactly.
 * Run it after ordinary numerical checks; no reference engine supplies its mathematical results.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Show signed endpoint values using ordinary independently owned public results. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t values[] = {num2_erfinv(NUM2_ONE), num2_erfcinv(NUM2_ZERO),
                          num2_Ei(NUM2_ZERO), num2_Li(NUM2_ONE), num2_normal_cdf(NUM2_NEG_INF),
                          num2_normal_pdf(NUM2_INF), num2_normal_logpdf(NUM2_INF),
                          num2_normal_pdfinv(NUM2_ZERO), num2_normal_logpdfinv(NUM2_NEG_INF),
                          num2_gamma(NUM2_INF), num2_lgamma(NUM2_NEG_INF), num2_digamma(NUM2_INF),
                          num2_trigamma(NUM2_INF), num2_tetragamma(NUM2_INF),
                          num2_gammainv(NUM2_INF), num2_gamma(NUM2_NAN)};
    const char *const labels[] = {"erfinv(1)", "erfcinv(0)", "Ei(0)", "Li(1)", "normal_cdf(-inf)",
                                 "normal_pdf(inf)", "normal_logpdf(inf)", "normal_pdfinv(0)", "normal_logpdfinv(-inf)",
                                 "gamma(inf)", "lgamma(-inf)", "digamma(inf)", "trigamma(inf)",
                                 "tetragamma(inf)", "gammainv(inf)", "gamma(nan)"};
    const char *const expected[] = {"inf", "inf", "-inf", "-inf", "0.0", "0.0", "-inf", "inf", "inf",
                                   "inf", "inf", "inf", "0.0", "-0.0", "nan", "nan"};
    puts("README example: mathematical limits");
    for (unsigned i = 0; i < sizeof(values) / sizeof(*values); ++i) {
        char *text = num2_to_c_string(values[i]);
        if (!text || strcmp(text, expected[i])) { free(text); return 1; }
        printf("%s: %s\n", labels[i], text);
        free(text);
    }
    return 0;
}

static void readme_programme(void)
{
    TEST_ASSERT_INT_EQ(readme_example(), 0);
}

/* Run the documented programme on the shared output lane after ordinary numerical regressions. */
int tests_main(void)
{
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_programme, readme_examples, "number2,readme,output");
    return TEST_EXIT_CODE();
}
