/**
 * @file test_calc_touch.c
 * @brief Execute the served calculator's real touch handler against controlled browser event fixtures.
 *
 * Reads the maintained viewer and gesture fixtures with the file module, then evaluates the original
 * handler in an isolated JavaScriptCore context. Touch sequences check taps, swipes, repaint-retargeted
 * releases and recovery without a network server, GPU or browser profile. JavaScriptCore is an optional
 * verification runtime loaded dynamically; neither the calculator nor ordinary controller tests require it.
 */
#include <dlfcn.h>
#include <glib-object.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "file-t.h"
#include "format-t.h"

static string_t *read_source(const char *name)
{
    string_t *path = string_new_with(name);
    file_t *file = path ? file_new(path) : NULL;
    string_t *text = file ? file_read_all_text(file) : NULL;
    file_free(file);
    string_free(path);
    return text;
}

/* Exercise the maintained browser handler rather than a reimplementation of its gesture decisions. */
int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    void *runtime = dlopen("libjavascriptcoregtk-6.0.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!runtime) {
        fputs("SKIP: Optional JavaScriptCore GTK runtime is unavailable\n", stderr);
        return 77;
    }
    gpointer (*create)(void) = dlsym(runtime, "jsc_context_new");
    gpointer (*evaluate)(gpointer, const char *, gssize) = dlsym(runtime, "jsc_context_evaluate");
    gpointer (*exception)(gpointer) = dlsym(runtime, "jsc_context_get_exception");
    char *(*exception_text)(gpointer) = dlsym(runtime, "jsc_exception_to_string");
    char *(*value_text)(gpointer) = dlsym(runtime, "jsc_value_to_string");
    if (!create || !evaluate || !exception || !exception_text || !value_text) return 2;
    string_t *page = read_source(argv[1]), *script = read_source(argv[2]);
    const char *start = page ? strstr(string_c_str(page), "        function installTouchEvents(remote) {") : NULL;
    const char *end = start ? strstr(start, "\n        function layoutCalculator() {") : NULL;
    bool ok = script && start && end && string_append_cstr(script, "\n") >= 0 &&
              string_append_bytes(script, start, (size_t)(end - start)) >= 0;
    gpointer context = ok ? create() : NULL;
    gpointer result = context ? evaluate(context, string_c_str(script), -1) : NULL;
    gpointer error = context ? exception(context) : NULL;
    if (error) {
        char *message = exception_text(error);
        fprintf(stderr, "Touch regression failed: %s\n", message ? message : "unknown exception");
        g_free(message);
    }
    ok = context && result && !error && ok;
    if (result) g_object_unref(result);
    if (ok) {
        result = evaluate(context, "JSON.stringify(testResults)", -1);
        char *report = result ? value_text(result) : NULL;
        ok = report && !exception(context);
        if (report) fmt_print("{report}\n", FMT(report));
        g_free(report);
        if (result) g_object_unref(result);
    }
    if (context) g_object_unref(context);
    string_free(script);
    string_free(page);
    /* Registered GObject type callbacks keep their runtime code resident until process exit. */
    return ok ? 0 : 1;
}
