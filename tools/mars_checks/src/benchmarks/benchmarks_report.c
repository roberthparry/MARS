/**
 * @file benchmarks_report.c
 * @brief Database-derived benchmark tables and staged Markdown refreshes.
 *
 * Uses one selected run for catalogue coverage and precision columns. Automatic refreshes select newer completed
 * same-environment observations for unchanged workloads; explicit run requests retain their historical values.
 * Unsupported-only operations and backends are omitted without changing stored observations.
 * Source markers delimit managed tables; all documents are prepared before publication, and unrelated
 * prose is preserved byte for byte. No benchmark is executed while rendering documentation.
 * Parameter-specific workloads display their public operation with a qualifier, retaining their stored keys.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file-t.h"
#include "checks_support.h"
#define MARS_BENCHMARKS_INTERNAL_ACCESS
#include "benchmarks_internal.h"

typedef struct {
    const char *key, *label;
} benchmark_workload_label_t;

static int benchmark_workload_label_compare(const void *key, const void *entry)
{
    const benchmark_workload_label_t *workload = entry;
    return strcmp(key, workload->key);
}

static const char *benchmark_workload_label(const char *key)
{
    static const benchmark_workload_label_t labels[] = {
        {"lambert_S_constant_base", "lambert_S (constant base)"},
        {"lambert_S_finite", "lambert_S (finite section)"},
        {"lambert_S_unit_circle", "lambert_S (unit-circle base)"},
        {"lerch_phi_integer_order", "lerch_phi (integer order)"},
        {"lerch_phi_negative_order", "lerch_phi (negative order)"},
        {"zatahp_integral", "zatahp (integer order)"}
    };
    const benchmark_workload_label_t *workload = bsearch(key, labels, sizeof labels / sizeof *labels,
                                                       sizeof *labels, benchmark_workload_label_compare);
    return workload ? workload->label : key;
}

/* Group the integer part of a displayed number, keeping its decimal point and fractional digits intact. */
static bool benchmark_grouped_number(string_t *out, const char *number)
{
    size_t sign = number[0] == '-' || number[0] == '+' ? 1u : 0u;
    size_t end = sign + strspn(number + sign, "0123456789");
    if (sign && string_append_bytes(out, number, sign) < 0) return false;
    for (size_t i = sign; i < end; ++i) {
        if (i > sign && (end - i) % 3 == 0 && string_append_char(out, ' ') < 0) return false;
        if (string_append_char(out, number[i]) < 0) return false;
    }
    return string_append_cstr(out, number + end) >= 0;
}

/* Native and independent timing tables share units and grouping. */
bool benchmark_format_duration(string_t *out, double ns)
{
    const char *unit = "ns";
    unsigned decimals = 1;
    double value = ns;
    if (ns >= 1000000000) { value = ns / 1000000000; unit = "s"; decimals = 3; }
    else if (ns >= 1000000) { value = ns / 1000000; unit = "ms"; decimals = 3; }
    else if (ns >= 1000) { value = ns / 1000; unit = "µs"; }
    string_t *number = string_sprintf("%.*f", (int)decimals, value);
    bool ok = number && benchmark_grouped_number(out, string_c_str(number)) &&
              string_append_format(out, " %s", unit) >= 0;
    string_free(number);
    return ok;
}

static bool benchmark_backend_table(sqlite_t *db, long run, bool latest, const char *backend,
                                      const char *heading, string_t *text)
{
    sqlite_stmt_t *profiles = sqlite_stmt_prepare(db,
        "SELECT DISTINCT bits\n"
        "FROM benchmark_result\n"
        "WHERE run_id = ?1 AND backend = ?2 AND outcome <> 'unsupported'\n"
        "ORDER BY bits");
    bool ok = profiles && sqlite_stmt_bind_int64(profiles, 1, run) && sqlite_stmt_bind_text(profiles, 2, backend);
    int bits[64];
    unsigned columns = 0;
    sqlite_step_result_t step = SQLITE_STEP_DONE;
    while (ok && (step = sqlite_stmt_step(profiles)) == SQLITE_STEP_ROW) {
        if (columns == sizeof bits / sizeof *bits) { ok = false; break; }
        bits[columns++] = sqlite_stmt_column_int(profiles, 0);
    }
    sqlite_stmt_finalize(profiles);
    if (!ok || step != SQLITE_STEP_DONE) return false;
    if (!columns) return true;
    if (heading && *heading) string_append_format(text, "\n### %s\n\n", heading);
    else if (!heading) string_append_format(text, "\n### `%s`\n\n", backend);
    string_append_cstr(text, "| Operation | Inputs |");
    for (unsigned i = 0; i < columns; ++i) {
        if (bits[i]) string_append_format(text, " %d bits |", bits[i]);
        else string_append_cstr(text, " Exact |");
    }
    string_append_cstr(text, "\n|---|---|");
    for (unsigned i = 0; i < columns; ++i) string_append_cstr(text, "---:|");
    string_append_cstr(text, "\n");
    sqlite_stmt_t *rows = sqlite_stmt_prepare(db,
        "SELECT operation, arguments, complex_mask\n"
        "FROM benchmark_result\n"
        "WHERE run_id = ?1 AND backend = ?2 AND outcome <> 'unsupported'\n"
        "GROUP BY operation, arguments, complex_mask\n"
        "ORDER BY operation, arguments, complex_mask");
    sqlite_stmt_t *cell = sqlite_stmt_prepare(db,
        "SELECT n.outcome,n.median_ns,n.timing_outlier FROM benchmark_result n "
        "JOIN benchmark_run b ON b.id=n.run_id JOIN benchmark_run base ON base.id=?1 "
        "WHERE n.operation=?2 AND n.backend=?3 AND n.bits=?4 AND n.arguments=?5 AND n.complex_mask=?6 "
        "AND b.status='complete' AND (n.run_id=?1 OR (?7 AND n.run_id>?1 "
        "AND b.machine=base.machine AND b.cpu=base.cpu AND b.system=base.system "
        "AND b.compiler=base.compiler AND b.build_flags=base.build_flags AND b.clock=base.clock)) "
        "ORDER BY n.run_id DESC LIMIT 1");
    ok = ok && rows && cell && sqlite_stmt_bind_int64(rows, 1, run) && sqlite_stmt_bind_text(rows, 2, backend);
    while (ok && (step = sqlite_stmt_step(rows)) == SQLITE_STEP_ROW) {
        const char *name = sqlite_stmt_column_text(rows, 0);
        const char *arguments = sqlite_stmt_column_text(rows, 1);
        unsigned mask = (unsigned)sqlite_stmt_column_int(rows, 2);
        string_t *literal = benchmark_arguments_text(arguments, backend, mask);
        string_t *inputs = benchmark_arguments_markdown(literal, benchmark_backend_exact(backend));
        string_free(literal);
        ok = inputs != NULL;
        if (ok) string_append_format(text, "| %s | %s |", benchmark_workload_label(name), string_c_str(inputs));
        string_free(inputs);
        for (unsigned i = 0; ok && i < columns; ++i) {
            ok = sqlite_stmt_bind_int64(cell, 1, run) && sqlite_stmt_bind_text(cell, 2, name) &&
                 sqlite_stmt_bind_text(cell, 3, backend) && sqlite_stmt_bind_int(cell, 4, bits[i]) &&
                 sqlite_stmt_bind_text(cell, 5, arguments) && sqlite_stmt_bind_int(cell, 6, (int)mask) &&
                 sqlite_stmt_bind_int(cell, 7, latest);
            sqlite_step_result_t value = ok ? sqlite_stmt_step(cell) : SQLITE_STEP_ERROR;
            if (value == SQLITE_STEP_ROW) {
                const char *outcome = sqlite_stmt_column_text(cell, 0);
                string_append_cstr(text, " ");
                if (!strcmp(outcome, "pass")) {
                    ok = benchmark_format_duration(text, sqlite_stmt_column_double(cell, 1));
                    if (sqlite_stmt_column_int(cell, 2)) string_append_cstr(text, " †");
                } else string_append_cstr(text, !strcmp(outcome, "unsupported") ? "—" : outcome);
                string_append_cstr(text, " |");
            } else if (value == SQLITE_STEP_DONE) string_append_cstr(text, " — |");
            else ok = false;
            sqlite_stmt_reset(cell);
        }
        string_append_cstr(text, "\n");
    }
    sqlite_stmt_finalize(cell);
    sqlite_stmt_finalize(rows);
    return ok && step == SQLITE_STEP_DONE;
}

static string_t *benchmark_document(sqlite_t *db, long run, bool latest, const char *module)
{
    sqlite_stmt_t *info = sqlite_stmt_prepare(db,
        "SELECT started_utc, cpu, system, compiler, build_flags, requested_samples, clock "
        "FROM benchmark_run WHERE id = ?1 AND status = 'complete'");
    bool ok = info && sqlite_stmt_bind_int64(info, 1, run) && sqlite_stmt_step(info) == SQLITE_STEP_ROW;
    string_t *out = ok ? string_new() : NULL;
    if (out) {
        string_append_format(out, "\nBenchmark run **%ld**, %s (UTC).\n\nMachine: %s.\n\nSystem: %s.\n\n"
            "Compiler: %s; build flags: %s.\n\nMedian per call from %d timed batches.\n\nTiming method: %s.\n\n"
            "Argument parsing, output validation, disposal and database writes are outside timing.\n"
            "Timings use spaces for thousands grouping and a decimal point; bit counts are ungrouped.\n"
            "Inputs show the actual operands, including +0.125i for permitted complex arguments; integer orders remain real.\n"
            "Parenthesised qualifiers describe parameter-specific workloads of the same public function.\n"
            "`number-double` includes generic number dispatch; the other fixed profiles call qfloat/qcomplex directly.\n"
            "Requested multiprecision bits do not guarantee that every algorithm achieves that accuracy.\n"
            "The historical profile keys `mpfr` and `mpc` identify native MARS real/complex calculations.\n"
            "Actual external-library timings, when measured, appear separately below.\n"
            "Operations and precision columns with only unsupported results are omitted; — denotes an unsupported cell.\n"
            "Failures and timeouts remain visible. † marks a retained slowdown outlier.\n",
            run, sqlite_stmt_column_text(info, 0), sqlite_stmt_column_text(info, 1), sqlite_stmt_column_text(info, 2),
            sqlite_stmt_column_text(info, 3), sqlite_stmt_column_text(info, 4),
            sqlite_stmt_column_int(info, 5), sqlite_stmt_column_text(info, 6));
    }
    sqlite_stmt_finalize(info);
    if (out && latest)
        string_append_cstr(out,
            "\nCatalogue coverage comes from the full run above. Each timing cell uses the newest completed "
            "observation for the identical operands, profile and precision in the same machine, CPU, system, "
            "compiler, build flags and timing protocol. New failures and timeouts replace earlier successes; "
            "retained outlier flags are preserved. Filtered confirmations may have different sample counts, "
            "recorded with their run in the benchmark database. Explicit run reports remain historical.\n");
    static const struct { const char *key, *number_heading; } backends[] = {
        {"number-double", "number / double precision"},
        {"qfloat", NULL},
        {"qcomplex", NULL},
        {"mpfr", "number / multi-precision floating point"},
        {"mpc", "number / multi-precision complex floating point"},
        {"exact-integer", "number / unrestricted integer"},
        {"exact-fraction", "number / unrestricted fraction"}
    };
    bool number_module = !strcmp(module, "number");
    for (size_t i = 0; ok && i < sizeof backends / sizeof *backends; ++i) {
        bool selected = !strcmp(module, "all") || (number_module && backends[i].number_heading) ||
            !strcmp(module, backends[i].key);
        const char *heading = number_module ? backends[i].number_heading :
                              benchmark_backend_exact(backends[i].key) ? benchmark_backend_title(backends[i].key) : NULL;
        if (selected && number_module && !strcmp(backends[i].key, "exact-fraction")) {
            string_append_cstr(out,
                "\n### number / unrestricted fraction\n\n"
                "`number_t` uses native exact rational arithmetic. The operands below have large integer\n"
                "numerators and denominators; parsing and canonical reduction precede timing. Every result\n"
                "is checked to remain an exact fraction. Arithmetic cost depends on operand sizes and\n"
                "cancellation, rather than a floating-point precision. These workloads use a 16384-bit\n"
                "rational size budget so intermediate results remain exact; general transcendental\n"
                "functions usually require inexact real or complex results.\n\n");
            heading = "";
        }
        if (selected) ok = benchmark_backend_table(db, run, latest, backends[i].key, heading, out);
    }
    if (ok) ok = benchmark_report_references(db, run, latest, module, out);
    if (!ok) { string_free(out); return NULL; }
    return out;
}

/* Preserve the full catalogue while allowing automatic refreshes to include later paired confirmations. */
int benchmark_report(const string_t *root, sqlite_t *db, long run, bool update)
{
    bool latest_comparisons = update && !run;
    if (!run) {
        const char *query = update
            ? "SELECT max(b.id) FROM benchmark_run AS b WHERE b.status = 'complete' AND b.filter = '' "
              "AND (SELECT count(*) FROM benchmark_result WHERE run_id = b.id) = "
              "(SELECT count(*) FROM benchmark_operation) * (SELECT count(*) FROM benchmark_profile)"
            : "SELECT max(id) FROM benchmark_run WHERE status = 'complete'";
        sqlite_stmt_t *latest = sqlite_stmt_prepare(db, query);
        if (latest && sqlite_stmt_step(latest) == SQLITE_STEP_ROW) run = (long)sqlite_stmt_column_int64(latest, 0);
        sqlite_stmt_finalize(latest);
    }
    if (!run) { fputs("No completed benchmark run is available.\n", stderr); return 1; }
    if (!update) {
        string_t *out = benchmark_document(db, run, false, "all");
        bool ok = out && fputs(string_c_str(out), stdout) != EOF;
        string_free(out);
        return ok ? 0 : 1;
    }
    static const struct { const char *path, *module; } guides[] = {
        {"docs/benchmarks.md", "all"}, {"docs/number.md", "number"},
        {"docs/qfloat.md", "qfloat"}, {"docs/qcomplex.md", "qcomplex"}
    };
    string_t *directory = checks_path(root, "docs");
    file_t *staging = file_create_temp_directory(directory);
    string_free(directory);
    if (!staging) return 1;
    file_t *prepared[4] = {0}, *destinations[4] = {0};
    bool ok = true;
    for (unsigned i = 0; ok && i < 4; ++i) {
        string_t *path = checks_path(root, guides[i].path), *source = checks_read(path);
        string_t *content = benchmark_document(db, run, latest_comparisons, guides[i].module);
        const char *text = source ? string_c_str(source) : "";
        const char *begin = strstr(text, "<!-- MARS-BENCHMARKS:BEGIN -->");
        const char *end = begin ? strstr(begin, "<!-- MARS-BENCHMARKS:END -->") : NULL;
        ok = content && begin && end && !strstr(begin + 1, "<!-- MARS-BENCHMARKS:BEGIN -->") &&
             !strstr(end + 1, "<!-- MARS-BENCHMARKS:END -->");
        string_t *replacement = ok ? checks_slice(source, 0,
            (size_t)(begin - text) + strlen("<!-- MARS-BENCHMARKS:BEGIN -->")) : NULL;
        if (replacement) {
            checks_append(replacement, content);
            string_append_cstr(replacement, "\n");
            string_t *tail = checks_slice(source, (size_t)(end - text),
                                          string_byte_length(source) - (size_t)(end - text));
            checks_append(replacement, tail);
            string_free(tail);
            string_t *temporary = string_sprintf("%s/%u.md", file_path(staging), i);
            prepared[i] = file_new(temporary);
            destinations[i] = file_new(path);
            ok = prepared[i] && destinations[i] && file_write_all_text(prepared[i], replacement);
            string_free(temporary);
        }
        string_free(replacement); string_free(content); string_free(source); string_free(path);
    }
    for (unsigned i = 0; ok && i < 4; ++i) ok = file_move(prepared[i], destinations[i], true);
    for (unsigned i = 0; i < 4; ++i) {
        if (prepared[i] && file_exists(prepared[i])) (void)file_delete(prepared[i]);
        file_free(prepared[i]); file_free(destinations[i]);
    }
    if (!file_remove_directory(staging)) ok = false;
    file_free(staging);
    if (!ok) fputs("Cannot refresh benchmark tables: check markers, completed run and document permissions.\n", stderr);
    else if (latest_comparisons)
        printf("Benchmark tables refreshed from run %ld; timings include newer completed observations and pairs.\n", run);
    else printf("Benchmark tables refreshed from run %ld.\n", run);
    return ok ? 0 : 1;
}
