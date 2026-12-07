/**
 * @file test_cfg_make.c
 * @brief Root Make installer dispatch and argument-forwarding regressions.
 *
 * Dry runs retain the root Makefile's goal validation. Real recipe runs replace
 * CONFIG_PROGRAM with this executable in a private self-fixture mode, avoiding
 * another jurisdiction import. Only build/dependency prerequisites are bypassed;
 * the installer recipe and its target-specific exports remain authoritative.
 * Test-storage synchronisation has its own database regressions and is bypassed here to avoid real catalogue writes.
 * Self-fixtures copy the running image through procfs, retaining a usable executable after a concurrent rebuild.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "file-t.h"
#include "lab_process.h"
#include "test_harness.h"
#include "test_cfg_support.h"

static bool test_cfg_make_forward_fixture(const char *directory);

/* Snapshot the running image rather than a pathname which rebuilding can replace or unlink. */
static string_t *test_cfg_make_program(const char *directory)
{
    file_t *self = file_new_cstr("/proc/self/exe");
    string_t *path = string_sprintf("%s/config fixture", directory);
    file_t *copy = path ? file_new(path) : NULL;
    bool ok = self && copy && file_open_follow(self, FILE_MODE_OPEN, FILE_ACCESS_READ) && file_create(copy);
    unsigned char bytes[65536];
    while (ok) {
        size_t length = 0u, written = 0u;
        ok = file_read(self, bytes, sizeof bytes, &length);
        if (!ok || !length)
            break;
        ok = file_write(copy, bytes, length, &written) && written == length;
    }
    bool closed_self = self && file_close(self), closed_copy = copy && file_close(copy);
    ok = ok && closed_self && closed_copy && file_chmod(copy, 0700);
    file_free(copy);
    file_free(self);
    if (!ok) {
        string_free(path);
        return NULL;
    }
    return path;
}

/* Exit before the harness can save configuration or recursively register cases. */
void test_cfg_make_self_fixture(void)
{
    const char *replacement = getenv("MARS_TEST_MAKE_REPLACED");
    if (replacement) {
        string_t *directory = string_new_with(replacement);
        string_t *path = directory ? string_sprintf("%S/config fixture", directory) : NULL;
        file_t *running = path ? file_new(path) : NULL, *self = file_new_cstr("/proc/self/exe");
        char *link = NULL;
        bool ok = directory && running && self && !unsetenv("MARS_TEST_MAKE_REPLACED") && file_delete(running) &&
                  file_read_link(self, &link) && strstr(link, " (deleted)") &&
                  test_cfg_make_forward_fixture(string_c_str(directory));
        free(link);
        file_free(self);
        file_free(running);
        string_free(path);
        string_free(directory);
        if (ok)
            fputs("replaced executable fixture verified\n", stdout);
        fflush(NULL);
        _exit(ok ? 0 : 93);
    }
    const char *program = getenv("MARS_TEST_MAKE_PROGRAM");
    if (!program)
        return;
    const char *location = getenv("MARS_CALENDAR_LOCATION_ARGUMENT");
    const char *language = getenv("MARS_CALENDAR_LANGUAGE_ARGUMENT");
    const char *expected_location = getenv("MARS_TEST_MAKE_LOCATION");
    const char *expected_language = getenv("MARS_TEST_MAKE_LANGUAGE");
    file_t *command = file_new_cstr("/proc/self/cmdline");
    char bytes[4096];
    size_t length = 0, prefix = strlen(program) + 1;
    if (getenv("MARS_TEST_MAKE_RELEASE")) {
        bool ok = command && file_open_read(command) && file_read(command, bytes, sizeof(bytes), &length) &&
                  prefix <= length && !memcmp(bytes, program, prefix);
        bool setup = ok && length == prefix + sizeof("paths\0init") &&
                     !memcmp(bytes + prefix, "paths\0init", sizeof("paths\0init"));
        bool migrate = ok && length == prefix + sizeof("settings\0init") &&
                       !memcmp(bytes + prefix, "settings\0init", sizeof("settings\0init"));
        bool update = ok && length == prefix + sizeof("databases-ensure") &&
                      !memcmp(bytes + prefix, "databases-ensure", sizeof("databases-ensure"));
        const char *report_level = getenv("SQLCIPHER_REPORT_LEVEL");
        ok = (setup || migrate || update) && report_level && *report_level;
        file_free(command);
        const char *phase = setup ? "setup" : migrate ? "migration" : "update";
        if (ok) { printf("release %s fixture verified\n", phase); fflush(stdout); }
        const char *fail = getenv("MARS_TEST_MAKE_FAIL");
        _exit(ok && (!fail || strcmp(fail, phase)) ? 0 : 93);
    }
    bool ok = command && file_open_read(command) && file_read(command, bytes, sizeof(bytes), &length) &&
              length == prefix + sizeof("jurisdiction") && prefix <= sizeof(bytes) && !memcmp(bytes, program, prefix) &&
              !memcmp(bytes + prefix, "jurisdiction", sizeof("jurisdiction")) && location && expected_location &&
              !strcmp(location, expected_location) && language && expected_language &&
              !strcmp(language, expected_language);
    file_free(command);
    if (ok) {
        fputs("make fixture verified\n", stdout);
        fflush(stdout);
    }
    _exit(ok ? 0 : 93);
}

static bool test_cfg_make_environment(void)
{
    /* Do not inherit a parent Make jobserver, goals, overrides or injected makefile. */
    return !unsetenv("MAKEFLAGS") && !unsetenv("MFLAGS") && !unsetenv("MAKEOVERRIDES") && !unsetenv("MAKEFILES") &&
           !unsetenv("MARS_TEST_MAKE_PROGRAM");
}

static bool test_cfg_make_run(bool dry, const char *program, const char *first, const char *second, const char *third,
                              const char *location, const char *language, bool success)
{
    const char *args[24];
    size_t count = 0;
    args[count++] = "make";
    args[count++] = "--no-print-directory";
    args[count++] = "-j1";
    if (dry)
        args[count++] = "-n";
    args[count++] = "-o";
    args[count++] = "native-config";
    args[count++] = "-o";
    args[count++] = "check-deps";
    args[count++] = "JURISDICTION_RULES_SOURCES=";
    args[count++] = program;
    args[count++] = location;
    args[count++] = language;
    args[count++] = first;
    if (second)
        args[count++] = second;
    if (third)
        args[count++] = third;
    args[count] = NULL;
    string_t *output = NULL;
    int status = -1;
    bool ok = lab_proc_run(args, MARS_CONFIG_ROOT_DIR, 30000, 262144, &output, &status) &&
              (success ? status == 0 : status != 0);
    if (ok && success)
        ok = output && string_find(output, dry ? "\" jurisdiction" : "make fixture verified\n") >= 0;
    if (!ok)
        fprintf(stderr, "Make entrypoint %s %s failed (status %d):\n%s\n", first, second ? second : "", status,
                output ? string_c_str(output) : "no output");
    string_free(output);
    return ok;
}

static bool test_cfg_make_dry_fixture(const char *directory)
{
    (void)directory;
    return test_cfg_make_environment() &&
           test_cfg_make_run(true, "CONFIG_PROGRAM=/not-executed/native-config", "install-jurisdiction-db", "limmen",
                             NULL, "LOCATION=", "CALENDAR_LANGUAGE=", true) &&
           test_cfg_make_run(true, "CONFIG_PROGRAM=/not-executed/native-config", "install-jurisdiction-db", NULL, NULL,
                             "LOCATION=", "CALENDAR_LANGUAGE=", true) &&
           test_cfg_make_run(true, "CONFIG_PROGRAM=/not-executed/native-config", "install-jurisdiction-db", NULL, NULL,
                             "LOCATION=New York, US-NY", "CALENDAR_LANGUAGE=es_US", true);
}

static bool test_cfg_make_reject_fixture(const char *directory)
{
    (void)directory;
    static const char *const rejected[] = {"clean", "release-evidence", "test_jurisdiction", "../town"};
    bool ok = test_cfg_make_environment();
    for (size_t i = 0; i < sizeof(rejected) / sizeof(*rejected) && ok; ++i)
        ok = test_cfg_make_run(true, "CONFIG_PROGRAM=/not-executed/native-config", "install-jurisdiction-db",
                               rejected[i], NULL, "LOCATION=", "CALENDAR_LANGUAGE=", false);
    return ok &&
           test_cfg_make_run(true, "CONFIG_PROGRAM=/not-executed/native-config", "install-jurisdiction-db", "limmen",
                             "test", "LOCATION=", "CALENDAR_LANGUAGE=", false) &&
           test_cfg_make_run(true, "CONFIG_PROGRAM=/not-executed/native-config", "not-a-mars-target", NULL, NULL,
                             "LOCATION=", "CALENDAR_LANGUAGE=", false);
}

static bool test_cfg_make_forward_fixture(const char *directory)
{
    string_t *executable = test_cfg_make_program(directory);
    string_t *override = executable ? string_sprintf("CONFIG_PROGRAM=%s", string_c_str(executable)) : NULL;
    bool ok = executable && override && test_cfg_make_environment() &&
              !setenv("MARS_TEST_MAKE_PROGRAM", string_c_str(executable), 1);
    static const struct {
        const char *town, *location, *language, *expected_location, *expected_language;
    } cases[] = {{"limmen", "LOCATION=", "CALENDAR_LANGUAGE=fy_NL", "limmen", "fy_NL"},
                 {NULL, "LOCATION=New York, US-NY", "CALENDAR_LANGUAGE=es_US", "New York, US-NY", "es_US"},
                 {"limmen", "LOCATION=Québec, CA-QC", "CALENDAR_LANGUAGE=French", "Québec, CA-QC", "French"},
                 {NULL, "LOCATION=", "CALENDAR_LANGUAGE=", "", ""}};
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases) && ok; ++i)
        ok = !setenv("MARS_TEST_MAKE_LOCATION", cases[i].expected_location, 1) &&
             !setenv("MARS_TEST_MAKE_LANGUAGE", cases[i].expected_language, 1) &&
             test_cfg_make_run(false, string_c_str(override), "install-jurisdiction-db", cases[i].town, NULL,
                               cases[i].location, cases[i].language, true);
    string_free(override);
    string_free(executable);
    return ok;
}

static bool test_cfg_make_replaced_fixture(const char *directory)
{
    string_t *program = test_cfg_make_program(directory), *output = NULL;
    const char *arguments[] = {program ? string_c_str(program) : "", NULL};
    int status = -1;
    bool ok = program && test_cfg_make_environment() && !setenv("MARS_TEST_MAKE_REPLACED", directory, 1) &&
              lab_proc_run(arguments, MARS_CONFIG_ROOT_DIR, 30000, 262144, &output, &status) && status == 0 &&
              output && string_find(output, "replaced executable fixture verified\n") >= 0;
    if (!ok)
        fprintf(stderr, "Replaced Make fixture failed (status %d): %s\n", status,
                output ? string_c_str(output) : "no output");
    string_free(output);
    string_free(program);
    return ok;
}

static void test_cfg_make_dry(void)
{
    TEST_ASSERT_TRUE(test_cfg_isolated(test_cfg_make_dry_fixture), "root Make accepts supported installer goals");
}

static void test_cfg_make_reject(void)
{
    TEST_ASSERT_TRUE(test_cfg_isolated(test_cfg_make_reject_fixture), "town shorthand cannot mask other Make targets");
}

static void test_cfg_make_forward(void)
{
    TEST_ASSERT_TRUE(test_cfg_isolated(test_cfg_make_forward_fixture),
                     "actual root recipe preserves argv, town precedence, spaces, accents and language exports");
}

static void test_cfg_make_replaced(void)
{
    TEST_ASSERT_TRUE(test_cfg_isolated(test_cfg_make_replaced_fixture),
                     "Make forwarding survives replacement of the running test executable");
}

static bool test_cfg_make_uninstall_check(const char *directory, bool all)
{
    (void)directory;
    if (!test_cfg_make_environment()) return false;
    const char *args[] = {"make", "--no-print-directory", "-j1", "-n", "-o", "native-config",
                          all ? "uninstall-mars-db" : "uninstall-jurisdiction-db", NULL};
    string_t *output = NULL;
    int status = -1;
    bool ok = lab_proc_run(args, MARS_CONFIG_ROOT_DIR, 30000, 262144, &output, &status) && status == 0 &&
              output && string_find(output, "uninstall jurisdiction") >= 0 && string_find(output, ".env") < 0;
    if (all) ok = ok && string_find(output, "uninstall almanac") >= 0 && string_find(output, "uninstall globe") >= 0;
    string_free(output);
    return ok;
}

static bool test_cfg_make_uninstall_fixture(const char *directory)
{
    return test_cfg_make_uninstall_check(directory, false);
}

static bool test_cfg_make_uninstall_all_fixture(const char *directory)
{
    return test_cfg_make_uninstall_check(directory, true);
}

static void test_cfg_make_uninstall(void)
{
    TEST_ASSERT_TRUE(test_cfg_isolated(test_cfg_make_uninstall_fixture),
                     "jurisdiction removal is idempotent and preserves unrelated databases and settings");
}

static void test_cfg_make_uninstall_all(void)
{
    TEST_ASSERT_TRUE(test_cfg_isolated(test_cfg_make_uninstall_all_fixture),
                     "combined removal is idempotent and preserves history, settings, custom stores and river checkpoints");
}

static bool test_cfg_make_help_fixture(const char *directory)
{
    (void)directory;
    const char *args[] = {"make", "--no-print-directory", "-j1", "help", NULL};
    string_t *output = NULL;
    int status = -1;
    bool ok = test_cfg_make_environment() &&
              lab_proc_run(args, MARS_CONFIG_ROOT_DIR, 30000, 262144, &output, &status) && status == 0 && output &&
              string_find(output, "make native-lab ") >= 0 && string_find(output, "make test_http_live ") >= 0 &&
              string_find(output, "make test_lab_native ") >= 0 && string_find(output, "make lab-browser-test ") >= 0 &&
              string_find(output, "make install-mars-db ") >= 0 && string_find(output, "make uninstall-mars-db ") >= 0 &&
              string_find(output, "also install missing globe, almanac and jurisdiction databases") >= 0 &&
              string_find(output, "Missing databases are skipped") < 0 &&
              string_find(output, "Reserved; currently refuses changes") < 0;
    static const char *const obsolete[] = {
        "lab-workers", "lab-build", "test-http-live", "check-jurisdiction-db-deps",
        "mars_lab", "equation_lab", "diffequation_lab", "matrix_lab", "integrator_lab",
        "datetime_lab", "almanac_lab", "almanac_event_lab", "holiday_lab", "ophelia"
    };
    /* Keep-going visits every obsolete goal in one parse of the real Makefile. */
    const char *probe[6 + sizeof obsolete / sizeof *obsolete] = {
        "make", "--no-print-directory", "-j1", "-n", "-k"
    };
    for (size_t i = 0; i < sizeof obsolete / sizeof *obsolete; ++i)
        probe[5 + i] = obsolete[i];
    probe[5 + sizeof obsolete / sizeof *obsolete] = NULL;
    string_t *rejected = NULL;
    status = 0;
    ok = ok && lab_proc_run(probe, MARS_CONFIG_ROOT_DIR, 30000, 262144, &rejected, &status) && status != 0;
    for (size_t i = 0; i < sizeof obsolete / sizeof *obsolete && ok; ++i) {
        string_t *diagnostic = string_sprintf("No rule to make target '%s'", obsolete[i]);
        ok = string_find(output, obsolete[i]) < 0 && diagnostic && rejected &&
             string_find(rejected, string_c_str(diagnostic)) >= 0;
        string_free(diagnostic);
    }
    string_free(rejected);
    string_free(output);
    output = NULL;
    const char *focused[] = {"make", "--no-print-directory", "-j1", "CHECKS_BIN=/not-built/checks",
                             "help", "bench-db", "ARGS=run --operation zeta", NULL};
    ok = ok && lab_proc_run(focused, MARS_CONFIG_ROOT_DIR, 30000, 262144, &output, &status) &&
         status == 0 && output && string_find(output, "Benchmark database") >= 0 &&
         string_find(output, "--operation NAME") >= 0 && string_find(output, "--backend NAME") >= 0 &&
         string_find(output, "--bits N") >= 0 && string_find(output, "--run RUN") >= 0 &&
         string_find(output, "--samples N") >= 0 && string_find(output, "--max-mib N") >= 0 &&
         string_find(output, "Build and cleanup") < 0 && string_find(output, "MARS Lab") < 0 &&
         string_find(output, "/not-built/checks") < 0;
    string_free(output);
    return ok;
}

static void test_cfg_make_help(void)
{
    TEST_ASSERT_TRUE(test_cfg_isolated(test_cfg_make_help_fixture),
                     "help lists current targets and obsolete aliases are removed");
}

static bool test_cfg_make_databases_fixture(const char *directory)
{
    (void)directory;
    const char *args[] = {"make", "--no-print-directory", "-n", "-j1", "-o", "native-config",
                         "-o", "check-native-deps", "CONFIG_PROGRAM=/not-executed/native-config",
                         "ALMANAC_RULES_SOURCES=", "JURISDICTION_RULES_SOURCES=", "install-mars-db", NULL};
    string_t *output = NULL;
    int status = -1;
    bool ok = test_cfg_make_environment() && lab_proc_run(args, MARS_CONFIG_ROOT_DIR, 30000, 1048576, &output, &status) &&
              status == 0 && output;
    ok = ok && string_find(output, "\" databases") >= 0 &&
         string_find(output, "\" globe-install") < 0 && string_find(output, "\" almanac") < 0 &&
         string_find(output, "\" jurisdiction") < 0;
    string_free(output);
    return ok;
}

static void test_cfg_make_databases(void)
{
    TEST_ASSERT_TRUE(test_cfg_isolated(test_cfg_make_databases_fixture),
                     "combined database target dispatches one shared-password installer");
}

static bool test_cfg_make_release_fixture(const char *directory)
{
    string_t *executable = test_cfg_make_program(directory);
    bool ok = test_cfg_make_environment() && executable;
    string_t *program = ok ? string_sprintf("CONFIG_PROGRAM=%s", string_c_str(executable)) : NULL;
    string_t *launcher_path = string_sprintf("%s/launcher", directory);
    string_t *launcher_arg = launcher_path ? string_sprintf("MARS_LAB_LAUNCHER=%s", string_c_str(launcher_path)) : NULL;
    file_t *launcher = launcher_path ? file_new(launcher_path) : NULL;
    /* An unrelated archived dependency must never enter the active Make graph. */
    string_t *foreign_path = string_sprintf("%s/archived.d", directory);
    file_t *foreign = foreign_path ? file_new(foreign_path) : NULL;
    const char *foreign_rule = "$(error An unrelated fixture dependency was included)\n";
    ok = ok && program && launcher_arg && launcher && !setenv("MARS_TEST_MAKE_PROGRAM", string_c_str(executable), 1) &&
         !setenv("MARS_TEST_MAKE_RELEASE", "1", 1) && !unsetenv("MARS_TEST_MAKE_FAIL") && foreign &&
         file_write_all_bytes(foreign, foreign_rule, strlen(foreign_rule));
    const char *args[] = {"make", "--no-print-directory", "-j1", "-o", "check-native-deps",
        "MAKE=make --no-print-directory -j1 -o check-compliance -o all -o native-config -o check-native-deps "
        "-o test-db-sync-if-needed",
        program ? string_c_str(program) : "", launcher_arg ? string_c_str(launcher_arg) : "", "release", NULL};
    for (unsigned pass = 0; pass < 6 && ok; ++pass) {
        if (pass == 1) ok = file_write_all_bytes(launcher, "fixture", 7) && file_chmod(launcher, 0600);
        if (pass == 2) ok = file_chmod(launcher, 0700);
        if (pass >= 3) ok = !setenv("MARS_TEST_MAKE_FAIL", pass == 3 ? "update" : pass == 4 ? "setup" : "migration", 1);
        string_t *output = NULL;
        int status = -1;
        bool ran = ok && lab_proc_run(args, MARS_CONFIG_ROOT_DIR, 30000, 262144, &output, &status);
        int process_error = errno;
        ok = ok && ran && output &&
             ((status == 0) == (pass < 3));
        string_offset_t setup = string_find(output, "release setup fixture verified");
        string_offset_t migration = string_find(output, "release migration fixture verified");
        string_offset_t update = string_find(output, "release update fixture verified");
        string_offset_t sync = string_find(output, "DEBUG=0 test-db-sync-if-needed");
        ok = ok && sync >= 0 && ((setup >= 0) == (pass >= 2)) &&
             ((migration >= 0) == (pass >= 2 && pass != 4)) && ((update >= 0) == (pass == 2 || pass == 3)) &&
             (setup < 0 || setup > sync) &&
             (migration < 0 || migration > setup) && (update < 0 || update > migration);
        if (!ok)
            fprintf(stderr, "Release dispatch pass %u failed (ran=%d, status=%d, error=%d): %s\n", pass, ran,
                    status, process_error, output ? string_c_str(output) : "no output");
        string_free(output);
    }
    string_free(executable); file_free(launcher);
    file_free(foreign);
    string_free(foreign_path);
    string_free(program); string_free(launcher_arg); string_free(launcher_path);
    return ok;
}

static void test_cfg_make_release(void)
{
    TEST_ASSERT_TRUE(test_cfg_isolated(test_cfg_make_release_fixture),
                     "release configures before updating, only with an installed launcher, and stops on either failure");
}

/* Register ordinary Make integration cases before the README groups. */
void test_cfg_make_cases(void)
{
    TEST_RUN_IN_GROUP(test_cfg_make_release, tests, NULL);
    TEST_RUN_IN_GROUP(test_cfg_make_databases, tests, NULL);
    TEST_RUN_IN_GROUP(test_cfg_make_dry, tests, NULL);
    TEST_RUN_IN_GROUP(test_cfg_make_reject, tests, NULL);
    TEST_RUN_IN_GROUP(test_cfg_make_forward, tests, NULL);
    TEST_RUN_IN_GROUP(test_cfg_make_replaced, tests, NULL);
    TEST_RUN_IN_GROUP(test_cfg_make_uninstall, tests, NULL);
    TEST_RUN_IN_GROUP(test_cfg_make_uninstall_all, tests, NULL);
    TEST_RUN_IN_GROUP(test_cfg_make_help, tests, NULL);
}
