/**
 * @file test_number_polylog_integer_readme.c
 * @brief Runnable guide example for exact and integer-order polylogarithm and Legendre chi input.
 *
 * This ordinary executable retains the guide's exact calls and output. It links the numerical closure
 * without numerical reference libraries and executes after the ordinary mathematical checks.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Match the guide's original exact inputs, scoped ownership and native formatted output. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t fraction = num_create_from_string("2/3");
    number_t three = num_create_from_long(3);
    number_t zero = num_polylog(NUM_ZERO, fraction);
    number_t third = num_polylog(three, NUM_ONE);
    number_t chi_third = num_legendre_chi(three, NUM_ONE);
    number_t chi_zero = num_legendre_chi(NUM_ZERO, fraction);
    string_t *text = num_sprintf_text("Li0(2/3): %.12n\nLi3(1): %.12n\nchi3(1): %.12n\nchi0(2/3): %.12n\n",
                                      zero, third, chi_third, chi_zero);
    bool ok = text && !strcmp(string_c_str(text),
                              "Li0(2/3): 2\nLi3(1): 1.20205690316\nchi3(1): 1.05179979026\nchi0(2/3): ⁶⁄₅\n");
    if (ok) fputs(string_c_str(text), stdout);
    else if (text) fprintf(stderr, "README integer polylog output mismatch: [%s]\n", string_c_str(text));
    string_free(text);
    return !ok;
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
