/**
 * @file test_number_special_limits_readme.c
 * @brief Runnable guide example for native mathematical endpoint infinities.
 *
 * This public-API programme mirrors the development guide's input, ownership and output exactly.
 * Run it after ordinary numerical checks; no reference engine supplies its mathematical results.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Show signed endpoint values using ordinary independently owned public results. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t values[] = {num_erfinv(NUM_ONE), num_erfcinv(NUM_ZERO),
                          num_Ei(NUM_ZERO), num_Li(NUM_ONE), num_normal_cdf(NUM_NINF),
                          num_normal_pdf(NUM_INF), num_normal_logpdf(NUM_INF),
                          num_normal_pdfinv(NUM_ZERO), num_normal_logpdfinv(NUM_NINF),
                          num_gamma(NUM_INF), num_lgamma(NUM_NINF), num_digamma(NUM_INF),
                          num_trigamma(NUM_INF), num_tetragamma(NUM_INF),
                          num_gammainv(NUM_INF), num_gamma(NUM_NAN)};
    const char *const labels[] = {"erfinv(1)", "erfcinv(0)", "Ei(0)", "Li(1)", "normal_cdf(-inf)",
                                 "normal_pdf(inf)", "normal_logpdf(inf)", "normal_pdfinv(0)", "normal_logpdfinv(-inf)",
                                 "gamma(inf)", "lgamma(-inf)", "digamma(inf)", "trigamma(inf)",
                                 "tetragamma(inf)", "gammainv(inf)", "gamma(nan)"};
    const char *const expected[] = {"inf", "inf", "-inf", "-inf", "0.0", "0.0", "-inf", "nan", "inf",
                                   "inf", "inf", "inf", "0.0", "-0.0", "nan", "nan"};
    puts("README example: mathematical limits");
    for (unsigned i = 0; i < sizeof(values) / sizeof(*values); ++i) {
        char *text = num_to_c_string(values[i]);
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
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_programme, readme_examples, "number,readme,output");
    return TEST_EXIT_CODE();
}
