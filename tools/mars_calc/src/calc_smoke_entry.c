/**
 * @file calc_smoke_entry.c
 * @brief Optional native GTK self-checks for numerical constant entry and retained source identities.
 *
 * Uses an independent text surface and disposable session to verify ordinary digits remain editable while
 * explicitly selected constants retain their identities through operators, inspection, diagnostics and reopening.
 * Invoked only by the calculator's smoke-test route; it never changes the live calculator or user preferences.
 */
#include <gtk/gtk.h>
#include <string.h>

#include "file-t.h"
#include "format-t.h"
#include "calc_engine.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_display_internal.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_entry_internal.h"

static bool smoke_entry_source(calc_display_t *display, const char *expected)
{
    string_t *source = calc_display_source(display);
    bool ok = source && !strcmp(string_c_str(source), expected);
    if (!ok)
        g_printerr("Constant source: got %s; expected %s\n", source ? string_c_str(source) : "(null)", expected);
    string_free(source);
    return ok;
}

bool calc_smoke_entry_sources(void)
{
    calc_display_t *display = calc_display_new();
    bool ok = display && calc_display_insert_constant(display, "3.14159", "pi") &&
              !strcmp(calc_display_text(display), "3.14159") && smoke_entry_source(display, "(pi)") &&
              calc_display_insert(display, "+2") && smoke_entry_source(display, "(pi)+2");
    calc_display_show_stack(display, "X: 3");
    calc_display_hide_stack(display);
    ok = smoke_entry_source(display, "(pi)+2") && ok;
    calc_display_show_error(display, "test diagnostic");
    ok = calc_display_dismiss_error(display) && smoke_entry_source(display, "(pi)+2") && ok;
    calc_session_view_t view = {0}, restored = {0};
    calc_t *calculator = calc_new(), *loaded = calc_new(), *reference = calc_new();
    string_t *source = calc_display_source(display);
    ok = calc_display_capture_session(display, &view) && source && calc_set_precision(calculator, 53) &&
         calc_enter(calculator, string_c_str(source)) && ok;
    string_free(source);
    string_t *temporary = string_new_with("/tmp");
    file_t *root = file_create_temp_directory(temporary);
    string_t *path = root ? fmt_string("{root}/session", FMT(root, file_path(root))) : NULL;
    file_t *session = path ? file_new(path) : NULL;
    bool found = false;
    ok = session && calc_session_save(path, calculator, &view) &&
         calc_session_load(path, &loaded, &restored, &found) && found &&
         calc_display_set_input(display, "unrelated") && calc_display_restore_session(display, loaded, &restored) &&
         smoke_entry_source(display, "(pi)+2") && calc_set_precision(loaded, 1024) &&
         calc_set_precision(reference, 1024) && calc_enter(reference, "pi+2") && ok;
    number_t value = calc_result(loaded), expected = calc_result(reference);
    ok = num_eq(value, expected) && ok;
    num_destroy(&expected);
    num_destroy(&value);
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(calc_display_editor(display)));
    GtkTextIter first, last;
    gtk_text_buffer_get_iter_at_offset(buffer, &first, 2);
    gtk_text_buffer_get_iter_at_offset(buffer, &last, 3);
    gtk_text_buffer_delete(buffer, &first, &last);
    gtk_text_buffer_insert(buffer, &first, "9", 1);
    ok = smoke_entry_source(display, "3.94159+2") && ok;
    ok = calc_display_set_input(display, "3.14159") && smoke_entry_source(display, "3.14159") &&
         calc_display_set_input(display, "2+") && calc_display_insert_constant(display, "2.71828", "e") &&
         calc_display_insert(display, "+") && calc_display_insert_constant(display, "3.14159", "pi") &&
         smoke_entry_source(display, "2+(e)+(pi)") && ok;
    string_t *annotations = calc_display_annotations(display), *visible = string_new_with(calc_display_input(display));
    ok = annotations && visible && calc_display_set_input(display, string_c_str(visible)) &&
         calc_display_annotate(display, annotations) && smoke_entry_source(display, "2+(e)+(pi)") && ok;
    string_free(visible);
    string_free(annotations);
    ok = calc_display_set_input(display, "") && calc_display_insert_constant(display, "3.14159", "pi") &&
         calc_display_insert(display, "5") && smoke_entry_source(display, "3.141595") && ok;
    if (session)
        ok = file_delete(session) && ok;
    ok = root && file_remove_directory(root) && ok;
    file_free(session);
    file_free(root);
    string_free(path);
    string_free(temporary);
    calc_free(reference);
    calc_free(loaded);
    calc_free(calculator);
    calc_session_view_clear(&restored);
    calc_session_view_clear(&view);
    calc_display_free(display);
    g_print("Calculator constant origins: %s (numeric display, operators, edits, retained views and saved sources)\n",
            ok ? "passed" : "failed");
    return ok;
}
