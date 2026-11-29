/**
 * @file test_format_output.c
 * @brief Adapt format-specific result and error reporting to the shared test diagnostics.
 *
 * The independent harness owns aligned labels, complete counted-byte reporting and diagnostic timing.
 * These helpers add the formatter's existing diagnostic without formatting through the module under test.
 * README inputs use the shared TEST_CALL/TEST_VALUE facilities and leave captured programme stdout unchanged.
 */
#include <errno.h>
#include <stdio.h>

#include "format-t.h"
#include "test_harness.h"
#define MARS_TEST_FORMAT_INTERNAL_ACCESS
#include "test_format_internal.h"

/* Delegate complete counted output, preserving terminal colours and embedded NULs. */
void test_format_output(const char *label, const char *bytes, size_t length)
{
    test_detail_bytes(label, bytes, length);
}

/* Report the current diagnostic without running another formatting operation. */
void test_format_error(const char *label)
{
    int saved_errno = errno;
    const fmt_error_t *error = fmt_last_error();
    char offset[48] = "", argument[48] = "";
    if (error->offset != SIZE_MAX)
        snprintf(offset, sizeof(offset), "; byte %zu", error->offset);
    if (error->argument != SIZE_MAX)
        snprintf(argument, sizeof(argument), "; argument %zu", error->argument);
    test_detail_output("%s: error %d: %s%s%s", label, (int)error->code,
                        error->message ? error->message : "", offset, argument);
    errno = saved_errno;
}

/* Display owned or borrowed result text without changing its lifetime or diagnostic state. */
void test_format_text(const char *label, const string_t *text)
{
    if (text)
        test_format_output(label, string_c_str(text), string_byte_length(text));
    else
        test_format_error(label);
}
