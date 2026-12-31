/**
 * @file benchmarks_comparison_report.c
 * @brief Same-case native and independent-library Markdown timing comparisons.
 *
 * Joins immutable observations by their run, operation, native profile and precision.
 * Saved operand spellings and library versions remain attached to their own run.
 * Documentation may select newer completed pairs from the same environment, while
 * explicit historical reports retain their original observations. This reader
 * has no dependency on GMP, MPFR or MPC and never launches mathematical work.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "checks_support.h"
#define MARS_BENCHMARKS_INTERNAL_ACCESS
#include "benchmarks_internal.h"

/* Rank every outcome before selecting measured cases: a newer failure must never expose an older success. */
static const char comparison_observations[] =
    "WITH observations AS ("
    "SELECT n.*,r.outcome AS reference_outcome,r.median_ns AS reference_ns,"
    "r.timing_outlier AS reference_outlier,r.version,r.method,r.sample_count AS reference_samples,"
    "row_number() OVER (PARTITION BY n.operation,n.backend,n.bits ORDER BY n.run_id DESC) AS position,"
    "max(CASE WHEN r.outcome<>'unsupported' OR r.method<>'unavailable' THEN 1 ELSE 0 END) "
    "OVER (PARTITION BY n.operation,n.backend,n.bits) AS measured "
    "FROM benchmark_result n JOIN benchmark_run b ON b.id=n.run_id "
    "JOIN benchmark_run base ON base.id=?1 LEFT JOIN benchmark_reference_result r "
    "ON r.run_id=n.run_id AND r.operation=n.operation AND r.backend=n.backend AND r.bits=n.bits "
    "WHERE b.status='complete' AND (n.run_id=?1 OR (?2 AND n.run_id>?1 "
    "AND b.machine=base.machine AND b.cpu=base.cpu AND b.system=base.system "
    "AND b.compiler=base.compiler AND b.build_flags=base.build_flags AND b.clock=base.clock)) "
    "AND (?3='all' OR (?3='number' AND n.backend NOT IN ('qfloat','qcomplex')) OR n.backend=?3)),"
    "selected AS (SELECT * FROM observations WHERE position=1 AND measured) ";

static sqlite_stmt_t *comparison_query(sqlite_t *db, long run, bool latest, const char *module, const char *sql)
{
    string_t *source = string_sprintf("%s%s", comparison_observations, sql);
    sqlite_stmt_t *query = source ? sqlite_stmt_prepare(db, string_c_str(source)) : NULL;
    string_free(source);
    if (query && (!sqlite_stmt_bind_int64(query, 1, run) || !sqlite_stmt_bind_int(query, 2, latest) ||
                  !sqlite_stmt_bind_text(query, 3, module))) {
        sqlite_stmt_finalize(query);
        query = NULL;
    }
    return query;
}

static bool has_reference_table(sqlite_t *db, bool *present)
{
    sqlite_stmt_t *query = sqlite_stmt_prepare(db,
        "SELECT EXISTS(SELECT 1 FROM sqlite_master WHERE type='table' AND name='benchmark_reference_result')");
    bool ok = query && sqlite_stmt_step(query) == SQLITE_STEP_ROW;
    if (ok) *present = sqlite_stmt_column_int(query, 0) != 0;
    sqlite_stmt_finalize(query);
    return ok;
}

static bool comparison_table(sqlite_t *db, long run, bool latest, const char *backend, const char *title,
                              const char *library, string_t *out, size_t *count)
{
    sqlite_stmt_t *query = comparison_query(db, run, latest, backend,
        "SELECT operation,arguments,complex_mask,bits,outcome,median_ns,timing_outlier,"
        "coalesce(reference_outcome,'unavailable'),reference_ns,reference_outlier,"
        "coalesce(version,'unavailable'),coalesce(method,'unavailable'),run_id,sample_count,reference_samples "
        "FROM selected ORDER BY operation,bits");
    bool ok = query != NULL;
    bool heading = false;
    sqlite_step_result_t step = SQLITE_STEP_DONE;
    while (ok && (step = sqlite_stmt_step(query)) == SQLITE_STEP_ROW) {
        if (!heading) {
            ok = string_append_format(out, "\n### %s compared with %s\n\n", title, library) >= 0 &&
                 string_append_format(out,
                    "| Operation | Inputs | Precision | MARS | %s | MARS/%s | Run | Samples (MARS/reference) | Reference |\n"
                    "|---|---|---:|---:|---:|---:|---:|---:|---|\n", library, library) >= 0;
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
        if (ok) ok = string_append_format(out, " | %lld | %d/%d | %s %s; %s%s |\n",
                                           (long long)sqlite_stmt_column_int64(query, 12),
                                           sqlite_stmt_column_int(query, 13), sqlite_stmt_column_int(query, 14),
                                           library, version, method,
                                           !strcmp(reference_outcome, "mismatch") ? "; accuracy mismatch" : "") >= 0;
        ++*count;
    }
    sqlite_stmt_finalize(query);
    return ok && step == SQLITE_STEP_DONE;
}

static bool comparison_sources(sqlite_t *db, long run, bool latest, const char *module, string_t *out)
{
    sqlite_stmt_t *query = comparison_query(db, run, latest, module,
        "SELECT DISTINCT b.id,b.started_utc,b.library_sha256,b.executable_sha256,b.reference_sha256 "
        "FROM selected n JOIN benchmark_run b ON b.id=n.run_id ORDER BY b.id");
    bool ok = query != NULL, heading = false;
    sqlite_step_result_t step = SQLITE_STEP_DONE;
    while (ok && (step = sqlite_stmt_step(query)) == SQLITE_STEP_ROW) {
        if (!heading) {
            ok = string_append_cstr(out,
                "\n### Comparison run provenance\n\n"
                "Each row above uses both timings from its stated run. Source fingerprints identify the "
                "builds measured; older observations remain historical evidence, not a claim about unmeasured builds.\n\n"
                "| Run | Started (UTC) | MARS library SHA-256 | MARS worker SHA-256 | Reference worker SHA-256 |\n"
                "|---:|---|---|---|---|\n") >= 0;
            heading = true;
        }
        if (ok) ok = string_append_format(out, "| %lld | %s | `%s` | `%s` | `%s` |\n",
            (long long)sqlite_stmt_column_int64(query, 0), sqlite_stmt_column_text(query, 1),
            sqlite_stmt_column_text(query, 2), sqlite_stmt_column_text(query, 3),
            sqlite_stmt_column_text(query, 4)) >= 0;
    }
    sqlite_stmt_finalize(query);
    return ok && step == SQLITE_STEP_DONE;
}

/* Keep both sides of a comparison together, including subsequent unsuccessful observations. */
bool benchmark_report_references(sqlite_t *db, long run, bool latest, const char *module, string_t *out)
{
    bool present = false;
    if (!has_reference_table(db, &present)) return false;
    bool ok = string_append_cstr(out,
        "\n### Independent library comparisons\n\n"
        "Ratios are **MARS elapsed time / reference elapsed time**: **0.80× means MARS is faster; "
        "1.20× means it is slower**. Inputs, output precision, sample count and timing protocol match "
        "within each pair. Fresh result creation is timed; parsing, validation and final disposal are outside "
        "the timer. The workers execute sequentially. Compositions are explicitly labelled. "
        "A ratio is omitted for an unavailable, failed or mismatching result. "
        "† retains the original slowdown warning on either observation; it is not a new accepted baseline.\n") >= 0;
    if (ok && latest) ok = string_append_format(out,
        "\nThese comparisons use the latest completed observation for each case from run %ld onwards, "
        "on the same machine, CPU, system, compiler, build flags and timing protocol. The catalogue coverage "
        "above comes from run %ld, with compatible later timing updates. Newer failures, timeouts and "
        "unavailable references are shown rather than "
        "replaced by older successes. Run and sample columns disclose filtered confirmations.\n", run, run) >= 0;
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
        if (selected) ok = comparison_table(db, run, latest, profiles[i].key, profiles[i].title,
                                            profiles[i].library, out, &count);
    }
    if (ok && count) ok = comparison_sources(db, run, latest, module, out);
    if (ok && !count) ok = string_append_cstr(out,
        "\nNo independent reference timings were recorded for these profiles in this run. "
        "Run a fresh catalogue with the direct-reference worker to populate these tables. "
        "Historical measurements are never substituted or inferred.\n") >= 0;
    return ok;
}
