/**
 * @file calc_display.c
 * @brief One GTK text surface for calculator entry, full results, diagnostics and optional stack inspection.
 *
 * Stores presentation state rather than mathematical operands. Result text never becomes a calculation
 * input implicitly: new typing starts an entry, while Infix operator continuation inserts ans. Native text
 * buffer signals enforce the input bound and keep mouse, keyboard, paste and keypad edits consistent.
 * Diagnostics retain the preceding view for Escape recovery and never enter the numerical parser.
 * A rounded toggle sits flush with the scrolling frame's bottom-right corner. It expands the same surface;
 * stack inspection uses compact type and a visible scrollbar that leaves the corner control clear.
 */
#include <string.h>

#include "format-t.h"
#include "calc_engine.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_display_internal.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_entry_internal.h"

typedef enum { CALC_DISPLAY_RESULT, CALC_DISPLAY_INPUT, CALC_DISPLAY_STACK, CALC_DISPLAY_ERROR } calc_display_mode_t;

struct _calc_display_t {
    GtkWidget *root, *scroll, *view, *expander;
    GtkTextBuffer *buffer;
    GtkTextMark *end_mark;
    string_t *cache, *saved, *saved_annotations;
    calc_display_mode_t mode, saved_mode;
    calc_presentation_t presentation, saved_presentation;
    guint scroll_tick;
    unsigned scroll_frames;
    unsigned saved_cursor, saved_anchor;
    bool updating, infix, has_answer, editing_signal;
};

static void calc_display_selection(calc_display_t *display, unsigned *cursor, unsigned *anchor)
{
    GtkTextIter insert, bound;
    gtk_text_buffer_get_iter_at_mark(display->buffer, &insert, gtk_text_buffer_get_insert(display->buffer));
    gtk_text_buffer_get_iter_at_mark(display->buffer, &bound, gtk_text_buffer_get_selection_bound(display->buffer));
    *cursor = (unsigned)gtk_text_iter_get_offset(&insert);
    *anchor = (unsigned)gtk_text_iter_get_offset(&bound);
}

static void calc_display_select(calc_display_t *display, unsigned cursor, unsigned anchor)
{
    GtkTextIter insert, bound;
    unsigned count = (unsigned)gtk_text_buffer_get_char_count(display->buffer);
    gtk_text_buffer_get_iter_at_offset(display->buffer, &insert, (int)MIN(cursor, count));
    gtk_text_buffer_get_iter_at_offset(display->buffer, &bound, (int)MIN(anchor, count));
    gtk_text_buffer_select_range(display->buffer, &insert, &bound);
}

bool calc_display_capture_session(calc_display_t *display, calc_session_view_t *view)
{
    if (!display || !view || view->input)
        return false;
    bool retained = display->mode == CALC_DISPLAY_STACK || display->mode == CALC_DISPLAY_ERROR;
    calc_display_mode_t mode = retained ? display->saved_mode : display->mode;
    const char *input = calc_display_input(display);
    string_t *text = string_new();
    if (!text || string_append_bytes(text, input, strlen(input)) != 0) {
        string_free(text);
        return false;
    }
    view->input = text;
    view->annotations = calc_display_annotations(display);
    if (!view->annotations)
        return false;
    view->editing = mode == CALC_DISPLAY_INPUT;
    view->presentation = retained ? display->saved_presentation : display->presentation;
    view->stack = display->mode == CALC_DISPLAY_STACK;
    view->expanded = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(display->expander));
    if (retained) {
        view->cursor = display->saved_cursor;
        view->anchor = display->saved_anchor;
    } else if (view->editing)
        calc_display_selection(display, &view->cursor, &view->anchor);
    return true;
}

bool calc_display_restore_session(calc_display_t *display, const calc_t *calculator, const calc_session_view_t *view)
{
    if (!display || !calculator || !view || !view->input)
        return false;
    if (view->editing) {
        if (!calc_display_set_input(display, string_c_str(view->input)))
            return false;
        if (!calc_display_annotate(display, view->annotations))
            return false;
        calc_display_select(display, view->cursor, view->anchor);
    } else {
        string_t *text = calc_result_present(calculator, view->presentation);
        if (!text && view->presentation != CALC_DECIMAL)
            return false;
        calc_display_show_presentation(display, text ? string_c_str(text) : NULL, view->presentation);
        string_free(text);
    }
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(display->expander), view->expanded);
    return true;
}

static void calc_display_changed(GtkTextBuffer *buffer, gpointer data)
{
    (void)buffer;
    calc_display_t *display = data;
    string_free(display->cache);
    display->cache = NULL;
}

static gboolean calc_display_scroll_bottom(GtkWidget *widget, GdkFrameClock *clock, gpointer data)
{
    (void)widget;
    (void)clock;
    calc_display_t *display = data;
    /* Font reflow and focus scrolling must settle before the final stack position is selected. */
    if (display->mode == CALC_DISPLAY_STACK && display->scroll_frames++ < 2)
        return G_SOURCE_CONTINUE;
    if (display->mode == CALC_DISPLAY_STACK) {
        GtkAdjustment *adjustment = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(display->scroll));
        gtk_adjustment_set_value(adjustment, gtk_adjustment_get_upper(adjustment) -
                                             gtk_adjustment_get_page_size(adjustment));
    }
    display->scroll_tick = 0;
    return G_SOURCE_REMOVE;
}

static void calc_display_queue_scroll(calc_display_t *display)
{
    /* GTK validates the final line before following this mark, including lazy font and wrapping changes. */
    gtk_text_view_scroll_to_mark(GTK_TEXT_VIEW(display->view), display->end_mark, 0, true, 0, 1);
    if (display->scroll_tick)
        gtk_widget_remove_tick_callback(display->view, display->scroll_tick);
    display->scroll_frames = 0;
    display->scroll_tick = gtk_widget_add_tick_callback(display->view, calc_display_scroll_bottom, display, NULL);
}

static void calc_display_replace(calc_display_t *display, const char *text)
{
    char *copy = g_strdup(text);
    calc_entry_clear(display->buffer);
    bool stack = display->mode == CALC_DISPLAY_STACK;
    if (stack)
        gtk_widget_add_css_class(display->view, "stack");
    else
        gtk_widget_remove_css_class(display->view, "stack");
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(display->scroll), GTK_POLICY_NEVER,
                                   stack ? GTK_POLICY_ALWAYS : GTK_POLICY_AUTOMATIC);
    if (display->mode == CALC_DISPLAY_ERROR)
        gtk_widget_add_css_class(display->view, "error");
    else
        gtk_widget_remove_css_class(display->view, "error");
    display->updating = true;
    if (display->editing_signal) {
        /* A native edit already owns a user action; set_text would begin an incompatible irreversible action. */
        GtkTextIter start, end;
        gtk_text_buffer_get_bounds(display->buffer, &start, &end);
        gtk_text_buffer_delete(display->buffer, &start, &end);
        gtk_text_buffer_insert(display->buffer, &start, copy, -1);
    } else
        gtk_text_buffer_set_text(display->buffer, copy, -1);
    g_free(copy);
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(display->buffer, &end);
    gtk_text_buffer_place_cursor(display->buffer, &end);
    gtk_text_view_set_editable(GTK_TEXT_VIEW(display->view), display->mode != CALC_DISPLAY_STACK);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(display->view), display->mode != CALC_DISPLAY_STACK);
    if (stack)
        calc_display_queue_scroll(display);
    display->updating = false;
}

static void calc_display_grip(GtkDrawingArea *area, cairo_t *cr, int width, int height, gpointer data)
{
    (void)data;
    GdkRGBA colour;
    gtk_widget_get_color(GTK_WIDGET(area), &colour);
    gdk_cairo_set_source_rgba(cr, &colour);
    cairo_set_line_width(cr, 1.25);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    for (int offset = 3; offset <= 11; offset += 4) {
        cairo_move_to(cr, width - 4 - offset, height - 4);
        cairo_line_to(cr, width - 4, height - 4 - offset);
    }
    cairo_stroke(cr);
}

static void calc_display_expansion_changed(GtkToggleButton *button, gpointer data)
{
    calc_display_t *display = data;
    bool expanded = gtk_toggle_button_get_active(button);
    gtk_widget_set_vexpand(display->root, expanded);
    const char *label = expanded ? "Restore compact display" : "Expand display";
    gtk_widget_set_tooltip_text(GTK_WIDGET(button), label);
    gtk_accessible_update_property(GTK_ACCESSIBLE(button), GTK_ACCESSIBLE_PROPERTY_LABEL, label, -1);
    if (display->mode == CALC_DISPLAY_STACK)
        calc_display_queue_scroll(display);
}

static void calc_display_inserted(GtkTextBuffer *buffer, GtkTextIter *location, char *text, int length, gpointer data)
{
    calc_display_t *display = data;
    if (display->updating)
        return;
    if (display->mode != CALC_DISPLAY_INPUT) {
        g_signal_stop_emission_by_name(buffer, "insert-text");
        display->editing_signal = true;
        calc_display_hide_stack(display);
        string_t *input = string_new();
        if (display->infix && length == 1 && strchr("+-*/^%", *text))
            string_append_cstr(input, display->has_answer ? "ans" : "0");
        if (input && string_append_bytes(input, text, (size_t)length) >= 0)
            calc_display_set_input(display, string_c_str(input));
        string_free(input);
        display->editing_signal = false;
        gtk_text_buffer_get_end_iter(buffer, location);
        return;
    }
    size_t bytes = strlen(calc_display_text(display));
    if ((size_t)length > CALC_INPUT_LIMIT || bytes > CALC_INPUT_LIMIT - (size_t)length) {
        g_signal_stop_emission_by_name(buffer, "insert-text");
        gtk_widget_error_bell(display->view);
    }
}

static void calc_display_deleted(GtkTextBuffer *buffer, GtkTextIter *start, GtkTextIter *end, gpointer data)
{
    calc_display_t *display = data;
    if (display->updating || display->mode == CALC_DISPLAY_INPUT)
        return;
    g_signal_stop_emission_by_name(buffer, "delete-range");
    display->editing_signal = true;
    calc_display_set_input(display, "");
    display->editing_signal = false;
    gtk_text_buffer_get_end_iter(buffer, start);
    *end = *start;
}

/* Own one reference so delayed window jobs cannot leave display callbacks pointing at freed state. */
calc_display_t *calc_display_new(void)
{
    calc_display_t *display = g_new0(calc_display_t, 1);
    display->root = gtk_overlay_new();
    g_object_ref_sink(display->root);
    display->scroll = gtk_scrolled_window_new();
    gtk_widget_add_css_class(display->scroll, "display-frame");
    gtk_widget_set_overflow(display->scroll, GTK_OVERFLOW_HIDDEN);
    gtk_scrolled_window_set_overlay_scrolling(GTK_SCROLLED_WINDOW(display->scroll), false);
    display->view = gtk_text_view_new();
    display->buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(display->view));
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(display->buffer, &end);
    display->end_mark = gtk_text_buffer_create_mark(display->buffer, NULL, &end, false);
    display->infix = true;
    gtk_widget_set_size_request(display->scroll, -1, 140);
    gtk_widget_add_css_class(display->view, "display");
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(display->view), GTK_WRAP_WORD_CHAR);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(display->scroll), display->view);
    gtk_overlay_set_child(GTK_OVERLAY(display->root), display->scroll);
    display->expander = gtk_toggle_button_new();
    gtk_widget_add_css_class(display->expander, "display-expander");
    GtkWidget *grip = gtk_drawing_area_new();
    gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(grip), 22);
    gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(grip), 22);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(grip), calc_display_grip, NULL, NULL);
    gtk_button_set_child(GTK_BUTTON(display->expander), grip);
    gtk_widget_set_halign(display->expander, GTK_ALIGN_END);
    gtk_widget_set_valign(display->expander, GTK_ALIGN_END);
    gtk_widget_set_cursor_from_name(display->expander, "pointer");
    gtk_overlay_add_overlay(GTK_OVERLAY(display->root), display->expander);
    gtk_overlay_set_measure_overlay(GTK_OVERLAY(display->root), display->expander, false);
    g_signal_connect(display->expander, "toggled", G_CALLBACK(calc_display_expansion_changed), display);
    calc_display_expansion_changed(GTK_TOGGLE_BUTTON(display->expander), display);
    g_signal_connect(display->buffer, "changed", G_CALLBACK(calc_display_changed), display);
    g_signal_connect(display->buffer, "insert-text", G_CALLBACK(calc_display_inserted), display);
    g_signal_connect(display->buffer, "delete-range", G_CALLBACK(calc_display_deleted), display);
    g_signal_connect_after(display->buffer, "insert-text", G_CALLBACK(calc_entry_inserted), display);
    calc_display_show_result(display, NULL);
    return display;
}

/* Disconnect borrowed callbacks before releasing the widget tree and cached text. */
void calc_display_free(calc_display_t *display)
{
    if (!display)
        return;
    g_signal_handlers_disconnect_by_data(display->buffer, display);
    g_signal_handlers_disconnect_by_data(display->expander, display);
    if (display->scroll_tick)
        gtk_widget_remove_tick_callback(display->view, display->scroll_tick);
    g_object_unref(display->root);
    string_free(display->cache);
    string_free(display->saved);
    string_free(display->saved_annotations);
    g_free(display);
}

/* Borrow the single scrollable calculator surface with its expansion control. */
GtkWidget *calc_display_widget(const calc_display_t *display)
{
    return display ? display->root : NULL;
}

/* Borrow the toggle used by the window to divide spare height between the display and keypad. */
GtkWidget *calc_display_expander(const calc_display_t *display)
{
    return display ? display->expander : NULL;
}

/* Borrow its sole text view. */
GtkWidget *calc_display_editor(const calc_display_t *display)
{
    return display ? display->view : NULL;
}

/* Cache a native buffer copy until the next edit, without reparsing mathematical output. */
const char *calc_display_text(calc_display_t *display)
{
    if (!display)
        return "";
    if (!display->cache) {
        GtkTextIter start, end;
        gtk_text_buffer_get_bounds(display->buffer, &start, &end);
        char *text = gtk_text_buffer_get_text(display->buffer, &start, &end, false);
        display->cache = string_new_with(text);
        g_free(text);
    }
    return display->cache ? string_c_str(display->cache) : "";
}

/* Only actual entry text is supplied to the numerical controller. */
const char *calc_display_input(calc_display_t *display)
{
    if (!display)
        return "";
    if (display->mode == CALC_DISPLAY_STACK || display->mode == CALC_DISPLAY_ERROR)
        return display->saved_mode == CALC_DISPLAY_INPUT && display->saved ? string_c_str(display->saved) : "";
    return display->mode == CALC_DISPLAY_INPUT ? calc_display_text(display) : "";
}

/* Replace the editable input; this never changes calculator operands. */
bool calc_display_set_input(calc_display_t *display, const char *input)
{
    if (!display || !input || strnlen(input, CALC_INPUT_LIMIT + 1) > CALC_INPUT_LIMIT)
        return false;
    display->mode = CALC_DISPLAY_INPUT;
    display->presentation = CALC_DECIMAL;
    calc_display_replace(display, input);
    string_free(display->saved);
    display->saved = NULL;
    string_free(display->saved_annotations);
    display->saved_annotations = NULL;
    return true;
}

/* Render one of the four temporary answer views while leaving every calculation operand in the controller. */
void calc_display_show_presentation(calc_display_t *display, const char *text, calc_presentation_t presentation)
{
    if (!display || (unsigned)presentation >= CALC_PRESENTATION_COUNT)
        return;
    display->mode = CALC_DISPLAY_RESULT;
    display->presentation = text ? presentation : CALC_DECIMAL;
    display->has_answer = text != NULL;
    calc_display_replace(display, text ? text : "0");
    string_free(display->saved);
    display->saved = NULL;
    string_free(display->saved_annotations);
    display->saved_annotations = NULL;
}

/* Render a result at full stored precision and wait for a new entry or ans continuation. */
void calc_display_show_result(calc_display_t *display, const char *text)
{
    calc_display_show_presentation(display, text, CALC_DECIMAL);
}

/* Retain the DMS presentation kind separately from the numeric answer and pending entry. */
void calc_display_show_dms(calc_display_t *display, const char *text)
{
    if (text)
        calc_display_show_presentation(display, text, CALC_DMS);
}

/* Preserve the cursor and explicit selection while using the same buffer signals as native typing. */
bool calc_display_insert(calc_display_t *display, const char *text)
{
    if (!display || !text)
        return false;
    calc_display_hide_stack(display);
    size_t length = strnlen(text, CALC_INPUT_LIMIT + 1);
    if (length > CALC_INPUT_LIMIT)
        return false;
    GtkTextIter start, end;
    bool selection = display->mode == CALC_DISPLAY_INPUT &&
                     gtk_text_buffer_get_selection_bounds(display->buffer, &start, &end);
    size_t existing = display->mode == CALC_DISPLAY_INPUT ? strlen(calc_display_text(display)) : 0;
    if (selection) {
        char *selected = gtk_text_buffer_get_text(display->buffer, &start, &end, false);
        existing -= strlen(selected);
        g_free(selected);
    } else if (calc_display_showing_result(display) && display->infix && length == 1 && strchr("+-*/^%", *text)) {
        existing = display->has_answer ? 3 : 1;
    }
    if (existing > CALC_INPUT_LIMIT - length)
        return false;
    gtk_widget_grab_focus(display->view);
    if (selection)
        gtk_text_buffer_delete(display->buffer, &start, &end);
    gtk_text_buffer_get_iter_at_mark(display->buffer, &start, gtk_text_buffer_get_insert(display->buffer));
    gtk_text_buffer_insert(display->buffer, &start, text, (int)length);
    gtk_text_buffer_place_cursor(display->buffer, &start);
    return true;
}

static bool calc_display_operand_edge(GtkTextIter at, bool before)
{
    if (before && !gtk_text_iter_backward_char(&at))
        return false;
    /* Only the nearest non-space character matters; each walk is bounded by CALC_INPUT_LIMIT. */
    while (!gtk_text_iter_is_end(&at)) {
        gunichar c = gtk_text_iter_get_char(&at);
        if (!g_unichar_isspace(c))
            return g_unichar_isalnum(c) || c == '_' || c == '.' || c == (before ? ')' : '(') ||
                   (before && c == '!');
        if (!(before ? gtk_text_iter_backward_char(&at) : gtk_text_iter_forward_char(&at)))
            break;
    }
    return false;
}

/* Keep constant digits separate from neighbouring operands without changing cursor or selection semantics. */
static bool calc_display_insert_numeric(calc_display_t *display, const char *text, const char *name)
{
    if (!display || !text || !*text)
        return false;
    calc_display_hide_stack(display);
    bool left = false, right = false;
    if (display->mode == CALC_DISPLAY_INPUT) {
        GtkTextIter start, end;
        if (!gtk_text_buffer_get_selection_bounds(display->buffer, &start, &end)) {
            gtk_text_buffer_get_iter_at_mark(display->buffer, &start, gtk_text_buffer_get_insert(display->buffer));
            end = start;
        }
        left = calc_display_operand_edge(start, true);
        right = calc_display_operand_edge(end, false);
    }
    string_t *insertion = fmt_string("{prefix}{text}{suffix}", FMT(prefix, left ? "*" : ""), FMT(text),
                                    FMT(suffix, right ? "*" : ""));
    bool ok = insertion && calc_display_insert(display, string_c_str(insertion));
    if (ok && name) {
        GtkTextIter cursor;
        gtk_text_buffer_get_iter_at_mark(display->buffer, &cursor, gtk_text_buffer_get_insert(display->buffer));
        unsigned end = (unsigned)gtk_text_iter_get_offset(&cursor) - (right ? 1 : 0);
        ok = calc_entry_mark(display->buffer, end - (unsigned)g_utf8_strlen(text, -1), end, name);
    }
    string_free(insertion);
    return ok;
}

/* Insert ordinary numeric text without attributing a constant identity to coincident digits. */
bool calc_display_insert_number(calc_display_t *display, const char *text)
{
    return calc_display_insert_numeric(display, text, NULL);
}

/* Explicit keypad constants keep their identities independently of the displayed approximation. */
bool calc_display_insert_constant(calc_display_t *display, const char *text, const char *name)
{
    return name && calc_display_insert_numeric(display, text, name);
}

string_t *calc_display_annotations(calc_display_t *display)
{
    bool retained = display->mode == CALC_DISPLAY_STACK || display->mode == CALC_DISPLAY_ERROR;
    return retained ? (display->saved_annotations ? string_clone(display->saved_annotations) : string_new()) :
                     calc_display_editing(display) ? calc_entry_export(display->buffer) : string_new();
}

bool calc_display_annotate(calc_display_t *display, const string_t *annotations)
{
    return calc_entry_import(display->buffer, annotations);
}

string_t *calc_display_source(calc_display_t *display)
{
    return calc_display_editing(display) ? calc_entry_source(display->buffer) : string_new();
}

/* Recognise only a decimal mantissa, with an input-size-bounded backward walk from the cursor. */
static bool calc_display_mantissa_before(GtkTextIter at)
{
    bool digit = false, point = false;
    while (gtk_text_iter_backward_char(&at)) {
        gunichar c = gtk_text_iter_get_char(&at);
        if (c >= '0' && c <= '9')
            digit = true;
        else if (c == '.' && !point)
            point = true;
        else
            return digit && !g_unichar_isalnum(c) && c != '_' && c != '.';
    }
    return digit;
}

/* EE edits a decimal literal; it never invokes the exponential function or Euler's constant. */
bool calc_display_insert_exponent(calc_display_t *display)
{
    if (!display)
        return false;
    calc_display_hide_stack(display);
    if (!calc_display_editing(display) || !*calc_display_input(display))
        return calc_display_insert(display, "1e");
    GtkTextIter start, end;
    if (gtk_text_buffer_get_selection_bounds(display->buffer, &start, &end))
        return false;
    gtk_text_buffer_get_iter_at_mark(display->buffer, &start, gtk_text_buffer_get_insert(display->buffer));
    gunichar next = gtk_text_iter_get_char(&start);
    return next != 'e' && next != 'E' && calc_display_mantissa_before(start) && calc_display_insert(display, "e");
}

/* A bounded local token walk distinguishes exponent signs from signs of whole operands. */
bool calc_display_toggle_exponent_sign(calc_display_t *display)
{
    if (!display || !calc_display_editing(display))
        return false;
    calc_display_hide_stack(display);
    GtkTextIter at, end;
    if (gtk_text_buffer_get_selection_bounds(display->buffer, &at, &end))
        return false;
    gtk_text_buffer_get_iter_at_mark(display->buffer, &at, gtk_text_buffer_get_insert(display->buffer));
    while (gtk_text_iter_backward_char(&at)) {
        gunichar c = gtk_text_iter_get_char(&at);
        if (c >= '0' && c <= '9')
            continue;
        if ((c == '+' || c == '-') && !gtk_text_iter_backward_char(&at))
            return false;
        c = gtk_text_iter_get_char(&at);
        if ((c != 'e' && c != 'E') || !calc_display_mantissa_before(at))
            return false;
        gtk_text_iter_forward_char(&at);
        c = gtk_text_iter_get_char(&at);
        if (c == '+' || c == '-') {
            end = at;
            gtk_text_iter_forward_char(&end);
            gtk_text_buffer_delete(display->buffer, &at, &end);
        } else if (strlen(calc_display_input(display)) == CALC_INPUT_LIMIT) {
            gtk_widget_error_bell(display->view);
            return true;
        }
        if (c != '-')
            gtk_text_buffer_insert(display->buffer, &at, "-", 1);
        gtk_widget_grab_focus(display->view);
        return true;
    }
    return false;
}

/* Store the entry convention without evaluating or modifying display text. */
void calc_display_set_infix(calc_display_t *display, bool infix)
{
    if (display)
        display->infix = infix;
}

/* Distinguish rendered answers from a pending editable input. */
bool calc_display_showing_result(const calc_display_t *display)
{
    return display && display->mode == CALC_DISPLAY_RESULT;
}

/* Inspection retains its previous presentation; input always uses ordinary decimal entry semantics. */
calc_presentation_t calc_display_presentation(const calc_display_t *display)
{
    return !display || display->mode == CALC_DISPLAY_ERROR ? CALC_DECIMAL :
           display->mode == CALC_DISPLAY_STACK ? display->saved_presentation :
                                                                       display->presentation;
}

/* Distinguish entry from answer without treating stack text as a new mathematical input. */
bool calc_display_editing(const calc_display_t *display)
{
    return display && (display->mode == CALC_DISPLAY_INPUT ||
                       (display->mode == CALC_DISPLAY_STACK && display->saved_mode == CALC_DISPLAY_INPUT));
}

/* Stack inspection temporarily retains the DMS view, including its decimal-return action. */
bool calc_display_showing_dms(const calc_display_t *display)
{
    return display && calc_display_presentation(display) == CALC_DMS;
}

/* Inspect the stack in the existing surface, retaining the previous contents independently. */
void calc_display_show_stack(calc_display_t *display, const char *text)
{
    if (!display || !text)
        return;
    if (display->mode != CALC_DISPLAY_STACK && display->mode != CALC_DISPLAY_ERROR) {
        string_free(display->saved);
        display->saved = string_new_with(calc_display_text(display));
        string_free(display->saved_annotations);
        display->saved_annotations = calc_display_annotations(display);
        display->saved_mode = display->mode;
        display->saved_presentation = display->presentation;
        calc_display_selection(display, &display->saved_cursor, &display->saved_anchor);
    }
    display->mode = CALC_DISPLAY_STACK;
    calc_display_replace(display, text);
}

static void calc_display_restore(calc_display_t *display)
{
    display->mode = display->saved_mode;
    display->presentation = display->saved_presentation;
    calc_display_replace(display, display->saved ? string_c_str(display->saved) : "");
    calc_display_annotate(display, display->saved_annotations);
    string_free(display->saved_annotations);
    display->saved_annotations = NULL;
    if (display->mode == CALC_DISPLAY_INPUT)
        calc_display_select(display, display->saved_cursor, display->saved_anchor);
    string_free(display->saved);
    display->saved = NULL;
}

/* Restore the exact pending entry or answer presentation after inspection. */
void calc_display_hide_stack(calc_display_t *display)
{
    if (display && display->mode == CALC_DISPLAY_STACK)
        calc_display_restore(display);
}

/* Reuse the single temporary-view snapshot so diagnostics never become arithmetic input. */
void calc_display_show_error(calc_display_t *display, const char *message)
{
    if (!display || !message || !*message)
        return;
    if (display->mode != CALC_DISPLAY_ERROR && display->mode != CALC_DISPLAY_STACK) {
        display->saved = string_new_with(calc_display_text(display));
        string_free(display->saved_annotations);
        display->saved_annotations = calc_display_annotations(display);
        display->saved_mode = display->mode;
        display->saved_presentation = display->presentation;
        calc_display_selection(display, &display->saved_cursor, &display->saved_anchor);
    }
    display->mode = CALC_DISPLAY_ERROR;
    calc_display_replace(display, message);
}

/* Dismiss a diagnostic without changing the retained entry, numerical answer or presentation. */
bool calc_display_dismiss_error(calc_display_t *display)
{
    if (!display || display->mode != CALC_DISPLAY_ERROR)
        return false;
    calc_display_restore(display);
    return true;
}

/* Distinguish a visible diagnostic from editable mathematical input. */
bool calc_display_showing_error(const calc_display_t *display)
{
    return display && display->mode == CALC_DISPLAY_ERROR;
}

/* Expose inspection state for the window's Stack toggle. */
bool calc_display_showing_stack(const calc_display_t *display)
{
    return display && display->mode == CALC_DISPLAY_STACK;
}
