/**
 * @file test_number2_lerch_readme.c
 * @brief Runnable README example for exact and numerical native Lerch values.
 *
 * The existing guide's exact negative-order polynomial and positive-order disk example share
 * the documented public API and expected output. This programme runs after ordinary checks;
 * its numerical owners are reclaimed by the public temporary scope.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Reproduce both documented calls and their complete displayed output. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t half = num2_create_from_frac(1, 2);
    number2_t exact = num2_lerch_phi(half, num2_create_from_long(-2), NUM2_ONE);
    number2_t numerical = num2_lerch_phi(half, NUM2_TWO, NUM2_ONE);
    if (!num2_is_valid(exact) || !num2_is_exact(exact) || !num2_is_valid(numerical)) return 1;
    string_t *text = num2_sprintf_text("Phi(1/2,-2,1): %.12n\nPhi(1/2,2,1): %.12n\n", exact, numerical);
    bool ok = text && !strcmp(string_c_str(text), "Phi(1/2,-2,1): 12\nPhi(1/2,2,1): 1.16448105293\n");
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
