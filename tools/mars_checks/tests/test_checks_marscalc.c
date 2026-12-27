/**
 * @file test_checks_marscalc.c
 * @brief Run independently linked clients of the numerical library distributions.
 *
 * The build links one client with the whole static archive and another with only libmarsnum.so. Each runs in
 * its own empty temporary directory, proving that public numerical APIs work without libmars or application
 * data. These ordinary checks precede README examples and use the shared selection and timing harness.
 * A further client loads full MARS to verify one numerical implementation and attach/detach currency support.
 */
#include <stdio.h>
#include <string.h>

#include "checks_process.h"
#include "test_harness.h"
#include "test_checks.h"

static bool test_marsnum_client(const char *programme, const char *library)
{
    string_t *root = test_checks_root(), *output = NULL, *errors = NULL;
    checks_strings_t *arguments = checks_strings_new();
    checks_strings_add(arguments, checks_text(programme));
    if (library)
        checks_strings_add(arguments, checks_text(library));
    int status = -1;
    bool ran = checks_process_run(arguments, root, 30, &output, &errors, &status);
    const char *expected = "libmarsnum: exact, 256-bit, complex and formatting checks passed\n";
    bool ok = ran && status == 0 && output && !strcmp(string_c_str(output), expected);
    if (!ok)
        fprintf(stderr, "Numerical client %s: status=%d\n%s\n%s\n", programme, status,
                output ? string_c_str(output) : "", errors ? string_c_str(errors) : "");
    string_free(errors);
    string_free(output);
    checks_strings_free(arguments);
    return test_checks_finish(root) && ok;
}

static void test_checks_marscalc_static(void)
{
    TEST_ASSERT_TRUE(test_marsnum_client(MARS_CHECKS_MARSNUM_STATIC_PATH, NULL), "independent whole-archive numerical client");
}

static void test_checks_marscalc_shared(void)
{
    TEST_ASSERT_TRUE(test_marsnum_client(MARS_CHECKS_MARSNUM_SHARED_PATH, NULL), "independent shared numerical client");
}

static void test_checks_marsnum_full_shared(void)
{
    TEST_ASSERT_TRUE(test_marsnum_client(MARS_CHECKS_MARSNUM_SHARED_PATH, MARS_CHECKS_FULL_SHARED_PATH),
                     "full MARS reuses numerical symbols, precision and optional currency compilation");
}

/* Register numerical distribution checks before the README programmes. */
void test_checks_marscalc_cases(void)
{
    TEST_RUN_IN_GROUP(test_checks_marscalc_static, tests, "build,numeric");
    TEST_RUN_IN_GROUP(test_checks_marscalc_shared, tests, "build,numeric");
    TEST_RUN_IN_GROUP(test_checks_marsnum_full_shared, tests, "build,numeric");
}
