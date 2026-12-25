/**
 * @file test_number_complex_gamma_inverse_readme.c
 * @brief Runnable README example of eight non-real native Gamma-family inverse round trips.
 *
 * The ordinary programme uses public owning values and one temporary scope. Its fixed transcript
 * follows ordinary numerical regressions and demonstrates Gamma, log-Gamma and factorial inversion
 * without changing the selected branch, source value or default precision during the calculation.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* README example: invert the same non-real target through both branches and their forward functions. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (num_set_default_prec_bits(106)) return 1;
    number_t target = num_create_from_parts(NUM_ONE, NUM_ONE);
    number_t gamma_root = num_gammainv(target);
    number_t log_gamma_root = num_lgammainv(target);
    number_t factorial_root = num_factorialinv(target);
    number_t gamma_lower = num_gammainv_m1(target);
    number_t log_gamma_lower = num_lgammainv_m1(target);
    number_t digamma_root = num_digammainv(target);
    number_t trigamma_root = num_trigammainv(target);
    number_t tetragamma_root = num_tetragammainv(target);
    number_t values[] = {num_gamma(gamma_root), num_lgamma(log_gamma_root),
        num_gamma(num_add(factorial_root, NUM_ONE)), num_gamma(gamma_lower), num_lgamma(log_gamma_lower),
        num_digamma(digamma_root), num_trigamma(trigamma_root), num_tetragamma(tetragamma_root)};
    const char *names[] = {"Gamma", "Log Gamma", "Factorial", "Lower Gamma", "Lower Log Gamma",
        "Digamma", "Trigamma", "Tetragamma"};
    char transcript[1024] = {0};
    size_t used = 0;
    for (unsigned i = 0; i < 8; ++i) {
        if (!num_is_valid(values[i])) return 1;
        double real = num_to_double(num_real_part(values[i]));
        double imaginary = num_to_double(num_imag_part(values[i]));
        int count = snprintf(transcript + used, sizeof transcript - used,
            "%s inverse round-trip: %.12f + %.12fi\n", names[i], real, imaginary);
        if (count < 0 || (size_t)count >= sizeof transcript - used) return 1;
        used += (size_t)count;
    }
    const char *expected = "Gamma inverse round-trip: 1.000000000000 + 1.000000000000i\n"
        "Log Gamma inverse round-trip: 1.000000000000 + 1.000000000000i\n"
        "Factorial inverse round-trip: 1.000000000000 + 1.000000000000i\n"
        "Lower Gamma inverse round-trip: 1.000000000000 + 1.000000000000i\n"
        "Lower Log Gamma inverse round-trip: 1.000000000000 + 1.000000000000i\n"
        "Digamma inverse round-trip: 1.000000000000 + 1.000000000000i\n"
        "Trigamma inverse round-trip: 1.000000000000 + 1.000000000000i\n"
        "Tetragamma inverse round-trip: 1.000000000000 + 1.000000000000i\n";
    if (strcmp(transcript, expected)) return 1;
    fputs(transcript, stdout);
    return 0;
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
