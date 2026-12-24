/**
 * @file test_number2_bessel_readme.c
 * @brief Runnable Bessel and Lommel entry example synchronised with the Number2 guide.
 *
 * This programme follows ordinary numerical checks. It preserves the guide's public calls,
 * default precision, automatic lifetime scope and complete accompanying output transcript.
 */
#include <stdio.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Match the guide's cylinder and Lommel calls and their native output rounding. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t ordinary = num2_bessel_J(NUM2_ZERO, NUM2_ONE);
    number2_t modified = num2_bessel_I(NUM2_ZERO, NUM2_ONE);
    if (!num2_is_valid(ordinary) || !num2_is_valid(modified)) return 1;
    printf("J_0(1)=%.12f; I_0(1)=%.12f\n", num2_to_double(ordinary), num2_to_double(modified));
    number2_t second = num2_bessel_Y(NUM2_ZERO, NUM2_ONE);
    number2_t decaying = num2_bessel_K(NUM2_ZERO, NUM2_ONE);
    if (!num2_is_valid(second) || !num2_is_valid(decaying)) return 1;
    printf("Y_0(1)=%.12f; K_0(1)=%.12f\n", num2_to_double(second), num2_to_double(decaying));
    number2_t lommel = num2_lommel_S(NUM2_ONE, NUM2_ZERO, NUM2_ONE);
    if (!num2_is_valid(lommel)) return 1;
    printf("s_(1,0)(1)=%.12f\n", num2_to_double(lommel));
    return 0;
}

static void readme_cylinder(void)
{
    TEST_ASSERT_INT_EQ(readme_example(), 0);
}

/* Register the unchanged guide programme on the output lane after ordinary numerical tests. */
int tests_main(void)
{
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_cylinder, readme_examples, "number2,cylinder,readme,output");
    return TEST_EXIT_CODE();
}
