/**
 * @file test_number2_polylog_integer_readme.c
 * @brief Runnable guide example for exact and integer-order polylogarithm and Legendre chi input.
 *
 * This ordinary executable retains the guide's exact calls and output. It links the numerical closure
 * without numerical reference libraries and executes after the ordinary mathematical checks.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Match the guide's original exact inputs, scoped ownership and native formatted output. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t fraction = num2_create_from_string("2/3");
    number2_t three = num2_create_from_long(3);
    number2_t zero = num2_polylog(NUM2_ZERO, fraction);
    number2_t third = num2_polylog(three, NUM2_ONE);
    number2_t chi_third = num2_legendre_chi(three, NUM2_ONE);
    number2_t chi_zero = num2_legendre_chi(NUM2_ZERO, fraction);
    string_t *text = num2_sprintf_text("Li0(2/3): %.12n\nLi3(1): %.12n\nchi3(1): %.12n\nchi0(2/3): %.12n\n",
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
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_programme, readme_examples, "number2,readme,output");
    return TEST_EXIT_CODE();
}
