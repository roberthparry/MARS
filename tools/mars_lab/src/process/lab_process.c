/**
 * @file lab_process.c
 * @brief Linux spawn, bounded output collection and child cleanup for native MARS Lab.
 *
 * Implements the private lab_process.h interface using the public process lifecycle,
 * a non-blocking capture pipe and bounded collection. Child output is retained
 * in the public string module's storage. POSIX descriptor I/O is necessary here:
 * the current public file-t.h API has no descriptor-adoption operation and opens
 * regular files only, so it cannot represent this anonymous pipe. This execution
 * core has no dependency on the Lab's calculation registry or server entry points.
 * Built-in calculation command construction lives separately in lab_process_worker.c.
 *
 * Each invocation owns its capture descriptors and delegates direct-child ownership to process_t. UTF-8
 * collection, input preparation and resident calculation protocols remain Lab responsibilities. No global
 * signal handlers or working-directory changes are installed by the execution adapter.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "file-t.h"
#include "string-t.h"
#include "process-t.h"
#include "mars_paths.h"
#include "lab_process.h"
#define MARS_LAB_PROCESS_INTERNAL_ACCESS
#include "lab_process_session.h"

static const volatile sig_atomic_t *lab_process_cancel_flag;
static _Thread_local bool (*lab_process_cancel_check)(void *);
static _Thread_local void *lab_process_cancel_argument;

/* Install only around the request's synchronous child-processing work. */
void lab_proc_set_cancel_check(bool (*check)(void *), void *argument)
{
    lab_process_cancel_check = check;
    lab_process_cancel_argument = argument;
}

/* A worker receives an explicit snapshot rather than inheriting another thread's TLS implicitly. */
lab_proc_cancel_context_t lab_proc_cancel_context(void)
{
    return (lab_proc_cancel_context_t){lab_process_cancel_check, lab_process_cancel_argument};
}

/* Consult both process-wide and request-local observers without retaining new ownership. */
bool lab_proc_cancelled(void)
{
    return (lab_process_cancel_flag && *lab_process_cancel_flag) ||
           (lab_process_cancel_check && lab_process_cancel_check(lab_process_cancel_argument));
}

/* Register the worker-owned flag before running child processes. */
void lab_proc_set_cancel_flag(const volatile sig_atomic_t *flag)
{
    lab_process_cancel_flag = flag;
}

/* Keep pipe descriptors clear of all standard descriptors, even when those are closed. */
static bool lab_proc_pipe(int descriptors[2])
{
    if (pipe2(descriptors, O_CLOEXEC) < 0)
        return false;
    for (size_t i = 0; i < 2; ++i) {
        if (descriptors[i] >= STDERR_FILENO + 1)
            continue;
        int replacement = fcntl(descriptors[i], F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
        if (replacement < 0)
            return false;
        close(descriptors[i]);
        descriptors[i] = replacement;
    }
    int flags = fcntl(descriptors[0], F_GETFL);
    return flags >= 0 && fcntl(descriptors[0], F_SETFL, flags | O_NONBLOCK) == 0;
}

static bool lab_proc_process_cancelled(void *argument)
{
    (void)argument;
    return lab_proc_cancelled();
}

static int64_t lab_proc_remaining(const struct timespec *start, unsigned timeout_ms)
{
    if (lab_proc_cancelled()) {
        errno = ECANCELED;
        return -1;
    }
    if (!timeout_ms) return INT64_MAX;
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) < 0)
        return -1;
    int64_t elapsed = (int64_t)(now.tv_sec - start->tv_sec) * 1000000000 + now.tv_nsec - start->tv_nsec;
    int64_t remaining = (int64_t)timeout_ms * 1000000 - elapsed;
    if (remaining <= 0) {
        errno = ETIMEDOUT;
        return -1;
    }
    return remaining;
}

/* Retain the resident protocol's deadline checks without requiring an external child handle. */
int lab_proc_interval(const struct timespec *start, unsigned timeout_ms)
{
    int64_t remaining = lab_proc_remaining(start, timeout_ms);
    return remaining < 0 ? -1 : remaining >= 20000000 ? 20 : (int)((remaining + 999999) / 1000000);
}

static int lab_proc_prepare_input(file_t *file, const string_t *input, const struct timespec *start,
                                  unsigned timeout_ms)
{
    if (!file_open(file, FILE_MODE_CREATE_NEW, FILE_ACCESS_WRITE))
        return errno;
    const char *bytes = string_c_str(input);
    size_t length = string_byte_length(input);
    size_t offset = 0;
    while (offset < length) {
        if (lab_proc_interval(start, timeout_ms) < 0)
            return errno;
        size_t count = length - offset;
        if (count > 4096)
            count = 4096;
        size_t written = 0;
        if (!file_write(file, bytes + offset, count, &written))
            return errno;
        if (!written)
            return EIO;
        offset += written;
    }
    return file_close(file) ? 0 : errno;
}

/* Retain at most three trailing bytes when a UTF-8 scalar spans pipe reads. */
int lab_proc_append(string_t *output, char *buffer, size_t count, size_t *pending)
{
    size_t complete = count;
    size_t lead = count;
    /* UTF-8 scalars contain at most four bytes, so this backwards scan is bounded. */
    while (lead && count - lead < 3 && ((unsigned char)buffer[lead - 1] & 0xc0) == 0x80)
        --lead;
    if (lead) {
        unsigned char byte = (unsigned char)buffer[lead - 1];
        size_t width = byte >= 0xc2 && byte <= 0xdf   ? 2
                       : byte >= 0xe0 && byte <= 0xef ? 3
                       : byte >= 0xf0 && byte <= 0xf4 ? 4
                                                      : 1;
        if (count - (lead - 1) < width)
            complete = lead - 1;
    }
    errno = 0;
    if (string_append_utf8_exact(output, buffer, complete) != 0)
        return errno == ENOMEM ? ENOMEM : EILSEQ;
    *pending = count - complete;
    memmove(buffer, buffer + complete, *pending);
    return 0;
}

static int lab_proc_collect(process_t *child, int reader, size_t max_output, string_t *output)
{
    size_t captured = 0;
    size_t pending = 0;
    bool eof = false;
    bool exited = false;
    char buffer[4096 + 3];
    for (;;) {
        if (lab_proc_cancelled())
            return ECANCELED;
        if (!process_poll(child, &exited)) return errno;
        if (exited && eof)
            return 0;
        int interval = process_interval(child, 20);
        if (interval < 0)
            return errno;
        struct pollfd descriptor = {.fd = eof ? -1 : reader, .events = POLLIN};
        int ready = poll(&descriptor, 1, interval);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            return errno;
        }
        if (!ready)
            continue;
        if (descriptor.revents & POLLNVAL)
            return EBADF;
        /* One read per iteration ensures continuously writing children cannot starve the deadline. */
        size_t capacity = sizeof(buffer) - pending;
        if (max_output - captured < capacity)
            capacity = max_output - captured + 1;
        ssize_t count = read(reader, buffer + pending, capacity);
        if (count < 0) {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
                continue;
            return errno;
        }
        if (!count) {
            if (pending)
                return EILSEQ;
            eof = true;
            continue;
        }
        size_t accepted = (size_t)count;
        bool overflow = accepted > max_output - captured;
        if (overflow)
            accepted = max_output - captured;
        int append_error = lab_proc_append(output, buffer, pending + accepted, &pending);
        if (append_error)
            return overflow ? EFBIG : append_error;
        captured += accepted;
        if (overflow)
            return EFBIG;
    }
}

/* Run one argument vector and transfer captured output to the caller on success or failure. */
bool lab_proc_run(const char *const argv[], const char *cwd, unsigned timeout_ms, size_t max_output, string_t **output,
                  int *exit_status)
{
    return lab_proc_run_input(argv, cwd, NULL, timeout_ms, max_output, output, exit_status);
}

static bool lab_proc_run_input_mode(const char *const argv[], const char *cwd, const string_t *input, unsigned timeout_ms,
                                   size_t max_output, string_t **output, int *exit_status, bool cooperative)
{
    if (output)
        *output = NULL;
    if (exit_status)
        *exit_status = -1;
    if (!argv || !argv[0] || !argv[0][0] || !output || !exit_status) {
        errno = EINVAL;
        return false;
    }
    /* Leave headroom for the string module's doubling allocation policy. */
    if (max_output > SIZE_MAX / 2 - 1) {
        errno = EOVERFLOW;
        return false;
    }
    *output = string_new();
    if (!*output) {
        errno = ENOMEM;
        return false;
    }
    int descriptors[2] = {-1, -1};
    process_t *child = NULL;
    struct timespec start;
    int error = 0;
    file_t *directory = NULL;
    file_t *input_file = NULL;
    if (clock_gettime(CLOCK_MONOTONIC, &start) < 0 || !lab_proc_pipe(descriptors)) {
        error = errno;
        goto cleanup;
    }
    if (lab_proc_interval(&start, timeout_ms) < 0) {
        error = errno;
        goto cleanup;
    }
    if (input) {
        directory = mars_path_temporary();
        if (!directory) {
            error = errno;
            goto cleanup;
        }
        string_t *path = string_sprintf("%s/stdin", file_path(directory));
        input_file = path ? file_new(path) : NULL;
        string_free(path);
        if (!input_file) {
            error = ENOMEM;
            goto cleanup;
        }
        error = lab_proc_prepare_input(input_file, input, &start, timeout_ms);
        if (error)
            goto cleanup;
    }
    if (lab_proc_interval(&start, timeout_ms) < 0) {
        error = errno;
        goto cleanup;
    }
    int64_t remaining = lab_proc_remaining(&start, timeout_ms);
    if (remaining < 0) { error = errno; goto cleanup; }
    process_options_t options = {
        .directory = cwd,
        .input = {.mode = input_file ? PROCESS_IO_FILE : PROCESS_IO_NULL,
                  .path = input_file ? file_path(input_file) : NULL},
        .output = {.mode = PROCESS_IO_DESCRIPTOR, .descriptor = descriptors[1]},
        .errors = {.mode = PROCESS_IO_STDOUT},
        .timeout_ms = timeout_ms ? (uint64_t)((remaining + 999999) / 1000000) : 0,
        .stop_grace_ms = cooperative ? 250 : 0,
        .cleanup = PROCESS_CLEANUP_ON_FAILURE,
        .cancelled = lab_proc_process_cancelled
    };
    child = process_new(argv, &options);
    if (!child) { error = errno; goto cleanup; }
    if (input_file && !file_delete(input_file))
        error = errno;
    close(descriptors[1]);
    descriptors[1] = -1;
    if (!error)
        error = lab_proc_collect(child, descriptors[0], max_output, *output);
    bool collected = error ? process_stop(child, cooperative && (error == ECANCELED || error == ETIMEDOUT) ? 250 : 0) :
                             process_wait(child);
    if (!collected && !error) error = errno;
    process_result_t result;
    if (process_result(child, &result))
        *exit_status = result.signal_number ? 128 + result.signal_number : result.exit_code;

cleanup:
    if (!process_free(child) && !error) error = errno;
    if (input_file) {
        file_close(input_file);
        if (!file_delete(input_file) && !error)
            error = errno;
        file_free(input_file);
    }
    if (directory) {
        bool removed = file_remove_directory(directory);
        if (!removed && !error)
            error = errno;
        file_free(directory);
    }
    if (descriptors[0] >= 0)
        close(descriptors[0]);
    if (descriptors[1] >= 0)
        close(descriptors[1]);
    errno = error;
    return error == 0;
}

/* Generic external programmes retain the original immediate-stop policy. */
bool lab_proc_run_input(const char *const argv[], const char *cwd, const string_t *input, unsigned timeout_ms,
                        size_t max_output, string_t **output, int *exit_status)
{
    return lab_proc_run_input_mode(argv, cwd, input, timeout_ms, max_output, output, exit_status, false);
}

/* Built-in workers may unwind normally before the fixed hard-stop grace expires. */
bool lab_proc_run_input_cooperative(const char *const argv[], const char *cwd, const string_t *input,
                                   unsigned timeout_ms, size_t max_output, string_t **output, int *exit_status)
{
    return lab_proc_run_input_mode(argv, cwd, input, timeout_ms, max_output, output, exit_status, true);
}
