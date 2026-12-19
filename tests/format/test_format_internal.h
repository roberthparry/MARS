/**
 * @file test_format_internal.h
 * @brief Private format-suite contracts for isolated core and owning-header checks.
 *
 * Shares regression entry points between the core-only translation unit, single-type-header fixtures, README
 * examples and the full format suite. This header is local to format tests; ordinary callers use format-t.h or
 * a type's own API.
 */
#ifndef MARS_TEST_FORMAT_INTERNAL_H
#define MARS_TEST_FORMAT_INTERNAL_H

#if !defined(MARS_TEST_FORMAT_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_TEST_FORMAT_INTERNAL_ACCESS."
#endif

#include <stdbool.h>

#include "string-t.h"

/**
 * @brief Run SQL-backed scanning cases and native bounds, ownership and atomicity fixtures.
 * @return Nothing; assertions use the shared harness and all owned temporary strings are released.
 * Run sequentially before the format README examples; destinations and numeric context do not escape the fixtures.
 */
void test_format_scan(void);

/**
 * @brief Check conditional masks, calendar conversions and exact fraction choices over decimal intervals.
 * @return Nothing; records SQL-backed adapter assertions and releases all coefficient text.
 * Run sequentially before README examples; no compiled plans or borrowed payloads escape a case.
 */
void test_format_interval(void);

/**
 * @brief Check arbitrary-sized fraction masks, exact rounding boundaries and compiled-template reuse.
 * @return Nothing; reports harness assertions and releases every local number, string and template.
 * The checks preserve the caller's numerical backend and precision and run before README examples.
 */
void test_format_fraction_limits(void);

/**
 * @brief Run the format guide's improper and mixed fraction-mask example after ordinary tests.
 * @return Nothing; prints and checks the documented output and releases all local values and strings.
 */
void example_format_fraction_masks(void);

/**
 * @brief Execute and verify the format guide's typed-scanning programme after ordinary tests.
 * @return Nothing; emits the documented transcript and reports assertions through the harness.
 * Uses only local character arrays and scalars and retains no caller-owned resources.
 */
void example_format_scan(void);

/**
 * @brief Run the guide's exact Unicode fraction input and addition example after ordinary checks.
 * @return Nothing; prints the documented result, checks exact arithmetic and releases every numerical owner.
 */
void example_format_scan_fractions(void);

/**
 * @brief Run the monetary snapshot, default jurisdiction and stream refresh regression.
 * @note Takes no parameters or ownership. Saves and restores its fixture settings, asserts metadata lifetimes,
 * checks missing-catalogue failure and exercises stream cache clearing. Runs sequentially before README examples.
 */
void test_format_currency_snapshot(void);

/**
 * @brief Run the percentage and international currency README programme.
 * @note Takes no parameters or ownership. Prints the documented output and checks successful formatting.
 * Run sequentially after ordinary format tests, alongside the other README programmes.
 */
void example_format_percent_currency(void);

/**
 * @brief Print complete counted result bytes, preserving ANSI colours and displaying embedded NULs as \\0.
 * @param label Borrowed non-NULL label describing the result.
 * @param bytes Borrowed output buffer; may be NULL only when length is zero.
 * @param length Number of bytes to display without truncation.
 * @note Transfers no ownership, preserves errno and formatter diagnostics, and locks stderr during reporting.
 * Output errors remain ordinary stdio stream errors; this diagnostic helper returns no status.
 */
void test_format_output(const char *label, const char *bytes, size_t length);

/**
 * @brief Print the current formatter diagnostic, including any located byte and argument indices.
 * @param label Borrowed non-NULL description of the failing operation.
 * @note Takes no ownership and preserves errno and the thread-local formatter diagnostic. Locks stderr while
 * reporting; output errors remain stdio stream errors and no status is returned.
 */
void test_format_error(const char *label);

/**
 * @brief Display complete result text, or its current formatter diagnostic when text is NULL.
 * @param label Borrowed non-NULL result label.
 * @param text Borrowed string, or NULL for a failed formatting operation.
 * @note Transfers no ownership and preserves errno and formatter diagnostics. Uses the counted-output helper's
 * stderr locking and stdio error behaviour; callers retain responsibility for releasing owned text.
 */
void test_format_text(const char *label, const string_t *text);

/** @brief Prepare an owned disposable locale fixture, returning false on failure; run sequentially. */
bool test_format_locale_setup(void);

/** @brief Restore saved configuration and release the locale fixture; takes no arguments and transfers no ownership. */
void test_format_locale_cleanup(void);

/** @brief Check immutable locale snapshot ownership; releases all local resources and reports harness assertions. */
void test_format_locale_snapshot(void);

/** @brief Verify cache refresh and missing-database behaviour; restores fixture settings and releases local values. */
void test_format_locale_cache(void);

/** @brief Check every catalogue locale against the SQL Lingua view, restoring fixture settings before returning. */
void test_format_locale_catalogue(void);

/** @brief Run the multilingual README programme, checking its byte count and releasing its date after printing. */
void example_format_locales(void);

/** @brief Run the date-case README example; verify its output count and release its local datetime. */
void example_format_datetime_case(void);

/** @brief Run the datetime guide's first-day multilingual example; check its byte count and release its date. */
void example_datetime_lingua_new_year(void);

/**
 * @brief Check core-only capture, adapter payload lifetime, validation and compiled type identity.
 * @note Takes no parameters or ownership. Reports failures through the ordinary test harness and releases all
 * local templates and text before returning; run sequentially with the rest of the format suite.
 */
void test_format_core(void);

/**
 * @brief Verify interpolation with only qfloat-t.h as the library header.
 * @note Takes no parameters or ownership. Reports failures through the test harness, releases fixture resources
 * and returns after the module-header selection check. Run sequentially with the ordinary suite.
 */
void test_format_qfloat_header(void);

/**
 * @brief Verify interpolation with only qcomplex-t.h as the library header.
 * @note Takes no parameters or ownership. Reports failures through the test harness, releases fixture resources
 * and returns after the module-header selection check. Run sequentially with the ordinary suite.
 */
void test_format_qcomplex_header(void);

/**
 * @brief Verify interpolation with only number-t.h as the library header.
 * @note Takes no parameters or ownership. Reports failures through the test harness, releases fixture resources
 * and returns after the module-header selection check. Run sequentially with the ordinary suite.
 */
void test_format_number_header(void);

/**
 * @brief Verify interpolation with only matrix-t.h as the library header.
 * @note Takes no parameters or ownership. Reports failures through the test harness, releases fixture resources
 * and returns after the module-header selection check. Run sequentially with the ordinary suite.
 */
void test_format_matrix_header(void);

/**
 * @brief Verify interpolation with only expression-t.h as the library header.
 * @note Takes no parameters or ownership. Reports failures through the test harness, releases fixture resources
 * and returns after the module-header selection check. Run sequentially with the ordinary suite.
 */
void test_format_expression_header(void);

/**
 * @brief Run the format guide's named README example and check its result.
 * @note Takes no parameters or ownership. Produces the documented output and reports failures through the test
 * harness; releases local resources before returning. Run after ordinary checks with the other README examples.
 */
void example_format_named(void);

/**
 * @brief Run the format guide's named-calculation README example and check its result.
 * @note Takes no parameters or ownership. Produces the documented output and reports failures through the test
 * harness; releases local resources before returning. Run after ordinary checks with the other README examples.
 */
void example_format_positions(void);

/**
 * @brief Run the format guide's string README example and check its result.
 * @note Takes no parameters or ownership. Produces the documented output and reports failures through the test
 * harness; releases local resources before returning. Run after ordinary checks with the other README examples.
 */
void example_format_string(void);

/**
 * @brief Run the format guide's builder README example and check its result.
 * @note Takes no parameters or ownership. Produces the documented output and reports failures through the test
 * harness; releases local resources before returning. Run after ordinary checks with the other README examples.
 */
void example_format_builder(void);

/**
 * @brief Run the format guide's native README example and check its result.
 * @note Takes no parameters or ownership. Produces the documented output and reports failures through the test
 * harness; releases local resources before returning. Run after ordinary checks with the other README examples.
 */
void example_format_native(void);

/**
 * @brief Run the format guide's compiled README example and check its result.
 * @note Takes no parameters or ownership. Produces the documented output and reports failures through the test
 * harness; releases local resources before returning. Run after ordinary checks with the other README examples.
 */
void example_format_compiled(void);

/**
 * @brief Run the format guide's custom README example and check its result.
 * @note Takes no parameters or ownership. Produces the documented output and reports failures through the test
 * harness; releases local resources before returning. Run after ordinary checks with the other README examples.
 */
void example_format_custom(void);

/**
 * @brief Run the format guide's error README example and check its result.
 * @note Takes no parameters or ownership. Produces the documented output and reports failures through the test
 * harness; releases local resources before returning. Run after ordinary checks with the other README examples.
 */
void example_format_error(void);

/**
 * @brief Run the format guide's emoji README example and check its output byte count.
 * @note Takes no parameters or ownership. Prints the documented UTF-8 text and Unicode scalar representations,
 * reporting failures through the test harness. Run after ordinary checks with the other README examples.
 */
void example_format_emoji(void);

/**
 * @brief Run the format guide's owned_string README programme and check its output size.
 * @note Takes no parameters or ownership. Prints the documented output and reports failures through the test
 * harness, releasing local values before returning. Run after ordinary checks with the other README examples.
 */
void example_format_owned_string(void);

/**
 * @brief Run the format guide's datetime README programme and check its output size.
 * @note Takes no parameters or ownership. Prints the documented output and reports failures through the test
 * harness, releasing local values before returning. Run after ordinary checks with the other README examples.
 */
void example_format_datetime(void);

/**
 * @brief Run the format guide's symbolic README programme and check its output size.
 * @note Takes no parameters or ownership. Prints the documented output and reports failures through the test
 * harness, releasing local values before returning. Run after ordinary checks with the other README examples.
 */
void example_format_symbolic(void);

/**
 * @brief Run the format guide's mask README programme and check its output size.
 * @note Takes no parameters or ownership. Prints the documented output and reports failures through the test
 * harness, releasing local values before returning. Run after ordinary checks with the other README examples.
 */
void example_format_mask(void);

/**
 * @brief Run the counted-mask README programme with named counts, global precision and space grouping.
 * @note Takes no parameters or ownership. Prints the documented output, releases its local number and restores
 * the original global precision before reporting assertions. Run after ordinary checks with README examples.
 */
void example_format_mask_counts(void);

/**
 * @brief Run the weekday-name README programme and check all seven two-letter abbreviations.
 * @note Takes no parameters or ownership. Prints the documented sequence and releases its local datetime before
 * reporting assertions. Run after ordinary checks with the other README examples.
 */
void example_format_weekday_names(void);

/**
 * @brief Verify datetime-only header isolation and typed interpolation after explicitly including format-t.h.
 * @note Takes no parameters or ownership. Reports assertions through the ordinary harness and releases local
 * fixture values before returning; run sequentially with the other ordinary format checks.
 */
void test_format_datetime_header(void);

/**
 * @brief Verify datetime interpolation when format-t.h precedes datetime-t.h.
 * @note Takes no arguments or ownership. Releases local dates and strings and reports failures to the harness.
 */
void test_format_datetime_format_first(void);

/** @brief Check mutable/const native series captures and NULL diagnostics, releasing all local fixture values. */
void test_format_timeseries_header(void);

/** @brief Run the native series README example, checking its output byte count and releasing its series. */
void example_format_timeseries(void);

/**
 * @brief Verify typed equation interpolation with only the owning public header.
 * @note Takes no parameters or ownership. Reports assertions through the ordinary harness and releases local
 * fixture values before returning; run sequentially with the other ordinary format checks.
 */
void test_format_equation_header(void);

/**
 * @brief Verify typed TeX interpolation with only the owning public header.
 * @note Takes no parameters or ownership. Reports assertions through the ordinary harness and releases local
 * fixture values before returning; run sequentially with the other ordinary format checks.
 */
void test_format_TeX_header(void);

/**
 * @brief Run the literal-date README programme with explicit month and ordinal-day fields.
 * @note Takes no parameters or ownership. Produces the documented ordinary and superscript suffixes, reports
 * assertions through the harness and releases its datetime. Run after ordinary format checks.
 */
void example_format_date_literals(void);

/**
 * @brief Run the named-colour README programme using fixed RGB names, signal Amber and the Peach palette alias.
 * @note Takes no arguments or ownership. Prints the documented visible text with ANSI colours, checks the byte
 * count including resets and reports failures to the harness. Run after ordinary checks with other README cases.
 */
void example_format_colours(void);

/**
 * @brief Run the text-effect README programme with combined colours and Unicode script fields.
 * @note Takes no parameters or ownership. Produces the documented visible output, checks its byte count including
 * SGR effects and resets, and reports assertions through the harness. Run sequentially after ordinary format checks.
 */
void example_format_styles(void);

/**
 * @brief Run the date and semantic binding-colour README programme.
 * @note Takes no parameters or ownership. Produces the documented coloured date and expression output, verifies
 * its byte count and releases native fixtures. Run sequentially after ordinary format checks.
 */
void example_format_binding_colours(void);

#endif
