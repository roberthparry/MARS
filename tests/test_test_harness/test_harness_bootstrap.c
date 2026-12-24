/**
 * @file test_harness_bootstrap.c
 * @brief Bootstrap verification of the harness using C/POSIX facilities and no libmars linkage.
 *
 * Exercises assertions, opaque validity callbacks, nested registration, case resources and output capture.
 * Subprocess probes verify failure/skip accounting and diagnostics independently of MARS configuration or
 * storage. This executable intentionally creates no test catalogue or persistent results database.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "test_harness.h"
#include "test_harness_adapter.h"

TEST_SUITE_CONFIG(TEST_CONFIG_NONE);

static int independent_equal(const void *got, const void *want, void *ctx)
{
    return *(const int *)got + *(const int *)ctx == *(const int *)want;
}

static int independent_format(const void *value, test_text_t *out, void *ctx)
{
    (void)ctx;
    return test_text_append_cstr(out, "value=") || test_text_append_format(out, "%d", *(const int *)value);
}

static int offset = 1;
static const test_validity_contract_t independent_contract = {
    "independent", independent_equal, independent_format, &offset
};

static void test_core_assertions(void)
{
    TEST_ASSERT_NULL(test_harness_adapter());
    int argc = 2;
    char executable[] = "native-test", option[] = "--test-plan";
    char *argv[] = {executable, option, NULL};
    TEST_ASSERT_INT_EQ(test_program_arguments(&argc, argv), 0);
    TEST_ASSERT_INT_EQ(argc, 2);
    TEST_ASSERT_TRUE(argv[0] == executable && argv[1] == option && argv[2] == NULL,
            "default suite argument hook preserves common options and caller-owned pointers");
    TEST_ASSERT_INT_EQ(42, 42);
    TEST_ASSERT_LONG_EQ(123456L, 123456L);
    TEST_ASSERT_DOUBLE_EQ(0.125, 1.0 / 8.0, 1e-12);
    TEST_ASSERT_STR_EQ("plain C", "plain C");
    int got = 4, want = 5;
    TEST_ASSERT_TRUE(test_assert_validity(&independent_contract, &got, &want, __FILE__, __LINE__), "opaque values");
}

static void test_core_resources(void)
{
    const char *directory = test_case_temp_dir(), *path = test_case_temp_path("capture.txt");
    TEST_ASSERT_NOT_NULL(directory);
    TEST_ASSERT_NOT_NULL(path);
    struct stat info;
    TEST_ASSERT_INT_EQ(stat(directory, &info), 0);
    TEST_ASSERT_TRUE(S_ISDIR(info.st_mode), "case owns a private temporary directory");
    const char *captured = NULL;
    int saved = test_case_begin_stdout_capture("capture.txt", &captured);
    TEST_ASSERT_TRUE(saved >= 0, "capture starts without MARS file handling");
    puts("independent output");
    bool restored = test_case_end_stdout_capture(saved);
    TEST_ASSERT_TRUE(restored, "capture restores stdout");
    FILE *input = fopen(captured, "r");
    char text[64] = {0};
    bool read = input && fgets(text, sizeof text, input);
    if (input) fclose(input);
    TEST_ASSERT_TRUE(read, "capture is readable using stdio");
    TEST_ASSERT_STR_EQ(text, "independent output\n");

    const char *captured_error = NULL;
    int saved_error = test_case_begin_stderr_capture("error-capture.txt", &captured_error);
    TEST_ASSERT_TRUE(saved_error >= 0, "stderr capture starts without capturing harness diagnostics");
    fputs("independent error\n", stderr);
    TEST_ASSERT_TRUE(test_case_end_stderr_capture(saved_error), "stderr capture restores its original descriptor");
    input = fopen(captured_error, "r");
    memset(text, 0, sizeof(text));
    read = input && fgets(text, sizeof(text), input);
    if (input)
        fclose(input);
    TEST_ASSERT_TRUE(read, "stderr capture is readable using stdio");
    TEST_ASSERT_STR_EQ(text, "independent error\n");
}

static void test_core_nested_leaf(void)
{
    TEST_ASSERT_TRUE(true, "nested callback executed");
}

static void test_core_nested(void)
{
    TEST_RUN_SUBTEST(test_core_nested_leaf, "core");
}

static void test_core_registry(void)
{
    char name[32];
    for (unsigned i = 0; i < 23; ++i) {
        snprintf(name, sizeof name, "checker-%02u", (17 * i) % 23);
        test_register_validity_checker(name, test_validity_contract_int());
    }
    for (unsigned i = 0; i < 23; ++i) {
        snprintf(name, sizeof name, "checker-%02u", i);
        TEST_ASSERT_TRUE(test_find_validity_checker(name) == test_validity_contract_int(), "copied and indexed name");
    }
    test_register_validity_checker("checker-11", &independent_contract);
    TEST_ASSERT_TRUE(test_find_validity_checker("checker-11") == &independent_contract, "duplicate replaces contract");
    TEST_ASSERT_NULL(test_find_validity_checker("absent"));
}

static void core_probe_failure(void)
{
    int got = 7, want = 90;
    (void)test_assert_validity(&independent_contract, &got, &want, __FILE__, __LINE__);
}

static void core_probe_skip(void)
{
    test_mark_skip(__FILE__, __LINE__, "intentional bootstrap skip");
}

static void core_probe_details(void)
{
    int calls = 0;
    int value = TEST_VALUE(value, ++calls);
    int result = TEST_CALL(value + 1);
    TEST_ASSERT_INT_EQ(result, 2);
    TEST_ASSERT_LONG_EQ(9L, 9L);
    TEST_ASSERT_DOUBLE_EQ(0.125, 1.0 / 8.0, 1e-12);
    TEST_ASSERT_STR_EQ("unchanged programme text", "unchanged programme text");
    int got = 4, want = 5;
    TEST_ASSERT_VALID(&independent_contract, &got, &want);
    TEST_ASSERT_NULL(NULL);
    TEST_ASSERT_NOT_NULL(&value);
    TEST_ASSERT_FALSE(false, "false assertion still shows its observed value");
    /* Cross both common stdio buffer sizes immediately before a multibyte character. */
    for (size_t i = 0; i < 8191u; ++i)
        fputc('a', stdout);
    fputs("€Z\n", stdout);
    test_detail_output("after a buffered UTF-8 boundary");
    test_detail_bytes("complete bytes", "a\0\033[31mred\033[0m", sizeof("a\0\033[31mred\033[0m") - 1u);
    errno = EDOM;
    test_detail_input("explicit input");
    test_detail_output("explicit result");
    bool preserved = errno == EDOM;
    TEST_ASSERT_TRUE(preserved, "diagnostics preserve errno");
    TEST_ASSERT_INT_EQ(calls, 1);
}

static void test_core_subprocesses(void)
{
    /* Valgrind redirects readlink to the client binary; directly executing the proc link relaunches Valgrind. */
    char executable[4096];
    ssize_t length = readlink("/proc/self/exe", executable, sizeof executable);
    TEST_ASSERT_TRUE(length > 0 && (size_t)length < sizeof executable, "resolve the bootstrap executable");
    executable[length] = '\0';
    const char *modes[] = {"fail", "skip", "details", "quiet"};
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes); ++i) {
        const char *path = test_case_temp_path(modes[i]);
        TEST_ASSERT_NOT_NULL(path);
        pid_t child = fork();
        TEST_ASSERT_TRUE(child >= 0, "fork bootstrap probe");
        if (!child) {
            FILE *output = freopen(path, "w", stdout);
            if (!output || dup2(fileno(output), STDERR_FILENO) < 0 ||
                setenv("MARS_TEST_CORE_PROBE", modes[i], 1) ||
                setenv("MARS_TEST_DETAILS", i == 3u ? "0" : "1", 1))
                _exit(120);
            execl(executable, "test_test_harness", (char *)NULL);
            _exit(121);
        }
        int status = 0;
        pid_t waited;
        do waited = waitpid(child, &status, 0); while (waited < 0 && errno == EINTR);
        TEST_ASSERT_TRUE(waited == child && WIFEXITED(status), "probe completed normally");
        TEST_ASSERT_INT_EQ(WEXITSTATUS(status), i ? 0 : 1);
        FILE *input = fopen(path, "r");
        TEST_ASSERT_NOT_NULL(input);
        char line[4096];
        bool found = false;
        bool run = false, diagnostic_input = false, diagnostic_output = false, bytes = false, domain = false;
        bool previous_domain = false, previous_scalar = false, scalar = false;
        bool unicode = false;
        while (fgets(line, sizeof line, input)) {
            if (strstr(line, i == 0u ? "want value=90, got value=7" :
                             i == 1u ? "intentional bootstrap skip" : "PASS:"))
                found = true;
            run = run || strstr(line, "   " C_BOLD C_YELLOW "RUN:" C_RESET " ");
            diagnostic_input = diagnostic_input || strstr(line, " " C_BOLD C_MAGENTA "INPUT:" C_RESET " ");
            diagnostic_output = diagnostic_output || strstr(line, C_BOLD C_CYAN "OUTPUT:" C_RESET "   actual = ");
            bytes = bytes || strstr(line, "a\\0\033[31mred\033[0m");
            domain = domain || (previous_domain && !strcmp(line, "        expected = value=5 [independent]\n"));
            scalar = scalar || (previous_scalar && !strcmp(line, "        expected = 2\n"));
            previous_domain = strstr(line, "   actual = value=4\n") != NULL;
            previous_scalar = strstr(line, "   actual = 2\n") != NULL;
            unicode = unicode || strstr(line, "€Z\n");
        }
        fclose(input);
        TEST_ASSERT_TRUE(found, "independent formatter and skip diagnostics survive reporting");
        if (i >= 2u) {
            TEST_ASSERT_TRUE(run, "RUN retains its yellow label and aligned colon");
            TEST_ASSERT_TRUE(unicode, "stdout and diagnostic descriptors cannot interleave a UTF-8 character");
            TEST_ASSERT_TRUE(i == 2u ? diagnostic_input && diagnostic_output && bytes && domain && scalar :
                                      !diagnostic_input && !diagnostic_output && !bytes && !domain && !scalar,
                "expected values occupy a separate line aligned with actual; compact mode bypasses diagnostics");
        }
    }
}

/* Register bootstrap cases without a configuration or database service. */
int tests_main(void)
{
    const char *probe = getenv("MARS_TEST_CORE_PROBE");
    if (probe) {
        if (!strcmp(probe, "fail")) TEST_RUN_CASE(core_probe_failure, "probe");
        else if (!strcmp(probe, "skip")) TEST_RUN_CASE(core_probe_skip, "probe");
        else TEST_RUN_CASE(core_probe_details, "probe");
        return 0;
    }
    TEST_RUN_CASE(test_core_assertions, "core");
    TEST_RUN_CASE(test_core_resources, "core");
    TEST_RUN_CASE(test_core_nested, "core");
    TEST_RUN_CASE(test_core_registry, "core");
    TEST_RUN_CASE(test_core_subprocesses, "core");
    return 0;
}
