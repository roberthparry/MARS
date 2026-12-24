/**
 * @file test_number2_hurwitz_inverse_readme.c
 * @brief Runnable guide example for inverse Hurwitz branches and inverse zeta derivative.
 *
 * Known half-shift and exponent-two identities supply the displayed examples. The programme uses
 * the documented public calls and exact expected output, runs after ordinary numerical checks and
 * links without any external numerical reference library. A scope releases temporary numerical owners.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Reproduce the existing guide's inverse inputs, calls and complete displayed output. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t square = num2_sqr(NUM2_PI);
    number2_t shift = num2_invzetah_a(num2_div(square, NUM2_TWO), NUM2_TWO);
    number2_t exponent = num2_invzetah_s(num2_div(square, num2_create_from_long(6)), NUM2_ONE);
    number2_t derivative = num2_zetapinv(num2_zetap(NUM2_TWO));
    if (!num2_is_valid(shift) || !num2_is_valid(exponent) || !num2_is_valid(derivative)) return 1;
    string_t *text = num2_sprintf_text("shift: %.12n\nexponent: %.12n\nderivative inverse: %.12n\n",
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
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_programme, readme_examples, "number2,readme,output");
    return TEST_EXIT_CODE();
}
