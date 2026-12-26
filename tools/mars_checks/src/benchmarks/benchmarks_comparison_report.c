/**
 * @file benchmarks_comparison_report.c
 * @brief Same-case native and independent-library Markdown timing comparisons.
 *
 * Joins immutable observations by their run, operation, native profile and precision.
 * Saved operand spellings and library versions remain attached to their own run;
 * no historical timings are inferred or mixed with later measurements. This reader
 * has no dependency on GMP, MPFR or MPC and never launches mathematical work.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "checks_support.h"
#define MARS_BENCHMARKS_INTERNAL_ACCESS
#include "benchmarks_internal.h"

static bool has_reference_table(sqlite_t *db, bool *present)
{
    sqlite_stmt_t *query = sqlite_stmt_prepare(db,
        "SELECT EXISTS(SELECT 1 FROM sqlite_master WHERE type='table' AND name='benchmark_reference_result')");
    bool ok = query && sqlite_stmt_step(query) == SQLITE_STEP_ROW;
    if (ok) *present = sqlite_stmt_column_int(query, 0) != 0;
    sqlite_stmt_finalize(query);
    return ok;
}

static bool comparison_table(sqlite_t *db, long run, const char *backend, const char *title,
                              const char *library, string_t *out, size_t *count)
{
    sqlite_stmt_t *query = sqlite_stmt_prepare(db,
        "SELECT n.operation,n.arguments,n.complex_mask,n.bits,n.outcome,n.median_ns,n.timing_outlier,"
        "r.outcome,r.median_ns,r.timing_outlier,r.version,r.method "
        "FROM benchmark_result n JOIN benchmark_reference_result r "
        "ON r.run_id=n.run_id AND r.operation=n.operation AND r.backend=n.backend AND r.bits=n.bits "
        "WHERE n.run_id=?1 AND n.backend=?2 AND (r.outcome<>'unsupported' OR r.method<>'unavailable') "
        "ORDER BY n.operation,n.bits");
    bool ok = query && sqlite_stmt_bind_int64(query, 1, run) && sqlite_stmt_bind_text(query, 2, backend);
    bool heading = false;
    sqlite_step_result_t step = SQLITE_STEP_DONE;
    while (ok && (step = sqlite_stmt_step(query)) == SQLITE_STEP_ROW) {
        if (!heading) {
            ok = string_append_format(out, "\n### %s compared with %s\n\n", title, library) >= 0 &&
                 string_append_format(out,
                    "| Operation | Inputs | Precision | MARS | %s | MARS/%s | Reference |\n"
                    "|---|---|---:|---:|---:|---:|---|\n", library, library) >= 0;
            heading = true;
        }
        const char *operation = sqlite_stmt_column_text(query, 0);
        const char *arguments = sqlite_stmt_column_text(query, 1);
        unsigned mask = (unsigned)sqlite_stmt_column_int(query, 2);
        int bits = sqlite_stmt_column_int(query, 3);
        const char *native_outcome = sqlite_stmt_column_text(query, 4);
        const char *reference_outcome = sqlite_stmt_column_text(query, 7);
        const char *version = sqlite_stmt_column_text(query, 10), *method = sqlite_stmt_column_text(query, 11);
        string_t *literal = benchmark_arguments_text(arguments, backend, mask);
        string_t *inputs = literal ? benchmark_arguments_markdown(literal, benchmark_backend_exact(backend)) : NULL;
        string_free(literal);
        ok = inputs && string_append_format(out, "| %s | %s | ", operation, string_c_str(inputs)) >= 0 && ok;
        string_free(inputs);
        if (ok) ok = bits ? string_append_format(out, "%d bits | ", bits) >= 0 :
                            string_append_cstr(out, "Exact | ") >= 0;
        bool native_pass = !strcmp(native_outcome, "pass"), reference_pass = !strcmp(reference_outcome, "pass");
        if (ok) ok = native_pass ? benchmark_format_duration(out, sqlite_stmt_column_double(query, 5)) :
                                  string_append_cstr(out, native_outcome) >= 0;
        if (ok && sqlite_stmt_column_int(query, 6)) ok = string_append_cstr(out, " †") >= 0;
        if (ok) ok = string_append_cstr(out, " | ") >= 0;
        if (ok) ok = reference_pass || !strcmp(reference_outcome, "mismatch") ?
                     benchmark_format_duration(out, sqlite_stmt_column_double(query, 8)) :
                     string_append_cstr(out, reference_outcome) >= 0;
        if (ok && sqlite_stmt_column_int(query, 9)) ok = string_append_cstr(out, " †") >= 0;
        double native_ns = sqlite_stmt_column_double(query, 5), reference_ns = sqlite_stmt_column_double(query, 8);
        if (ok) ok = string_append_cstr(out, " | ") >= 0;
        if (ok && native_pass && reference_pass && !sqlite_stmt_column_is_null(query, 5) &&
            !sqlite_stmt_column_is_null(query, 8) && native_ns >= 0 && reference_ns > 0 &&
            isfinite(native_ns / reference_ns)) {
            ok = string_append_format(out, "%.3f×", native_ns / reference_ns) >= 0;
            if (ok && (sqlite_stmt_column_int(query, 6) || sqlite_stmt_column_int(query, 9)))
                ok = string_append_cstr(out, " †") >= 0;
        } else if (ok) ok = string_append_cstr(out, "—") >= 0;
        if (ok) ok = string_append_format(out, " | %s %s; %s%s |\n", library, version, method,
                                           !strcmp(reference_outcome, "mismatch") ? "; accuracy mismatch" : "") >= 0;
        ++*count;
    }
    sqlite_stmt_finalize(query);
    return ok && step == SQLITE_STEP_DONE;
}

/* Append only measured, matched observations from the selected run. */
bool benchmark_report_references(sqlite_t *db, long run, const char *module, string_t *out)
{
    bool present = false;
    if (!has_reference_table(db, &present)) return false;
    string_t *worker = NULL;
    if (present) {
        sqlite_stmt_t *metadata = sqlite_stmt_prepare(db,
            "SELECT reference_sha256 FROM benchmark_run WHERE id=?1");
        bool found = metadata && sqlite_stmt_bind_int64(metadata, 1, run) &&
                     sqlite_stmt_step(metadata) == SQLITE_STEP_ROW;
        if (found) worker = checks_text(sqlite_stmt_column_text(metadata, 0));
        sqlite_stmt_finalize(metadata);
        if (!found || !worker) return false;
        present = string_byte_length(worker) != 0;
    }
    bool ok = string_append_cstr(out,
        "\n### Independent library comparisons\n\n"
        "Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; "
        "1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match "
        "within this run. Fresh result creation is timed; parsing, validation and final disposal are outside "
        "the timer. The workers execute sequentially. Compositions are explicitly labelled. "
        "A ratio is omitted for an unavailable, failed or mismatching result. "
        "† retains the original slowdown warning on either observation; it is not a new accepted baseline.\n") >= 0;
    if (ok && present) ok = string_append_format(out, "\nReference worker SHA-256: `%s`.\n", string_c_str(worker)) >= 0;
    string_free(worker);
    static const struct { const char *key, *title, *library; } profiles[] = {
        {"number-double", "Native Number (53 bits)", "MPFR"},
        {"qfloat", "qfloat (106 bits)", "MPFR"},
        {"qcomplex", "qcomplex (106 bits)", "MPC"},
        {"mpfr", "Native Number real", "MPFR"},
        {"mpc", "Native Number complex", "MPC"},
        {"exact-integer", "Native Number integers", "GMP"},
        {"exact-fraction", "Native Number fractions", "GMP"}
    };
    size_t count = 0;
    for (size_t i = 0; ok && present && i < sizeof profiles / sizeof *profiles; ++i) {
        bool selected = !strcmp(module, "all") ||
                        (!strcmp(module, "number") && strcmp(profiles[i].key, "qfloat") &&
                                                          strcmp(profiles[i].key, "qcomplex")) ||
                        !strcmp(module, profiles[i].key);
        if (selected) ok = comparison_table(db, run, profiles[i].key, profiles[i].title,
                                            profiles[i].library, out, &count);
    }
    if (ok && !count) ok = string_append_cstr(out,
        "\nNo independent reference timings were recorded for these profiles in this run. "
        "Run a fresh catalogue with the direct-reference worker to populate these tables. "
        "Historical measurements are never substituted or inferred.\n") >= 0;
    return ok;
}
