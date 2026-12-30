/**
 * @file checks_process.c
 * @brief Compiler word splitting and synchronous child execution without a shell.
 *
 * The public process module owns spawning, stop conditions and child/group cleanup. This adapter retains
 * compiler word parsing, command-scoped signal handling, private capture files and live output observation.
 * Capture content is read through the file module and temporary trees are removed on every return path.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <errno.h>
#include <math.h>
#include <poll.h>
#include <signal.h>
#include <stdlib.h>

#include "process-t.h"
#include "mars_paths.h"
#include "checks_process.h"

static volatile sig_atomic_t checks_process_signal;
static struct sigaction checks_process_previous_int;
static struct sigaction checks_process_previous_term;
static bool checks_process_interrupt_active;

static void checks_process_record_signal(int signal_number)
{
    if (!checks_process_signal)
        checks_process_signal = signal_number;
}

/* Install command-scoped handlers without performing cleanup in signal context. */
bool checks_process_interrupt_begin(void)
{
    if (checks_process_interrupt_active) {
        errno = EBUSY;
        return false;
    }
    struct sigaction action = {.sa_handler = checks_process_record_signal};
    sigemptyset(&action.sa_mask);
    sigaddset(&action.sa_mask, SIGINT);
    sigaddset(&action.sa_mask, SIGTERM);
    checks_process_signal = 0;
    if (sigaction(SIGINT, &action, &checks_process_previous_int))
        return false;
    if (sigaction(SIGTERM, &action, &checks_process_previous_term)) {
        int error = errno;
        sigaction(SIGINT, &checks_process_previous_int, NULL);
        errno = error;
        return false;
    }
    checks_process_interrupt_active = true;
    return true;
}

/* Restore the caller's dispositions after all child and fixture cleanup. */
void checks_process_interrupt_end(void)
{
    if (!checks_process_interrupt_active)
        return;
    sigaction(SIGINT, &checks_process_previous_int, NULL);
    sigaction(SIGTERM, &checks_process_previous_term, NULL);
    checks_process_interrupt_active = false;
    checks_process_signal = 0;
}

/* Expose the recorded interruption to command dispatch and README iteration. */
int checks_process_interrupt_signal(void)
{
    return (int)checks_process_signal;
}

/* Parse compiler options without shell expansion. */
bool checks_shell_words(const string_t *text, checks_strings_t *words)
{
    string_t *word = checks_text("");
    unsigned char quote = 0;
    bool active = false;
    size_t length = string_byte_length(text), start = 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned char c = checks_byte(text, i);
        if (c >= 128) {
            start = i;
            while (i + 1 < length && checks_byte(text, i + 1) >= 128)
                ++i;
            string_t *part = checks_slice(text, start, i - start + 1);
            checks_append(word, part);
            string_free(part);
            active = true;
        } else if (c == '\\' && quote != '\'') {
            if (++i == length) {
                string_free(word);
                return false;
            }
            c = checks_byte(text, i);
            if (quote == '"' && c != '"' && c != '\\')
                string_append_char(word, '\\');
            if (c >= 128) {
                start = i;
                while (i + 1 < length && checks_byte(text, i + 1) >= 128)
                    ++i;
                string_t *part = checks_slice(text, start, i - start + 1);
                checks_append(word, part);
                string_free(part);
            } else {
                string_append_char(word, (char)c);
            }
            active = true;
        } else if (quote) {
            if (c == quote)
                quote = 0;
            else
                string_append_char(word, (char)c);
        } else if (c == '\'' || c == '"') {
            quote = c;
            active = true;
        } else if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            if (active) {
                checks_strings_add(words, word);
                word = checks_text("");
                active = false;
            }
        } else {
            string_append_char(word, (char)c);
            active = true;
        }
    }
    if (!quote && active)
        checks_strings_add(words, word);
    else
        string_free(word);
    return !quote;
}

static bool checks_process_cancelled(void *argument)
{
    (void)argument;
    return checks_process_interrupt_signal() != 0;
}

static bool checks_process_run_captured(const checks_strings_t *arguments, const string_t *cwd, double timeout,
                                        string_t **output, string_t **errors, int *status,
                                        checks_process_observer_t observer, void *context, bool merged)
{
    *output = *errors = NULL;
    *status = -1;
    if (checks_process_interrupt_signal()) {
        errno = ECANCELED;
        return false;
    }
    size_t count = checks_strings_count(arguments);
    if (!count || !string_byte_length(checks_strings_get(arguments, 0))) {
        errno = EINVAL;
        return false;
    }
    if (!isfinite(timeout) || timeout > (double)INT64_MAX / 1e9) {
        errno = isfinite(timeout) ? EOVERFLOW : EINVAL;
        return false;
    }
    file_t *temporary = mars_path_temporary();
    if (!temporary)
        return false;
    string_t *root = checks_text(file_path(temporary));
    file_free(temporary);
    string_t *out_path = checks_path(root, "stdout"), *err_path = checks_path(root, "stderr");
    char **argv = calloc(count + 1, sizeof(*argv));
    if (!argv)
        checks_fatal("allocating argument vector");
    for (size_t i = 0; i < count; ++i)
        argv[i] = (char *)string_c_str(checks_strings_get(arguments, i));
    process_options_t options = {
        .directory = cwd ? string_c_str(cwd) : NULL,
        .input = {.mode = PROCESS_IO_NULL},
        .output = {.mode = PROCESS_IO_FILE, .path = string_c_str(out_path)},
        .errors = {.mode = merged ? PROCESS_IO_STDOUT : PROCESS_IO_FILE, .path = string_c_str(err_path)},
        .timeout_ms = timeout > 0 ? (uint64_t)ceil(timeout * 1000) : 0,
        .cancelled = checks_process_cancelled
    };
    process_t *child = process_new((const char *const *)argv, &options);
    int error = child ? 0 : errno;
    free(argv);
    if (!error) {
        double next_observation = 0;
        for (;;) {
            double elapsed = process_elapsed_seconds(child);
            if (elapsed < 0) { error = errno; break; }
            if (observer && elapsed >= next_observation) {
                observer(out_path, elapsed, context);
                next_observation = elapsed + .25;
            }
            int interval = process_interval(child, 10);
            bool exited;
            if (interval < 0 || !process_poll(child, &exited)) { error = errno; break; }
            if (exited) break;
            if (poll(NULL, 0, interval) < 0 && errno != EINTR) { error = errno; break; }
        }
        bool collected = error ? process_stop(child, 0) : process_wait(child);
        if (!collected && !error) error = errno;
        process_result_t result;
        if (process_result(child, &result))
            *status = result.signal_number ? -result.signal_number : result.exit_code;
        if (observer)
            observer(out_path, process_elapsed_seconds(child), context);
        *output = checks_read(out_path);
        *errors = merged ? string_new() : checks_read(err_path);
        if ((!*output || !*errors) && !error)
            error = errno ? errno : EIO;
    }
    if (!process_free(child) && !error) error = errno;
    checks_remove_tree(root);
    string_free(out_path);
    string_free(err_path);
    string_free(root);
    errno = error;
    return !error;
}

/* Execute a child with separate captured streams and synchronous output observation. */
bool checks_process_run_observed(const checks_strings_t *arguments, const string_t *cwd, double timeout,
                                string_t **output, string_t **errors, int *status,
                                checks_process_observer_t observer, void *context)
{
    return checks_process_run_captured(arguments, cwd, timeout, output, errors, status, observer, context, false);
}

/* Observe both child streams in their shared descriptor order. */
bool checks_process_run_merged_observed(const checks_strings_t *arguments, const string_t *cwd, double timeout,
                                       string_t **output, string_t **errors, int *status,
                                       checks_process_observer_t observer, void *context)
{
    return checks_process_run_captured(arguments, cwd, timeout, output, errors, status, observer, context, true);
}

/* The unobserved path retains the same process and ownership rules. */
bool checks_process_run(const checks_strings_t *arguments, const string_t *cwd, double timeout, string_t **output,
                        string_t **errors, int *status)
{
    return checks_process_run_observed(arguments, cwd, timeout, output, errors, status, NULL, NULL);
}

/* Read the Git index using NUL-delimited records. */
checks_strings_t *checks_git_paths(const string_t *root, bool staged)
{
    checks_strings_t *arguments = checks_strings_new();
    const char *const all[] = {"git", "ls-files", "-z"};
    const char *const changed[] = {"git", "diff", "--cached", "--name-only", "--diff-filter=ACMR", "-z"};
    size_t count = staged ? sizeof(changed) / sizeof(*changed) : sizeof(all) / sizeof(*all);
    for (size_t i = 0; i < count; ++i)
        checks_strings_add(arguments, checks_text(staged ? changed[i] : all[i]));
    string_t *output = NULL, *errors = NULL;
    int status;
    bool ok = checks_process_run(arguments, root, 0, &output, &errors, &status);
    checks_strings_t *paths = ok && !status ? checks_split(output, 0) : NULL;
    if (!paths && errors)
        string_fprintf(stderr, "%s", string_c_str(errors));
    if (paths)
        checks_strings_sort(paths);
    checks_strings_free(arguments);
    string_free(output);
    string_free(errors);
    return paths;
}
