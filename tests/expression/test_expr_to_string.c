/**
 * @file test_expr_to_string.c
 * @brief Expression rendering and reparsing regression helpers.
 *
 * Checks native, executable and TeX output and supports parse-value or expected-failure comparisons. It protects
 * mathematical presentation and its round-trip contract.
 *
 * Used by the project test harness for regression verification. Select cases through tests/test_config.json and
 * run suites sequentially; this source is not part of the installed library.
 */

#include "format-t.h"
#include "string-t.h"
#include "json-t.h"
#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "internal/expr_internal.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expression/expr_internal.h"
#include "test_database.h"
#include "test_expr.h"

typedef struct {
    char *label;
    char *tex;
} TeX_preview_entry_t;

static TeX_preview_entry_t *g_TeX_preview_entries = NULL;
static size_t g_TeX_preview_count = 0u;
static size_t g_TeX_preview_cap = 0u;
static int g_TeX_preview_cleanup_registered = 0;

static void TeX_preview_cleanup(void)
{
    size_t i;

    for (i = 0u; i < g_TeX_preview_count; ++i) {
        free(g_TeX_preview_entries[i].label);
        free(g_TeX_preview_entries[i].tex);
    }
    free(g_TeX_preview_entries);
    g_TeX_preview_entries = NULL;
    g_TeX_preview_count = 0u;
    g_TeX_preview_cap = 0u;
}

static char *TeX_preview_strdup(const char *s)
{
    size_t n;
    char *copy;

    if (!s)
        return NULL;

    n = strlen(s) + 1u;
    copy = malloc(n);
    if (!copy)
        return NULL;
    memcpy(copy, s, n);
    return copy;
}

static char *TeX_preview_path_from_source(const char *source_file)
{
    size_t len = strlen(source_file);
    char *path = malloc(len + 5u);

    if (!path)
        return NULL;

    memcpy(path, source_file, len + 1u);
    if (len >= 2u && strcmp(path + len - 2u, ".c") == 0)
        strcpy(path + len - 2u, ".tex");
    else
        strcat(path, ".tex");

    return path;
}

static void TeX_preview_write_escaped(FILE *f, const char *s)
{
    const char *p;

    if (!s)
        return;

    for (p = s; *p; ++p) {
        switch (*p) {
            case '\\':
                fputs("\\textbackslash{}", f);
                break;
            case '{':
                fputs("\\{", f);
                break;
            case '}':
                fputs("\\}", f);
                break;
            case '_':
                fputs("\\_", f);
                break;
            case '^':
                fputs("\\^{}", f);
                break;
            case '%':
                fputs("\\%", f);
                break;
            case '&':
                fputs("\\&", f);
                break;
            case '#':
                fputs("\\#", f);
                break;
            case '$':
                fputs("\\$", f);
                break;
            default:
                fputc(*p, f);
                break;
        }
    }
}

static void TeX_preview_emit_case(const char *source_file, const char *label, const char *tex)
{
    char *path;
    FILE *f;
    size_t i;

    if (!label || !tex)
        return;

    if (!g_TeX_preview_cleanup_registered) {
        atexit(TeX_preview_cleanup);
        g_TeX_preview_cleanup_registered = 1;
    }

    if (g_TeX_preview_count == g_TeX_preview_cap) {
        size_t new_cap = g_TeX_preview_cap == 0u ? 8u : g_TeX_preview_cap * 2u;
        TeX_preview_entry_t *new_entries = realloc(g_TeX_preview_entries, new_cap * sizeof(*new_entries));
        if (!new_entries)
            return;
        g_TeX_preview_entries = new_entries;
        g_TeX_preview_cap = new_cap;
    }

    g_TeX_preview_entries[g_TeX_preview_count].label = TeX_preview_strdup(label);
    g_TeX_preview_entries[g_TeX_preview_count].tex = TeX_preview_strdup(tex);
    if (!g_TeX_preview_entries[g_TeX_preview_count].label || !g_TeX_preview_entries[g_TeX_preview_count].tex) {
        free(g_TeX_preview_entries[g_TeX_preview_count].label);
        free(g_TeX_preview_entries[g_TeX_preview_count].tex);
        g_TeX_preview_entries[g_TeX_preview_count].label = NULL;
        g_TeX_preview_entries[g_TeX_preview_count].tex = NULL;
        return;
    }
    ++g_TeX_preview_count;

    path = TeX_preview_path_from_source(source_file);
    if (!path)
        return;

    f = fopen(path, "wb");
    if (!f) {
        free(path);
        return;
    }

    fprintf(f, "\\documentclass{article}\n");
    fprintf(f, "\\usepackage{amsmath}\n");
    fprintf(f, "\\usepackage[margin=1in]{geometry}\n");
    fprintf(f, "\\begin{document}\n");
    fprintf(f, "\\section*{Generated TeX Samples}\n");
    fprintf(f, "\\noindent Source: \\texttt{");
    TeX_preview_write_escaped(f, source_file);
    fprintf(f, "}\n\n");

    for (i = 0u; i < g_TeX_preview_count; ++i) {
        fprintf(f, "\\subsection*{Sample %zu}\n", i + 1u);
        fprintf(f, "\\noindent\\texttt{");
        TeX_preview_write_escaped(f, g_TeX_preview_entries[i].label);
        fprintf(f,
                "}\n"
                "\\begin{flushleft}\n"
                "$\\displaystyle %s$\n"
                "\\end{flushleft}\n\n",
                g_TeX_preview_entries[i].tex);
    }

    fprintf(f, "\\end{document}\n");
    fclose(f);
    free(path);
}

/* ------------------------------------------------------------------------- */
/* expr_to_string Tests                                                        */
/* ------------------------------------------------------------------------- */

/* Detect whether a string is multiline */
static int is_multiline(const char *s)
{
    return s && strchr(s, '\n');
}

/* Print aligned multiline blocks */
static void print_multiline(const char *label, const char *s)
{
    /* Pad label to fixed width so got/want align */
    int base_indent = fprintf(stderr, "  %-8s ", label);

    if (!s) {
        fprintf(stderr, "(null)\n");
        return;
    }

    size_t pos = 0u;
    size_t len = strlen(s);
    int first = 1;

    while (pos < len) {
        size_t line_len;

        if (!first) {
            /* indent continuation lines to same column */
            for (int i = 0; i < base_indent; i++)
                fputc(' ', stderr);
        }

        line_len = strcspn(&s[pos], "\n");
        if (pos + line_len < len) {
            fwrite(&s[pos], 1, line_len + 1u, stderr);
            pos += line_len + 1u;
        } else {
            fprintf(stderr, "%s\n", &s[pos]);
            break;
        }

        first = 0;
    }
}

/* PASS with optional separator */
void to_string_pass(const char *msg, const char *got, const char *want)
{
    fprintf(stderr, C_BOLD C_GREEN "PASS " C_RESET "%s\n" C_RESET, msg);

    int multi = is_multiline(got) || is_multiline(want);

    print_multiline("got", got);

    if (multi)
        fprintf(stderr, "  ───────────────────────────────\n");

    print_multiline("want", want);
}

void to_string_fail(const char *file, int line, int col, const char *msg, const char *got, const char *want)
{
    fprintf(stderr, C_BOLD C_RED "FAIL" C_RESET " %s: " C_RED "%s:%d:%d\n" C_RESET, msg, file, line, col);

    int multi = is_multiline(got) || is_multiline(want);

    print_multiline("got", got);

    if (multi)
        fprintf(stderr, "  ───────────────────────────────\n");

    print_multiline("want", want);
    TEST_FAIL();
}

/* Compare two strings ignoring trailing whitespace */
int str_eq(const char *a, const char *b)
{
    size_t la = strlen(a);
    size_t lb = strlen(b);

    while (la > 0 && (a[la - 1] == '\n' || a[la - 1] == '\r' || a[la - 1] == ' ' || a[la - 1] == '\t'))
        --la;

    while (lb > 0 && (b[lb - 1] == '\n' || b[lb - 1] == '\r' || b[lb - 1] == ' ' || b[lb - 1] == '\t'))
        --lb;

    return la == lb && memcmp(a, b, la) == 0;
}

typedef struct {
    char *buf;
    size_t len;
    size_t cap;
} test_sbuf_t;

static int test_sbuf_reserve(test_sbuf_t *b, size_t extra)
{
    size_t need = b->len + extra + 1u;
    char *next;

    if (need <= b->cap)
        return 1;

    size_t cap = b->cap ? b->cap : 128u;
    while (cap < need)
        cap *= 2u;

    next = realloc(b->buf, cap);
    if (!next)
        return 0;

    b->buf = next;
    b->cap = cap;
    return 1;
}

static int test_sbuf_putn(test_sbuf_t *b, const char *s, size_t n)
{
    if (!test_sbuf_reserve(b, n))
        return 0;

    memcpy(b->buf + b->len, s, n);
    b->len += n;
    b->buf[b->len] = '\0';
    return 1;
}

static int test_sbuf_puts(test_sbuf_t *b, const char *s)
{
    return test_sbuf_putn(b, s, strlen(s));
}

static int test_sbuf_putc(test_sbuf_t *b, char c)
{
    return test_sbuf_putn(b, &c, 1u);
}

static char *test_sbuf_steal(test_sbuf_t *b)
{
    char *out;

    if (!b->buf) {
        b->buf = malloc(1u);
        if (!b->buf)
            return NULL;
        b->buf[0] = '\0';
    }

    out = b->buf;
    b->buf = NULL;
    b->len = 0u;
    b->cap = 0u;
    return out;
}

static char *test_copy_range(const char *first, const char *last)
{
    size_t n = (size_t)(last - first);
    char *out = malloc(n + 1u);

    if (!out)
        return NULL;

    memcpy(out, first, n);
    out[n] = '\0';
    return out;
}

static char *test_trim_copy_range(const char *first, const char *last)
{
    size_t start = 0u;
    size_t end = (size_t)(last - first);

    while (start < end && (first[start] == ' ' || first[start] == '\t'))
        start++;
    while (end > start && (first[end - 1u] == ' ' || first[end - 1u] == '\t'))
        end--;
    return test_copy_range(&first[start], &first[end]);
}

static char *test_c_style_body_from_legacy(const char *body)
{
    test_sbuf_t out = {0};

    for (size_t pos = 0u; body[pos] != '\0'; ++pos) {
        if (body[pos] == '*' || body[pos] == '/') {
            if (!test_sbuf_puts(&out, body[pos] == '*' ? "." : "/")) {
                free(out.buf);
                return NULL;
            }
        } else if (!test_sbuf_putc(&out, body[pos])) {
            free(out.buf);
            return NULL;
        }
    }

    return test_sbuf_steal(&out);
}

typedef struct {
    char *name;
    char *value;
    int is_const;
} test_legacy_binding_t;

static int test_legacy_binding_is_const_name(const char *name, const char *value)
{
    if (!name)
        return 0;

    if (strcmp(name, "π") == 0 || strcmp(name, "τ") == 0 || strcmp(name, "@tau") == 0)
        return 1;
    if (strcmp(name, "e") == 0)
        return value && strncmp(value, "2.718281828", 11u) == 0;
    if (strcmp(name, "[pi]") == 0 || strcmp(name, "[tau]") == 0 || strcmp(name, "[2pi]") == 0)
        return 1;
    if (strncmp(name, "c", 1u) == 0 && strstr(name, "\xE2\x82"))
        return 1;

    return 0;
}

static int test_legacy_arg_is_const(const char *name, const test_legacy_binding_t *bindings, size_t nbindings)
{
    for (size_t i = 0u; i < nbindings; ++i) {
        if (bindings[i].is_const && strcmp(bindings[i].name, name) == 0)
            return 1;
    }
    return 0;
}

static int test_emit_c_arg_list(test_sbuf_t *out, const char *args, int typed, const test_legacy_binding_t *bindings,
                                size_t nbindings)
{
    size_t len = args ? strlen(args) : 0u;
    size_t pos = 0u;
    int first = 1;

    if (!args || !*args)
        return test_sbuf_puts(out, typed ? "void" : "");

    while (pos < len) {
        size_t start = pos;
        size_t end;
        char *name;

        while (pos < len && args[pos] != ',')
            pos++;
        end = pos;

        name = test_trim_copy_range(&args[start], &args[end]);
        if (!name)
            return 0;

        if (!first && !test_sbuf_puts(out, ", ")) {
            free(name);
            return 0;
        }
        if (typed && test_legacy_arg_is_const(name, bindings, nbindings) && !test_sbuf_puts(out, "const ")) {
            free(name);
            return 0;
        }
        if (!test_sbuf_puts(out, name)) {
            free(name);
            return 0;
        }

        free(name);
        first = 0;
        if (pos < len && args[pos] == ',')
            pos++;
        while (pos < len && (args[pos] == ' ' || args[pos] == '\t'))
            pos++;
    }

    return 1;
}

static int test_emit_c_variable_bindings(test_sbuf_t *out, const char *args, const test_legacy_binding_t *bindings,
                                         size_t nbindings)
{
    size_t len = args ? strlen(args) : 0u;
    size_t pos = 0u;

    while (pos < len) {
        size_t start = pos;
        size_t end;
        char *name;
        const char *value = "NAN";

        while (pos < len && args[pos] != ',')
            pos++;
        end = pos;
        name = test_trim_copy_range(&args[start], &args[end]);
        if (!name)
            return 0;

        for (size_t i = 0u; i < nbindings; ++i) {
            if (strcmp(bindings[i].name, name) == 0) {
                value = bindings[i].value;
                break;
            }
        }
        if (test_legacy_arg_is_const(name, bindings, nbindings) && !test_sbuf_puts(out, "const ")) {
            free(name);
            return 0;
        }
        if (!test_sbuf_puts(out, name) || !test_sbuf_puts(out, " = ") ||
            !test_sbuf_puts(out, strcmp(value, "NAN") == 0 || strcmp(value, "?") == 0 ? "?" : value) ||
            !test_sbuf_puts(out, ".\n")) {
            free(name);
            return 0;
        }

        free(name);
        if (pos < len && args[pos] == ',')
            pos++;
        while (pos < len && (args[pos] == ' ' || args[pos] == '\t'))
            pos++;
    }

    return 1;
}

static char *test_legacy_function_want_to_c(const char *legacy)
{
    test_legacy_binding_t bindings[64];
    size_t nbindings = 0u;
    const char *line = legacy;
    char *args = NULL;
    char *body = NULL;
    char *body_c = NULL;
    test_sbuf_t out = {0};

    memset(bindings, 0, sizeof(bindings));

    while (line && line[0] != '\0') {
        const char *eol = strchr(line, '\n');
        const char *end = eol ? eol : line + strlen(line);

        if ((size_t)(end - line) >= 5u && memcmp(line, "expr(", 5u) == 0) {
            const char *args_start = line + 5;
            const char *args_end = strstr(args_start, ") = ");
            if (!args_end)
                goto fail;
            args = test_copy_range(args_start, args_end);
            body = test_copy_range(args_end + 4, end);
            if (!args || !body)
                goto fail;
        } else if ((size_t)(end - line) >= 6u && memcmp(line, "return", 6u) == 0) {
            /* Rebuilt from the parsed expr() signature. */
        } else {
            const char *eq = strstr(line, " = ");
            if (eq && eq < end && nbindings < sizeof(bindings) / sizeof(bindings[0])) {
                bindings[nbindings].name = test_trim_copy_range(line, eq);
                bindings[nbindings].value = test_trim_copy_range(eq + 3, end);
                if (!bindings[nbindings].name || !bindings[nbindings].value)
                    goto fail;
                bindings[nbindings].is_const =
                    test_legacy_binding_is_const_name(bindings[nbindings].name, bindings[nbindings].value);
                ++nbindings;
            }
        }

        line = eol ? eol + 1 : end;
    }

    if (!body)
        goto fail;

    body_c = test_c_style_body_from_legacy(body);
    if (!body_c)
        goto fail;

    if (!test_sbuf_puts(&out, "expression expr(") || !test_emit_c_arg_list(&out, args, 1, bindings, nbindings) ||
        !test_sbuf_puts(&out, ") {\n") || !test_sbuf_puts(&out, "    return ") || !test_sbuf_puts(&out, body_c) ||
        !test_sbuf_puts(&out, ".\n}\n\n") || !test_emit_c_variable_bindings(&out, args, bindings, nbindings) ||
        !test_sbuf_puts(&out, "output(expr(") || !test_emit_c_arg_list(&out, args, 0, bindings, nbindings) ||
        !test_sbuf_puts(&out, "))."))
        goto fail;

    for (size_t i = 0; i < nbindings; ++i) {
        free(bindings[i].name);
        free(bindings[i].value);
    }
    free(args);
    free(body);
    free(body_c);
    return test_sbuf_steal(&out);

fail:
    for (size_t i = 0; i < nbindings; ++i) {
        free(bindings[i].name);
        free(bindings[i].value);
    }
    free(args);
    free(body);
    free(body_c);
    free(out.buf);
    return NULL;
}

static void test_to_string_basic_const_expr(void)
{
    expr_t *c = test_expr_new_const_d(3.5);
    char *got = expr_to_string(c, style_EXPRESSION);

    const char *want = "3.5";

    if (str_eq(got, want))
        to_string_pass("basic const (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "basic const (EXPR)", got, want);

    free(got);
    expr_free(c);
}

static void test_to_string_basic_const_func(void)
{
    expr_t *c = test_expr_new_const_d(3.5);
    char *got = expr_to_string(c, style_FUNCTION);

    const char *want = "expression expr() {\n"
                         "    return 3.5.\n"
                         "}\n"
                         "\n"
                         "output(expr()).";

    if (str_eq(got, want))
        to_string_pass("basic const (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "basic const (FUNC)", got, want);

    free(got);
    expr_free(c);
}

void test_to_string_basic_const(void)
{
    TEST_RUN_SUBTEST(test_to_string_basic_const_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_basic_const_func, NULL);
}

/* ============================================================
 * BASIC VAR
 * ============================================================ */

static void test_to_string_basic_var_expr(void)
{
    expr_t *x = test_expr_new_named_var_d(42.0, "x");
    char *got = expr_to_string(x, style_EXPRESSION);

    const char *want = "{ x | x = 42 }";

    if (str_eq(got, want))
        to_string_pass("basic var (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "basic var (EXPR)", got, want);

    free(got);
    expr_free(x);
}

static void test_to_string_basic_var_func(void)
{
    expr_t *x = test_expr_new_named_var_d(42.0, "x");
    expr_t *unknown = expr_new_named_var(NUM_NAN, "x");
    char *got = expr_to_string(x, style_FUNCTION);
    char *unknown_got = expr_to_string(unknown, style_FUNCTION);

    const char *want = "expression expr(x) {\n"
                         "    return x.\n"
                         "}\n"
                         "\n"
                         "x = 42.\n"
                         "output(expr(x)).";
    const char *unknown_want = "expression expr(x) {\n"
                                 "    return x.\n"
                                 "}\n"
                                 "\n"
                                 "x = ?.\n"
                                 "output(expr(x)).";

    if (str_eq(got, want))
        to_string_pass("basic var (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "basic var (FUNC)", got, want);

    if (str_eq(unknown_got, unknown_want))
        to_string_pass("unknown basic var (FUNC)", unknown_got, unknown_want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "unknown basic var (FUNC)", unknown_got, unknown_want);

    free(unknown_got);
    free(got);
    expr_free(unknown);
    expr_free(x);
}

void test_to_string_basic_var(void)
{
    TEST_RUN_SUBTEST(test_to_string_basic_var_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_basic_var_func, NULL);
}

static void test_to_string_basic_var_TeX(void)
{
    const struct {
        const char *name;
        const char *TeX;
    } cases[] = {
        {"x0",    "x_{0}"},
        {"time",  "\\mathit{time}"},
        {"theta", "\\mathit{theta}"},
        {"θ",     "\\theta"},
        {"time₁", "\\mathit{time_{1}}"},
    };

    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        expr_t *x = test_expr_new_named_var_d(42.0, cases[i].name);
        char *got = expr_to_string(x, style_LATEX);
        char want[256];

        snprintf(want, sizeof(want), "\\left\\{ %s \\;\\middle|\\; %s = 42 \\right\\}", cases[i].TeX, cases[i].TeX);
        TeX_preview_emit_case(__FILE__, cases[i].name, got);
        if (str_eq(got, want))
            to_string_pass(cases[i].name, got, want);
        else
            to_string_fail(__FILE__, __LINE__, 1, cases[i].name, got, want);

        free(got);
        expr_free(x);
    }
}

static void test_to_string_nested_transcendental_TeX(void)
{
    expr_t *x = test_expr_new_named_var_d(1.0, "x0");
    expr_t *y = test_expr_new_named_var_d(2.0, "y1");
    expr_t *xy = expr_mul(x, y);
    expr_t *sin_xy = expr_sin(xy);
    expr_t *exp_term = expr_exp(sin_xy);
    expr_t *log_y = expr_log(y);
    expr_t *x_log_y = expr_mul(x, log_y);
    expr_t *f = expr_add(exp_term, x_log_y);
    char *got = expr_to_string(f, style_LATEX);

    const char *want = "\\left\\{ e^{\\sin(x_{0}\\mkern-2mu y_{1})} + x_{0}\\mkern-2mu \\ln(y_{1}) "
                         "\\;\\middle|\\; x_{0} = 1, y_{1} = 2 \\right\\}";

    TeX_preview_emit_case(__FILE__, "nested transcendental (TEX)", got);

    if (str_eq(got, want))
        to_string_pass("nested transcendental (TEX)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "nested transcendental (TEX)", got, want);

    free(got);
    expr_free(f);
    expr_free(x_log_y);
    expr_free(log_y);
    expr_free(exp_term);
    expr_free(sin_xy);
    expr_free(xy);
    expr_free(x);
    expr_free(y);
}

static void test_to_string_atan_TeX(void)
{
    expr_t *x = test_expr_new_named_var_d(1.0, "x");
    expr_t *f = expr_atan(x);
    char *got = expr_to_TeX_body(f);
    const char *want = "\\arctan(x)";

    if (str_eq(got, want))
        to_string_pass("arctan (TEX)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "arctan (TEX)", got, want);

    free(got);
    expr_free(f);
    expr_free(x);
}

static void test_to_string_nested_quotient_pow_TeX(void)
{
    expr_t *x = test_expr_new_named_var_d(2.0, "x0");
    expr_t *y = test_expr_new_named_var_d(3.0, "y1");
    expr_t *x2 = expr_pow_d(x, 2.0);
    expr_t *y2 = expr_pow_d(y, 2.0);
    expr_t *sum = expr_add(x2, y2);
    expr_t *den = expr_add_d(y, 1.0);
    expr_t *frac = expr_div(sum, den);
    expr_t *f = expr_log(frac);
    char *got = expr_to_string(f, style_LATEX);

    const char *want = "\\left\\{ \\ln(\\frac{x_{0}^{2} + y_{1}^{2}}{y_{1} + 1}) "
                         "\\;\\middle|\\; x_{0} = 2, y_{1} = 3 \\right\\}";

    TeX_preview_emit_case(__FILE__, "nested quotient pow (TEX)", got);

    if (str_eq(got, want))
        to_string_pass("nested quotient pow (TEX)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "nested quotient pow (TEX)", got, want);

    free(got);
    expr_free(f);
    expr_free(frac);
    expr_free(den);
    expr_free(sum);
    expr_free(y2);
    expr_free(x2);
    expr_free(x);
    expr_free(y);
}

static void test_to_string_log10_TeX(void)
{
    expr_t *x = test_expr_new_named_var_d(100.0, "x0");
    expr_t *f = expr_log10(x);
    char *got_TeX = expr_to_string(f, style_LATEX);
    char *got_expression = expr_to_string(f, style_EXPRESSION);
    char *got_function = expr_to_string(f, style_FUNCTION);

    const char *want_TeX = "\\left\\{ \\lg(x_{0}) \\;\\middle|\\; x_{0} = 100 \\right\\}";
    const char *want_expression = "{ lg(x₀) | x₀ = 100 }";
    const char *want_function = "expression expr(x₀) {\n"
                                  "    return lg(x₀).\n"
                                  "}\n"
                                  "\n"
                                  "x₀ = 100.\n"
                                  "output(expr(x₀)).";

    TeX_preview_emit_case(__FILE__, "log10 (TEX)", got_TeX);

    if (str_eq(got_TeX, want_TeX))
        to_string_pass("log10 canonical lg name (TEX)", got_TeX, want_TeX);
    else
        to_string_fail(__FILE__, __LINE__, 1, "log10 canonical lg name (TEX)", got_TeX, want_TeX);

    if (str_eq(got_expression, want_expression))
        to_string_pass("log10 canonical lg name (EXPR)", got_expression, want_expression);
    else
        to_string_fail(__FILE__, __LINE__, 1, "log10 canonical lg name (EXPR)", got_expression, want_expression);

    if (str_eq(got_function, want_function))
        to_string_pass("log10 canonical lg name (FUNC)", got_function, want_function);
    else
        to_string_fail(__FILE__, __LINE__, 1, "log10 canonical lg name (FUNC)", got_function, want_function);

    free(got_function);
    free(got_expression);
    free(got_TeX);
    expr_free(f);
    expr_free(x);
}

static void test_to_string_exp_unit_fraction_root_TeX(void)
{
    expr_t *eighth = expr_new_const(NUM_ONE_EIGHTH);
    expr_t *f = expr_exp(eighth);
    char *got = f ? expr_to_string(f, style_LATEX) : NULL;
    const char *want = "\\sqrt[8]{e}";

    if (str_eq(got, want))
        to_string_pass("exp unit fraction renders as TeX root", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "exp unit fraction renders as TeX root", got ? got : "(null)", want);

    free(got);
    expr_free(f);
    expr_free(eighth);
}

static void test_to_string_parsed_exp_unit_fraction_root_TeX(void)
{
    expr_t *f = expr_from_string("{ exp(1/8) }", NULL);
    char *got = f ? expr_to_string(f, style_LATEX) : NULL;
    const char *want = "\\sqrt[8]{e}";

    if (str_eq(got, want))
        to_string_pass("parsed exp unit fraction renders as TeX root", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "parsed exp unit fraction renders as TeX root", got ? got : "(null)",
                       want);

    free(got);
    expr_free(f);
}

static void test_to_string_numeric_factor_before_fractional_power_TeX(void)
{
    expr_t *f = expr_from_string("{ 5*5^(1/3) }", NULL);
    char *got = f ? expr_to_string(f, style_LATEX) : NULL;
    const char *want = "5 \\times 5^{\\frac{1}{3}}";

    if (str_eq(got, want))
        to_string_pass("numeric factor before fractional power is unambiguous (TEX)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "numeric factor before fractional power is unambiguous (TEX)",
                       got ? got : "(null)", want);

    free(got);
    expr_free(f);
}

static void test_to_string_symbolic_constants_TeX(void)
{
    expr_t *f = expr_from_string("{ exp(@pi*i*3/2*x) }", NULL);
    char *got = f ? expr_to_string(f, style_LATEX) : NULL;

    const char *want = "\\left\\{ e^{\\pi\\mkern-2mu i\\mkern-2mu \\frac{3}{2}\\mkern-2mu x} "
                         "\\;\\middle|\\; x = ? \\right\\}";

    TeX_preview_emit_case(__FILE__, "symbolic constants (TEX)", got);

    if (str_eq(got, want))
        to_string_pass("symbolic constants (TEX)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "symbolic constants (TEX)", got, want);

    free(got);
    expr_free(f);
}

static void test_to_string_symbolic_constant_quotient_TeX(void)
{
    expr_t *f = expr_from_string("{ 1/pi }", NULL);
    char *got = f ? expr_to_string(f, style_LATEX) : NULL;

    const char *want = "\\frac{1}{\\pi}";

    TeX_preview_emit_case(__FILE__, "symbolic constant quotient (TEX)", got);

    if (str_eq(got, want))
        to_string_pass("symbolic constant quotient (TEX)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "symbolic constant quotient (TEX)", got, want);

    free(got);
    expr_free(f);
}

static void test_to_string_lambert_w_TeX(void)
{
    expr_t *x0 = test_expr_new_named_var_d(1.0, "x0");
    expr_t *x1 = test_expr_new_named_var_s("-0.2", "x1");
    expr_t *w0 = expr_lambert_W0(x0);
    expr_t *wm1 = expr_lambert_Wm1(x1);
    char *got_w0 = expr_to_string(w0, style_LATEX);
    char *got_wm1 = expr_to_string(wm1, style_LATEX);

    const char *want_w0 = "\\left\\{ W_{0}(x_{0}) \\;\\middle|\\; x_{0} = 1 \\right\\}";
    const char *want_wm1 = "\\left\\{ W_{-1}(x_{1}) \\;\\middle|\\; x_{1} = -0.2 \\right\\}";

    TeX_preview_emit_case(__FILE__, "lambert W0 (TEX)", got_w0);
    TeX_preview_emit_case(__FILE__, "lambert W-1 (TEX)", got_wm1);

    if (str_eq(got_w0, want_w0))
        to_string_pass("lambert W0 (TEX)", got_w0, want_w0);
    else
        to_string_fail(__FILE__, __LINE__, 1, "lambert W0 (TEX)", got_w0, want_w0);

    if (str_eq(got_wm1, want_wm1))
        to_string_pass("lambert W-1 (TEX)", got_wm1, want_wm1);
    else
        to_string_fail(__FILE__, __LINE__, 1, "lambert W-1 (TEX)", got_wm1, want_wm1);

    free(got_w0);
    free(got_wm1);
    expr_free(w0);
    expr_free(wm1);
    expr_free(x0);
    expr_free(x1);
}

static void test_to_string_gammainv_TeX(void)
{
    expr_t *f = expr_from_string("{ lgamma(x) - ln(5) | x = gammainv(5) }", NULL);
    char *got = f ? expr_to_string(f, style_LATEX) : NULL;

    const char *want = "\\left\\{ \\ln\\Gamma(x) - \\ln(5) \\;\\middle|\\; "
                         "x = \\Gamma_0^{-1}(5) \\right\\}";

    TeX_preview_emit_case(__FILE__, "gammainv inverse gamma (TEX)", got);

    if (str_eq(got, want))
        to_string_pass("gammainv inverse gamma (TEX)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "gammainv inverse gamma (TEX)", got, want);

    free(got);
    expr_free(f);
}

static void test_to_string_gamma_polygamma_standard_names(void)
{
    expr_t *f = expr_from_string("{ gamma(x) + digamma(x) + trigamma(x) + polygamma(2, x) | x = 3 }", NULL);
    expr_t *second = expr_from_string("{ gamma(x)*(trigamma(x)+digamma(x)^2) | x = 2 }", NULL);
    char *got_expr = f ? expr_to_string(f, style_EXPRESSION) : NULL;
    char *got_TeX = f ? expr_to_string(f, style_LATEX) : NULL;
    char *got_func = f ? expr_to_string(f, style_FUNCTION) : NULL;
    char *got_second_TeX = second ? expr_to_string(second, style_LATEX) : NULL;

    const char *want_expr = "{ Γ(x) + ψ⁽⁰⁾(x) + ψ⁽¹⁾(x) + ψ⁽²⁾(x) | x = 3 }";
    const char *want_TeX = "\\left\\{ \\Gamma(x) + \\psi^{(0)}(x) + \\psi^{(1)}(x) + \\psi^{(2)}(x) "
                             "\\;\\middle|\\; x = 3 \\right\\}";
    const char *want_func = "expression expr(x) {\n"
                              "    return gamma(x) + digamma(x) + trigamma(x) + polygamma(2, x).\n"
                              "}\n"
                              "\n"
                              "x = 3.\n"
                              "output(expr(x)).";
    const char *want_second_TeX = "\\left\\{ \\Gamma(x)\\mkern-2mu \\left(\\psi^{(1)}(x) + "
                                    "\\psi^{(0)}(x)^{2}\\right) \\;\\middle|\\; x = 2 \\right\\}";

    if (str_eq(got_expr, want_expr))
        to_string_pass("gamma/polygamma standard names (EXPR)", got_expr, want_expr);
    else
        to_string_fail(__FILE__, __LINE__, 1, "gamma/polygamma standard names (EXPR)", got_expr, want_expr);

    if (str_eq(got_TeX, want_TeX))
        to_string_pass("gamma/polygamma standard names (TEX)", got_TeX, want_TeX);
    else
        to_string_fail(__FILE__, __LINE__, 1, "gamma/polygamma standard names (TEX)", got_TeX, want_TeX);

    if (str_eq(got_func, want_func))
        to_string_pass("gamma/polygamma standard names (FUNCTION)", got_func, want_func);
    else
        to_string_fail(__FILE__, __LINE__, 1, "gamma/polygamma standard names (FUNCTION)", got_func, want_func);

    if (str_eq(got_second_TeX, want_second_TeX))
        to_string_pass("gamma second derivative polygamma power (TEX)", got_second_TeX, want_second_TeX);
    else
        to_string_fail(__FILE__, __LINE__, 1, "gamma second derivative polygamma power (TEX)", got_second_TeX,
                       want_second_TeX);

    free(got_expr);
    free(got_TeX);
    free(got_func);
    free(got_second_TeX);
    expr_free(f);
    expr_free(second);
}

static void test_to_string_non_simple_var_bracketed_expr(void)
{
    expr_t *v = test_expr_new_named_var_d(42.0, "a0b0");
    char *got = expr_to_string(v, style_EXPRESSION);

    const char *want = "{ [a0b₀] | [a0b₀] = 42 }";

    if (str_eq(got, want))
        to_string_pass("non-simple var bracketed (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "non-simple var bracketed (EXPR)", got, want);

    free(got);
    expr_free(v);
}

static void test_to_string_non_simple_var_bracketed_func(void)
{
    expr_t *v = test_expr_new_named_var_d(42.0, "a0b0");
    char *got = expr_to_string(v, style_FUNCTION);

    const char *want = "expression expr([a0b₀]) {\n"
                         "    return [a0b₀].\n"
                         "}\n"
                         "\n"
                         "[a0b₀] = 42.\n"
                         "output(expr([a0b₀])).";

    if (str_eq(got, want))
        to_string_pass("non-simple var bracketed (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "non-simple var bracketed (FUNC)", got, want);

    free(got);
    expr_free(v);
}

void test_to_string_non_simple_var_bracketed(void)
{
    TEST_RUN_SUBTEST(test_to_string_non_simple_var_bracketed_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_non_simple_var_bracketed_func, NULL);
}

/* ============================================================
 * ADDITION
 * ============================================================ */

static void test_to_string_addition_expr(void)
{
    expr_t *x = test_expr_new_named_var_d(1, "x");
    expr_t *y = test_expr_new_named_var_d(2, "y");
    expr_t *f = expr_add(x, y);

    char *got = expr_to_string(f, style_EXPRESSION);
    const char *want = "{ x + y | x = 1, y = 2 }";

    if (str_eq(got, want))
        to_string_pass("addition (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "addition (EXPR)", got, want);

    free(got);
    expr_free(x);
    expr_free(y);
    expr_free(f);
}

static void test_to_string_addition_func(void)
{
    expr_t *x = test_expr_new_named_var_d(1, "x");
    expr_t *y = test_expr_new_named_var_d(2, "y");
    expr_t *f = expr_add(x, y);

    char *got = expr_to_string(f, style_FUNCTION);
    const char *want = "expression expr(x, y) {\n"
                         "    return x + y.\n"
                         "}\n"
                         "\n"
                         "x = 1.\n"
                         "y = 2.\n"
                         "output(expr(x, y)).";

    if (str_eq(got, want))
        to_string_pass("addition (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "addition (FUNC)", got, want);

    free(got);
    expr_free(x);
    expr_free(y);
    expr_free(f);
}

void test_to_string_addition(void)
{
    TEST_RUN_SUBTEST(test_to_string_addition_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_addition_func, NULL);
}

static void test_to_string_wrapped_TeX_aligned_subtraction(void)
{
    expr_t *x = test_expr_new_named_var_d(1, "x");
    expr_t *y = test_expr_new_named_var_d(2, "y");
    expr_t *z = test_expr_new_named_var_d(3, "z");
    expr_t *neg_y = expr_neg(y);
    expr_t *x_minus_y = expr_add(x, neg_y);
    expr_t *f = expr_add(x_minus_y, z);
    char *got = expr_to_TeX_body_wrapped(f, 1u);
    const char *want = "aligned wrapped TeX with subtraction, not + -";

    if (got && strstr(got, "\\begin{aligned}[t]") && strstr(got, "\\\\") && strstr(got, "{} - y") &&
        !strstr(got, "+ -"))
        to_string_pass("wrapped TeX aligned subtraction", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "wrapped TeX aligned subtraction", got, want);

    free(got);
    expr_free(f);
    expr_free(x_minus_y);
    expr_free(neg_y);
    expr_free(x);
    expr_free(y);
    expr_free(z);
}

static void test_to_string_wrapped_TeX_distributes_scale(void)
{
    expr_t *x = test_expr_new_named_var_d(1, "x");
    expr_t *y = test_expr_new_named_var_d(2, "y");
    expr_t *z = test_expr_new_named_var_d(3, "z");
    expr_t *k = test_expr_new_named_var_d(4, "k");
    expr_t *neg_y = expr_neg(y);
    expr_t *x_minus_y = expr_add(x, neg_y);
    expr_t *sum = expr_add(x_minus_y, z);
    expr_t *f = expr_mul(k, sum);
    char *got = expr_to_TeX_body_wrapped(f, 1u);
    const char *want = "scaled wrapped TeX distributes factor without tall delimiters";

    if (got && strstr(got, "\\begin{aligned}[t]") && strstr(got, "k\\mkern-2mu x") &&
        strstr(got, "{} - k\\mkern-2mu y") && strstr(got, "{} + k\\mkern-2mu z") &&
        !strstr(got, "\\left(\\begin{aligned}"))
        to_string_pass("wrapped TeX distributes scale", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "wrapped TeX distributes scale", got, want);

    free(got);
    expr_free(f);
    expr_free(sum);
    expr_free(x_minus_y);
    expr_free(neg_y);
    expr_free(x);
    expr_free(y);
    expr_free(z);
    expr_free(k);
}

static void test_to_string_negative_rhs_expr(void)
{
    expr_t *x = test_expr_new_named_var_d(2, "x");
    expr_t *y = test_expr_new_named_var_d(3, "y");
    expr_t *z = test_expr_new_named_var_d(4, "z");
    expr_t *neg_y = expr_neg(y);
    expr_t *frac = expr_div(neg_y, z);
    expr_t *f = expr_sub(x, frac);
    char *got = expr_to_string(f, style_EXPRESSION);
    const char *want = "{ x + y/z | x = 2, y = 3, z = 4 }";

    if (str_eq(got, want))
        to_string_pass("negative rhs quotient (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "negative rhs quotient (EXPR)", got, want);

    free(got);
    expr_free(neg_y);
    expr_free(frac);
    expr_free(f);
    expr_free(x);
    expr_free(y);
    expr_free(z);
}

static void test_to_string_double_negative_expr(void)
{
    expr_t *x = test_expr_new_named_var_d(2, "x");
    expr_t *y = test_expr_new_named_var_d(3, "y");
    expr_t *neg_y = expr_neg(y);
    expr_t *f = expr_sub(x, neg_y);
    char *got = expr_to_string(f, style_EXPRESSION);
    const char *want = "{ x + y | x = 2, y = 3 }";

    if (str_eq(got, want))
        to_string_pass("double negative rhs (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "double negative rhs (EXPR)", got, want);

    free(got);
    expr_free(neg_y);
    expr_free(f);
    expr_free(x);
    expr_free(y);
}

static void test_to_string_nested_negative_rhs_expr(void)
{
    expr_t *a = test_expr_new_named_var_d(5, "a");
    expr_t *b = test_expr_new_named_var_d(6, "b");
    expr_t *one = test_expr_new_const_d(1);
    expr_t *two = test_expr_new_const_d(2);
    expr_t *two_over_a = expr_div(two, a);
    expr_t *inner = expr_sub(one, two_over_a);
    expr_t *neg_inner = expr_neg(inner);
    expr_t *neg_inner_over_a = expr_div(neg_inner, a);
    expr_t *minus_two = test_expr_new_const_d(-2);
    expr_t *rhs = expr_div(neg_inner_over_a, b);
    expr_t *lhs = expr_div(minus_two, a);
    expr_t *f = expr_sub(lhs, rhs);
    char *got = expr_to_string(f, style_EXPRESSION);
    const char *want = "{ -2/a + (1 - 2/a)/a/b | a = 5, b = 6 }";

    if (str_eq(got, want))
        to_string_pass("nested negative rhs quotient (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "nested negative rhs quotient (EXPR)", got, want);

    free(got);
    expr_free(f);
    expr_free(lhs);
    expr_free(rhs);
    expr_free(minus_two);
    expr_free(neg_inner_over_a);
    expr_free(neg_inner);
    expr_free(inner);
    expr_free(two_over_a);
    expr_free(two);
    expr_free(one);
    expr_free(a);
    expr_free(b);
}

/* ============================================================
 * NESTED MUL + ADD
 * ============================================================ */

static void test_to_string_nested_mul_add_expr(void)
{
    expr_t *x = test_expr_new_named_var_d(2, "x");
    expr_t *y = test_expr_new_named_var_d(3, "y");
    expr_t *z = test_expr_new_named_var_d(4, "z");

    expr_t *xy = expr_mul(x, y);
    expr_t *f = expr_add(xy, z);
    expr_t *simp = expr_simplify(f);

    char *got = expr_to_string(simp, style_EXPRESSION);
    const char *want = "{ xy + z | z = 4, x = 2, y = 3 }";

    if (str_eq(got, want))
        to_string_pass("nested mul+add (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "nested mul+add (EXPR)", got, want);

    free(got);
    expr_free(simp);
    expr_free(xy);
    expr_free(x);
    expr_free(y);
    expr_free(z);
    expr_free(f);
}

static void test_to_string_nested_mul_add_func(void)
{
    expr_t *x = test_expr_new_named_var_d(2, "x");
    expr_t *y = test_expr_new_named_var_d(3, "y");
    expr_t *z = test_expr_new_named_var_d(4, "z");

    expr_t *xy = expr_mul(x, y);
    expr_t *f = expr_add(xy, z);
    expr_t *simp = expr_simplify(f);

    char *got = expr_to_string(simp, style_FUNCTION);
    const char *want = "expression expr(z, x, y) {\n"
                         "    return z + x.y.\n"
                         "}\n"
                         "\n"
                         "z = 4.\n"
                         "x = 2.\n"
                         "y = 3.\n"
                         "output(expr(z, x, y)).";

    if (str_eq(got, want))
        to_string_pass("nested mul+add (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "nested mul+add (FUNC)", got, want);

    free(got);
    expr_free(simp);
    expr_free(xy);
    expr_free(x);
    expr_free(y);
    expr_free(z);
    expr_free(f);
}

static void test_to_string_polynomial_degree_order_expr(void)
{
    struct {
        const char *label;
        const char *source;
        const char *want;
    } cases[] = {{"polynomial terms sort by degree in x then y", "{ y^2+x*y+x^2 | x = ?, y = ? }",
                  "{ x² + xy + y² | y = ?, x = ? }"},
                 {"polynomial terms sort lexicographically across variables",
                  "{ c*y^3+b*x*y^2+a*x*y+x^2 | x = ?, y = ?; a = ?, b = ?, c = ? }",
                  "{ x² + bxy² + axy + cy³ | y = ?, x = ?; c = ?, b = ?, a = ? }"},
                 {"polynomial terms sort by x then y then z", "{ y*z^2+x*z+x*y^2+x^2 | x = ?, y = ?, z = ? }",
                  "{ x² + xy² + xz + yz² | y = ?, z = ?, x = ? }"}};

    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        expr_t *f = expr_from_string(cases[i].source, NULL);
        char *got = f ? expr_to_string(f, style_EXPRESSION) : NULL;

        if (got && str_eq(got, cases[i].want))
            to_string_pass(cases[i].label, got, cases[i].want);
        else
            to_string_fail(__FILE__, __LINE__, 1, cases[i].label, got, cases[i].want);

        free(got);
        expr_free(f);
    }
}

static void test_to_string_binary_integer_superscripts(void)
{
    static const struct { const char *base; long exponent; const char *expected; } cases[] = {
        {"x",     3L, "x³"},
        {"x",    12L, "x¹²"},
        {"x+1",   4L, "(x + 1)⁴"},
        {"x",    -3L, "1/x³"},
        {"x+1",  -2L, "1/(x + 1)²"}
    };
    for (size_t i = 0u; i < sizeof cases / sizeof *cases; ++i) {
        expr_bindings_t *bindings = NULL, *copied_bindings = NULL;
        expr_t *base = expr_from_string(cases[i].base, &bindings);
        expr_t *exponent = expr_const_long(cases[i].exponent);
        expr_t *power = expr_pow_xp(base, exponent);
        char *native = expr_to_string(power, style_UNBOUND);
        char *function = expr_to_string(power, style_FUNCTION);
        bool matched = native && !strcmp(native, cases[i].expected);
        bool executable = function && strstr(function, "^") && !strstr(function, "³") && !strstr(function, "⁴");
        expr_t *copied = native ? expr_from_string(native, &copied_bindings) : NULL;
        expr_set_val(expr_bindings_get(bindings, "x"), NUM_ONE);
        expr_set_val(expr_bindings_get(copied_bindings, "x"), NUM_ONE);
        number_t expected_value = expr_eval(power), copied_value = copied ? expr_eval(copied) : num_clone(NUM_NAN);
        bool round_trip = copied && num_eq(expected_value, copied_value);
        num_destroy(&copied_value); num_destroy(&expected_value);
        printf("  binary integer power: %s\n", native ? native : "NULL");
        expr_free(copied); expr_bindings_free(copied_bindings);
        free(function); free(native);
        expr_free(power); expr_free(exponent); expr_free(base);
        expr_bindings_free(bindings);
        ASSERT_TRUE(matched);
        ASSERT_TRUE(executable);
        ASSERT_TRUE(round_trip);
    }
    expr_t *x = expr_new_named_var(NUM_NAN, "x"), *n = expr_new_named_const(NUM_TWO, "n");
    expr_t *power = expr_pow_xp(x, n);
    char *native = expr_to_string(power, style_UNBOUND);
    bool symbolic = native && !strcmp(native, "x^n");
    free(native); expr_free(power); expr_free(n); expr_free(x);
    ASSERT_TRUE(symbolic);
}

static void test_to_string_series_ascending_powers(void)
{
    static const struct {
        const char *base;
        long sign;
    } cases[] = {{"x", 1L}, {"x", -1L}, {"x-1", 1L}, {"t", 1L}};
    static const struct {
        style_t style;
        const char *second;
        const char *sixth;
    } styles[] = {{style_UNBOUND, "²", "⁶"}, {style_LATEX, "^{2}", "^{6}"}, {style_FUNCTION, "^2", "^6"}};
    for (size_t i = 0u; i < sizeof(cases) / sizeof(*cases); ++i) {
        expr_t *base = expr_from_string(cases[i].base, NULL);
        expr_t *second_power = expr_mul_simplify_owned(expr_clone(base), expr_clone(base));
        expr_t *fourth_power = expr_mul_simplify_owned(expr_clone(second_power), expr_clone(second_power));
        expr_t *sixth_power = expr_mul_simplify_owned(expr_clone(fourth_power), expr_clone(second_power));
        expr_t *constant = expr_const_long(7L * cases[i].sign);
        expr_t *second_term = expr_mul_long(second_power, 3L * cases[i].sign);
        expr_t *sixth_term = expr_mul_long(sixth_power, 5L);
        expr_t *partial = expr_add(sixth_term, second_term);
        expr_t *polynomial = expr_add(partial, constant);
        expr_t *argument = expr_mul_simplify_owned(expr_clone(sixth_power), expr_clone(base));
        expr_t *remainder = expr_new_arbitrary_function("O", argument);
        /* Put the remainder first to check that presentation does not depend on construction order. */
        expr_t *series = expr_add(remainder, polynomial);
        for (size_t j = 0u; j < sizeof(styles) / sizeof(*styles); ++j) {
            char *text = expr_to_string(series, styles[j].style);
            printf("Series ordering (%s, style %d): %s\n", cases[i].base, (int)styles[j].style,
                   text ? text : "NULL");
            ASSERT_NOT_NULL(text);
            const char *constant = text ? strstr(text, "7") : NULL;
            const char *second = constant ? strstr(constant, styles[j].second) : NULL;
            const char *sixth = second ? strstr(second, styles[j].sixth) : NULL;
            const char *tail = sixth ? strstr(sixth, "O") : NULL;
            ASSERT_NOT_NULL(constant);
            ASSERT_NOT_NULL(second);
            ASSERT_NOT_NULL(sixth);
            ASSERT_NOT_NULL(tail);
            free(text);
        }
        expr_free(series);
        expr_free(remainder);
        expr_free(argument);
        expr_free(polynomial);
        expr_free(partial);
        expr_free(sixth_term);
        expr_free(second_term);
        expr_free(constant);
        expr_free(sixth_power);
        expr_free(fourth_power);
        expr_free(second_power);
        expr_free(base);
    }
}

void test_to_string_nested_mul_add(void)
{
    TEST_RUN_SUBTEST(test_to_string_nested_mul_add_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_nested_mul_add_func, NULL);
    TEST_RUN_SUBTEST(test_to_string_polynomial_degree_order_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_series_ascending_powers, NULL);
    TEST_RUN_SUBTEST(test_to_string_binary_integer_superscripts, NULL);
}

static void test_to_string_atan2_expr(void)
{
    expr_t *x = test_expr_new_named_var_d(2, "x");
    expr_t *y = test_expr_new_named_var_d(3, "y");

    expr_t *f = expr_atan2(x, y);

    char *got = expr_to_string(f, style_EXPRESSION);
    const char *want = "{ atan2(x, y) | x = 2, y = 3 }";

    if (str_eq(got, want))
        to_string_pass("atan2 (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "atan2 (EXPR)", got, want);

    free(got);
    expr_free(x);
    expr_free(y);
    expr_free(f);
}

static void test_to_string_atan2_func(void)
{
    expr_t *x = test_expr_new_named_var_d(2, "x");
    expr_t *y = test_expr_new_named_var_d(3, "y");

    expr_t *f = expr_atan2(x, y);

    char *got = expr_to_string(f, style_FUNCTION);
    const char *want = "expression expr(x, y) {\n"
                         "    return atan2(x, y).\n"
                         "}\n"
                         "\n"
                         "x = 2.\n"
                         "y = 3.\n"
                         "output(expr(x, y)).";

    if (str_eq(got, want))
        to_string_pass("atan2 (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "atan2 (FUNC)", got, want);

    free(got);
    expr_free(x);
    expr_free(y);
    expr_free(f);
}

void test_to_string_atan2(void)
{
    TEST_RUN_SUBTEST(test_to_string_atan2_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_atan2_func, NULL);
}

/* ============================================================
 * POW SUPERSCRIPT
 * ============================================================ */

static void test_to_string_pow_superscript_expr(void)
{
    expr_t *x = test_expr_new_named_var_d(2, "x");
    expr_t *f = expr_pow_d(x, 3);

    char *got = expr_to_string(f, style_EXPRESSION);
    const char *want = "{ x³ | x = 2 }";

    if (str_eq(got, want))
        to_string_pass("pow superscript (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "pow superscript (EXPR)", got, want);

    free(got);
    expr_free(x);
    expr_free(f);
}

static void test_to_string_pow_superscript_func(void)
{
    expr_t *x = test_expr_new_named_var_d(2, "x");
    expr_t *f = expr_pow_d(x, 3);

    char *got = expr_to_string(f, style_FUNCTION);
    const char *want = "expression expr(x) {\n"
                         "    return x^3.\n"
                         "}\n"
                         "\n"
                         "x = 2.\n"
                         "output(expr(x)).";

    if (str_eq(got, want))
        to_string_pass("pow superscript (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "pow superscript (FUNC)", got, want);

    free(got);
    expr_free(x);
    expr_free(f);
}

static void test_to_string_complex_const_pow_expr(void)
{
    number_t n = num_create_from_string("1 + 2i");
    expr_t *base = expr_new_const(n);
    expr_t *pow = expr_pow_d(base, 6.0);
    expr_t *f = expr_add_d(pow, 1.0);
    char *got = expr_to_string(f, style_EXPRESSION);
    const char *want = "(1 + 2i)⁶ + 1";

    if (str_eq(got, want))
        to_string_pass("complex const power base (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "complex const power base (EXPR)", got, want);

    free(got);
    expr_free(f);
    expr_free(pow);
    expr_free(base);
    num_destroy(&n);
}

static void test_to_string_complex_const_pow_func(void)
{
    number_t n = num_create_from_string("1 + 2i");
    expr_t *base = expr_new_const(n);
    expr_t *pow = expr_pow_d(base, 6.0);
    expr_t *f = expr_add_d(pow, 1.0);
    char *got = expr_to_string(f, style_FUNCTION);
    const char *want = "expression expr() {\n"
                         "    return (1 + 2i)^6 + 1.\n"
                         "}\n"
                         "\n"
                         "output(expr()).";

    if (str_eq(got, want))
        to_string_pass("complex const power base (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "complex const power base (FUNC)", got, want);

    free(got);
    expr_free(f);
    expr_free(pow);
    expr_free(base);
    num_destroy(&n);
}

static void test_to_string_complex_const_pow_TeX(void)
{
    number_t n = num_create_from_string("1 + 2i");
    expr_t *base = expr_new_const(n);
    expr_t *pow = expr_pow_d(base, 6.0);
    expr_t *f = expr_add_d(pow, 1.0);
    char *got = expr_to_string(f, style_LATEX);
    const char *want = "\\left(1 + 2i\\right)^{6} + 1";

    if (str_eq(got, want))
        to_string_pass("complex const power base (TEX)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "complex const power base (TEX)", got, want);

    free(got);
    expr_free(f);
    expr_free(pow);
    expr_free(base);
    num_destroy(&n);
}

static void test_to_string_parsed_complex_const_pow_TeX(void)
{
    expr_t *f = expr_from_string("{ (1 + 2i)^6 + 1 }", NULL);
    char *got = f ? expr_to_string(f, style_LATEX) : NULL;
    const char *want = "118 + 44\\mkern-2mu i";

    if (str_eq(got, want))
        to_string_pass("parsed complex const power base (TEX)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "parsed complex const power base (TEX)", got, want);

    free(got);
    expr_free(f);
}

static void test_to_string_parsed_complex_const_pow_expr(void)
{
    expr_t *f = expr_from_string("{ (1 + 2i)^6 + 1 }", NULL);
    char *got = f ? expr_to_string(f, style_EXPRESSION) : NULL;
    const char *want = "118 + 44i";

    if (str_eq(got, want))
        to_string_pass("parsed complex const power base (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "parsed complex const power base (EXPR)", got, want);

    free(got);
    expr_free(f);
}

static void test_to_string_power_base_is_grouped_TeX(void)
{
    expr_t *a = test_expr_new_named_var_d(2, "a");
    expr_t *x = test_expr_new_named_var_d(3, "x");
    expr_t *neg_x = expr_neg(x);
    expr_t *inner = expr_pow_xp(a, neg_x);
    expr_t *f = expr_pow(inner, &NUM_TWO);
    char *got = expr_to_string(f, style_LATEX);
    const char *want = "\\left\\{ \\left(a^{-x}\\right)^{2} \\;\\middle|\\; "
                         "a = 2, x = 3 \\right\\}";

    if (str_eq(got, want))
        to_string_pass("power base is grouped (TEX)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "power base is grouped (TEX)", got, want);

    free(got);
    expr_free(f);
    expr_free(inner);
    expr_free(neg_x);
    expr_free(x);
    expr_free(a);
}

static void test_to_string_negative_const_power_base_is_grouped(void)
{
    expr_t *f = expr_from_string("{ (-1)^k | k = NAN }", NULL);
    char *expression = f ? expr_to_string(f, style_EXPRESSION) : NULL;
    char *function = f ? expr_to_string(f, style_FUNCTION) : NULL;
    const char *want = "(-1)^k";

    if (expression && function && strstr(expression, want) && strstr(function, want))
        to_string_pass("negative constant power base is grouped", expression, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "negative constant power base is grouped",
                       expression ? expression : function, want);

    free(function);
    free(expression);
    expr_free(f);
}

static void test_to_string_power_of_power_simplifies_expr(void)
{
    expr_t *f = expr_from_string("{ (a^(-x))² | x = NAN; a = NAN }", NULL);
    expr_t *simp = f ? expr_simplify(f) : NULL;
    char *got = simp ? expr_to_string(simp, style_EXPRESSION) : NULL;
    const char *want = "{ a^(-2x) | x = ?; a = ? }";

    if (str_eq(got, want))
        to_string_pass("power of power simplifies (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "power of power simplifies (EXPR)", got, want);

    free(got);
    expr_free(simp);
    expr_free(f);
}

static void test_to_string_powered_exponent_TeX(void)
{
    expr_t *f = expr_from_string("{ a^(x^2) | x = NAN; a = NAN }", NULL);
    char *got = f ? expr_to_string(f, style_LATEX) : NULL;
    const char *want = "\\left\\{ a^{x^{2}} \\;\\middle|\\; "
                         "x = ?; a = ? \\right\\}";

    if (str_eq(got, want))
        to_string_pass("powered exponent renders without double superscript (TEX)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "powered exponent renders without double superscript (TEX)", got, want);

    free(got);
    expr_free(f);
}

void test_to_string_pow_superscript(void)
{
    TEST_RUN_SUBTEST(test_to_string_pow_superscript_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_pow_superscript_func, NULL);
    TEST_RUN_SUBTEST(test_to_string_complex_const_pow_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_complex_const_pow_func, NULL);
    TEST_RUN_SUBTEST(test_to_string_complex_const_pow_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_parsed_complex_const_pow_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_parsed_complex_const_pow_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_power_base_is_grouped_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_negative_const_power_base_is_grouped, NULL);
    TEST_RUN_SUBTEST(test_to_string_power_of_power_simplifies_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_powered_exponent_TeX, NULL);
}

/* ============================================================
 * UNARY SIN
 * ============================================================ */

static void test_to_string_unary_sin_expr(void)
{
    expr_t *x = test_expr_new_named_var_d(0.5, "x");
    expr_t *f = expr_sin(x);

    char *got = expr_to_string(f, style_EXPRESSION);
    const char *want = "{ sin(x) | x = 0.5 }";

    if (str_eq(got, want))
        to_string_pass("unary sin (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "unary sin (EXPR)", got, want);

    free(got);
    expr_free(x);
    expr_free(f);
}

static void test_to_string_unary_sin_func(void)
{
    expr_t *x = test_expr_new_named_var_d(0.5, "x");
    expr_t *f = expr_sin(x);

    char *got = expr_to_string(f, style_FUNCTION);
    const char *want = "expression expr(x) {\n"
                         "    return sin(x).\n"
                         "}\n"
                         "\n"
                         "x = 0.5.\n"
                         "output(expr(x)).";

    if (str_eq(got, want))
        to_string_pass("unary sin (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "unary sin (FUNC)", got, want);

    free(got);
    expr_free(x);
    expr_free(f);
}

void test_to_string_unary_sin(void)
{
    TEST_RUN_SUBTEST(test_to_string_unary_sin_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_unary_sin_func, NULL);
}

static void test_to_string_unary_sqrt_expr(void)
{
    expr_t *x = test_expr_new_named_var_d(4.0, "x");
    expr_t *f = expr_sqrt(x);
    char *got = expr_to_string(f, style_EXPRESSION);
    const char *want = "{ √x | x = 4 }";

    if (str_eq(got, want))
        to_string_pass("unary sqrt (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "unary sqrt (EXPR)", got, want);

    free(got);
    expr_free(x);
    expr_free(f);
}

static void test_to_string_unary_sqrt_func(void)
{
    expr_t *x = test_expr_new_named_var_d(4.0, "x");
    expr_t *f = expr_sqrt(x);
    char *got = expr_to_string(f, style_FUNCTION);
    const char *want = "expression expr(x) {\n"
                         "    return sqrt(x).\n"
                         "}\n"
                         "\n"
                         "x = 4.\n"
                         "output(expr(x)).";

    if (str_eq(got, want))
        to_string_pass("unary sqrt (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "unary sqrt (FUNC)", got, want);

    free(got);
    expr_free(x);
    expr_free(f);
}

void test_to_string_unary_sqrt(void)
{
    TEST_RUN_SUBTEST(test_to_string_unary_sqrt_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_unary_sqrt_func, NULL);
}

/* ============================================================
 * FUNCTION STYLE (identity)
 * ============================================================ */

static void test_to_string_function_style_expr(void)
{
    expr_t *x = test_expr_new_named_var_d(10, "x");
    char *got = expr_to_string(x, style_EXPRESSION);

    const char *want = "{ x | x = 10 }";

    if (str_eq(got, want))
        to_string_pass("function style identity (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "function style identity (EXPR)", got, want);

    free(got);
    expr_free(x);
}

static void test_to_string_function_style_func(void)
{
    expr_t *x = test_expr_new_named_var_d(10, "x");
    char *got = expr_to_string(x, style_FUNCTION);

    const char *want = "expression expr(x) {\n"
                         "    return x.\n"
                         "}\n"
                         "\n"
                         "x = 10.\n"
                         "output(expr(x)).";

    if (str_eq(got, want))
        to_string_pass("function style identity (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "function style identity (FUNC)", got, want);

    free(got);
    expr_free(x);
}

static void test_to_string_function_style_signed_sum(void)
{
    expr_t *x = test_expr_new_named_var_d(1, "x");
    expr_t *three = test_expr_new_const_d(3);
    expr_t *minus_seven = test_expr_new_const_d(-7);
    expr_t *sin_x = expr_sin(x);
    expr_t *exp_sin_x = expr_exp(sin_x);
    expr_t *x2 = expr_mul(x, x);
    expr_t *three_x2 = expr_mul(three, x2);
    expr_t *sum = expr_add(exp_sin_x, three_x2);
    expr_t *f = expr_add(sum, minus_seven);
    expr_t *simp = expr_simplify(f);
    char *got = expr_to_string(simp, style_FUNCTION);

    const char *want = "expression expr(x) {\n"
                         "    return exp(sin(x)) + 3.x^2 - 7.\n"
                         "}\n"
                         "\n"
                         "x = 1.\n"
                         "output(expr(x)).";

    if (str_eq(got, want))
        to_string_pass("function style signed sum (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "function style signed sum (FUNC)", got, want);

    free(got);
    expr_free(simp);
    expr_free(x);
    expr_free(three);
    expr_free(minus_seven);
    expr_free(sin_x);
    expr_free(exp_sin_x);
    expr_free(x2);
    expr_free(three_x2);
    expr_free(sum);
    expr_free(f);
}

static void test_to_string_function_style_sub_negative_product(void)
{
    expr_t *E = test_expr_new_named_var_d(0.8, "E");
    expr_t *ecc = test_expr_new_named_var_d(0.0167, "e");
    expr_t *sin_E = expr_sin(E);
    expr_t *ecc_sin_E = expr_mul(ecc, sin_E);
    expr_t *f = expr_sub(E, ecc_sin_E);
    char *got = expr_to_string(f, style_FUNCTION);

    const char *want = "expression expr(E, e) {\n"
                         "    return E - e.sin(E).\n"
                         "}\n"
                         "\n"
                         "E = 0.8000000000000000444089209850062616.\n"
                         "e = 0.01669999999999999956701302039618894.\n"
                         "output(expr(E, e)).";

    if (str_eq(got, want))
        to_string_pass("function style negative product rhs (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "function style negative product rhs (FUNC)", got, want);

    free(got);
    expr_free(f);
    expr_free(ecc_sin_E);
    expr_free(sin_E);
    expr_free(ecc);
    expr_free(E);
}

static void test_to_string_function_style_preserves_math_names(void)
{
    /* README example: style_FUNCTION variable and constant declarations. */
    expr_t *f = expr_from_string(
        "{ tan(x*y*c0/2) | "
        "x = 3.29929295579108949982756921421358070866178174810740656177232818327906094186165, "
        "y = 3.29929295579108949982756921421358070866178174810740656177232818327906094186165; c0 = gamma }",
        NULL);
    char *got = expr_to_string(f, style_FUNCTION);

    const char *want = "expression expr(x, y, const c₀) {\n"
                         "    return tan(c₀.x.y/2).\n"
                         "}\n"
                         "\n"
                         "x = 3.29929295579108949982756921421358070866178174810740656177232818327906094186165.\n"
                         "y = 3.29929295579108949982756921421358070866178174810740656177232818327906094186165.\n"
                         "const c₀ = @eulermascheroni.\n"
                         "output(expr(x, y, c₀)).";

    if (str_eq(got, want))
        to_string_pass("function style preserves mathematical names (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "function style preserves mathematical names (FUNC)", got, want);

    free(got);
    expr_free(f);
}

static void test_to_string_function_style_extracts_variable_dependent_dag_nodes(void)
{
    expr_t *f = expr_from_string("cos(sin(x))+exp(sin(x))+ln(sin(x))+tan(sin(x))+sqrt(sin(x))+asin(sin(x))"
                                 "+cosh(sin(x))+sinh(sin(x))+tanh(sin(x))+acos(sin(x))+atan(sin(x))",
                                 NULL);
    char *got = expr_to_string(f, style_FUNCTION);
    const char *want_assignment = "    v1 = sin(x).\n";

    if (got && !strstr(got, "Intermediate expressions") && strstr(got, want_assignment) &&
        !strstr(got, "const v1 = sin(x)."))
        to_string_pass("function style extracts variable-dependent DAG nodes (FUNC)", got, want_assignment);
    else
        to_string_fail(__FILE__, __LINE__, 1, "function style extracts variable-dependent DAG nodes (FUNC)", got,
                       want_assignment);

    free(got);
    expr_free(f);
}

static void test_to_string_function_style_extracts_short_shared_dag_nodes(void)
{
    expr_t *f = expr_from_string("cos(sin(x))+exp(sin(x))", NULL);
    char *got = expr_to_string(f, style_FUNCTION);
    const char *want_assignment = "    v1 = sin(x).\n";
    const char *want_return = "    return cos(v1) + exp(v1).\n";

    if (got && !strstr(got, "Intermediate expressions") && strstr(got, want_assignment) &&
        strstr(got, want_return))
        to_string_pass("function style extracts short shared DAG nodes (FUNC)", got, want_return);
    else
        to_string_fail(__FILE__, __LINE__, 1, "function style extracts short shared DAG nodes (FUNC)", got,
                       want_return);

    free(got);
    expr_free(f);
}

static void test_to_string_function_style_extracts_shared_quotient_factor(void)
{
    expr_t *f = expr_from_string("sin(n*x/2)*cos((n+1)*x/2)/sin(x/2)", NULL);
    char *got = expr_to_string(f, style_FUNCTION);
    const char *want_assignment = "    v1 = x/2.\n";
    const char *want_return = "    return sin(n.v1).cos((n + 1).v1)/sin(v1).\n";

    if (got && strstr(got, want_assignment) && strstr(got, want_return))
        to_string_pass("function style extracts shared quotient factor (FUNC)", got, want_return);
    else
        to_string_fail(__FILE__, __LINE__, 1, "function style extracts shared quotient factor (FUNC)", got,
                       want_return);

    free(got);
    expr_free(f);
}

void test_to_string_function_style(void)
{
    TEST_RUN_SUBTEST(test_to_string_function_style_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_function_style_func, NULL);
    TEST_RUN_SUBTEST(test_to_string_function_style_signed_sum, NULL);
    TEST_RUN_SUBTEST(test_to_string_function_style_sub_negative_product, NULL);
    TEST_RUN_SUBTEST(test_to_string_function_style_preserves_math_names, NULL);
    TEST_RUN_SUBTEST(test_to_string_function_style_extracts_variable_dependent_dag_nodes, NULL);
    TEST_RUN_SUBTEST(test_to_string_function_style_extracts_short_shared_dag_nodes, NULL);
    TEST_RUN_SUBTEST(test_to_string_function_style_extracts_shared_quotient_factor, NULL);
}

static void test_to_string_floor_ceil_expr(void)
{
    expr_t *x = test_expr_new_named_var_d(1.5, "x");
    expr_t *y = test_expr_new_named_var_d(-1.5, "y");
    expr_t *floor_x = expr_floor(x);
    expr_t *ceil_y = expr_ceil(y);
    expr_t *f = expr_add(floor_x, ceil_y);
    char *got = expr_to_string(f, style_EXPRESSION);
    const char *want = "{ ⌊x⌋ + ⌈y⌉ | x = 1.5, y = -1.5 }";

    if (str_eq(got, want))
        to_string_pass("floor/ceil mathematical notation (EXPR)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "floor/ceil mathematical notation (EXPR)", got, want);

    free(got);
    expr_free(f);
    expr_free(ceil_y);
    expr_free(floor_x);
    expr_free(y);
    expr_free(x);
}

static void test_to_string_floor_ceil_func(void)
{
    expr_t *x = test_expr_new_named_var_d(1.5, "x");
    expr_t *y = test_expr_new_named_var_d(-1.5, "y");
    expr_t *floor_x = expr_floor(x);
    expr_t *ceil_y = expr_ceil(y);
    expr_t *f = expr_add(floor_x, ceil_y);
    char *got = expr_to_string(f, style_FUNCTION);
    const char *want = "expression expr(x, y) {\n"
                         "    return floor(x) + ceil(y).\n"
                         "}\n"
                         "\n"
                         "x = 1.5.\n"
                         "y = -1.5.\n"
                         "output(expr(x, y)).";

    if (str_eq(got, want))
        to_string_pass("floor/ceil function notation (FUNC)", got, want);
    else
        to_string_fail(__FILE__, __LINE__, 1, "floor/ceil function notation (FUNC)", got, want);

    free(got);
    expr_free(f);
    expr_free(ceil_y);
    expr_free(floor_x);
    expr_free(y);
    expr_free(x);
}

void test_to_string_floor_ceil(void)
{
    TEST_RUN_SUBTEST(test_to_string_floor_ceil_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_floor_ceil_func, NULL);
}

/* ============================================================
 * SPECIAL FUNCTIONS — round-trip for all 18 new ops
 * ============================================================ */

/* check_roundtrip is defined later in the from_string section */
void check_roundtrip(const char *label, expr_t *f, int line);

void test_to_string_special_functions(void)
{
    /* Unary functions */
    {
        expr_t *x = test_expr_new_named_var_d(-3.0, "x");
        check_roundtrip("to_string: abs(x)", expr_abs(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(1.5, "x");
        check_roundtrip("to_string: floor(x)", expr_floor(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(1.5, "x");
        check_roundtrip("to_string: ceil(x)", expr_ceil(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(0.5, "x");
        check_roundtrip("to_string: erf(x)", expr_erf(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(0.5, "x");
        check_roundtrip("to_string: erfc(x)", expr_erfc(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(0.5, "x");
        check_roundtrip("to_string: erfinv(x)", expr_erfinv(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(0.5, "x");
        check_roundtrip("to_string: erfcinv(x)", expr_erfcinv(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(3.0, "x");
        check_roundtrip("to_string: gamma(x)", expr_gamma(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(1.329340388179137, "x");
        check_roundtrip("to_string: gammainv(x)", expr_gammainv(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(3.0, "x");
        check_roundtrip("to_string: lgamma(x)", expr_lgamma(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(1.0, "x");
        check_roundtrip("to_string: digamma(x)", expr_digamma(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *q = test_expr_new_named_var_d(0.5, "q");
        expr_t *z = test_expr_new_named_var_d(1.0, "z");
        expr_t *f = expr_qdigamma(q, z);
        expr_t *dq = f ? expr_create_deriv(f, q) : NULL;
        expr_t *dz = f ? expr_create_deriv(f, z) : NULL;
        expr_t *q_primitive = f ? expr_integrate(f, q) : NULL;
        expr_t *z_primitive = f ? expr_integrate(f, z) : NULL;
        char *dq_text = dq ? expr_to_string(dq, style_UNBOUND) : NULL;
        char *dz_text = dz ? expr_to_string(dz, style_UNBOUND) : NULL;

        expr_retain(f); /* check_roundtrip consumes its input; retain our local owner. */
        check_roundtrip("to_string: qdigamma(q,z)", f, __LINE__);
        ASSERT_NOT_NULL(dq_text);
        ASSERT_NOT_NULL(dz_text);
        ASSERT_NOT_NULL(strstr(dq_text, "Dq(ψq(q, z))"));
        ASSERT_NOT_NULL(strstr(dz_text, "Dz(ψq(q, z))"));
        ASSERT_TRUE(expr_contains_integral_operation(q_primitive));
        ASSERT_TRUE(expr_contains_integral_operation(z_primitive));
        free(dz_text);
        free(dq_text);
        expr_free(z_primitive);
        expr_free(q_primitive);
        expr_free(dz);
        expr_free(dq);
        expr_free(f);
        expr_free(z);
        expr_free(q);
    }
    {
        expr_t *x = test_expr_new_named_var_d(1.0, "x");
        check_roundtrip("to_string: W₀(x)", expr_lambert_W0(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(-0.2, "x");
        check_roundtrip("to_string: W₋₁(x)", expr_lambert_Wm1(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(0.0, "x");
        check_roundtrip("to_string: normal_pdf(x)", expr_normal_pdf(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(0.0, "x");
        check_roundtrip("to_string: normal_cdf(x)", expr_normal_cdf(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(0.0, "x");
        check_roundtrip("to_string: normal_logpdf(x)", expr_normal_logpdf(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(1.0, "x");
        check_roundtrip("to_string: ei(x)", expr_Ei(x), __LINE__);
        expr_free(x);
    }
    {
        expr_t *x = test_expr_new_named_var_d(1.0, "x");
        check_roundtrip("to_string: e1(x)", expr_E1(x), __LINE__);
        expr_free(x);
    }
    /* Binary functions */
    {
        expr_t *x = test_expr_new_named_var_d(2.0, "x");
        expr_t *y = test_expr_new_named_var_d(3.0, "y");
        expr_t *f = expr_beta(x, y);
        expr_free(x);
        expr_free(y);
        check_roundtrip("to_string: beta(x,y)", f, __LINE__);
    }
    {
        expr_t *x = test_expr_new_named_var_d(2.0, "x");
        expr_t *y = test_expr_new_named_var_d(3.0, "y");
        expr_t *f = expr_logbeta(x, y);
        expr_free(x);
        expr_free(y);
        check_roundtrip("to_string: logbeta(x,y)", f, __LINE__);
    }
    {
        expr_t *order = test_expr_new_named_const_d(0.5, "nu");
        expr_t *x = test_expr_new_named_var_d(2.0, "x");
        expr_t *f = expr_bessel_J(order, x);
        expr_free(order);
        expr_free(x);
        check_roundtrip("to_string: BesselJ(nu,x)", f, __LINE__);
    }
    {
        expr_t *order = test_expr_new_named_const_d(0.5, "nu");
        expr_t *x = test_expr_new_named_var_d(2.0, "x");
        expr_t *f = expr_bessel_Y(order, x);
        expr_free(order);
        expr_free(x);
        check_roundtrip("to_string: BesselY(nu,x)", f, __LINE__);
    }
    {
        expr_t *x = test_expr_new_named_var_d(3.0, "x");
        expr_t *y = test_expr_new_named_var_d(4.0, "y");
        expr_t *f = expr_hypot(x, y);
        expr_free(x);
        expr_free(y);
        check_roundtrip("to_string: hypot(x,y)", f, __LINE__);
    }
    {
        expr_t *upper[] = {test_expr_new_named_const_d(0.5, "a")};
        expr_t *lower[] = {test_expr_new_named_const_d(1.5, "b")};
        expr_t *x = test_expr_new_named_var_d(0.2, "x");
        expr_t *f = expr_hypergeometric_pFq(1u, (const expr_t *const *)upper, 1u, (const expr_t *const *)lower, x);

        expr_free(x);
        expr_free(lower[0]);
        expr_free(upper[0]);
        {
            char *TeX = expr_to_string(f, style_LATEX);

            ASSERT_NOT_NULL(TeX);
            ASSERT_NOT_NULL(strstr(TeX, "{}_{1}F_{1}\\left(a; b; x\\right)"));
            ASSERT_NULL(strstr(TeX, "\\begin{matrix}"));
            free(TeX);
        }
        check_roundtrip("to_string: general pFq", f, __LINE__);
    }
    {
        expr_t *a = test_expr_new_named_const_d(1.25, "a");
        expr_t *parameters[] = {test_expr_new_named_const_d(0.5, "b1"), test_expr_new_named_const_d(1.5, "b2"),
                                test_expr_new_named_const_d(2.0, "b3")};
        expr_t *c = test_expr_new_named_const_d(2.25, "c");
        expr_t *variables[] = {test_expr_new_named_var_d(0.1, "x"), test_expr_new_named_var_d(0.2, "y"),
                               test_expr_new_named_var_d(0.3, "z")};
        expr_t *f = expr_lauricella_F(a, 3u, (const expr_t *const *)parameters, c, (const expr_t *const *)variables);

        for (size_t i = 0u; i < 3u; ++i) {
            expr_free(variables[i]);
            expr_free(parameters[i]);
        }
        expr_free(c);
        expr_free(a);
        check_roundtrip("to_string: general Lauricella FD", f, __LINE__);
    }
}

static void test_to_string_appell_f1(void)
{
    static const char *const inputs[] = {"{ appell_F1(1, 1, 1, 2, x, y) }", "{ F1(1, 1, 1, 2, x, y) }",
                                         "{ F_1(1, 1, 1, 2, x, y) }", "{ F₁(1, 1, 1, 2, x, y) }", NULL};
    const char *want_expr = "F₁(1; 1, 1; 2; x, y)";
    const char *want_func = "appellf1(1, 1, 1, 2, x, y)";
    const char *want_TeX = "F_{1}\\left(1; 1, 1; 2; x, y\\right)";

    for (size_t i = 0u; inputs[i]; ++i) {
        expr_t *f = expr_from_string(inputs[i], NULL);
        char *got_expr = f ? expr_to_string(f, style_EXPRESSION) : NULL;
        char *got_func = f ? expr_to_string(f, style_FUNCTION) : NULL;
        char *got_TeX = f ? expr_to_string(f, style_LATEX) : NULL;

        ASSERT_NOT_NULL(f);
        if (got_expr)
            to_string_pass("appell_F1 alias (EXPR)", got_expr, want_expr);
        else
            to_string_fail(__FILE__, __LINE__, 1, "appell_F1 alias (EXPR)", "(null)", want_expr);
        if (got_func)
            to_string_pass("appell_F1 alias (FUNCTION)", got_func, want_func);
        else
            to_string_fail(__FILE__, __LINE__, 1, "appell_F1 alias (FUNCTION)", "(null)", want_func);
        if (got_TeX)
            to_string_pass("appell_F1 alias (TEX)", got_TeX, want_TeX);
        else
            to_string_fail(__FILE__, __LINE__, 1, "appell_F1 alias (TEX)", "(null)", want_TeX);

        free(got_TeX);
        free(got_func);
        free(got_expr);
        expr_free(f);
    }
}

static void test_to_string_clausen(void)
{
    static const struct {
        const char *source;
        const char *expression;
        const char *function;
        const char *TeX;
    } cases[] = {
        {"Cl2(x)", "Cl₂(x)", "return clausen2(x).", "\\operatorname{Cl}_{2}(x)"},
        {"Cl(3,x)", "Cl(3, x)", "return cl(3, x).", "\\operatorname{Cl}_{3}(x)"},
        {"cl(n,x)", "Cl(n, x)", "return cl(n, x).", "\\operatorname{Cl}_{n}(x)"},
        {"cl(n+1,x)", "Cl(n + 1, x)", "return cl(n + 1, x).", "\\operatorname{Cl}_{n + 1}(x)"},
    };

    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        expr_t *expr = expr_from_string(cases[i].source, NULL);
        char *expression = expr ? expr_to_string(expr, style_UNBOUND) : NULL;
        char *function = expr ? expr_to_string(expr, style_FUNCTION) : NULL;
        char *TeX = expr ? expr_to_string(expr, style_LATEX) : NULL;
        expr_t *roundtrip = expression ? expr_from_string(expression, NULL) : NULL;
        char *roundtrip_text = roundtrip ? expr_to_string(roundtrip, style_UNBOUND) : NULL;

        ASSERT_NOT_NULL(expression);
        ASSERT_NOT_NULL(function);
        ASSERT_NOT_NULL(TeX);
        ASSERT_NOT_NULL(roundtrip_text);
        TEST_ASSERT_STR_EQ(expression, cases[i].expression);
        ASSERT_NOT_NULL(strstr(function, cases[i].function));
        ASSERT_NOT_NULL(strstr(TeX, cases[i].TeX));
        TEST_ASSERT_STR_EQ(roundtrip_text, expression);
        free(roundtrip_text);
        expr_free(roundtrip);
        free(TeX);
        free(function);
        free(expression);
        expr_free(expr);
    }
}

static void test_to_string_function_uses_lowercase_builtin_names_cases_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *expression = expr_from_string(string_c_str(row->input), NULL);
    char *function = expression ? expr_to_string(expression, style_FUNCTION) : NULL;

    ASSERT_NOT_NULL(expression);
    if (function && strstr(function, string_c_str(row->expected)))
        to_string_pass("canonical lowercase FUNCTION name", function, string_c_str(row->expected));
    else
        to_string_fail(__FILE__, __LINE__, 1, "canonical lowercase FUNCTION name", function,
                       string_c_str(row->expected));

    free(function);
    expr_free(expression);
}

static void test_to_string_function_uses_lowercase_builtin_names(void)
{
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_to_string_function_uses_lowercase_builtin_names_cases", NULL,
        test_to_string_function_uses_lowercase_builtin_names_cases_row);
}

/* ============================================================
 * TEST SUITE RUNNER
 * ============================================================ */

static void test_to_string_conjugate_overbar_TeX(void)
{
    static const struct { const char *source; const char *expected; } cases[] = {
        {"conj(A)", "\\overline{A}"},
        {"conj(x+y)", "\\overline{x + y}"},
        {"conj(A)^2", "\\overline{A}"},
        {"sqrt(conj(z)+2*z)", "\\overline{z}"}
    };
    for (size_t i = 0u; i < sizeof(cases) / sizeof(*cases); ++i) {
        expr_t *expr = expr_from_string(cases[i].source, NULL);
        char *TeX = expr ? expr_to_TeX_body(expr) : NULL;
        char *plain = expr ? expr_to_string(expr, style_UNBOUND) : NULL;
        bool ok = TeX && strstr(TeX, cases[i].expected) && !strstr(TeX, "conj") &&
                  plain && strstr(plain, "conj");
        if (i == 2u)
            ok = ok && strstr(TeX, "^{2}");
        printf("  %s -> %s\n", cases[i].source, TeX ? TeX : "NULL");
        free(plain);
        free(TeX);
        expr_free(expr);
        ASSERT_TRUE(ok);
    }
}

static void test_to_string_square_denominator(void)
{
    const size_t saved = num_get_default_prec_bits();
    static const size_t precisions[] = {53u, 256u};
    static const char *const sources[] = {
        "7/625", "-7/625", "-1957044392389164807/62500000000",
        "7/6250000000000000000000000000000000000000000"
    };
    bool ok = true;
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        num_set_default_prec_bits(precisions[p]);
        for (size_t i = 0; i < sizeof(sources) / sizeof(*sources); ++i) {
            /* The very large exact fraction needs the wider rational working budget. */
            if (p == 0 && i == 3)
                continue;
            number_t value = num_create_from_string(sources[i]);
            expr_t *atom = expr_new_const(value);
            expr_t *root = expr_sqrt(atom);
            expr_t *raw = i == 2 ? expr_mul_long(root, 10000) : expr_clone(root);
            expr_t *simplified = raw ? expr_simplify(raw) : NULL;
            char *TeX = simplified ? expr_to_TeX_body(simplified) : NULL;
            char *plain = simplified ? expr_to_string(simplified, style_EXPRESSION) : NULL;
            char *function = simplified ? expr_to_string(simplified, style_FUNCTION) : NULL;
            printf("  %zu bits: %s -> %s\n", precisions[p], sources[i], TeX ? TeX : "NULL");
            ok = ok && TeX && plain && function && !strstr(TeX, "625") && !strstr(plain, "625") &&
                 !strstr(function, "625") && strstr(TeX, "25");
            expr_t *again = simplified ? expr_simplify(simplified) : NULL;
            char *repeat = again ? expr_to_TeX_body(again) : NULL;
            ok = ok && repeat && TeX && !strcmp(repeat, TeX);
            number_t before = expr_eval(raw), after = expr_eval(simplified);
            number_t delta = num_sub(before, after), error = num_abs(delta), scale = num_abs(before);
            number_t epsilon = num_create_from_string(p ? "1/1000000000000000000000000000000000000000000000000000000000000"
                                                       : "1/1000000000000");
            number_t tolerance = num_mul(scale, epsilon);
            ok = ok && num_is_finite(after) && num_le(error, tolerance);
            num_destroy(&tolerance);
            num_destroy(&epsilon);
            num_destroy(&scale);
            num_destroy(&error);
            num_destroy(&delta);
            num_destroy(&after);
            num_destroy(&before);
            free(repeat);
            expr_free(again);
            free(function);
            free(plain);
            free(TeX);
            expr_free(simplified);
            expr_free(raw);
            expr_free(root);
            expr_free(atom);
            num_destroy(&value);
        }
        static const struct { const char *input; const char *expected; } parsed[] = {
            {"sqrt(7/625)", "\\frac{\\sqrt{7}}{25}"},
            {"sqrt(-7/625)", "\\frac{\\sqrt{-7}}{25}"},
            {"sqrt(7/626)", "626"},
            {"sqrt(0.0112)", "\\frac{\\sqrt{7}}{25}"}
        };
        for (size_t i = 0; i < sizeof(parsed) / sizeof(*parsed); ++i) {
            expr_t *raw = expr_from_string(parsed[i].input, NULL);
            expr_t *simplified = raw ? expr_simplify(raw) : NULL;
            char *TeX = simplified ? expr_to_TeX_body(simplified) : NULL;
            printf("  %zu bits: %s -> %s\n", precisions[p], parsed[i].input, TeX ? TeX : "NULL");
            ok = ok && TeX && strstr(TeX, parsed[i].expected);
            free(TeX);
            expr_free(simplified);
            expr_free(raw);
        }
        number_t inexact = num_create_from_double(0.0112);
        expr_t *atom = expr_new_const(inexact);
        expr_t *raw = expr_sqrt(atom);
        expr_t *simplified = expr_simplify(raw);
        char *before = expr_to_TeX_body(raw), *after = expr_to_TeX_body(simplified);
        ok = ok && !num_is_exact(inexact) && before && after && !strcmp(before, after);
        free(after);
        free(before);
        expr_free(simplified);
        expr_free(raw);
        expr_free(atom);
        num_destroy(&inexact);
    }
    num_set_default_prec_bits(saved);
    ASSERT_TRUE(ok);
}

static void test_to_string_exact_rational_TeX(void)
{
    static const struct { const char *source; const char *expected; bool radical; } cases[] = {
        {"1/3", "\\frac{1}{3}", false},
        {"7/16", "\\frac{7}{16}", false},
        {"30864197253/250000000000", "0.123456789012", false},
        {"-30864197253/250000000000", "-0.123456789012", false},
        {"1957044392389164807/62500000000", "31312710.278226636912", false},
        {"-1957044392389164807/62500000000", "31312710.278226636912", true}
    };
    for (size_t i = 0u; i < sizeof(cases) / sizeof(*cases); ++i) {
        number_t value = num_create_from_string(cases[i].source);
        expr_t *atom = expr_new_const(value);
        expr_t *expr = cases[i].radical ? expr_sqrt(atom) : expr_clone(atom);
        char *TeX = expr ? expr_to_TeX_body(expr) : NULL;
        bool ok = num_is_exact(value) && TeX && strstr(TeX, cases[i].expected) &&
                  (!cases[i].radical || strstr(TeX, "\\sqrt{"));
        printf("  %s -> %s\n", cases[i].source, TeX ? TeX : "NULL");
        free(TeX);
        expr_free(expr);
        expr_free(atom);
        num_destroy(&value);
        ASSERT_TRUE(ok);
    }
}

static void test_to_string_exact_rational_powers_cases_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *source = expr_from_string(string_c_str(row->input), NULL), *result = expr_simplify(source);
    number_t value = NUM_NAN, expected = num_create_from_string(string_c_str(row->expected));
    bool ok = result && expr_match_const_value(result, &value) && num_is_exact(value) && num_eq(value, expected);
    char *text = result ? expr_to_string(result, style_UNBOUND) : NULL;
    printf("  %s = %s\n", string_c_str(row->input), text ? text : "NULL");
    free(text);
    num_destroy(&expected);
    num_destroy(&value);
    expr_free(result);
    expr_free(source);
    ASSERT_TRUE(ok);
}

static void test_to_string_exact_rational_powers(void)
{
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_to_string_exact_rational_powers_cases", NULL,
        test_to_string_exact_rational_powers_cases_row);
    expr_t *symbolic = expr_from_string("{x^(3/2) | x=9}", NULL);
    expr_t *irrational = expr_from_string("2^(3/2)", NULL);
    expr_t *binding = expr_from_string("{x+c | x=?; c=9^(3/2)}", NULL);
    char *symbolic_text = expr_to_string(symbolic, style_UNBOUND);
    char *binding_text = expr_to_string(binding, style_EXPRESSION);
    number_t value = expr_eval(irrational);
    ASSERT_TRUE(symbolic_text && strstr(symbolic_text, "x") && !strstr(symbolic_text, "27"));
    ASSERT_TRUE(binding_text && strstr(binding_text, "c = 27"));
    ASSERT_TRUE(!num_is_exact(value));
    num_destroy(&value);
    free(binding_text);
    free(symbolic_text);
    expr_free(binding);
    expr_free(irrational);
    expr_free(symbolic);

    /* Retain native working before the same exact powers disappear from the result. */
    number_t nine_value = num_create_from_long(9), four_value = num_create_from_long(4);
    expr_t *nine = expr_new_const(nine_value), *four = expr_new_const(four_value);
    number_t exponent = num_create_from_frac(3, 2);
    expr_t *upper = expr_pow(nine, &exponent), *lower = expr_pow(four, &exponent);
    expr_t *sum = expr_add(upper, lower);
    string_t *working = expr_exact_power_working(sum);
    ASSERT_TRUE(working && string_find(working, " = 27") >= 0 && string_find(working, " = 8") >= 0);
    string_free(working);
    expr_free(sum);
    expr_free(lower);
    expr_free(upper);
    expr_free(four);
    expr_free(nine);
    num_destroy(&four_value);
    num_destroy(&nine_value);
    num_destroy(&exponent);
}

static void test_to_string_indexed_principal_roots_cases_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *expr = expr_from_string(string_c_str(row->input), NULL);
    char *text = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    expr_t *parsed = text ? expr_from_string(text, NULL) : NULL;
    number_t before = expr_eval(expr), after = expr_eval(parsed);
    number_t difference = num_sub(before, after), error = num_abs(difference);
    number_t tolerance = num_create_from_string("1/1000000000000");
    long before_order = 0, after_order = 0;
    bool before_family = expr_explicit_root_order(expr, &before_order);
    bool after_family = expr_explicit_root_order(parsed, &after_order);
    bool ok = expr && parsed && text && strstr(text, string_c_str(row->expected)) && num_is_finite(after) &&
              num_le(error, tolerance) && before_family == after_family && before_order == after_order;
    printf("  %s -> %s\n", string_c_str(row->input), text ? text : "NULL");
    num_destroy(&tolerance);
    num_destroy(&error);
    num_destroy(&difference);
    num_destroy(&after);
    num_destroy(&before);
    expr_free(parsed);
    free(text);
    expr_free(expr);
    ASSERT_TRUE(ok);
}

static void test_to_string_indexed_principal_roots_invalid_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *expr = expr_from_string(string_c_str(row->input), NULL);
    bool rejected = expr == NULL;
    expr_free(expr);
    ASSERT_TRUE(rejected);
}

static void test_to_string_indexed_principal_roots(void)
{
    expr_t *quarter = expr_from_string("1/4", NULL), *half = expr_new_const(NUM_HALF);
    expr_t *raw = expr_pow_xp(quarter, half), *simplified = expr_simplify(raw);
    number_t exact = NUM_NAN;
    bool folded = expr_match_const_value(simplified, &exact) && num_is_exact(exact) && num_eq(exact, NUM_HALF);
    num_destroy(&exact);
    expr_free(simplified); expr_free(raw); expr_free(half); expr_free(quarter);
    ASSERT_TRUE(folded);

    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_to_string_indexed_principal_roots_cases", NULL,
        test_to_string_indexed_principal_roots_cases_row);
    /* Unsupported numeric orders remain readable function calls, not overflowing radical indices. */
    expr_t *large = expr_from_string("root(x,2147483648)", NULL);
    char *large_text = large ? expr_to_string(large, style_UNBOUND) : NULL;
    bool large_ok = large_text && !strcmp(large_text, "root(x, 2147483648)");
    free(large_text);
    expr_free(large);
    ASSERT_TRUE(large_ok);
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_to_string_indexed_principal_roots_invalid", NULL,
        test_to_string_indexed_principal_roots_invalid_row);
}

static void test_to_string_compact_product_quotient_TeX_sources_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *expr = expr_from_string(string_c_str(row->input), NULL);
    char *TeX = expr ? expr_to_TeX_body(expr) : NULL;
    char *native = expr ? expr_to_string(expr, style_UNBOUND) : NULL;
    const char *slash = native ? strchr(native, '/') : NULL;
    const char *sum = native ? strpbrk(native, "+-") : NULL;
    bool numerator_first = slash && sum && sum < slash;
    const char *cursor = TeX && !strncmp(TeX, "\\frac{", 6) ? TeX + 5 : NULL;
    /* A single complete fraction must contain both the coefficient and its sum. */
    for (unsigned part = 0; cursor && part < 2; ++part) {
        unsigned depth = 0;
        if (*cursor != '{') {
            cursor = NULL;
            break;
        }
        do {
            if (*cursor == '{') ++depth;
            if (*cursor == '}') --depth;
            ++cursor;
        } while (*cursor && depth);
        if (depth) cursor = NULL;
    }
    bool complete = cursor && !*cursor;
    printf("Compact quotient: %s -> %s\n", string_c_str(row->input), TeX ? TeX : "(null)");
    free(TeX);
    free(native);
    expr_free(expr);
    ASSERT_TRUE(complete);
    ASSERT_TRUE(numerator_first);
}

static void test_to_string_compact_product_quotient_TeX(void)
{
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_to_string_compact_product_quotient_TeX_sources", NULL,
        test_to_string_compact_product_quotient_TeX_sources_row);
}

static void test_to_string_complex_projection_TeX_cases_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *expr = expr_from_string(string_c_str(row->input), NULL);
    char *TeX = expr ? expr_to_TeX_body(expr) : NULL;
    string_t *expected = string_sprintf("\\mathfrak{%s}", string_c_str(row->expected));
    bool ok = TeX && expected && strstr(TeX, string_c_str(expected)) && !strstr(TeX, "\\operatorname") &&
              strstr(TeX, "\\mathopen{}\\left\\{");
    if (ok && strchr(string_c_str(row->input), '*'))
        ok = strstr(TeX, "\\,") && !strstr(TeX, "\\mkern-2mu");
    printf("  %s -> %s\n", string_c_str(row->input), TeX ? TeX : "NULL");
    string_free(expected);
    free(TeX);
    expr_free(expr);
    ASSERT_TRUE(ok);
}

static void test_to_string_complex_projection_TeX(void)
{
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_to_string_complex_projection_TeX_cases", NULL,
        test_to_string_complex_projection_TeX_cases_row);
}

static void test_to_string_unit_coefficients_TeX_cases_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *expr = expr_from_text(row->input, NULL);
    char *before = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    char *TeX = expr ? expr_to_TeX_body(expr) : NULL;
    char *after = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    bool ok = TeX && !strcmp(TeX, string_c_str(row->expected)) && before && after && !strcmp(before, after);
    printf("  %s -> %s\n", string_c_str(row->input), TeX ? TeX : "NULL");
    free(after);
    free(TeX);
    free(before);
    expr_free(expr);
    ASSERT_TRUE(ok);
}

static void test_to_string_unit_coefficients_TeX(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.unit_coefficients_TeX", NULL,
        test_to_string_unit_coefficients_TeX_cases_row);
}

static void test_to_string_shared_centres_row(const void *data)
{
    const test_database_case_t *row = data;
    json_t *inputs = json_from_text(row->input), *expected = json_from_text(row->expected);
    string_t *plain_key = string_new_with("plain"), *TeX_key = string_new_with("TeX");
    const json_t *plain_expected = json_object_get(expected, plain_key);
    const json_t *TeX_expected = json_object_get(expected, TeX_key);
    size_t count = json_array_size(inputs);
    expr_t *sources[16] = {0}, *ordered[16] = {0};
    const expr_t *expressions[16] = {0};
    char *before[16] = {0};
    bool ok = count >= 2u && count <= 16u && json_array_size(plain_expected) == count &&
              json_array_size(TeX_expected) == count;
    for (size_t i = 0u; ok && i < count; ++i) {
        sources[i] = expr_from_text(json_string_value(json_array_get(inputs, i)), NULL);
        expressions[i] = sources[i];
        before[i] = sources[i] ? expr_to_string(sources[i], style_UNBOUND) : NULL;
        ok = before[i] != NULL;
    }
    ok = ok && expr_beautify_shared_centre(expressions, count, ordered);
    for (size_t i = 0u; ok && i < count; ++i) {
        const expr_t *shown = ordered[i] ? ordered[i] : sources[i];
        char *plain = expr_to_string(shown, style_UNBOUND), *TeX = expr_to_TeX_body(shown);
        char *after = expr_to_string(sources[i], style_UNBOUND);
        const string_t *wanted_plain = json_string_value(json_array_get(plain_expected, i));
        const string_t *wanted_TeX = json_string_value(json_array_get(TeX_expected, i));
        expr_t *difference = expr_simplify_owned(expr_sub(shown, sources[i]));
        number_t residual = difference ? expr_eval(difference) : num_clone(NUM_NAN);
        ok = plain && TeX && after && wanted_plain && wanted_TeX && !strcmp(before[i], after) &&
             !strcmp(plain, string_c_str(wanted_plain)) && !strcmp(TeX, string_c_str(wanted_TeX)) &&
             num_is_zero(residual);
        expr_bindings_t *bindings = expr_bindings_from_expr_internal(sources[i]);
        /* Source binding changes must remain visible through a reordered graph, including repeated symbols. */
        for (long phase = 1L; ok && phase <= 2L; ++phase) {
            for (size_t j = 0u; j < expr_bindings_count(bindings); ++j) {
                number_t value = num_create_from_long(phase + (long)j);
                expr_set_val(expr_bindings_expr_at(bindings, j), value);
                num_destroy(&value);
            }
            number_t original = expr_eval(sources[i]), actual = expr_eval(shown);
            number_t error = num_sub(actual, original), magnitude = num_abs(error);
            number_t tolerance = num_create_from_string("1e-25");
            ok = num_is_finite(magnitude) && num_lt(magnitude, tolerance);
            num_destroy(&tolerance);
            num_destroy(&magnitude);
            num_destroy(&error);
            num_destroy(&actual);
            num_destroy(&original);
        }
        expr_bindings_free(bindings);
        printf("  %s[%zu] -> %s; %s\n", string_c_str(row->name), i, plain ? plain : "NULL", TeX ? TeX : "NULL");
        num_destroy(&residual);
        expr_free(difference);
        free(after);
        free(TeX);
        free(plain);
    }
    for (size_t i = 0u; i < 16u; ++i) {
        free(before[i]);
        expr_free(ordered[i]);
        expr_free(sources[i]);
    }
    string_free(TeX_key);
    string_free(plain_key);
    json_free(expected);
    json_free(inputs);
    ASSERT_TRUE(ok);
}

static void test_to_string_shared_centres(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.shared_centres", NULL,
        test_to_string_shared_centres_row);
}

static void test_to_string_equal_conjugate_sums(void)
{
    static const struct { const char *source; bool paired; } cases[] = {
        {"A+conj(A)", true}, {"conj(A)+A", true}, {"4*conj(A)+4*A+211", true},
        {"A+A+2*conj(A)", true}, {"-3*A-3*conj(A)", true}, {"A/3+conj(A)/3", true},
        {"i*A+i*conj(A)", true}, {"c*A+c*conj(A)", true}, {"exp(z)+conj(exp(z))", true},
        {"exp(2*x*3*y)+conj(exp(6*y*x))", true}, {"4*A+4*conj(A)-47", true},
        {"conj(A)+3*A", false}, {"3*A+conj(A)", false}, {"conj(A)+c*A", false},
        {"A+conj(A)+A", false}, {"A-conj(A)", false}, {"A+conj(B)", false}
    };
    for (size_t i = 0u; i < sizeof(cases) / sizeof(*cases); ++i) {
        expr_t *expr = expr_from_string(cases[i].source, NULL);
        char *TeX = expr ? expr_to_TeX_body(expr) : NULL;
        char *plain = expr ? expr_to_string(expr, style_UNBOUND) : NULL;
        char *function = expr ? expr_to_string(expr, style_FUNCTION) : NULL;
        bool ok = TeX && plain && function;
        if (ok)
            ok = !strstr(TeX, " + -") && !strstr(plain, " + -") && !strstr(function, " + -");
        if (ok && cases[i].paired)
            ok = strstr(TeX, "\\mathfrak{Re}") && !strstr(TeX, "\\overline") &&
                 strstr(plain, "Re(") && !strstr(plain, "conj") &&
                 strstr(function, "realpart(") && !strstr(function, "conj");
        else if (ok)
            ok = !strstr(TeX, "\\mathfrak{Re}") && strstr(TeX, "\\overline") &&
                 !strstr(plain, "Re(") && strstr(plain, "conj") &&
                 !strstr(function, "realpart(") && strstr(function, "conj");
        printf("  %s -> %s\n  %s\n  %s\n", cases[i].source, TeX ? TeX : "NULL",
               plain ? plain : "NULL", function ? function : "NULL");
        string_t *input = string_sprintf("{ %s | A = 2+3*i; B = -1+i; c = 2+i; x = 0.2; y = 0.3; z = 0.4+i }",
                                          cases[i].source);
        expr_t *bound = input ? expr_from_text(input, NULL) : NULL;
        char *bound_text = bound ? expr_to_string(bound, style_EXPRESSION) : NULL;
        expr_t *roundtrip = bound_text ? expr_from_string(bound_text, NULL) : NULL;
        number_t expected = bound ? expr_eval(bound) : num_clone(NUM_NAN);
        number_t actual = roundtrip ? expr_eval(roundtrip) : num_clone(NUM_NAN);
        number_t difference = num_sub(actual, expected), error = num_abs(difference);
        number_t tolerance = num_create_from_double(1e-12);
        ok = ok && num_is_finite(error) && num_lt(error, tolerance);
        num_destroy(&tolerance);
        num_destroy(&error);
        num_destroy(&difference);
        num_destroy(&actual);
        num_destroy(&expected);
        expr_free(roundtrip);
        free(bound_text);
        expr_free(bound);
        string_free(input);
        free(function);
        free(plain);
        free(TeX);
        expr_free(expr);
        ASSERT_TRUE(ok);
    }
}

static void test_to_string_shift_format_row(const void *data)
{
    const test_database_case_t *row = data;
    json_t *expected = json_from_text(row->expected);
    expr_t *source = expr_from_text(row->input, NULL);
    char *before = source ? expr_to_string(source, style_EXPRESSION) : NULL;
    string_t *beautify_key = string_new_with("beautify");
    bool beautify = false;
    json_bool_value(json_object_get(expected, beautify_key), &beautify);
    expr_t *shown = beautify ? expr_beautify_presimplified(source) : expr_clone(source);
    static const struct { style_t style; const char *key; } styles[] = {
        {style_UNBOUND, "plain"}, {style_FUNCTION, "function"}, {style_LATEX, "TeX"}
    };
    ASSERT_NOT_NULL(source);
    ASSERT_NOT_NULL(shown);
    ASSERT_NOT_NULL(expected);
    for (size_t i = 0u; i < sizeof styles / sizeof *styles; ++i) {
        char *text = expr_to_string(shown, styles[i].style);
        string_t *key = string_new_with(styles[i].key);
        const json_t *fragments = json_object_get(expected, key);
        ASSERT_NOT_NULL(text);
        for (size_t j = 0u; j < json_array_size(fragments); ++j) {
            const string_t *fragment = json_string_value(json_array_get(fragments, j));
            bool ok = text && fragment && strstr(text, string_c_str(fragment));
            if (!ok)
                printf("Shift format %s, %s: %s; expected %s\n", string_c_str(row->name), styles[i].key,
                       text ? text : "NULL", fragment ? string_c_str(fragment) : "NULL");
            ASSERT_TRUE(ok);
        }
        string_free(key);
        free(text);
    }
    char *bound = expr_to_string(shown, style_EXPRESSION);
    expr_t *round_trip = bound ? expr_from_string(bound, NULL) : NULL;
    number_t wanted = expr_eval(source), actual = round_trip ? expr_eval(round_trip) : num_clone(NUM_NAN);
    ASSERT_TRUE(num_is_finite(wanted) && num_is_finite(actual));
    TEST_ASSERT_EXPR_NUMBER_CLOSE(actual, wanted);
    char *after = expr_to_string(source, style_EXPRESSION);
    ASSERT_TRUE(before && after && !strcmp(before, after));
    free(after); free(bound); free(before);
    num_destroy(&actual); num_destroy(&wanted);
    expr_free(round_trip); expr_free(shown); expr_free(source);
    string_free(beautify_key);
    json_free(expected);
}

static void test_to_string_symmetric_shifts_TeX(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.shift_format", NULL, test_to_string_shift_format_row);
    static const struct { const char *source; const char *plus; const char *minus; } cases[] = {
        {"sin(t+x)+sin(x-t)", "x + t", "x - t"},
        {"cos(x-t)+sin(t+x)", "x + t", "x - t"},
        {"sin(a*q+z)+cos(z-a*q)", "z + a\\mkern-2mu q", "z - a\\mkern-2mu q"},
        {"sin(t+x^2)+cos(x^2-t)", "x^{2} + t", "x^{2} - t"},
        {"sin(exp(t)+x)+cos(x-exp(t))", "x + e^{t}", "x - e^{t}"},
        {"integral(exp(r),r,x-t,t+x)", "^{x + t}", "_{x - t}"},
        {"sin(t+x)+cos(x-2*t)", "t + x", "x - 2\\mkern-2mu t"}
    };
    for (size_t i = 0u; i < sizeof(cases) / sizeof(*cases); ++i) {
        expr_t *expr = expr_from_string(cases[i].source, NULL);
        char *before = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
        char *TeX = expr ? expr_to_TeX_body(expr) : NULL;
        char *after = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
        printf("  %s -> %s\n", cases[i].source, TeX ? TeX : "NULL");
        ASSERT_TRUE(TeX && strstr(TeX, cases[i].plus) && strstr(TeX, cases[i].minus));
        ASSERT_TRUE(before && after && strcmp(before, after) == 0);
        free(after);
        free(TeX);
        free(before);
        expr_free(expr);
    }
    /* A completed paired rendering must not change the ordinary order of an unrelated sum. */
    expr_t *unpaired = expr_from_string("t+x", NULL);
    char *TeX = unpaired ? expr_to_TeX_body(unpaired) : NULL;
    ASSERT_TRUE(TeX && strcmp(TeX, "t + x") == 0);
    free(TeX);
    expr_free(unpaired);
}

static void test_to_string_integrals_outside_fractions_TeX_cases_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *expr = expr_from_string(string_c_str(row->input), NULL);
    char *before = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    char *TeX = expr ? expr_to_TeX_body(expr) : NULL;
    char *after = expr ? expr_to_string(expr, style_EXPRESSION) : NULL;
    ASSERT_TRUE(TeX && strstr(TeX, string_c_str(row->expected)) == TeX);
    ASSERT_TRUE(strstr(TeX, "\\int") && !strstr(TeX, "\\frac{\\int"));
    ASSERT_TRUE(!strstr(TeX, "\\frac{1}{\\int") && !strstr(TeX, "\\frac{1}{e^{\\int"));
    ASSERT_TRUE(before && after && strcmp(before, after) == 0);
    printf("  %s -> %s\n", string_c_str(row->input), TeX ? TeX : "NULL");
    free(after);
    free(TeX);
    free(before);
    expr_free(expr);
}

static void test_to_string_integrals_outside_fractions_TeX(void)
{
    test_run_database_cases(__FILE__, __LINE__,
        "expression.test_to_string_integrals_outside_fractions_TeX_cases", NULL,
        test_to_string_integrals_outside_fractions_TeX_cases_row);
}

static void test_reciprocal_product_TeX_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *parsed = expr_from_text(row->input, NULL);
    expr_t *expression = parsed ? expr_simplify(parsed) : NULL;
    string_t *before = expression ? expr_to_text(expression, style_UNBOUND) : NULL;
    string_t *TeX = expression ? expr_to_text(expression, style_LATEX) : NULL;
    string_t *after = expression ? expr_to_text(expression, style_UNBOUND) : NULL;
    bool ok = TeX && string_find(TeX, string_c_str(row->expected)) >= 0 && before && after &&
              !strcmp(string_c_str(before), string_c_str(after));
    if (!ok)
        fmt_print("Reciprocal product: {:s}\nExpected: {:s}\nActual: {:s}\n",
            FMT(row->input),
            FMT(row->expected),
            FMT(TeX));
    string_free(after); string_free(TeX); string_free(before);
    expr_free(expression); expr_free(parsed);
    TEST_ASSERT_TRUE(ok, "algebraic reciprocal factors use one fraction without changing their native expression");
}

static void test_to_string_reciprocal_products_TeX(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.reciprocal_product_TeX", NULL,
                              test_reciprocal_product_TeX_row);
}

static void negative_sum_row(const void *data)
{
    const test_database_case_t *row = data;
    expr_t *expression = expr_from_text(row->input, NULL);
    json_t *expected = json_from_text(row->expected);
    static const style_t styles[] = {style_EXPRESSION, style_FUNCTION, style_LATEX};
    ASSERT_NOT_NULL(expression);
    ASSERT_NOT_NULL(expected);
    for (size_t i = 0u; i < sizeof styles / sizeof *styles; ++i) {
        const string_t *fragment = json_string_value(json_array_get(expected, i));
        char *text = expression ? expr_to_string(expression, styles[i]) : NULL;
        bool ok = text && fragment && strstr(text, string_c_str(fragment));
        if (!ok)
            fmt_print("Negative sum {:s}, style {:d}: {:s}; wanted {:s}\n",
                FMT(row->name),
                FMT(i),
                FMT(text ? text : "NULL"),
                FMT(fragment));
        ASSERT_TRUE(ok);
        if (i == 0u) {
            expr_t *round_trip = text ? expr_from_string(text, NULL) : NULL;
            number_t original = expression ? expr_eval(expression) : num_clone(NUM_NAN);
            number_t reparsed = round_trip ? expr_eval(round_trip) : num_clone(NUM_NAN);
            ASSERT_NOT_NULL(round_trip);
            if (num_is_nan(original))
                TEST_ASSERT_TRUE(num_is_valid(reparsed) && num_is_nan(reparsed),
                                 "an unevaluated infinite sum retains its NaN classification across parsing");
            else
                TEST_ASSERT_EXPR_NUMBER_CLOSE(reparsed, original);
            num_destroy(&reparsed); num_destroy(&original);
            expr_free(round_trip);
        }
        free(text);
    }
    json_free(expected);
    expr_free(expression);
}

static void test_to_string_negative_sums(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.negative_sums", NULL, negative_sum_row);
}

void test_to_string_all(void)
{
    TEST_RUN_SUBTEST(test_to_string_negative_sums, NULL);
    TEST_RUN_SUBTEST(test_to_string_indexed_principal_roots, NULL);
    TEST_RUN_SUBTEST(test_to_string_exact_rational_powers, NULL);
    TEST_RUN_SUBTEST(test_to_string_conjugate_overbar_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_complex_projection_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_unit_coefficients_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_shared_centres, NULL);
    TEST_RUN_SUBTEST(test_to_string_compact_product_quotient_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_exact_rational_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_square_denominator, NULL);
    TEST_RUN_SUBTEST(test_to_string_equal_conjugate_sums, NULL);
    TEST_RUN_SUBTEST(test_to_string_symmetric_shifts_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_integrals_outside_fractions_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_reciprocal_products_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_clausen, NULL);
    TEST_RUN_SUBTEST(test_to_string_basic_const, NULL);
    TEST_RUN_SUBTEST(test_to_string_basic_var, NULL);
    TEST_RUN_SUBTEST(test_to_string_basic_var_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_nested_transcendental_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_atan_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_nested_quotient_pow_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_log10_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_exp_unit_fraction_root_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_parsed_exp_unit_fraction_root_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_numeric_factor_before_fractional_power_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_symbolic_constants_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_symbolic_constant_quotient_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_lambert_w_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_gammainv_TeX, NULL);
    TEST_RUN_SUBTEST(test_to_string_gamma_polygamma_standard_names, NULL);
    TEST_RUN_SUBTEST(test_to_string_non_simple_var_bracketed, NULL);
    TEST_RUN_SUBTEST(test_to_string_addition, NULL);
    TEST_RUN_SUBTEST(test_to_string_wrapped_TeX_aligned_subtraction, NULL);
    TEST_RUN_SUBTEST(test_to_string_wrapped_TeX_distributes_scale, NULL);
    TEST_RUN_SUBTEST(test_to_string_negative_rhs_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_double_negative_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_nested_negative_rhs_expr, NULL);
    TEST_RUN_SUBTEST(test_to_string_nested_mul_add, NULL);
    TEST_RUN_SUBTEST(test_to_string_atan2, NULL);
    TEST_RUN_SUBTEST(test_to_string_pow_superscript, NULL);
    TEST_RUN_SUBTEST(test_to_string_unary_sin, NULL);
    TEST_RUN_SUBTEST(test_to_string_unary_sqrt, NULL);
    TEST_RUN_SUBTEST(test_to_string_function_style, NULL);
    TEST_RUN_SUBTEST(test_to_string_floor_ceil, NULL);
    TEST_RUN_SUBTEST(test_to_string_special_functions, NULL);
    TEST_RUN_SUBTEST(test_to_string_appell_f1, NULL);
    TEST_RUN_SUBTEST(test_to_string_function_uses_lowercase_builtin_names, NULL);
}

/* ============================================================
 *  make_expr_01        x*x
 * ============================================================ */
static expr_t *make_expr_01(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_mul(x, x); /* x*x */

    expr_free(x);
    return t1;
}

/* ============================================================
 *  make_expr_02        x*x*x
 * ============================================================ */
static expr_t *make_expr_02(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_mul(x, x);  /* x*x      */
    expr_t *t2 = expr_mul(t1, x); /* x*x*x    */

    expr_free(x);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_03        π * x^2
 * ============================================================ */
static expr_t *make_expr_03(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");

    expr_t *t1 = expr_pow_d(x, 2.0); /* x^2      */
    expr_t *t2 = expr_mul(pi, t1);   /* π * x^2  */

    expr_free(x);
    expr_free(pi);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_04        x*x + x*x
 * ============================================================ */
static expr_t *make_expr_04(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_mul(x, x);   /* x*x        */
    expr_t *t2 = expr_mul(x, x);   /* x*x        */
    expr_t *t3 = expr_add(t1, t2); /* x*x + x*x  */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_05        x*x + 3*x*x + 7
 * ============================================================ */
static expr_t *make_expr_05(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_mul(x, x);      /* x*x          */
    expr_t *t2 = expr_mul_d(t1, 3.0); /* 3*x*x        */
    expr_t *t3 = expr_add(t1, t2);    /* x*x+3*x*x    */
    expr_t *t4 = expr_add_d(t3, 7.0); /* x*x+3*x*x+7  */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    return t4;
}

/* ============================================================
 *  make_expr_06        2*x - 5*x
 * ============================================================ */
static expr_t *make_expr_06(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_mul_d(x, 2.0); /* 2*x   */
    expr_t *t2 = expr_mul_d(x, 5.0); /* 5*x   */
    expr_t *t3 = expr_sub(t1, t2);   /* 2*x-5*x */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_07        x^2 * x^3
 * ============================================================ */
static expr_t *make_expr_07(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_pow_d(x, 2.0); /* x^2      */
    expr_t *t2 = expr_pow_d(x, 3.0); /* x^3      */
    expr_t *t3 = expr_mul(t1, t2);   /* x^2*x^3  */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_08        x^2 * x * x^4
 * ============================================================ */
static expr_t *make_expr_08(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_pow_d(x, 2.0); /* x^2        */
    expr_t *t2 = expr_mul(t1, x);    /* x^2*x      */
    expr_t *t3 = expr_pow_d(x, 4.0); /* x^4        */
    expr_t *t4 = expr_mul(t2, t3);   /* x^2*x*x^4  */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    return t4;
}

/* ============================================================
 *  make_expr_09        x^2 * y^3 * x
 * ============================================================ */
static expr_t *make_expr_09(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *y = test_expr_new_named_var_d(1.25, "y");

    expr_t *t1 = expr_pow_d(x, 2.0); /* x^2        */
    expr_t *t2 = expr_pow_d(y, 3.0); /* y^3        */
    expr_t *t3 = expr_mul(t1, t2);   /* x^2*y^3    */
    expr_t *t4 = expr_mul(t3, x);    /* x^2*y^3*x  */

    expr_free(x);
    expr_free(y);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    return t4;
}

/* ============================================================
 *  make_expr_10        3*x^2 * 4*x
 * ============================================================ */
static expr_t *make_expr_10(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_pow_d(x, 2.0);  /* x^2        */
    expr_t *t2 = expr_mul_d(t1, 3.0); /* 3*x^2      */
    expr_t *t3 = expr_mul_d(x, 4.0);  /* 4*x        */
    expr_t *t4 = expr_mul(t2, t3);    /* 3*x^2*4*x  */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    return t4;
}

/* ============================================================
 *  make_expr_11        3*x * 2*y * x^2   → 6 x^3 y
 * ============================================================ */
static expr_t *make_expr_11(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *y = test_expr_new_named_var_d(1.25, "y");

    expr_t *t1 = expr_mul_d(x, 3.0); /* 3*x     */
    expr_t *t2 = expr_mul_d(y, 2.0); /* 2*y     */
    expr_t *t3 = expr_mul(t1, t2);   /* 3*x*2*y */
    expr_t *t4 = expr_pow_d(x, 2.0); /* x^2     */
    expr_t *t5 = expr_mul(t3, t4);   /* 3*x*2*y*x^2 */

    expr_free(x);
    expr_free(y);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    expr_free(t4);
    return t5;
}

/* ============================================================
 *  make_expr_12        x*x*y*x   → x^3 y
 * ============================================================ */
static expr_t *make_expr_12(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *y = test_expr_new_named_var_d(1.25, "y");

    expr_t *t1 = expr_mul(x, x);  /* x*x     */
    expr_t *t2 = expr_mul(t1, y); /* x*x*y   */
    expr_t *t3 = expr_mul(t2, x); /* x*x*y*x */

    expr_free(x);
    expr_free(y);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_13        3*x
 * ============================================================ */
static expr_t *make_expr_13(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_mul_d(x, 3.0); /* 3*x */

    expr_free(x);
    return t1;
}

/* ============================================================
 *  make_expr_14        3*x*x
 * ============================================================ */
static expr_t *make_expr_14(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_mul(x, x);      /* x*x   */
    expr_t *t2 = expr_mul_d(t1, 3.0); /* 3*x*x */

    expr_free(x);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_15        6*x
 * ============================================================ */
static expr_t *make_expr_15(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_mul_d(x, 6.0); /* 6*x */

    expr_free(x);
    return t1;
}

/* ============================================================
 *  make_expr_16        7*x^2
 * ============================================================ */
static expr_t *make_expr_16(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_pow_d(x, 2.0);  /* x^2     */
    expr_t *t2 = expr_mul_d(t1, 7.0); /* 7*x^2   */

    expr_free(x);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_17        2*x*y
 * ============================================================ */
static expr_t *make_expr_17(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *y = test_expr_new_named_var_d(1.25, "y");

    expr_t *t1 = expr_mul(x, y);      /* x*y     */
    expr_t *t2 = expr_mul_d(t1, 2.0); /* 2*x*y   */

    expr_free(x);
    expr_free(y);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_18        sin(x) * cos(x)
 * ============================================================ */
static expr_t *make_expr_18(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_sin(x);      /* sin(x) */
    expr_t *t2 = expr_cos(x);      /* cos(x) */
    expr_t *t3 = expr_mul(t1, t2); /* sin(x)*cos(x) */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_19        cos(x) * exp(x)
 * ============================================================ */
static expr_t *make_expr_19(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_cos(x);      /* cos(x) */
    expr_t *t2 = expr_exp(x);      /* exp(x) */
    expr_t *t3 = expr_mul(t1, t2); /* cos(x)*exp(x) */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_20        exp(x) * x*x   → x^2 * exp(x)
 * ============================================================ */
static expr_t *make_expr_20(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_exp(x);      /* exp(x) */
    expr_t *t2 = expr_mul(x, x);   /* x*x    */
    expr_t *t3 = expr_mul(t2, t1); /* x*x*exp(x) */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_21        3*exp(x) * x^2
 * ============================================================ */
static expr_t *make_expr_21(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_exp(x);         /* exp(x)     */
    expr_t *t2 = expr_mul_d(t1, 3.0); /* 3*exp(x)   */
    expr_t *t3 = expr_pow_d(x, 2.0);  /* x^2        */
    expr_t *t4 = expr_mul(t2, t3);    /* 3*exp(x)*x^2 */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    return t4;
}

/* ============================================================
 *  make_expr_22        sin(x) * x^2
 * ============================================================ */
static expr_t *make_expr_22(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_sin(x);        /* sin(x) */
    expr_t *t2 = expr_pow_d(x, 2.0); /* x^2    */
    expr_t *t3 = expr_mul(t1, t2);   /* sin(x)*x^2 */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_23        x*sin(x)*x   → x^2 * sin(x)
 * ============================================================ */
static expr_t *make_expr_23(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_sin(x);     /* sin(x) */
    expr_t *t2 = expr_mul(x, t1); /* x*sin(x) */
    expr_t *t3 = expr_mul(t2, x); /* x*sin(x)*x */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_24        exp(sin(x))
 * ============================================================ */
static expr_t *make_expr_24(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_sin(x);  /* sin(x) */
    expr_t *t2 = expr_exp(t1); /* exp(sin(x)) */

    expr_free(x);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_25        cos(x) * exp(sin(x))
 * ============================================================ */
static expr_t *make_expr_25(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_cos(x);      /* cos(x) */
    expr_t *t2 = expr_sin(x);      /* sin(x) */
    expr_t *t3 = expr_exp(t2);     /* exp(sin(x)) */
    expr_t *t4 = expr_mul(t1, t3); /* cos(x)*exp(sin(x)) */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    return t4;
}

/* ============================================================
 *  make_expr_26        x*x * exp(sin(x))
 * ============================================================ */
static expr_t *make_expr_26(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_mul(x, x);   /* x*x */
    expr_t *t2 = expr_sin(x);      /* sin(x) */
    expr_t *t3 = expr_exp(t2);     /* exp(sin(x)) */
    expr_t *t4 = expr_mul(t1, t3); /* x*x*exp(sin(x)) */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    return t4;
}

/* ============================================================
 *  make_expr_27        exp(sin(x)) * exp(cos(x))
 * ============================================================ */
static expr_t *make_expr_27(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_sin(x);      /* sin(x) */
    expr_t *t2 = expr_exp(t1);     /* exp(sin(x)) */
    expr_t *t3 = expr_cos(x);      /* cos(x) */
    expr_t *t4 = expr_exp(t3);     /* exp(cos(x)) */
    expr_t *t5 = expr_mul(t2, t4); /* exp(sin(x))*exp(cos(x)) */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    expr_free(t4);
    return t5;
}

/* ============================================================
 *  make_expr_28        exp(x^2) * exp(3*x^2)
 * ============================================================ */
static expr_t *make_expr_28(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_pow_d(x, 2.0);  /* x^2       */
    expr_t *t2 = expr_exp(t1);        /* exp(x^2)  */
    expr_t *t3 = expr_mul_d(t1, 3.0); /* 3*x^2     */
    expr_t *t4 = expr_exp(t3);        /* exp(3*x^2) */
    expr_t *t5 = expr_mul(t2, t4);    /* exp(x^2)*exp(3*x^2) */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    expr_free(t4);
    return t5;
}

/* ============================================================
 *  make_expr_29        exp(x) * exp(2*x)
 * ============================================================ */
static expr_t *make_expr_29(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_exp(x);        /* exp(x)   */
    expr_t *t2 = expr_mul_d(x, 2.0); /* 2*x      */
    expr_t *t3 = expr_exp(t2);       /* exp(2*x) */
    expr_t *t4 = expr_mul(t1, t3);   /* exp(x)*exp(2*x) */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    return t4;
}

/* ============================================================
 *  make_expr_30        exp(sin(x)) * exp(cos(x)) * exp(x)
 * ============================================================ */
static expr_t *make_expr_30(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_sin(x);      /* sin(x) */
    expr_t *t2 = expr_exp(t1);     /* exp(sin(x)) */
    expr_t *t3 = expr_cos(x);      /* cos(x) */
    expr_t *t4 = expr_exp(t3);     /* exp(cos(x)) */
    expr_t *t5 = expr_exp(x);      /* exp(x) */
    expr_t *t6 = expr_mul(t2, t4); /* exp(sin(x))*exp(cos(x)) */
    expr_t *t7 = expr_mul(t6, t5); /* exp(sin(x))*exp(cos(x))*exp(x) */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    expr_free(t4);
    expr_free(t5);
    expr_free(t6);
    return t7;
}

/* ============================================================
 *  make_expr_31        π * sin(x)
 * ============================================================ */
static expr_t *make_expr_31(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");

    expr_t *t1 = expr_sin(x);      /* sin(x)   */
    expr_t *t2 = expr_mul(pi, t1); /* π*sin(x) */

    expr_free(x);
    expr_free(pi);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_32        τ * cos(x)
 * ============================================================ */
static expr_t *make_expr_32(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");

    expr_t *t1 = expr_cos(x);       /* cos(x)   */
    expr_t *t2 = expr_mul(tau, t1); /* τ*cos(x) */

    expr_free(x);
    expr_free(tau);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_33        e * x^2
 * ============================================================ */
static expr_t *make_expr_33(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *e = test_expr_new_named_const_qf(QF_E, "e");

    expr_t *t1 = expr_pow_d(x, 2.0); /* x^2    */
    expr_t *t2 = expr_mul(e, t1);    /* e*x^2  */

    expr_free(x);
    expr_free(e);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_34        π * τ * e
 * ============================================================ */
static expr_t *make_expr_34(void)
{
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");
    expr_t *e = test_expr_new_named_const_qf(QF_E, "e");

    expr_t *t1 = expr_mul(pi, tau); /* π*τ   */
    expr_t *t2 = expr_mul(t1, e);   /* π*τ*e */

    expr_free(pi);
    expr_free(tau);
    expr_free(e);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_35        π * x * τ * y
 * ============================================================ */
static expr_t *make_expr_35(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *y = test_expr_new_named_var_d(1.25, "y");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");

    expr_t *t1 = expr_mul(pi, x);   /* π*x     */
    expr_t *t2 = expr_mul(t1, tau); /* π*x*τ   */
    expr_t *t3 = expr_mul(t2, y);   /* π*x*τ*y */

    expr_free(x);
    expr_free(y);
    expr_free(pi);
    expr_free(tau);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_36        e^(x) * π
 * ============================================================ */
static expr_t *make_expr_36(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");

    expr_t *t1 = expr_exp(x);      /* exp(x) */
    expr_t *t2 = expr_mul(t1, pi); /* exp(x)*π */

    expr_free(x);
    expr_free(pi);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_37        τ * exp(x^2)
 * ============================================================ */
static expr_t *make_expr_37(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");

    expr_t *t1 = expr_pow_d(x, 2.0); /* x^2        */
    expr_t *t2 = expr_exp(t1);       /* exp(x^2)   */
    expr_t *t3 = expr_mul(tau, t2);  /* τ*exp(x^2) */

    expr_free(x);
    expr_free(tau);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_38        e * sin(x) * cos(y)
 * ============================================================ */
static expr_t *make_expr_38(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *y = test_expr_new_named_var_d(1.25, "y");
    expr_t *e = test_expr_new_named_const_qf(QF_E, "e");

    expr_t *t1 = expr_sin(x);      /* sin(x) */
    expr_t *t2 = expr_cos(y);      /* cos(y) */
    expr_t *t3 = expr_mul(t1, t2); /* sin(x)*cos(y) */
    expr_t *t4 = expr_mul(e, t3);  /* e*sin(x)*cos(y) */

    expr_free(x);
    expr_free(y);
    expr_free(e);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    return t4;
}

/* ============================================================
 *  make_expr_39        π * exp(τ * x)
 * ============================================================ */
static expr_t *make_expr_39(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");

    expr_t *t1 = expr_mul(tau, x); /* τ*x        */
    expr_t *t2 = expr_exp(t1);     /* exp(τ*x)   */
    expr_t *t3 = expr_mul(pi, t2); /* π*exp(τ*x) */

    expr_free(x);
    expr_free(pi);
    expr_free(tau);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_40        e^(π*x) * τ
 * ============================================================ */
static expr_t *make_expr_40(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");

    expr_t *t1 = expr_mul(pi, x);   /* π*x      */
    expr_t *t2 = expr_exp(t1);      /* exp(π*x) */
    expr_t *t3 = expr_mul(t2, tau); /* exp(π*x)*τ */

    expr_free(x);
    expr_free(pi);
    expr_free(tau);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_41        sin(π * x)
 * ============================================================ */
static expr_t *make_expr_41(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");

    expr_t *t1 = expr_mul(pi, x); /* π*x       */
    expr_t *t2 = expr_sin(t1);    /* sin(π*x)  */

    expr_free(x);
    expr_free(pi);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_42        cos(τ * x)
 * ============================================================ */
static expr_t *make_expr_42(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");

    expr_t *t1 = expr_mul(tau, x); /* τ*x       */
    expr_t *t2 = expr_cos(t1);     /* cos(τ*x)  */

    expr_free(x);
    expr_free(tau);
    expr_free(t1);
    return t2;
}

/* ============================================================
 *  make_expr_43        exp(π * τ * x)
 * ============================================================ */
static expr_t *make_expr_43(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");

    expr_t *t1 = expr_mul(pi, tau); /* π*τ      */
    expr_t *t2 = expr_mul(t1, x);   /* π*τ*x    */
    expr_t *t3 = expr_exp(t2);      /* exp(π*τ*x) */

    expr_free(x);
    expr_free(pi);
    expr_free(tau);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_44        sin(x) + cos(x) + exp(x)
 * ============================================================ */
static expr_t *make_expr_44(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");

    expr_t *t1 = expr_sin(x);      /* sin(x) */
    expr_t *t2 = expr_cos(x);      /* cos(x) */
    expr_t *t3 = expr_add(t1, t2); /* sin(x)+cos(x) */
    expr_t *t4 = expr_exp(x);      /* exp(x) */
    expr_t *t5 = expr_add(t3, t4); /* sin(x)+cos(x)+exp(x) */

    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    expr_free(t4);
    return t5;
}

/* ============================================================
 *  make_expr_45        x + y + π + τ + e
 * ============================================================ */
static expr_t *make_expr_45(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *y = test_expr_new_named_var_d(1.25, "y");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");
    expr_t *e = test_expr_new_named_const_qf(QF_E, "e");

    expr_t *t1 = expr_add(x, y);    /* x+y     */
    expr_t *t2 = expr_add(t1, pi);  /* x+y+π   */
    expr_t *t3 = expr_add(t2, tau); /* x+y+π+τ */
    expr_t *t4 = expr_add(t3, e);   /* x+y+π+τ+e */

    expr_free(x);
    expr_free(y);
    expr_free(pi);
    expr_free(tau);
    expr_free(e);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    return t4;
}

/* ============================================================
 *  make_expr_46        x*y + π*x + τ*y + e
 * ============================================================ */
static expr_t *make_expr_46(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *y = test_expr_new_named_var_d(1.25, "y");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");
    expr_t *e = test_expr_new_named_const_qf(QF_E, "e");

    expr_t *t1 = expr_mul(x, y);   /* x*y     */
    expr_t *t2 = expr_mul(pi, x);  /* π*x     */
    expr_t *t3 = expr_mul(tau, y); /* τ*y     */
    expr_t *t4 = expr_add(t1, t2); /* x*y + π*x */
    expr_t *t5 = expr_add(t4, t3); /* x*y + π*x + τ*y */
    expr_t *t6 = expr_add(t5, e);  /* x*y + π*x + τ*y + e */

    expr_free(x);
    expr_free(y);
    expr_free(pi);
    expr_free(tau);
    expr_free(e);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    expr_free(t4);
    expr_free(t5);
    return t6;
}

/* ============================================================
 *  make_expr_47        (x + π) * (y + τ)
 * ============================================================ */
static expr_t *make_expr_47(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *y = test_expr_new_named_var_d(1.25, "y");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");

    expr_t *t1 = expr_add(x, pi);  /* x+π */
    expr_t *t2 = expr_add(y, tau); /* y+τ */
    expr_t *t3 = expr_mul(t1, t2); /* (x+π)*(y+τ) */

    expr_free(x);
    expr_free(y);
    expr_free(pi);
    expr_free(tau);
    expr_free(t1);
    expr_free(t2);
    return t3;
}

/* ============================================================
 *  make_expr_48        exp(x + π) * exp(y + τ)
 * ============================================================ */
static expr_t *make_expr_48(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *y = test_expr_new_named_var_d(1.25, "y");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");

    expr_t *t1 = expr_add(x, pi);  /* x+π */
    expr_t *t2 = expr_exp(t1);     /* exp(x+π) */
    expr_t *t3 = expr_add(y, tau); /* y+τ */
    expr_t *t4 = expr_exp(t3);     /* exp(y+τ) */
    expr_t *t5 = expr_mul(t2, t4); /* exp(x+π)*exp(y+τ) */

    expr_free(x);
    expr_free(y);
    expr_free(pi);
    expr_free(tau);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    expr_free(t4);
    return t5;
}

/* ============================================================
 *  make_expr_49        sin(x + π) * cos(y + τ)
 * ============================================================ */
static expr_t *make_expr_49(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *y = test_expr_new_named_var_d(1.25, "y");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");

    expr_t *t1 = expr_add(x, pi);  /* x+π */
    expr_t *t2 = expr_sin(t1);     /* sin(x+π) */
    expr_t *t3 = expr_add(y, tau); /* y+τ */
    expr_t *t4 = expr_cos(t3);     /* cos(y+τ) */
    expr_t *t5 = expr_mul(t2, t4); /* sin(x+π)*cos(y+τ) */

    expr_free(x);
    expr_free(y);
    expr_free(pi);
    expr_free(tau);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    expr_free(t4);
    return t5;
}

/* ============================================================
 *  make_expr_50        exp(sin(x + π) + cos(y + τ))
 * ============================================================ */
static expr_t *make_expr_50(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *y = test_expr_new_named_var_d(1.25, "y");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "@tau");

    expr_t *t1 = expr_add(x, pi);  /* x+π */
    expr_t *t2 = expr_sin(t1);     /* sin(x+π) */
    expr_t *t3 = expr_add(y, tau); /* y+τ */
    expr_t *t4 = expr_cos(t3);     /* cos(y+τ) */
    expr_t *t5 = expr_add(t2, t4); /* sin(x+π)+cos(y+τ) */
    expr_t *t6 = expr_exp(t5);     /* exp(sin(x+π)+cos(y+τ)) */

    expr_free(x);
    expr_free(y);
    expr_free(pi);
    expr_free(tau);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    expr_free(t4);
    expr_free(t5);
    return t6;
}

void test_expressions(void)
{
    /* ============================================================
     *  Test table (all 50 entries)
     * ============================================================ */
    struct {
        const char *src;
        expr_t *(*make)(void);
        const char *want_expr;
        const char *want_func;
        int line; /* NEW: source line of this test entry */
    } tests[] = {
        /* 01 */
        {"x*x", make_expr_01, "{ x² | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = x^2\n"
         "return expr(x)",
         __LINE__},

        /* 02 */
        {"x*x*x", make_expr_02, "{ x³ | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = x^3\n"
         "return expr(x)",
         __LINE__},

        /* 03 */
        {"π * x^2", make_expr_03, "{ πx² | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = @pi*x^2\n"
         "return expr(x)",
         __LINE__},

        /* 04 */
        {"x*x + x*x", make_expr_04, "{ 2x² | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = 2*x^2\n"
         "return expr(x)",
         __LINE__},

        /* 05 */
        {"x*x + 3*x*x + 7", make_expr_05, "{ 4x² + 7 | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = 4*x^2 + 7\n"
         "return expr(x)",
         __LINE__},

        /* 06 */
        {"2*x - 5*x", make_expr_06, "{ -3x | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = -3*x\n"
         "return expr(x)",
         __LINE__},

        /* 07 */
        {"x^2 * x^3", make_expr_07, "{ x⁵ | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = x^5\n"
         "return expr(x)",
         __LINE__},

        /* 08 */
        {"x^2 * x * x^4", make_expr_08, "{ x⁷ | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = x^7\n"
         "return expr(x)",
         __LINE__},

        /* 09 */
        {"x^2 * y^3 * x", make_expr_09, "{ x³y³ | x = 1.25, y = 1.25 }",
         "x = 1.25\n"
         "y = 1.25\n"
         "expr(x,y) = x^3*y^3\n"
         "return expr(x,y)",
         __LINE__},

        /* 10 */
        {"3*x^2 * 4*x", make_expr_10, "{ 12x³ | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = 12*x^3\n"
         "return expr(x)",
         __LINE__},

        /* 11 */
        {"3*x * 2*y * x^2", make_expr_11, "{ 6x³y | x = 1.25, y = 1.25 }",
         "x = 1.25\n"
         "y = 1.25\n"
         "expr(x,y) = 6*x^3*y\n"
         "return expr(x,y)",
         __LINE__},

        /* 12 */
        {"x*x*y*x", make_expr_12, "{ x³y | x = 1.25, y = 1.25 }",
         "x = 1.25\n"
         "y = 1.25\n"
         "expr(x,y) = x^3*y\n"
         "return expr(x,y)",
         __LINE__},

        /* 13 */
        {"3*x", make_expr_13, "{ 3x | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = 3*x\n"
         "return expr(x)",
         __LINE__},

        /* 14 */
        {"3*x*x", make_expr_14, "{ 3x² | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = 3*x^2\n"
         "return expr(x)",
         __LINE__},

        /* 15 */
        {"6*x", make_expr_15, "{ 6x | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = 6*x\n"
         "return expr(x)",
         __LINE__},

        /* 16 */
        {"7*x^2", make_expr_16, "{ 7x² | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = 7*x^2\n"
         "return expr(x)",
         __LINE__},

        /* 17 */
        {"2*x*y", make_expr_17, "{ 2xy | x = 1.25, y = 1.25 }",
         "x = 1.25\n"
         "y = 1.25\n"
         "expr(x,y) = 2*x*y\n"
         "return expr(x,y)",
         __LINE__},

        /* 18 */
        {"sin(x)*cos(x)", make_expr_18, "{ ½·sin(2x) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = sin(2*x)/2\n"
         "return expr(x)",
         __LINE__},

        /* 19 */
        {"cos(x)*exp(x)", make_expr_19, "{ cos(x)·exp(x) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = cos(x)*exp(x)\n"
         "return expr(x)",
         __LINE__},

        /* 20 */
        {"exp(x)*x*x", make_expr_20, "{ x²·exp(x) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = x^2*exp(x)\n"
         "return expr(x)",
         __LINE__},

        /* 21 */
        {"3*exp(x)*x^2", make_expr_21, "{ 3x²·exp(x) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = 3*x^2*exp(x)\n"
         "return expr(x)",
         __LINE__},

        /* 22 */
        {"sin(x)*x^2", make_expr_22, "{ x²·sin(x) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = x^2*sin(x)\n"
         "return expr(x)",
         __LINE__},

        /* 23 */
        {"x*sin(x)*x", make_expr_23, "{ x²·sin(x) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = x^2*sin(x)\n"
         "return expr(x)",
         __LINE__},

        /* 24 */
        {"exp(sin(x))", make_expr_24, "{ exp(sin(x)) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = exp(sin(x))\n"
         "return expr(x)",
         __LINE__},

        /* 25 */
        {"cos(x)*exp(sin(x))", make_expr_25, "{ cos(x)·exp(sin(x)) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = cos(x)*exp(sin(x))\n"
         "return expr(x)",
         __LINE__},

        /* 26 */
        {"x*x*exp(sin(x))", make_expr_26, "{ x²·exp(sin(x)) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = x^2*exp(sin(x))\n"
         "return expr(x)",
         __LINE__},

        /* 27 */
        {"exp(sin(x))*exp(cos(x))", make_expr_27, "{ exp(sin(x) + cos(x)) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = exp(sin(x) + cos(x))\n"
         "return expr(x)",
         __LINE__},

        /* 28 */
        {"exp(x^2)*exp(3*x^2)", make_expr_28, "{ exp(4x²) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = exp(4*x^2)\n"
         "return expr(x)",
         __LINE__},

        /* 29 */
        {"exp(x)*exp(2*x)", make_expr_29, "{ exp(3x) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = exp(3*x)\n"
         "return expr(x)",
         __LINE__},

        /* 30 */
        {"exp(sin(x))*exp(cos(x))*exp(x)", make_expr_30, "{ exp(sin(x) + cos(x) + x) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = exp(sin(x) + cos(x) + x)\n"
         "return expr(x)",
         __LINE__},

        /* 31 */
        {"π*sin(x)", make_expr_31, "{ π·sin(x) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = @pi*sin(x)\n"
         "return expr(x)",
         __LINE__},

        /* 32 */
        {"τ*cos(x)", make_expr_32, "{ τ·cos(x) | x = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,@tau) = @tau*cos(x)\n"
         "return expr(x,@tau)",
         __LINE__},

        /* 33 */
        {"e*x^2", make_expr_33, "{ ex² | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = e*x^2\n"
         "return expr(x)",
         __LINE__},

        /* 34 */
        {"π*τ*e", make_expr_34, "{ πτe | ; τ = 6.283185307179586476925286766559011 }",
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(@tau) = @pi*@tau*e\n"
         "return expr(@tau)",
         __LINE__},

        /* 35 */
        {"π*x*τ*y", make_expr_35, "{ πτxy | x = 1.25, y = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "y = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,y,@tau) = @pi*@tau*x*y\n"
         "return expr(x,y,@tau)",
         __LINE__},

        /* 36 */
        {"exp(x)*π", make_expr_36, "{ π·exp(x) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = @pi*exp(x)\n"
         "return expr(x)",
         __LINE__},

        /* 37 */
        {"τ*exp(x^2)", make_expr_37, "{ τ·exp(x²) | x = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,@tau) = @tau*exp(x^2)\n"
         "return expr(x,@tau)",
         __LINE__},

        /* 38 */
        {"e*sin(x)*cos(y)", make_expr_38, "{ e·sin(x)·cos(y) | x = 1.25, y = 1.25 }",
         "x = 1.25\n"
         "y = 1.25\n"
         "expr(x,y) = e*sin(x)*cos(y)\n"
         "return expr(x,y)",
         __LINE__},

        /* 39 */
        {"π*exp(τ*x)", make_expr_39, "{ π·exp(τx) | x = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,@tau) = @pi*exp(@tau*x)\n"
         "return expr(x,@tau)",
         __LINE__},

        /* 40 */
        {"exp(π*x)*τ", make_expr_40, "{ τ·exp(πx) | x = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,@tau) = @tau*exp(@pi*x)\n"
         "return expr(x,@tau)",
         __LINE__},

        /* 41 */
        {"sin(π*x)", make_expr_41, "{ sin(πx) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = sin(@pi*x)\n"
         "return expr(x)",
         __LINE__},

        /* 42 */
        {"cos(τ*x)", make_expr_42, "{ cos(τx) | x = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,@tau) = cos(@tau*x)\n"
         "return expr(x,@tau)",
         __LINE__},

        /* 43 */
        {"exp(π*τ*x)", make_expr_43, "{ exp(πτx) | x = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,@tau) = exp(@pi*@tau*x)\n"
         "return expr(x,@tau)",
         __LINE__},

        /* 44 */
        {"sin(x)+cos(x)+exp(x)", make_expr_44, "{ sin(x) + cos(x) + exp(x) | x = 1.25 }",
         "x = 1.25\n"
         "expr(x) = sin(x) + cos(x) + exp(x)\n"
         "return expr(x)",
         __LINE__},

        /* 45 */
        {"x + y + π + τ + e", make_expr_45,
         "{ x + y + e + π + τ | x = 1.25, y = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "y = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,y,@tau) = x + y + e + @pi + @tau\n"
         "return expr(x,y,@tau)",
         __LINE__},

        /* 46 */
        {"x*y + π*x + τ*y + e", make_expr_46,
         "{ xy + πx + τy + e | x = 1.25, y = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "y = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,y,@tau) = e + @pi*x + @tau*y + x*y\n"
         "return expr(x,y,@tau)",
         __LINE__},

        /* 47 */
        {"(x+π)*(y+τ)", make_expr_47,
         "{ (x + π)·(y + τ) | x = 1.25, y = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "y = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,y,@tau) = (x + @pi)*(y + @tau)\n"
         "return expr(x,y,@tau)",
         __LINE__},

        /* 48 */
        {"exp(x+π)*exp(y+τ)", make_expr_48,
         "{ exp(x + y + π + τ) | x = 1.25, y = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "y = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,y,@tau) = exp(x + y + @pi + @tau)\n"
         "return expr(x,y,@tau)",
         __LINE__},

        /* 49 */
        {"sin(x+π)*cos(y+τ)", make_expr_49,
         "{ sin(x + π)·cos(y + τ) | x = 1.25, y = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "y = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,y,@tau) = sin(x + @pi)*cos(y + @tau)\n"
         "return expr(x,y,@tau)",
         __LINE__},

        /* 50 */
        {"exp(sin(x+π) + cos(y+τ))", make_expr_50,
         "{ exp(sin(x + π) + cos(y + τ)) | x = 1.25, y = 1.25; τ = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "y = 1.25\n"
         "@tau = 6.283185307179586476925286766559011\n"
         "expr(x,y,@tau) = exp(sin(x + @pi) + cos(y + @tau))\n"
         "return expr(x,y,@tau)",
         __LINE__},
    };

    /* ============================================================
     *  Test loop — formatted with bold PASS/FAIL and file:line
     * ============================================================ */
    const int N = (int)(sizeof(tests) / sizeof(tests[0]));

    for (int i = 0; i < N; i++) {
        expr_t *f = tests[i].make();
        expr_t *simp = expr_simplify(f);

        char *got_expr = expr_to_string(simp, style_EXPRESSION);
        char *got_func = expr_to_string(simp, style_FUNCTION);
        char *want_func_c = test_legacy_function_want_to_c(tests[i].want_func);
        const char *want_func = want_func_c ? want_func_c : tests[i].want_func;

        int ok_expr = strcmp(got_expr, tests[i].want_expr) == 0;
        int ok_func = strcmp(got_func, want_func) == 0;

        /* ---------------- EXPR block ---------------- */
        if (ok_expr) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " %s (EXPR)\n", tests[i].src);
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " %s (EXPR): " C_RED "%s:%d:1\n" C_RESET, tests[i].src, __FILE__,
                   tests[i].line);
            TEST_FAIL();
        }

        printf(C_BOLD "  got      " C_RESET "%s\n", got_expr);
        printf(C_BOLD "  want " C_RESET "%s\n", tests[i].want_expr);

        /* ---------------- FUNC block ---------------- */
        if (ok_func) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " %s (FUNC)\n", tests[i].src);
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " %s (FUNC): " C_RED "%s:%d:1\n" C_RESET, tests[i].src, __FILE__,
                   tests[i].line);
            TEST_FAIL();
        }

        /* got block */
        {
            const char *p = got_func;
            const char *nl;
            printf(C_BOLD "  got      " C_RESET);
            while ((nl = strchr(p, '\n'))) {
                fwrite(p, 1, nl - p, stdout);
                printf("\n           ");
                p = nl + 1;
            }
            printf("%s\n", p);
        }

        printf("  ───────────────────────────────\n");

        /* want block */
        {
            const char *p = want_func;
            const char *nl;
            printf(C_BOLD "  want " C_RESET);
            while ((nl = strchr(p, '\n'))) {
                fwrite(p, 1, nl - p, stdout);
                printf("\n           ");
                p = nl + 1;
            }
            printf("%s\n", p);
        }

        printf("\n");

        free(got_expr);
        free(got_func);
        free(want_func_c);
        expr_free(simp);
        expr_free(f);
    }
}

/* ============================================================
 *  Builders for unnamed-variable tests (U01–U06)
 * ============================================================ */

/* U01: x₀² */
expr_t *make_expr_u01(void)
{
    expr_t *x = test_expr_new_var_d(1.25);
    expr_t *f = expr_mul(x, x);
    expr_free(x);
    return f;
}

/* U02: x₀³ */
expr_t *make_expr_u02(void)
{
    expr_t *x = test_expr_new_var_d(1.25);
    expr_t *t1 = expr_mul(x, x);
    expr_t *f = expr_mul(t1, x);
    expr_free(x);
    expr_free(t1);
    return f;
}

/* U03: x₀³x₁³  (mirrors test 09, but with unnamed vars) */
expr_t *make_expr_u03(void)
{
    expr_t *x = test_expr_new_var_d(1.25);
    expr_t *y = test_expr_new_var_d(1.25);
    expr_t *t1 = expr_pow_d(x, 2.0);
    expr_t *t2 = expr_pow_d(y, 3.0);
    expr_t *t3 = expr_mul(t1, t2);
    expr_t *f = expr_mul(t3, x);
    expr_free(x);
    expr_free(y);
    expr_free(t1);
    expr_free(t2);
    expr_free(t3);
    return f;
}

/* U04: 2x₀²  (coefficient stays numeric after simplification) */
expr_t *make_expr_u04(void)
{
    expr_t *x = test_expr_new_var_d(1.25);
    expr_t *t1 = expr_mul(x, x);
    expr_t *t2 = expr_mul(x, x);
    expr_t *f = expr_add(t1, t2);
    expr_free(x);
    expr_free(t1);
    expr_free(t2);
    return f;
}

/* U05: sin(x₀)·cos(x₀) */
expr_t *make_expr_u05(void)
{
    expr_t *x = test_expr_new_var_d(1.25);
    expr_t *sx = expr_sin(x);
    expr_t *cx = expr_cos(x);
    expr_t *f = expr_mul(sx, cx);
    expr_free(x);
    expr_free(sx);
    expr_free(cx);
    return f;
}

/* U06: exp(sin(x₀) + cos(x₀))  (exp merge) */
expr_t *make_expr_u06(void)
{
    expr_t *x = test_expr_new_var_d(1.25);
    expr_t *sx = expr_sin(x);
    expr_t *cx = expr_cos(x);
    expr_t *t1 = expr_exp(sx);
    expr_t *t2 = expr_exp(cx);
    expr_t *f = expr_mul(t1, t2);
    expr_free(x);
    expr_free(sx);
    expr_free(cx);
    expr_free(t1);
    expr_free(t2);
    return f;
}

/* ============================================================
 *  Builders for manually-subscripted constant tests (C01–C04)
 *
 *  Callers pass "c\xE2\x82\x80" (c₀) and "c\xE2\x82\x81" (c₁)
 *  as the name argument to expr_new_named_const so the names are
 *  simple (letter + subscript digit) — they won't be bracketed.
 * ============================================================ */

/* C01: c₀x₀²  (named const × unnamed var²) */
expr_t *make_expr_c01(void)
{
    expr_t *x = test_expr_new_var_d(1.25);
    expr_t *c = test_expr_new_named_const_qf(QF_PI, "c\xE2\x82\x80");
    expr_t *x2 = expr_pow_d(x, 2.0);
    expr_t *f = expr_mul(c, x2);
    expr_free(x);
    expr_free(c);
    expr_free(x2);
    return f;
}

/* C02: c₀·sin(x₀)  (named const × function — needs separator) */
expr_t *make_expr_c02(void)
{
    expr_t *x = test_expr_new_var_d(1.25);
    expr_t *c = test_expr_new_named_const_qf(QF_E, "c\xE2\x82\x80");
    expr_t *sx = expr_sin(x);
    expr_t *f = expr_mul(c, sx);
    expr_free(x);
    expr_free(c);
    expr_free(sx);
    return f;
}

/* C03: x₀ + x₁ + c₀ */
expr_t *make_expr_c03(void)
{
    expr_t *x = test_expr_new_var_d(1.25);
    expr_t *y = test_expr_new_var_d(1.25);
    expr_t *c = test_expr_new_named_const_qf(QF_PI, "c\xE2\x82\x80");
    expr_t *t1 = expr_add(x, y);
    expr_t *f = expr_add(t1, c);
    expr_free(x);
    expr_free(y);
    expr_free(c);
    expr_free(t1);
    return f;
}

/* C04: c₀x₀ + c₁  (two named consts with unnamed var; tests multi-const bindings) */
expr_t *make_expr_c04(void)
{
    expr_t *x = test_expr_new_var_d(1.25);
    expr_t *c0 = test_expr_new_named_const_qf(QF_PI, "c\xE2\x82\x80");
    expr_t *c1 = test_expr_new_named_const_qf(QF_E, "c\xE2\x82\x81");
    expr_t *t1 = expr_mul(c0, x);
    expr_t *f = expr_add(t1, c1);
    expr_free(x);
    expr_free(c0);
    expr_free(c1);
    expr_free(t1);
    return f;
}

/* ============================================================
 *  Builders for multi-character name tests (L01–L09)
 * ============================================================ */

/* L01: [radius]² */
expr_t *make_expr_l01(void)
{
    expr_t *r = test_expr_new_named_var_d(1.25, "radius");
    expr_t *f = expr_pow_d(r, 2.0);
    expr_free(r);
    return f;
}

/* L02: [base]·[height]  (two multi-char vars — separator needed) */
expr_t *make_expr_l02(void)
{
    expr_t *base = test_expr_new_named_var_d(1.25, "base");
    expr_t *height = test_expr_new_named_var_d(1.25, "height");
    expr_t *f = expr_mul(base, height);
    expr_free(base);
    expr_free(height);
    return f;
}

/* L03: [pi]·[radius]²  (multi-char named const × multi-char named var²) */
expr_t *make_expr_l03(void)
{
    expr_t *r = test_expr_new_named_var_d(1.25, "radius");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "pi");
    expr_t *r2 = expr_pow_d(r, 2.0);
    expr_t *f = expr_mul(pi, r2);
    expr_free(r);
    expr_free(pi);
    expr_free(r2);
    return f;
}

/* L04: π·[radius]²  (@pi → π is simple; radius is not — separator needed) */
expr_t *make_expr_l04(void)
{
    expr_t *r = test_expr_new_named_var_d(1.25, "radius");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "@pi");
    expr_t *r2 = expr_pow_d(r, 2.0);
    expr_t *f = expr_mul(pi, r2);
    expr_free(r);
    expr_free(pi);
    expr_free(r2);
    return f;
}

/* L05: sin([theta])·cos([theta]) */
expr_t *make_expr_l05(void)
{
    expr_t *t = test_expr_new_named_var_d(1.25, "theta");
    expr_t *st = expr_sin(t);
    expr_t *ct = expr_cos(t);
    expr_t *f = expr_mul(st, ct);
    expr_free(t);
    expr_free(st);
    expr_free(ct);
    return f;
}

/* L06: [pi]·[tau]·x  (two multi-char consts + one single-char var) */
expr_t *make_expr_l06(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *pi = test_expr_new_named_const_qf(QF_PI, "pi");
    expr_t *tau = test_expr_new_named_const_qf(QF_2PI, "tau");
    expr_t *t1 = expr_mul(pi, tau);
    expr_t *f = expr_mul(t1, x);
    expr_free(x);
    expr_free(pi);
    expr_free(tau);
    expr_free(t1);
    return f;
}

/* L07: [my var]²  (space in name) */
expr_t *make_expr_l07(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "my var");
    expr_t *f = expr_pow_d(x, 2.0);
    expr_free(x);
    return f;
}

/* L08: [2pi]·x  (name starting with a digit) */
expr_t *make_expr_l08(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x");
    expr_t *c = test_expr_new_named_const_qf(QF_PI, "2pi");
    expr_t *f = expr_mul(c, x);
    expr_free(x);
    expr_free(c);
    return f;
}

/* L09: [x']²  (non-alphanumeric character — apostrophe/prime) */
expr_t *make_expr_l09(void)
{
    expr_t *x = test_expr_new_named_var_d(1.25, "x'");
    expr_t *f = expr_pow_d(x, 2.0);
    expr_free(x);
    return f;
}

/* ============================================================
 *  test_expressions_unnamed
 * ============================================================ */
void test_expressions_unnamed(void)
{
    struct {
        const char *src;
        expr_t *(*make)(void);
        const char *want_expr;
        const char *want_func;
        int line;
    } tests[] = {
        /* U01 */
        {"x*x (unnamed)", make_expr_u01, "{ x₀² | x₀ = 1.25 }",
         "x₀ = 1.25\n"
         "expr(x₀) = x₀^2\n"
         "return expr(x₀)",
         __LINE__},

        /* U02 */
        {"x*x*x (unnamed)", make_expr_u02, "{ x₀³ | x₀ = 1.25 }",
         "x₀ = 1.25\n"
         "expr(x₀) = x₀^3\n"
         "return expr(x₀)",
         __LINE__},

        /* U03 */
        {"x^2*y^3*x (unnamed)", make_expr_u03, "{ x₀³x₁³ | x₀ = 1.25, x₁ = 1.25 }",
         "x₀ = 1.25\n"
         "x₁ = 1.25\n"
         "expr(x₀,x₁) = x₀^3*x₁^3\n"
         "return expr(x₀,x₁)",
         __LINE__},

        /* U04 */
        {"x*x + x*x (unnamed)", make_expr_u04, "{ 2x₀² | x₀ = 1.25 }",
         "x₀ = 1.25\n"
         "expr(x₀) = 2*x₀^2\n"
         "return expr(x₀)",
         __LINE__},

        /* U05 */
        {"sin(x)*cos(x) (unnamed)", make_expr_u05, "{ ½·sin(2x₀) | x₀ = 1.25 }",
         "x₀ = 1.25\n"
         "expr(x₀) = sin(2*x₀)/2\n"
         "return expr(x₀)",
         __LINE__},

        /* U06 */
        {"exp(sin(x))*exp(cos(x)) (unnamed)", make_expr_u06, "{ exp(sin(x₀) + cos(x₀)) | x₀ = 1.25 }",
         "x₀ = 1.25\n"
         "expr(x₀) = exp(sin(x₀) + cos(x₀))\n"
         "return expr(x₀)",
         __LINE__},

        /* C01 */
        {"c₀*x₀^2 (named const, unnamed var)", make_expr_c01,
         "{ c₀x₀² | x₀ = 1.25; c₀ = 3.141592653589793238462643383279505 }",
         "x₀ = 1.25\n"
         "c₀ = 3.141592653589793238462643383279505\n"
         "expr(x₀,c₀) = c₀*x₀^2\n"
         "return expr(x₀,c₀)",
         __LINE__},

        /* C02 */
        {"c₀*sin(x₀) (named const, unnamed var)", make_expr_c02,
         "{ c₀·sin(x₀) | x₀ = 1.25; c₀ = 2.718281828459045235360287471352664 }",
         "x₀ = 1.25\n"
         "c₀ = 2.718281828459045235360287471352664\n"
         "expr(x₀,c₀) = c₀*sin(x₀)\n"
         "return expr(x₀,c₀)",
         __LINE__},

        /* C03 */
        {"x₀ + x₁ + c₀", make_expr_c03,
         "{ x₀ + x₁ + c₀ | x₀ = 1.25, x₁ = 1.25; c₀ = 3.141592653589793238462643383279505 }",
         "x₀ = 1.25\n"
         "x₁ = 1.25\n"
         "c₀ = 3.141592653589793238462643383279505\n"
         "expr(x₀,x₁,c₀) = x₀ + x₁ + c₀\n"
         "return expr(x₀,x₁,c₀)",
         __LINE__},

        /* C04 */
        {"c₀*x₀ + c₁ (two named consts, unnamed var)", make_expr_c04,
         "{ c₀x₀ + c₁ | x₀ = 1.25; c₁ = 2.718281828459045235360287471352664, c₀ = 3.141592653589793238462643383279505 "
         "}",
         "x₀ = 1.25\n"
         "c₁ = 2.718281828459045235360287471352664\n"
         "c₀ = 3.141592653589793238462643383279505\n"
         "expr(x₀,c₁,c₀) = c₁ + c₀*x₀\n"
         "return expr(x₀,c₁,c₀)",
         __LINE__},
    };

    const int N = (int)(sizeof(tests) / sizeof(tests[0]));

    for (int i = 0; i < N; i++) {
        expr_t *f = tests[i].make();
        expr_t *simp = expr_simplify(f);

        char *got_expr = expr_to_string(simp, style_EXPRESSION);
        char *got_func = expr_to_string(simp, style_FUNCTION);
        char *want_func_c = test_legacy_function_want_to_c(tests[i].want_func);
        const char *want_func = want_func_c ? want_func_c : tests[i].want_func;

        int ok_expr = strcmp(got_expr, tests[i].want_expr) == 0;
        int ok_func = strcmp(got_func, want_func) == 0;

        if (ok_expr) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " %s (EXPR)\n", tests[i].src);
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " %s (EXPR): " C_RED "%s:%d:1\n" C_RESET, tests[i].src, __FILE__,
                   tests[i].line);
            TEST_FAIL();
        }

        printf(C_BOLD "  got      " C_RESET "%s\n", got_expr);
        printf(C_BOLD "  want " C_RESET "%s\n", tests[i].want_expr);

        if (ok_func) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " %s (FUNC)\n", tests[i].src);
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " %s (FUNC): " C_RED "%s:%d:1\n" C_RESET, tests[i].src, __FILE__,
                   tests[i].line);
            TEST_FAIL();
        }

        {
            const char *p = got_func;
            const char *nl;
            printf(C_BOLD "  got      " C_RESET);
            while ((nl = strchr(p, '\n'))) {
                fwrite(p, 1, nl - p, stdout);
                printf("\n           ");
                p = nl + 1;
            }
            printf("%s\n", p);
        }

        printf("  ───────────────────────────────\n");

        {
            const char *p = want_func;
            const char *nl;
            printf(C_BOLD "  want " C_RESET);
            while ((nl = strchr(p, '\n'))) {
                fwrite(p, 1, nl - p, stdout);
                printf("\n           ");
                p = nl + 1;
            }
            printf("%s\n", p);
        }

        printf("\n");

        free(got_expr);
        free(got_func);
        free(want_func_c);
        expr_free(simp);
        expr_free(f);
    }
}

/* ============================================================
 *  test_expressions_longname
 * ============================================================ */
void test_expressions_longname(void)
{
    struct {
        const char *src;
        expr_t *(*make)(void);
        const char *want_expr;
        const char *want_func;
        int line;
    } tests[] = {
        /* L01 */
        {"radius^2", make_expr_l01, "{ [radius]² | [radius] = 1.25 }",
         "radius = 1.25\n"
         "expr(radius) = radius^2\n"
         "return expr(radius)",
         __LINE__},

        /* L02 */
        {"base * height", make_expr_l02, "{ [base]·[height] | [base] = 1.25, [height] = 1.25 }",
         "base = 1.25\n"
         "height = 1.25\n"
         "expr(base,height) = base*height\n"
         "return expr(base,height)",
         __LINE__},

        /* L03 */
        {"pi * radius^2", make_expr_l03, "{ [pi]·[radius]² | [radius] = 1.25 }",
         "radius = 1.25\n"
         "expr(radius) = [pi]*radius^2\n"
         "return expr(radius)",
         __LINE__},

        /* L04 */
        {"@pi * radius^2", make_expr_l04, "{ π·[radius]² | [radius] = 1.25 }",
         "radius = 1.25\n"
         "expr(radius) = @pi*radius^2\n"
         "return expr(radius)",
         __LINE__},

        /* L05 */
        {"sin(theta)*cos(theta)", make_expr_l05, "{ sin([theta])·cos([theta]) | [theta] = 1.25 }",
         "[theta] = 1.25\n"
         "expr([theta]) = sin([theta])*cos([theta])\n"
         "return expr([theta])",
         __LINE__},

        /* L06 */
        {"pi * tau * x", make_expr_l06, "{ [pi]·[tau]·x | x = 1.25; [tau] = 6.283185307179586476925286766559011 }",
         "x = 1.25\n"
         "[tau] = 6.283185307179586476925286766559011\n"
         "expr(x,[tau]) = [pi]*[tau]*x\n"
         "return expr(x,[tau])",
         __LINE__},

        /* L07: space in name */
        {"\"my var\"^2", make_expr_l07, "{ [my var]² | [my var] = 1.25 }",
         "[my var] = 1.25\n"
         "expr([my var]) = [my var]^2\n"
         "return expr([my var])",
         __LINE__},

        /* L08: name starting with a digit */
        {"\"2pi\" * x", make_expr_l08, "{ [2pi]·x | x = 1.25; [2pi] = 3.141592653589793238462643383279505 }",
         "x = 1.25\n"
         "[2pi] = 3.141592653589793238462643383279505\n"
         "expr(x,[2pi]) = [2pi]*x\n"
         "return expr(x,[2pi])",
         __LINE__},

        /* L09: non-alphanumeric character (apostrophe/prime) */
        {"\"x'\"^2", make_expr_l09, "{ [x']² | [x'] = 1.25 }",
         "[x'] = 1.25\n"
         "expr([x']) = [x']^2\n"
         "return expr([x'])",
         __LINE__},
    };

    const int N = (int)(sizeof(tests) / sizeof(tests[0]));

    for (int i = 0; i < N; i++) {
        expr_t *f = tests[i].make();

        char *got_expr = expr_to_string(f, style_EXPRESSION);
        char *got_func = expr_to_string(f, style_FUNCTION);
        char *want_func_c = test_legacy_function_want_to_c(tests[i].want_func);
        const char *want_func = want_func_c ? want_func_c : tests[i].want_func;

        int ok_expr = strcmp(got_expr, tests[i].want_expr) == 0;
        int ok_func = strcmp(got_func, want_func) == 0;

        if (ok_expr) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " %s (EXPR)\n", tests[i].src);
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " %s (EXPR): " C_RED "%s:%d:1\n" C_RESET, tests[i].src, __FILE__,
                   tests[i].line);
            TEST_FAIL();
        }

        printf(C_BOLD "  got      " C_RESET "%s\n", got_expr);
        printf(C_BOLD "  want " C_RESET "%s\n", tests[i].want_expr);

        if (ok_func) {
            printf(C_BOLD C_GREEN "PASS" C_RESET " %s (FUNC)\n", tests[i].src);
        } else {
            printf(C_BOLD C_RED "FAIL" C_RESET " %s (FUNC): " C_RED "%s:%d:1\n" C_RESET, tests[i].src, __FILE__,
                   tests[i].line);
            TEST_FAIL();
        }

        {
            const char *p = got_func;
            const char *nl;
            printf(C_BOLD "  got      " C_RESET);
            while ((nl = strchr(p, '\n'))) {
                fwrite(p, 1, nl - p, stdout);
                printf("\n           ");
                p = nl + 1;
            }
            printf("%s\n", p);
        }

        printf("  ───────────────────────────────\n");

        {
            const char *p = want_func;
            const char *nl;
            printf(C_BOLD "  want " C_RESET);
            while ((nl = strchr(p, '\n'))) {
                fwrite(p, 1, nl - p, stdout);
                printf("\n           ");
                p = nl + 1;
            }
            printf("%s\n", p);
        }

        printf("\n");

        free(got_expr);
        free(got_func);
        free(want_func_c);
        expr_free(f);
    }
}

/* ============================================================
 *  test_expr_t_from_string — dedicated from_string test group
 * ============================================================ */

/* Round-trip helper: build a expr_t, convert to expr string, parse it back,
 * and verify the evaluated value matches the original. */
void check_roundtrip(const char *label, expr_t *f, int line)
{
    char *s = expr_to_string(f, style_EXPRESSION);
    expr_t *g = expr_from_string(s, NULL);

    if (!g) {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s (from_string returned NULL) %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  string " C_RESET "%s\n\n", s);
        TEST_FAIL();
        free(s);
        expr_free(f);
        return;
    }

    qfloat_t want = expr_eval_qf(f);
    qfloat_t got = expr_eval_qf(g);
    qfloat_t diff = qf_sub(got, want);
    double abs_err = fabs(qf_to_double(diff));
    double exp_d = fabs(qf_to_double(want));
    double rel_err = (exp_d > 0) ? abs_err / exp_d : abs_err;

    const double TOL = 2e-14; /* round-trip through double in binding values */
    if (abs_err < TOL || rel_err < TOL) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " %s\n", label);
        printf(C_BOLD "  string  " C_RESET "%s\n\n", s);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s value mismatch %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  string  " C_RESET "%s\n", s);
        fmt_print(C_BOLD "  got     " C_RESET "{got:.34q}\n", FMT(got));
        fmt_print(C_BOLD "  want  " C_RESET "{want:.34q}\n", FMT(want));
        printf("\n");
        TEST_FAIL();
    }

    free(s);
    expr_free(g);
    expr_free(f);
}

/* Check that parsing an explicit string gives a specific evaluated value. */
void check_parse_val(const char *label, const char *s, double want_d, int line)
{
    expr_t *g = expr_from_string(s, NULL);
    if (!g) {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s (NULL) %s:%d:1\n", label, __FILE__, line);
        TEST_FAIL();
        return;
    }
    double got = expr_eval_d(g);
    double err = fabs(got - want_d);
    double rel = (fabs(want_d) > 0) ? err / fabs(want_d) : err;
    const double TOL = 2e-14;
    if (err < TOL || rel < TOL) {
        char *parsed = expr_to_string(g, style_EXPRESSION);
        printf(C_BOLD C_GREEN "PASS" C_RESET " %s\n", label);
        printf(C_BOLD "  input   " C_RESET "%s\n", s);
        printf(C_BOLD "  parsed  " C_RESET "%s\n\n", parsed ? parsed : "(null)");
        free(parsed);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  string  " C_RESET "%s\n", s);
        printf(C_BOLD "  got     " C_RESET "%.17g\n", got);
        printf(C_BOLD "  want  " C_RESET "%.17g\n", want_d);
        printf("\n");
        TEST_FAIL();
    }
    expr_free(g);
}

/* Check that parsing a string returns NULL (want error path).
 * Note: expr_from_string prints diagnostics to stderr for error cases. */
void check_parse_null(const char *label, const char *s, int line)
{
    expr_t *g = expr_from_string(s, NULL);
    if (!g) {
        printf(C_BOLD C_GREEN "PASS" C_RESET " %s\n\n", label);
    } else {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s (want NULL) %s:%d:1\n\n", label, __FILE__, line);
        TEST_FAIL();
        expr_free(g);
    }
}

void check_parse_null_stderr_contains(const char *label, const char *s, const char *want_substring, int line)
{
    const char *capture_path = NULL;
    int saved_stderr;
    expr_t *g;
    FILE *f;
    long size;
    char *buf;
    size_t nread;

    saved_stderr = test_case_begin_stderr_capture("expr-from-string-stderr.txt", &capture_path);
    if (saved_stderr < 0 || !capture_path) {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s (stderr capture unavailable) %s:%d:1\n\n", label, __FILE__, line);
        TEST_FAIL();
        return;
    }

    g = expr_from_string(s, NULL);

    if (!test_case_end_stderr_capture(saved_stderr)) {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s (stderr restore failed) %s:%d:1\n\n", label, __FILE__, line);
        TEST_FAIL();
        if (g)
            expr_free(g);
        return;
    }

    if (g) {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s (want NULL) %s:%d:1\n\n", label, __FILE__, line);
        TEST_FAIL();
        expr_free(g);
        return;
    }

    f = fopen(capture_path, "rb");
    if (!f) {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s (stderr capture unreadable) %s:%d:1\n\n", label, __FILE__, line);
        TEST_FAIL();
        return;
    }

    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        printf(C_BOLD C_RED "FAIL" C_RESET " %s (stderr capture seek failed) %s:%d:1\n\n", label, __FILE__, line);
        TEST_FAIL();
        return;
    }

    size = ftell(f);
    if (size < 0 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        printf(C_BOLD C_RED "FAIL" C_RESET " %s (stderr capture size failed) %s:%d:1\n\n", label, __FILE__, line);
        TEST_FAIL();
        return;
    }

    buf = malloc((size_t)size + 1u);
    if (!buf) {
        fclose(f);
        printf(C_BOLD C_RED "FAIL" C_RESET " %s (stderr capture alloc failed) %s:%d:1\n\n", label, __FILE__, line);
        TEST_FAIL();
        return;
    }

    nread = fread(buf, 1, (size_t)size, f);
    buf[nread] = '\0';
    fclose(f);

    if (want_substring && *want_substring && !strstr(buf, want_substring)) {
        printf(C_BOLD C_RED "FAIL" C_RESET " %s (missing stderr substring) %s:%d:1\n", label, __FILE__, line);
        printf(C_BOLD "  want stderr to contain " C_RESET "%s\n", want_substring);
        printf(C_BOLD "  got stderr             " C_RESET "%s\n\n", buf);
        TEST_FAIL();
        free(buf);
        return;
    }

    printf(C_BOLD C_GREEN "PASS" C_RESET " %s\n", label);
    if (want_substring && *want_substring)
        printf(C_BOLD "  stderr  " C_RESET "contains \"%s\"\n\n", want_substring);
    else
        printf("\n");
    free(buf);
}

/* ---- Legacy pure-constant parse format: { name = val } ---- */
