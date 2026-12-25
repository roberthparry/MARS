/**
 * @file test_number_inverse_axis_readme.c
 * @brief Prepared runnable README example of a real-axis Cartesian inverse integral.
 *
 * Public construction, inverse evaluation and formatting produce the guide's accompanying output.
 * This programme follows ordinary numerical checks. A Number scope owns numerical temporaries;
 * the independently allocated formatted string is checked, printed and released explicitly.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Keep the existing module guide's example and its accompanying output synchronised. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t y = num_create_from_parts(NUM_ZERO, NUM_ZERO);
    number_t x = num_invEi(y);
    if (!num_is_valid(x)) return 1;
    number_t real = num_real_part(x), imaginary = num_imag_part(x);
    unsigned zero = num_is_zero(imaginary);
    string_t *text = fmt_string("README example: Cartesian inverse integral\n"
                                "invEi(0+0i): {real:0.0(12)}\n"
                                "Imaginary part is zero: {zero:d}\n", FMT(real), FMT(zero));
    const char *expected = "README example: Cartesian inverse integral\n"
                           "invEi(0+0i): 0.372507410781\n"
                           "Imaginary part is zero: 1\n";
    int status = !text || strcmp(string_c_str(text), expected) || fmt_print("{text}", FMT(text)) < 0;
    string_free(text);
    return status;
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
