/**
 * @file test_process.c
 * @brief Native child ownership, redirection, cancellation and reaping regressions.
 *
 * Database rows exercise literal arguments; stateful native fixtures independently check descriptor ownership,
 * fork inheritance, stopped children and descendant cleanup. Disposable directories and children are released
 * by their owning cases. Tests execute sequentially and the matching README example runs last.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include "file-t.h"
#include "string-t.h"
#include "thread-t.h"
#include "process-t.h"
#include "test_harness.h"
#include "test_database.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

typedef struct {
    file_t *directory, *output, *errors;
} process_fixture_t;

static void process_require(bool condition)
{
    if (!condition) abort();
}

static process_fixture_t process_fixture(void)
{
    char directory[] = "/tmp/mars-process-XXXXXX";
    process_require(mkdtemp(directory) != NULL);
    process_fixture_t fixture = {.directory = file_new_cstr(directory)};
    string_t *output = string_sprintf("%s/stdout", directory), *errors = string_sprintf("%s/stderr", directory);
    fixture.output = output ? file_new(output) : NULL;
    fixture.errors = errors ? file_new(errors) : NULL;
    string_free(output);
    string_free(errors);
    process_require(fixture.directory && fixture.output && fixture.errors);
    return fixture;
}

static void process_fixture_free(process_fixture_t *fixture)
{
    if (file_exists(fixture->output)) process_require(file_delete(fixture->output));
    if (file_exists(fixture->errors)) process_require(file_delete(fixture->errors));
    process_require(file_remove_directory(fixture->directory));
    file_free(fixture->output);
    file_free(fixture->errors);
    file_free(fixture->directory);
}

static process_options_t process_capture(const process_fixture_t *fixture)
{
    return (process_options_t){
        .input = {.mode = PROCESS_IO_NULL},
        .output = {.mode = PROCESS_IO_FILE, .path = file_path(fixture->output)},
        .errors = {.mode = PROCESS_IO_FILE, .path = file_path(fixture->errors)},
        .timeout_ms = 3000
    };
}

static bool process_text_equals(file_t *file, const char *expected)
{
    string_t *text = file_read_all_text(file);
    bool equal = text && !strcmp(string_c_str(text), expected);
    string_free(text);
    return equal;
}

static void test_process_argument_case(const void *data)
{
    const test_database_case_t *row = data;
    process_fixture_t fixture = process_fixture();
    process_options_t options = process_capture(&fixture);
    const char *arguments[] = {"/bin/sh", "-c", "printf '%s' \"$1\"; printf error >&2", "fixture",
                               string_c_str(row->input), NULL};
    process_t *child = process_new(arguments, &options);
    process_result_t result = {-1, -1};
    bool ok = child && process_wait(child) && process_result(child, &result) && !result.exit_code &&
              !result.signal_number && process_text_equals(fixture.output, string_c_str(row->expected)) &&
              process_text_equals(fixture.errors, "error");
    ok = process_free(child) && ok;
    process_fixture_free(&fixture);
    TEST_ASSERT_TRUE(ok, "argument bytes remain literal and standard streams are collected separately");
}

static void test_process_arguments(void)
{
    test_run_database_cases(__FILE__, __LINE__, "process.arguments", "tests.test_process_arguments",
                            test_process_argument_case);
}

static void test_process_invalid(void)
{
    const char *empty[] = {NULL}, *blank[] = {"", NULL}, *valid[] = {"/bin/true", NULL};
    process_options_t options = {.output = {.mode = PROCESS_IO_STDOUT}};
    TEST_ASSERT_TRUE(!process_new(NULL, NULL) && errno == EINVAL, "missing argument vector");
    TEST_ASSERT_TRUE(!process_new(empty, NULL) && errno == EINVAL, "empty argument vector");
    TEST_ASSERT_TRUE(!process_new(blank, NULL) && errno == EINVAL, "empty executable");
    TEST_ASSERT_TRUE(!process_new(valid, &options) && errno == EINVAL, "stdout cannot merge into itself");
    options.output.mode = PROCESS_IO_FILE;
    TEST_ASSERT_TRUE(!process_new(valid, &options) && errno == EINVAL, "file redirection requires a path");
    options.output.mode = PROCESS_IO_DESCRIPTOR;
    options.output.descriptor = -1;
    TEST_ASSERT_TRUE(!process_new(valid, &options) && errno == EBADF, "negative borrowed descriptor");
    options = (process_options_t){.timeout_ms = UINT64_MAX};
    TEST_ASSERT_TRUE(!process_new(valid, &options) && errno == EOVERFLOW, "deadline overflow");
    options = (process_options_t){.stop_grace_ms = UINT64_MAX};
    TEST_ASSERT_TRUE(!process_new(valid, &options) && errno == EOVERFLOW, "grace overflow");
    options = (process_options_t){.cleanup = (process_cleanup_t)99};
    TEST_ASSERT_TRUE(!process_new(valid, &options) && errno == EINVAL, "invalid group cleanup policy");
    bool exited = true;
    process_result_t result = {23, 42};
    TEST_ASSERT_TRUE(!process_poll(NULL, &exited) && exited && errno == EINVAL, "missing poll does not alter output");
    TEST_ASSERT_TRUE(!process_result(NULL, &result) && result.exit_code == 23 && errno == EINVAL, "invalid status");
    TEST_ASSERT_TRUE(process_interval(NULL, 0) < 0 && errno == EINVAL, "missing interval");
    TEST_ASSERT_TRUE(!process_wait(NULL) && errno == EINVAL, "missing wait");
    TEST_ASSERT_TRUE(!process_stop(NULL, 0) && errno == EINVAL, "missing stop");
    TEST_ASSERT_TRUE(process_elapsed_seconds(NULL) < 0 && errno == EINVAL, "missing elapsed time");
    TEST_ASSERT_TRUE(!process_diagnostic(NULL) && errno == EINVAL, "missing diagnostic");
    process_cancel(NULL);
    TEST_ASSERT_TRUE(process_free(NULL), "NULL release");
}

static void test_process_spawn_failure(void)
{
    const char *missing[] = {"/mars-process-fixture-does-not-exist", NULL};
    process_t *child = process_new(missing, NULL);
    bool missing_ok = !child && errno == ENOENT;
    if (child) process_require(process_free(child));
    process_options_t options = {.directory = "/mars-process-directory-does-not-exist"};
    const char *valid[] = {"/bin/true", NULL};
    child = process_new(valid, &options);
    bool directory_ok = !child && errno == ENOENT;
    if (child) process_require(process_free(child));
    TEST_ASSERT_TRUE(missing_ok && directory_ok, "spawn errors leave no child handle or parent directory change");
}

static void test_process_status_and_diagnostic(void)
{
    const char *arguments[] = {"/bin/sh", "-c", "exit 7", NULL};
    process_t *child = process_new(arguments, NULL);
    process_require(child != NULL);
    process_result_t result;
    bool ok = process_wait(child) && process_result(child, &result) && result.exit_code == 7 && !result.signal_number;
    diagnostic_t *diagnostic = process_diagnostic(child);
    ok = diagnostic && !strcmp(diagnostic_domain(diagnostic), "process.exit") && diagnostic_code(diagnostic) == 7 && ok;
    ok = process_wait(child) && process_free(child) && ok;
    ok = diagnostic && diagnostic_message(diagnostic) && ok;
    diagnostic_free(diagnostic);
    TEST_ASSERT_TRUE(ok, "non-zero child status is distinct from supervision failure and its diagnostic outlives the handle");
}

static void test_process_environment_and_directory(void)
{
    process_fixture_t fixture = process_fixture();
    process_options_t options = process_capture(&fixture);
    const char *environment[] = {"MARS_PROCESS_VALUE=literal value", "PATH=/not-the-parent-path", NULL};
    options.environment = environment;
    options.directory = file_path(fixture.directory);
    const char *arguments[] = {"sh", "-c", "printf '%s' \"$MARS_PROCESS_VALUE\"; pwd >&2", NULL};
    char *before = getcwd(NULL, 0);
    const char *old_value = getenv("MARS_PROCESS_VALUE");
    char *saved_value = old_value ? strdup(old_value) : NULL;
    process_require(!old_value || saved_value);
    process_t *child = process_new(arguments, &options);
    string_t *expected = string_sprintf("%s\n", file_path(fixture.directory));
    bool ok = child && process_wait(child) && process_text_equals(fixture.output, "literal value") && expected &&
              process_text_equals(fixture.errors, string_c_str(expected));
    char *after = getcwd(NULL, 0);
    const char *after_value = getenv("MARS_PROCESS_VALUE");
    ok = before && after && !strcmp(before, after) &&
         (saved_value ? after_value && !strcmp(saved_value, after_value) : !after_value) && ok;
    ok = process_free(child) && ok;
    free(saved_value);
    free(before);
    free(after);
    string_free(expected);
    process_fixture_free(&fixture);
    TEST_ASSERT_TRUE(ok, "child working directory and replacement environment leave the parent unchanged");
}

static void test_process_streams(void)
{
    process_fixture_t fixture = process_fixture();
    process_options_t options = process_capture(&fixture);
    options.errors.mode = PROCESS_IO_STDOUT;
    const char *arguments[] = {"/bin/sh", "-c", "printf first; printf second >&2; printf third", NULL};
    process_t *child = process_new(arguments, &options);
    bool ok = child && process_wait(child) && process_text_equals(fixture.output, "firstsecondthird");
    ok = process_free(child) && ok;
    string_t *text = string_new_with("supplied input");
    process_require(text && file_write_all_text(fixture.errors, text));
    string_free(text);
    options.input = (process_io_t){.mode = PROCESS_IO_FILE, .path = file_path(fixture.errors)};
    const char *cat[] = {"/bin/cat", NULL};
    child = process_new(cat, &options);
    ok = child && process_wait(child) && process_text_equals(fixture.output, "supplied input") && ok;
    ok = process_free(child) && ok;
    process_fixture_free(&fixture);
    TEST_ASSERT_TRUE(ok, "merged streams share ordering and file input remains caller-owned");
}

static void test_process_redirection_errors(void)
{
    process_fixture_t fixture = process_fixture();
    string_t *original = string_new_with("retained");
    process_require(original && file_write_all_text(fixture.errors, original));
    string_free(original);
    process_require(symlink(file_path(fixture.errors), file_path(fixture.output)) == 0);
    process_options_t options = process_capture(&fixture);
    const char *arguments[] = {"/bin/true", NULL};
    process_t *child = process_new(arguments, &options);
    bool ok = !child && errno == ELOOP && process_text_equals(fixture.errors, "retained");
    ok = process_free(child) && ok;
    process_fixture_free(&fixture);
    int descriptor = open("/dev/null", O_RDONLY);
    process_require(descriptor >= 0 && close(descriptor) == 0);
    options = (process_options_t){.output = {.mode = PROCESS_IO_DESCRIPTOR, .descriptor = descriptor}};
    child = process_new(arguments, &options);
    ok = !child && errno == EBADF && ok;
    ok = process_free(child) && ok;
    int source = open("/dev/null", O_RDONLY);
    process_require(source >= 0);
    int unavailable = fcntl(source, F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
    process_require(unavailable >= 0 && close(unavailable) == 0);
    options = (process_options_t){
        .input = {.mode = PROCESS_IO_DESCRIPTOR, .descriptor = source},
        .output = {.mode = PROCESS_IO_DESCRIPTOR, .descriptor = unavailable}
    };
    child = process_new(arguments, &options);
    bool original_closed = !child && errno == EBADF;
    bool released = process_free(child);
    close(source);
    TEST_ASSERT_TRUE(original_closed && released, "temporary copies cannot make an originally closed descriptor valid");
    TEST_ASSERT_TRUE(ok, "redirection rejects symbolic links without truncating targets and reports closed descriptors");
}

static void test_process_descriptor_ownership(void)
{
    int descriptors[2];
    process_require(pipe2(descriptors, O_CLOEXEC) == 0);
    process_options_t options = {
        .input = {.mode = PROCESS_IO_NULL},
        .output = {.mode = PROCESS_IO_DESCRIPTOR, .descriptor = descriptors[1]},
        .errors = {.mode = PROCESS_IO_STDOUT}, .timeout_ms = 2000
    };
    const char *arguments[] = {"/bin/sh", "-c", "printf pipe; printf error >&2", NULL};
    process_t *child = process_new(arguments, &options);
    bool ok = child && process_wait(child) && fcntl(descriptors[1], F_GETFD) >= 0;
    close(descriptors[1]);
    char buffer[32] = {0};
    ssize_t count = read(descriptors[0], buffer, sizeof buffer - 1);
    close(descriptors[0]);
    ok = process_free(child) && count == 9 && !strcmp(buffer, "pipeerror") && ok;
    TEST_ASSERT_TRUE(ok, "borrowed pipe descriptors remain open in the parent and only configured streams reach the child");
}

static void test_process_descriptor_hygiene(void)
{
    process_fixture_t fixture = process_fixture();
    process_options_t options = process_capture(&fixture);
    int descriptor = open("/dev/null", O_RDONLY);
    process_require(descriptor >= 3);
    char number[32];
    snprintf(number, sizeof number, "%d", descriptor);
    const char *arguments[] = {"/bin/sh", "-c", "test ! -e /proc/self/fd/\"$1\"", "fixture", number, NULL};
    process_t *child = process_new(arguments, &options);
    process_result_t result;
    bool ok = child && process_wait(child) && process_result(child, &result) && !result.exit_code;
    ok = fcntl(descriptor, F_GETFD) >= 0 && process_free(child) && ok;
    close(descriptor);
    process_fixture_free(&fixture);
    TEST_ASSERT_TRUE(ok, "unrelated non-CLOEXEC descriptors are closed only in the child");
}

static void test_process_descriptor_cycles(void)
{
    process_fixture_t fixture = process_fixture();
    pid_t forked = fork();
    if (!forked) {
        int first = open(file_path(fixture.output), O_CREAT | O_WRONLY | O_TRUNC, 0600);
        int second = open(file_path(fixture.errors), O_CREAT | O_WRONLY | O_TRUNC, 0600);
        bool ready = first >= 3 && second >= 3 && dup2(first, STDOUT_FILENO) == STDOUT_FILENO &&
                     dup2(second, STDERR_FILENO) == STDERR_FILENO;
        if (first >= 0) close(first);
        if (second >= 0) close(second);
        close(STDIN_FILENO);
        process_options_t options = {
            .input = {.mode = PROCESS_IO_NULL},
            .output = {.mode = PROCESS_IO_DESCRIPTOR, .descriptor = STDERR_FILENO},
            .errors = {.mode = PROCESS_IO_DESCRIPTOR, .descriptor = STDOUT_FILENO}, .timeout_ms = 2000
        };
        int extra[] = {STDERR_FILENO, STDOUT_FILENO};
        options.descriptors = extra;
        options.descriptor_count = 2;
        const char *arguments[] = {"/bin/sh", "-c",
                                   "printf stdout; printf stderr >&2; printf extra3 >&3; printf extra4 >&4", NULL};
        process_t *child = ready ? process_new(arguments, &options) : NULL;
        bool ok = child && process_wait(child);
        ok = process_free(child) && ok;
        _exit(ok ? 0 : 1);
    }
    int status = -1;
    bool ok = forked > 0 && waitpid(forked, &status, 0) == forked && WIFEXITED(status) && !WEXITSTATUS(status) &&
              process_text_equals(fixture.output, "stderrextra4") &&
              process_text_equals(fixture.errors, "stdoutextra3");
    process_fixture_free(&fixture);
    TEST_ASSERT_TRUE(ok, "descriptor swaps retain both original destinations even with standard input closed");
}

static void test_process_extra_descriptors(void)
{
    process_fixture_t fixture = process_fixture();
    int pipe_descriptors[2];
    process_require(pipe2(pipe_descriptors, O_CLOEXEC) == 0);
    int sources[] = {pipe_descriptors[1], pipe_descriptors[1]};
    process_options_t options = process_capture(&fixture);
    options.descriptors = sources;
    options.descriptor_count = 2;
    const char *arguments[] = {"/bin/sh", "-c", "printf first >&3; printf second >&4; test ! -e /proc/self/fd/5", NULL};
    process_t *child = process_new(arguments, &options);
    process_result_t result;
    bool ok = child && process_wait(child) && process_result(child, &result) && !result.exit_code &&
              fcntl(pipe_descriptors[1], F_GETFD) >= 0;
    ok = process_free(child) && ok;
    close(pipe_descriptors[1]);
    char text[32] = {0};
    ssize_t size = read(pipe_descriptors[0], text, sizeof text - 1);
    close(pipe_descriptors[0]);
    ok = size == 11 && !strcmp(text, "firstsecond") && ok;
    sources[0] = -1;
    options.descriptor_count = 1;
    child = process_new(arguments, &options);
    ok = !child && errno == EBADF && ok;
    process_free(child);
    options.descriptors = NULL;
    child = process_new(arguments, &options);
    ok = !child && errno == EINVAL && ok;
    process_free(child);
    options.descriptors = sources;
    options.descriptor_count = INT_MAX;
    child = process_new(arguments, &options);
    ok = !child && errno == EOVERFLOW && ok;
    process_free(child);
    process_fixture_free(&fixture);
    TEST_ASSERT_TRUE(ok, "explicit descriptors survive at dense child positions without transferring sources or leaking copies");
}

static void test_process_timeout(void)
{
    const char *arguments[] = {"/bin/sleep", "30", NULL};
    process_options_t options = {.timeout_ms = 30};
    process_t *child = process_new(arguments, &options);
    process_require(child != NULL);
    bool ran = process_wait(child);
    int error = errno;
    process_result_t result;
    diagnostic_t *diagnostic = process_diagnostic(child);
    bool ok = !ran && error == ETIMEDOUT && process_result(child, &result) && result.signal_number == SIGKILL &&
              diagnostic && !strcmp(diagnostic_domain(diagnostic), "process") && diagnostic_code(diagnostic) == ETIMEDOUT;
    diagnostic_free(diagnostic);
    ok = process_free(child) && ok;
    TEST_ASSERT_TRUE(ok, "deadline stops and reaps the child while retaining its termination status");
}

static void *process_cancel_thread(void *argument)
{
    process_cancel(argument);
    return NULL;
}

static void test_process_cancellation(void)
{
    computation_t *control = computation_new(NULL);
    const char *arguments[] = {"/bin/sleep", "30", NULL};
    process_options_t options = {.computation = control, .timeout_ms = 2000};
    process_t *child = process_new(arguments, &options);
    process_require(control && child);
    thread_t *thread = thread_new(process_cancel_thread, child);
    process_require(thread != NULL);
    bool ran = process_wait(child);
    int error = errno;
    bool joined = thread_join(thread, NULL), freed = thread_free(thread);
    bool ok = !ran && error == ECANCELED && joined && freed && computation_status(control) == COMPUTATION_ACTIVE;
    ok = process_free(child) && ok;
    computation_free(control);
    TEST_ASSERT_TRUE(ok, "cross-thread process cancellation stops the child without cancelling an unrelated shared scope");
}

static bool process_cancel_observer(void *argument)
{
    return ++*(unsigned *)argument > 2;
}

static void test_process_shared_control(void)
{
    const char *arguments[] = {"/bin/sleep", "30", NULL};
    computation_options_t budget = {.timeout_ms = 30};
    computation_t *control = computation_new(&budget);
    process_options_t options = {.computation = control};
    process_t *child = process_new(arguments, &options);
    process_require(control && child);
    computation_free(control);
    bool ran = process_wait(child);
    bool ok = !ran && errno == ETIMEDOUT;
    ok = process_free(child) && ok;
    unsigned calls = 0;
    options = (process_options_t){.cancelled = process_cancel_observer, .argument = &calls};
    child = process_new(arguments, &options);
    process_require(child != NULL);
    ran = process_wait(child);
    ok = !ran && errno == ECANCELED && process_free(child) && ok;
    TEST_ASSERT_TRUE(ok, "retained computation deadlines and ordinary cancellation observers stop child work");
}

typedef struct {
    computation_t *control;
    bool verified;
} process_scope_fixture_t;

static bool process_inherited_scope(void *argument)
{
    process_scope_fixture_t *fixture = argument;
    const char *arguments[] = {"/bin/sleep", "30", NULL};
    process_t *child = process_new(arguments, NULL);
    computation_cancel(fixture->control);
    bool ran = child && process_wait(child);
    int error = errno;
    fixture->verified = child && !ran && error == ECANCELED;
    fixture->verified = process_free(child) && fixture->verified;
    return true;
}

static void test_process_inherited_control(void)
{
    computation_t *control = computation_new(NULL);
    process_require(control != NULL);
    process_scope_fixture_t fixture = {.control = control};
    bool ran = computation_run(control, process_inherited_scope, &fixture);
    bool ok = !ran && errno == ECANCELED && fixture.verified && !computation_current();
    computation_free(control);
    const char *arguments[] = {"/bin/true", NULL};
    process_t *child = process_new(arguments, NULL);
    ok = child && process_wait(child) && ok;
    process_cancel(child);
    errno = EDOM;
    ok = process_interval(child, 0) == 0 && !process_diagnostic(child) && errno == EDOM && process_wait(child) && ok;
    ok = process_free(child) && ok;
    TEST_ASSERT_TRUE(ok, "ambient controls are inherited and late cancellation cannot change a completed success");
}

static void test_process_graceful_stop(void)
{
    int descriptors[2];
    process_require(pipe2(descriptors, O_CLOEXEC) == 0);
    process_options_t options = {.output = {.mode = PROCESS_IO_DESCRIPTOR, .descriptor = descriptors[1]}};
    const char *arguments[] = {"/bin/sh", "-c", "trap 'exit 0' TERM; printf ready; while :; do :; done", NULL};
    process_t *child = process_new(arguments, &options);
    close(descriptors[1]);
    struct pollfd ready = {.fd = descriptors[0], .events = POLLIN};
    char buffer[8];
    bool ok = child && poll(&ready, 1, 2000) > 0 && read(descriptors[0], buffer, sizeof buffer) == 5;
    process_result_t result;
    ok = ok && process_stop(child, 250) && process_result(child, &result) && !result.signal_number && !result.exit_code;
    close(descriptors[0]);
    ok = process_free(child) && ok;
    TEST_ASSERT_TRUE(ok, "an explicit grace period lets a signal-aware child finish normally");
}

static bool process_reap_descendant(pid_t descendant)
{
    if (descendant <= 1) return false;
    for (unsigned attempt = 0; attempt < 200; ++attempt) {
        int status;
        pid_t reaped = waitpid(descendant, &status, WNOHANG);
        if (reaped == descendant) return WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL;
        if (reaped < 0 && errno != EINTR) return false;
        poll(NULL, 0, 5);
    }
    if (kill(descendant, SIGKILL) < 0 && errno != ESRCH) return false;
    while (waitpid(descendant, NULL, 0) < 0 && errno == EINTR) {}
    return false;
}

static void test_process_descendants(void)
{
    int previous;
    process_require(prctl(PR_GET_CHILD_SUBREAPER, &previous) == 0 && prctl(PR_SET_CHILD_SUBREAPER, 1) == 0);
    process_fixture_t fixture = process_fixture();
    process_options_t options = process_capture(&fixture);
    const char *arguments[] = {"/bin/sh", "-c", "sleep 30 & printf '%s' \"$!\"; exit 0", NULL};
    process_t *child = process_new(arguments, &options);
    bool ok = child && process_wait(child);
    string_t *text = file_read_all_text(fixture.output);
    pid_t descendant = text ? (pid_t)strtol(string_c_str(text), NULL, 10) : -1;
    ok = process_reap_descendant(descendant) && ok;
    string_free(text);
    ok = process_free(child) && ok;
    process_fixture_free(&fixture);
    process_require(prctl(PR_SET_CHILD_SUBREAPER, previous) == 0);
    TEST_ASSERT_TRUE(ok, "normal completion terminates remaining owned-group writers before reaping the leader");
}

static void test_process_preserved_descendants(void)
{
    int previous;
    process_require(prctl(PR_GET_CHILD_SUBREAPER, &previous) == 0 && prctl(PR_SET_CHILD_SUBREAPER, 1) == 0);
    process_fixture_t fixture = process_fixture();
    process_options_t options = process_capture(&fixture);
    options.cleanup = PROCESS_CLEANUP_ON_FAILURE;
    const char *arguments[] = {"/bin/sh", "-c", "sleep 30 & printf '%s' \"$!\"; exit 0", NULL};
    process_t *child = process_new(arguments, &options);
    bool ok = child && process_wait(child);
    string_t *text = file_read_all_text(fixture.output);
    pid_t descendant = text ? (pid_t)strtol(string_c_str(text), NULL, 10) : -1;
    int status;
    ok = descendant > 1 && waitpid(descendant, &status, WNOHANG) == 0 && ok;
    ok = process_free(child) && ok;
    if (descendant > 1) {
        ok = kill(descendant, SIGKILL) == 0 && ok;
        ok = process_reap_descendant(descendant) && ok;
    }
    string_free(text);
    process_fixture_free(&fixture);
    process_require(prctl(PR_SET_CHILD_SUBREAPER, previous) == 0);
    TEST_ASSERT_TRUE(ok, "the explicit normal-success policy leaves background ownership with the application");
}

static void test_process_foreign_reap(void)
{
    process_fixture_t fixture = process_fixture();
    process_options_t options = process_capture(&fixture);
    const char *arguments[] = {"/bin/sh", "-c", "printf '%s' \"$$\"; exit 0", NULL};
    process_t *child = process_new(arguments, &options);
    process_require(child != NULL);
    bool exited = false;
    while (!exited && process_interval(child, 0) >= 0) {
        if (!process_poll(child, &exited)) break;
        if (!exited) poll(NULL, 0, 5);
    }
    string_t *text = file_read_all_text(fixture.output);
    pid_t pid = text ? (pid_t)strtol(string_c_str(text), NULL, 10) : -1;
    siginfo_t information = {0};
    bool reserved = exited && pid > 1 && waitid(P_PID, (id_t)pid, &information, WEXITED | WNOHANG | WNOWAIT) == 0 &&
                    information.si_pid == pid;
    int status;
    /* Deliberately violate the ownership contract to verify failure cannot signal a retired identity. */
    bool reaped = reserved && waitpid(pid, &status, 0) == pid;
    bool rejected = reaped && !process_stop(child, 0) && errno == ECHILD;
    diagnostic_t *diagnostic = process_diagnostic(child);
    bool ok = rejected && diagnostic && diagnostic_code(diagnostic) == ECHILD && process_elapsed_seconds(child) >= 0;
    diagnostic_free(diagnostic);
    ok = process_free(child) && ok;
    string_free(text);
    process_fixture_free(&fixture);
    TEST_ASSERT_TRUE(ok, "polling reserves identity and foreign reaping reports ECHILD without stale signalling");
}

static void test_process_child_signal_policy(void)
{
    pid_t forked = fork();
    if (!forked) {
        struct sigaction action = {.sa_handler = SIG_IGN};
        sigemptyset(&action.sa_mask);
        const char *arguments[] = {"/bin/true", NULL};
        bool ok = sigaction(SIGCHLD, &action, NULL) == 0;
        process_t *child = ok ? process_new(arguments, NULL) : NULL;
        ok = ok && !child && errno == EINVAL;
        process_free(child);
        _exit(ok ? 0 : 1);
    }
    int status = -1;
    bool ok = forked > 0 && waitpid(forked, &status, 0) == forked && WIFEXITED(status) && !WEXITSTATUS(status);
    TEST_ASSERT_TRUE(ok, "a constructor rejects SIGCHLD policies that discard ownership before it can be collected");
}

static void test_process_fork_inheritance(void)
{
    const char *arguments[] = {"/bin/sleep", "30", NULL};
    process_t *child = process_new(arguments, NULL);
    process_require(child != NULL);
    pid_t forked = fork();
    if (!forked) {
        bool exited;
        bool rejected = !process_poll(child, &exited) && errno == ECHILD;
        _exit(rejected && process_free(child) ? 0 : 1);
    }
    int status = -1;
    bool ok = forked > 0 && waitpid(forked, &status, 0) == forked && WIFEXITED(status) && !WEXITSTATUS(status);
    bool exited = true;
    ok = process_poll(child, &exited) && !exited && ok;
    ok = process_free(child) && ok;
    TEST_ASSERT_TRUE(ok, "forked copies cannot observe or stop the parent's child, including during release");
}

/* README example: docs/process.md, literal arguments and collected ownership. */
static void example_process_hello(void)
{
    const char *arguments[] = {"/bin/echo", "Hello from MARS", NULL};
    process_t *child = process_new(arguments, NULL);
    process_result_t result;
    bool ok = child && process_wait(child) && process_result(child, &result) && !result.signal_number && !result.exit_code;
    ok = process_free(child) && ok;
    TEST_ASSERT_TRUE(ok, "README programme prints its greeting and releases its child");
}

/* Execute native lifecycle cases before the documented programme example. */
int tests_main(void)
{
    TEST_RUN_IN_GROUP(test_process_invalid, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_spawn_failure, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_arguments, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_status_and_diagnostic, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_environment_and_directory, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_streams, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_redirection_errors, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_descriptor_ownership, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_descriptor_hygiene, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_descriptor_cycles, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_extra_descriptors, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_timeout, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_cancellation, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_shared_control, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_inherited_control, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_graceful_stop, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_descendants, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_preserved_descendants, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_foreign_reap, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_child_signal_policy, tests, NULL);
    TEST_RUN_IN_GROUP(test_process_fork_inheritance, tests, NULL);
    TEST_RUN_OUTPUT_IN_GROUP(example_process_hello, readme_examples);
    return 0;
}
