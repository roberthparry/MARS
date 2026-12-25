/**
 * @file test_number_bessel_readme.c
 * @brief Runnable Bessel and Lommel entry example synchronised with the Number guide.
 *
 * This programme follows ordinary numerical checks. It preserves the guide's public calls,
 * default precision, automatic lifetime scope and complete accompanying output transcript.
 */
#include <stdio.h>

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Match the guide's cylinder and Lommel calls and their native output rounding. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t ordinary = num_bessel_J(NUM_ZERO, NUM_ONE);
    number_t modified = num_bessel_I(NUM_ZERO, NUM_ONE);
    if (!num_is_valid(ordinary) || !num_is_valid(modified)) return 1;
    printf("J_0(1)=%.12f; I_0(1)=%.12f\n", num_to_double(ordinary), num_to_double(modified));
    number_t second = num_bessel_Y(NUM_ZERO, NUM_ONE);
    number_t decaying = num_bessel_K(NUM_ZERO, NUM_ONE);
    if (!num_is_valid(second) || !num_is_valid(decaying)) return 1;
    printf("Y_0(1)=%.12f; K_0(1)=%.12f\n", num_to_double(second), num_to_double(decaying));
    number_t lommel = num_lommel_S(NUM_ONE, NUM_ZERO, NUM_ONE);
    if (!num_is_valid(lommel)) return 1;
    printf("s_(1,0)(1)=%.12f\n", num_to_double(lommel));
    return 0;
}

static void readme_cylinder(void)
{
    TEST_ASSERT_INT_EQ(readme_example(), 0);
}

/* Register the unchanged guide programme on the output lane after ordinary numerical tests. */
int tests_main(void)
{
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_cylinder, readme_examples, "number,cylinder,readme,output");
    return TEST_EXIT_CODE();
}
