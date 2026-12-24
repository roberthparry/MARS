/**
 * @file test_number2_hurwitz_readme.c
 * @brief Runnable offline guide example for native positive-shift Hurwitz zeta and its derivative.
 *
 * The ordinary executable retains the guide's calls and expected output, without numerical reference
 * libraries. Its output check runs after the ordinary mathematical checks and owns all results in a scope.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Reproduce the guide's original exact inputs, native owning calls and displayed numerical output. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t value = num2_zetah(NUM2_TWO, NUM2_HALF);
    number2_t derivative = num2_zatahp(NUM2_TWO, NUM2_HALF);
    if (!num2_is_valid(value) || !num2_is_valid(derivative)) return 1;
    string_t *text = num2_sprintf_text("zeta(2,1/2): %.12n\n", value);
    bool ok = text && !strcmp(string_c_str(text), "zeta(2,1/2): 4.93480220054\n");
    if (ok) fputs(string_c_str(text), stdout);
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
