/**
 * @file test_number2_observations_readme.c
 * @brief Runnable public numerical-observation example synchronised with the local guide.
 *
 * Execute this README programme after ordinary checks. It demonstrates sign, leading binary
 * exponent and canonical significand queries while keeping the source values independently owned.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <inttypes.h>
#include <stdio.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Retain the guide's public construction and printed values after ordinary numerical checks. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t value = num2_create_from_double(1.5);
    number2_t fraction = num2_create_from_frac(1, 8);
    uint64_t mantissa = 0;
    if (!num2_is_valid(fraction) || !num2_get_mantissa_u64(value, &mantissa)) return 1;
    printf("Sign: %hd; exponent: %ld; mantissa: %" PRIu64 " (%zu bits)\n",
           num2_get_sign(value), num2_get_exponent2(value), mantissa, num2_get_mantissa_bits(value));
    printf("Fraction exponent: %ld\n", num2_get_exponent2(fraction));
    return num2_get_sign(value) != 1 || num2_get_exponent2(value) != 0 || mantissa != 3 ||
           num2_get_mantissa_bits(value) != 2 || num2_get_exponent2(fraction) != -3;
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
