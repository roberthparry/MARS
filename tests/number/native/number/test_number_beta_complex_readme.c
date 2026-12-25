/**
 * @file test_number_beta_complex_readme.c
 * @brief Runnable README example of conjugate Beta and complete analytic log-Beta turns.
 *
 * This programme follows ordinary numerical tests. It uses only public construction, mathematical
 * and formatting APIs, checks the documented output and releases every temporary through its scope.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Keep the printed example and the existing module guide's accompanying output synchronised. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t a = num_create_from_parts(NUM_ONE, NUM_HALF), b = num_conj(a);
    number_t value = num_beta(a, b);
    number_t point = num_create_from_parts(NUM_NEG_ONE, NUM_ONE);
    number_t logarithm = num_logbeta(point, num_create_from_long(3));
    number_t density = num_beta_pdf(NUM_HALF, a, b);
    if (!num_is_valid(value) || !num_is_valid(logarithm) || !num_is_valid(density)) return 1;
    number_t real = num_real_part(value), imaginary = num_imag_part(value);
    number_t log_real = num_real_part(logarithm), log_imaginary = num_imag_part(logarithm);
    number_t density_real = num_real_part(density), density_imaginary = num_imag_part(density);
    string_t *text = fmt_string("Conjugate Beta: ({real:0.0(12)}, {imaginary:0.0(12)})\n"
                                "Analytic log-Beta: ({log_real:0.0(12)}, {log_imaginary:0.0(12)})\n"
                                "Midpoint density: ({density_real:0.0(12)}, {density_imaginary:0.0(12)})\n",
                                FMT(real), FMT(imaginary), FMT(log_real), FMT(log_imaginary),
                                FMT(density_real), FMT(density_imaginary));
    const char *expected = "Conjugate Beta: (0.682569450331, 0.000000000000)\n"
                           "Analytic log-Beta: (0.000000000000, -4.712388980385)\n"
                           "Midpoint density: (1.465052383337, 0.000000000000)\n";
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
