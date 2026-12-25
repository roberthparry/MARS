/**
 * @file test_number_hurwitz_inverse_readme.c
 * @brief Runnable guide example for inverse Hurwitz branches and inverse zeta derivative.
 *
 * Known half-shift and exponent-two identities supply the displayed examples. The programme uses
 * the documented public calls and exact expected output, runs after ordinary numerical checks and
 * links without any external numerical reference library. A scope releases temporary numerical owners.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Reproduce the existing guide's inverse inputs, calls and complete displayed output. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t square = num_sqr(NUM_PI);
    number_t shift = num_invzetah_a(num_div(square, NUM_TWO), NUM_TWO);
    number_t exponent = num_invzetah_s(num_div(square, num_create_from_long(6)), NUM_ONE);
    number_t derivative = num_zetapinv(num_zetap(NUM_TWO));
    if (!num_is_valid(shift) || !num_is_valid(exponent) || !num_is_valid(derivative)) return 1;
    string_t *text = num_sprintf_text("shift: %.12n\nexponent: %.12n\nderivative inverse: %.12n\n",
                                      shift, exponent, derivative);
    bool ok = text && !strcmp(string_c_str(text), "shift: 0.5\nexponent: 2\nderivative inverse: 2\n");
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
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_programme, readme_examples, "number,readme,output");
    return TEST_EXIT_CODE();
}
