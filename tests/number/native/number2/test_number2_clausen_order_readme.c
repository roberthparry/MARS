/**
 * @file test_number2_clausen_order_readme.c
 * @brief Runnable guide example for explicit integer Clausen orders and exact named endpoints.
 *
 * Public calls, expected output and guide text remain synchronised. This example uses native
 * numeric printf presentation and links without numerical reference libraries. Run it after ordinary checks.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Match the guide's explicit-order calculation, scoped ownership and native output exactly. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t first = num2_clausen(1, NUM2_PI);
    number2_t third = num2_clausen(3, NUM2_ZERO);
    number2_t fourth = num2_clausen(4, NUM2_PI);
    string_t *text = num2_sprintf_text("Cl1(pi): %.12n\nCl3(0): %.12n\nCl4(pi): %.12n\n", first, third, fourth);
    bool ok = text && !strcmp(string_c_str(text),
                              "Cl1(pi): -0.69314718056\nCl3(0): 1.20205690316\nCl4(pi): 0\n");
    if (ok) fputs(string_c_str(text), stdout);
    else if (text) fprintf(stderr, "README Clausen output mismatch: [%s]\n", string_c_str(text));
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
