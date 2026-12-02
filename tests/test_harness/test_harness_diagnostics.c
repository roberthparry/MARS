/**
 * @file test_harness_diagnostics.c
 * @brief Shared aligned input/output diagnostics for every native test suite.
 *
 * Uses only independent C/POSIX reporting, preserving programme stdout, errno and ANSI output bytes. Detailed
 * runs show expressions, observed values and expectations for successful and failed assertions. Compact batches
 * bypass diagnostic formatting entirely. Diagnostic time is tracked separately from measured test work.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "test_harness.h"
#define MARS_TEST_HARNESS_INTERNAL_ACCESS
#include "test_harness_internal.h"

static bool diagnostic_details = true;
static FILE *diagnostic_stream;
static atomic_flag diagnostic_clock_lock = ATOMIC_FLAG_INIT;
static uint64_t diagnostic_elapsed_ns;
static unsigned diagnostic_active;
static struct timespec diagnostic_started;
static _Thread_local unsigned diagnostic_depth;

static void diagnostic_lock(void)
{
    while (atomic_flag_test_and_set_explicit(&diagnostic_clock_lock, memory_order_acquire)) {}
}

static uint64_t diagnostic_interval(struct timespec started, struct timespec finished)
{
    return (uint64_t)((int64_t)(finished.tv_sec - started.tv_sec) * INT64_C(1000000000) +
                      finished.tv_nsec - started.tv_nsec);
}

static void diagnostic_begin(void)
{
    if (diagnostic_depth++ == 0u) {
        diagnostic_lock();
        if (diagnostic_active++ == 0u)
            clock_gettime(CLOCK_MONOTONIC, &diagnostic_started);
        atomic_flag_clear_explicit(&diagnostic_clock_lock, memory_order_release);
    }
    /* Complete buffered UTF-8 before the independent descriptor writes to a merged console or capture. */
    fflush(stdout);
}

static void diagnostic_finish(int saved_errno)
{
    if (--diagnostic_depth == 0u) {
        diagnostic_lock();
        if (--diagnostic_active == 0u) {
            struct timespec finished;
            clock_gettime(CLOCK_MONOTONIC, &finished);
            diagnostic_elapsed_ns += diagnostic_interval(diagnostic_started, finished);
        }
        atomic_flag_clear_explicit(&diagnostic_clock_lock, memory_order_release);
    }
    errno = saved_errno;
}

static void diagnostic_write(bool input, const char *format, va_list arguments)
{
    if (!diagnostic_details)
        return;
    int saved_errno = errno;
    diagnostic_begin();
    FILE *stream = diagnostic_stream ? diagnostic_stream : stderr;
    flockfile(stream);
    fputs(input ? " " C_BOLD C_MAGENTA "INPUT:" C_RESET " " :
                  C_BOLD C_CYAN "OUTPUT:" C_RESET "   actual = ", stream);
    vfprintf(stream, format, arguments);
    fputc('\n', stream);
    funlockfile(stream);
    diagnostic_finish(saved_errno);
}

/* Report borrowed source expressions without changing stdout or errno. */
void test_detail_input(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    diagnostic_write(true, format, arguments);
    va_end(arguments);
}

/* Report an observed value without changing the test's output stream. */
void test_detail_output(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    diagnostic_write(false, format, arguments);
    va_end(arguments);
}

/* Preserve complete counted output, displaying embedded NUL bytes explicitly. */
void test_detail_bytes(const char *label, const char *bytes, size_t length)
{
    if (!diagnostic_details)
        return;
    int saved_errno = errno;
    diagnostic_begin();
    FILE *stream = diagnostic_stream ? diagnostic_stream : stderr;
    flockfile(stream);
    fprintf(stream, C_BOLD C_CYAN "OUTPUT:" C_RESET "   actual = %s (%zu bytes): |", label, length);
    for (size_t begin = 0, end = 0; begin < length; begin = end + 1u) {
        for (end = begin; end < length && bytes[end]; ++end) {}
        fwrite(bytes + begin, 1u, end - begin, stream);
        if (end < length)
            fputs("\\0", stream);
    }
    fputs("|\n", stream);
    funlockfile(stream);
    diagnostic_finish(saved_errno);
}

/* Expose the mode so optional database adapters can avoid preparing unused diagnostic text. */
bool test_details_enabled(void)
{
    return diagnostic_details;
}

void test_diagnostics_configure(bool enabled)
{
    diagnostic_details = enabled;
    if (!enabled || diagnostic_stream)
        return;
    int descriptor = fcntl(STDERR_FILENO, F_DUPFD_CLOEXEC, 3);
    diagnostic_stream = descriptor >= 0 ? fdopen(descriptor, "w") : NULL;
    if (!diagnostic_stream) {
        if (descriptor >= 0)
            close(descriptor);
        diagnostic_details = false;
        return;
    }
    (void)setvbuf(diagnostic_stream, NULL, _IONBF, 0);
}

void test_diagnostics_release(void)
{
    if (diagnostic_stream)
        fclose(diagnostic_stream);
    diagnostic_stream = NULL;
}

double test_diagnostics_elapsed_ms(void)
{
    diagnostic_lock();
    uint64_t elapsed = diagnostic_elapsed_ns;
    if (diagnostic_active) {
        struct timespec current;
        clock_gettime(CLOCK_MONOTONIC, &current);
        elapsed += diagnostic_interval(diagnostic_started, current);
    }
    atomic_flag_clear_explicit(&diagnostic_clock_lock, memory_order_release);
    return (double)elapsed / 1e6;
}

static void diagnostic_value(const test_validity_contract_t *contract, const void *value, test_text_t *out)
{
    if (contract->format && contract->format(value, out, contract->ctx) == 0)
        return;
    test_text_clear(out);
    (void)test_text_append_format(out, "%p", value);
}

void test_diagnostics_validity(const test_validity_contract_t *contract, const void *got, const void *want)
{
    if (!diagnostic_details)
        return;
    int saved_errno = errno;
    diagnostic_begin();
    test_text_t *observed = test_text_new(), *expected = test_text_new();
    if (observed && expected) {
        diagnostic_value(contract, got, observed);
        diagnostic_value(contract, want, expected);
        fprintf(diagnostic_stream ? diagnostic_stream : stderr,
                C_BOLD C_CYAN "OUTPUT:" C_RESET "   actual = %s\n        expected = %s [%s]\n",
                test_text_c_str(observed), test_text_c_str(expected), contract->name ? contract->name : "validity");
    }
    test_text_free(observed);
    test_text_free(expected);
    diagnostic_finish(saved_errno);
}
