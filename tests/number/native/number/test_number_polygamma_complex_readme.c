/**
 * @file test_number_polygamma_complex_readme.c
 * @brief Runnable README example of native complex digamma and higher Gamma derivatives.
 *
 * This programme follows ordinary numerical checks. Public construction, mathematical and formatting
 * interfaces produce the documented text. The Number scope releases temporary numerical owners;
 * the independently owned formatted string is checked, printed and released explicitly.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Keep the existing module guide's example, output and this executable synchronised. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t z = num_create_from_parts(NUM_ONE, NUM_ONE);
    number_t psi = num_digamma(z), tri = num_trigamma(z), third = num_polygamma(3, z);
    number_t seventeenth = num_polygamma(17, z);
    if (!num_is_valid(psi) || !num_is_valid(tri) || !num_is_valid(third) || !num_is_valid(seventeenth)) return 1;
    number_t pr = num_real_part(psi), pi = num_imag_part(psi);
    number_t tr = num_real_part(tri), ti = num_imag_part(tri);
    number_t hr = num_real_part(third), hi = num_imag_part(third);
    number_t sr = num_real_part(seventeenth), si = num_imag_part(seventeenth);
    string_t *text = fmt_string("README example: complex Gamma derivatives\n"
                                "Digamma(1+i): ({pr:0.0(12)}, {pi:0.0(12)})\n"
                                "Trigamma(1+i): ({tr:0.0(12)}, {ti:0.0(12)})\n"
                                "Polygamma(3,1+i): ({hr:0.0(12)}, {hi:0.0(12)})\n"
                                "Polygamma(17,1+i): ({sr:0.0(12)}, {si:0.0(12)})\n",
                                FMT(pr), FMT(pi), FMT(tr), FMT(ti), FMT(hr), FMT(hi), FMT(sr), FMT(si));
    const char *expected = "README example: complex Gamma derivatives\n"
                           "Digamma(1+i): (0.094650320622, 1.076674047469)\n"
                           "Trigamma(1+i): (0.463000096623, -0.794233542759)\n"
                           "Polygamma(3,1+i): (-1.522874448953, -0.317286578662)\n"
                           "Polygamma(17,1+i): (-85663084.763871073777, -694862376747.149798231506)\n";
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
