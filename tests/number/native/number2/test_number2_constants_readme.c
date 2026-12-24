/**
 * @file test_number2_constants_readme.c
 * @brief Runnable shared-constant and owned-snapshot example from the local Number2 guide.
 *
 * This README example runs after ordinary tests. It shows that destroying a shared clone leaves the
 * named constant alive and that explicit precision materialisation owns independent numerical digits.
 * Optional MARS formatting is used only to present the documented output.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <string.h>

#include "format-t.h"
#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Keep this example synchronised with the constant example in the ignored Number2 guide. */
static int readme_example(void)
{
    if (num2_set_default_prec_bits(128))
        return 1;
    number2_t alias = num2_clone(NUM2_PI);
    number2_t snapshot = num2_const_prec(alias, 256);
    num2_destroy(&alias);
    if (!num2_is_valid(snapshot))
        return 1;
    size_t bits = num2_get_prec_bits(snapshot);
    string_t *text = fmt_string("π: {pi:0.0(24)}\nSnapshot: {bits} bits",
                               FMT(pi, NUM2_PI), FMT(bits));
    bool ok = text && !strcmp(string_c_str(text),
                             "π: 3.141592653589793238462643\nSnapshot: 256 bits");
    int bytes = text ? fmt_print("{text}\n", FMT(text)) : -1;
    string_free(text);
    num2_destroy(&snapshot);
    return !ok || bytes < 0;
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
