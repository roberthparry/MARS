/**
 * @file test_calc_display.c
 * @brief Native stack-display geometry and shared-scroll regression checks.
 *
 * Uses a disposable GTK window and controller, without reading or saving a user session. Exercises real,
 * complex, pending and diagnostic views at fixed compact height, inline and overflow imaginary units,
 * a single bottom scrollbar moving the answer and stack together, answer-only percentage/DMS views,
 * compact standalone/Infix output and display-wide Shift-wheel handling.
 * Run sequentially in the GUI suite.
 */
#include <math.h>
#include <string.h>
#include <gtk/gtk.h>

#include "format-t.h"
#include "calc_engine.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_skin_internal.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_display_internal.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_stack_grid_internal.h"

static GdkModifierType wheel_modifiers;

/* Give the production scroll callback deterministic modifiers without constructing private GDK events. */
GdkModifierType __wrap_gtk_event_controller_get_current_event_state(GtkEventController *controller)
{
    (void)controller;
    return wheel_modifiers;
}

static void settle(void)
{
    gint64 deadline = g_get_monotonic_time() + 250000;
    do {
        while (g_main_context_iteration(NULL, false)) {}
        g_usleep(1000);
    } while (g_get_monotonic_time() < deadline);
}

static bool check(bool ok, const char *description)
{
    g_print("%s: %s\n", ok ? "PASS" : "FAIL", description);
    return ok;
}

static GtkWidget *find_name(GtkWidget *widget, const char *name)
{
    if (!strcmp(gtk_widget_get_name(widget), name)) return widget;
    /* Traversal is confined to this bounded test window, never production dispatch. */
    for (GtkWidget *child = gtk_widget_get_first_child(widget); child; child = gtk_widget_get_next_sibling(child)) {
        GtkWidget *found = find_name(child, name);
        if (found) return found;
    }
    return NULL;
}

static bool show_value(calc_display_t *display, calc_t *calculator, const char *input)
{
    if (!calc_action(calculator, "clear") || !calc_enter(calculator, input)) return false;
    string_t *text = calc_result_present(calculator, CALC_DECIMAL);
    bool ok = text && calc_display_show_value(display, calculator, string_c_str(text), CALC_DECIMAL) &&
              calc_display_show_stack(display, calculator);
    string_free(text);
    settle();
    return ok;
}

static char *buffer_text(GtkWidget *editor)
{
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor));
    GtkTextIter start, end;
    gtk_text_buffer_get_bounds(buffer, &start, &end);
    return gtk_text_buffer_get_text(buffer, &start, &end, false);
}

static GtkWidget *answer_unit(GtkWidget *editor)
{
    GtkWidget *scroll = gtk_widget_get_ancestor(editor, GTK_TYPE_SCROLLED_WINDOW);
    return gtk_grid_get_child_at(GTK_GRID(gtk_widget_get_parent(scroll)), 2, 2);
}

static bool wheel_scroll(GtkWidget *root, GtkAdjustment *horizontal)
{
    GListModel *controllers = gtk_widget_observe_controllers(root);
    GtkEventController *wheel = NULL;
    for (unsigned i = 0; !wheel && i < g_list_model_get_n_items(controllers); ++i) {
        GtkEventController *candidate = g_list_model_get_item(controllers, i);
        if (GTK_IS_EVENT_CONTROLLER_SCROLL(candidate)) wheel = candidate;
        else g_object_unref(candidate);
    }
    g_object_unref(controllers);
    if (!wheel) return false;
    bool ok = gtk_event_controller_get_propagation_phase(wheel) == GTK_PHASE_CAPTURE &&
              gtk_event_controller_get_widget(wheel) == root;
    gtk_adjustment_set_value(horizontal, 0);
    wheel_modifiers = GDK_SHIFT_MASK;
    gboolean handled = false;
    g_signal_emit_by_name(wheel, "scroll", 0.0, 1.0, &handled);
    double right = gtk_adjustment_get_value(horizontal);
    ok = handled && right > 0 && ok;
    wheel_modifiers = 0;
    g_signal_emit_by_name(wheel, "scroll", 0.0, 1.0, &handled);
    ok = !handled && gtk_adjustment_get_value(horizontal) == right && ok;
    wheel_modifiers = GDK_SHIFT_MASK;
    g_signal_emit_by_name(wheel, "scroll", 0.0, -1.0, &handled);
    ok = handled && gtk_adjustment_get_value(horizontal) == 0 && ok;
    g_signal_emit_by_name(wheel, "scroll", -10000.0, 0.0, &handled);
    ok = handled && gtk_adjustment_get_value(horizontal) == 0 && ok;
    wheel_modifiers = 0;
    g_object_unref(wheel);
    return ok;
}

static bool answer_presentations(calc_display_t *display, calc_t *calculator)
{
    static const char *const registers[] = {"", "1", "3\n+ 4i", "0.5"};
    static const struct { calc_presentation_t kind; const char *answer; } cases[] = {
        [0] = {CALC_DMS,     "0°30′00″"},
        [1] = {CALC_DECIMAL, "0.5"},
        [2] = {CALC_PERCENT, "50%"},
        [3] = {CALC_DECIMAL, "0.5"},
    };
    bool ok = calc_action(calculator, "clear") && calc_set_angle_mode(calculator, CALC_DEGREES) &&
              calc_enter(calculator, "1") && calc_enter(calculator, "3+4i") && calc_enter(calculator, "0.5");
    GtkWidget *editor = calc_display_editor(display);
    for (unsigned i = 0; ok && i < G_N_ELEMENTS(cases); ++i) {
        string_t *answer = calc_result_present(calculator, cases[i].kind);
        if (answer) calc_display_show_presentation(display, string_c_str(answer), cases[i].kind);
        ok = answer && !strcmp(string_c_str(answer), cases[i].answer) &&
             calc_display_show_stack(display, calculator);
        string_free(answer);
        /* Reopening Stack must preserve the selected Ans presentation and all committed register text. */
        calc_display_hide_stack(display);
        ok = calc_display_show_stack(display, calculator) && ok;
        settle();
        GtkGrid *values = calc_stack_grid_column(calc_display_stack_grid(display), CALC_STACK_VALUES);
        for (unsigned row = 0; ok && row < G_N_ELEMENTS(registers); ++row) {
            GtkWidget *cell = gtk_grid_get_child_at(values, 0, (int)row);
            ok = cell && !strcmp(gtk_label_get_text(GTK_LABEL(cell)), registers[row]);
        }
        char *text = buffer_text(editor);
        ok = !strcmp(text, cases[i].answer) && !strcmp(calc_display_text(display), cases[i].answer) &&
             calc_display_presentation(display) == cases[i].kind && calc_depth(calculator) == 3 && ok;
        g_free(text);
    }
    return calc_set_angle_mode(calculator, CALC_RADIANS) && ok;
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    gtk_init();
    calc_t *calculator = calc_new();
    if (!calculator || !calc_set_mode(calculator, CALC_RPN) || !calc_set_precision(calculator, 256)) return 1;
    calc_display_t *display = calc_display_new();
    calc_display_set_infix(display, false);
    GtkWidget *root = calc_display_widget(display), *editor = calc_display_editor(display);
    GtkWidget *window = g_object_ref_sink(gtk_window_new()), *body = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(window, "calculator");
    gtk_window_set_default_size(GTK_WINDOW(window), 520, 600);
    gtk_window_set_child(GTK_WINDOW(window), body);
    gtk_box_append(GTK_BOX(body), root);
    GtkWidget *spare = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_vexpand(spare, true);
    gtk_box_append(GTK_BOX(body), spare);
    GtkCssProvider *style = gtk_css_provider_new(), *palette = gtk_css_provider_new();
    GdkDisplay *screen = gtk_widget_get_display(window);
    gtk_style_context_add_provider_for_display(screen, GTK_STYLE_PROVIDER(style), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    gtk_style_context_add_provider_for_display(screen, GTK_STYLE_PROVIDER(palette),
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION + 1);
    string_t *path = fmt_string("{assets}/calculator.css", FMT(assets, argv[1]));
    gtk_css_provider_load_from_path(style, string_c_str(path));
    string_free(path);
    calc_skins_t *skins = calc_skins_new(argv[1]);
    GtkWidget *picture = g_object_ref_sink(gtk_picture_new());
    bool ok = skins && calc_skin_apply(skins, 0, palette, GTK_PICTURE(picture));
    ok = calc_display_show_stack(display, calculator) && ok;
    gtk_window_present(GTK_WINDOW(window));
    settle();
    int height = gtk_widget_get_height(root);
    ok = check(show_value(display, calculator, "3+4i") && gtk_widget_get_height(root) == height,
               "Complex answers retain the empty stack display's compact height") && ok;
    char *text = buffer_text(editor);
    GtkWidget *grid = calc_display_stack_grid(display);
    GtkWidget *x = gtk_grid_get_child_at(calc_stack_grid_column(grid, CALC_STACK_VALUES), 0, 3);
    GtkWidget *unit = gtk_grid_get_child_at(calc_stack_grid_column(grid, CALC_STACK_UNITS), 0, 3);
    ok = check(!strcmp(text, "3\n+ 4i") && !strcmp(text, gtk_label_get_text(GTK_LABEL(x))) &&
               !strcmp(calc_display_text(display), "3 + 4i") && gtk_widget_get_opacity(unit) == 0 &&
               gtk_widget_get_opacity(answer_unit(editor)) == 0 &&
               gtk_widget_has_css_class(editor, "stack-answer"),
               "Short imaginary parts keep inline i in both rows, without a second marker or changed copy text") && ok;
    g_free(text);
    ok = calc_display_set_input(display, "12.5") && ok;
    settle();
    ok = check(gtk_widget_get_height(root) == height && !strcmp(calc_display_input(display), "12.5"),
               "A separate pending entry leaves compact geometry and committed registers unchanged") && ok;
    calc_display_show_error(display, "An operation failed");
    settle();
    ok = check(gtk_widget_get_height(root) == height && calc_display_dismiss_error(display) &&
               !strcmp(calc_display_input(display), "12.5"),
               "Diagnostics keep the same display height and restore pending input") && ok;
    static const char long_value[] =
        "1+0.123456789012345678901234567890123456789012345678901234567890123456789012345678i";
    ok = show_value(display, calculator, long_value) && ok;
    grid = calc_display_stack_grid(display);
    unit = gtk_grid_get_child_at(calc_stack_grid_column(grid, CALC_STACK_UNITS), 0, 3);
    GtkWidget *bar = find_name(root, "marscalc-stack-horizontal");
    GtkAdjustment *shared = gtk_scrollbar_get_adjustment(GTK_SCROLLBAR(bar));
    GtkAdjustment *stack = calc_stack_grid_horizontal(grid);
    GtkAdjustment *answer = gtk_scrolled_window_get_hadjustment(GTK_SCROLLED_WINDOW(
        gtk_widget_get_ancestor(editor, GTK_TYPE_SCROLLED_WINDOW)));
    graphene_rect_t bar_bounds, answer_bounds;
    bool measured = gtk_widget_compute_bounds(bar, root, &bar_bounds) &&
                    gtk_widget_compute_bounds(editor, root, &answer_bounds);
    ok = check(gtk_widget_get_visible(bar) && measured && bar_bounds.origin.y >=
               answer_bounds.origin.y + answer_bounds.size.height && gtk_widget_get_height(root) == height &&
               gtk_widget_get_opacity(unit) == 1 && gtk_widget_get_opacity(answer_unit(editor)) == 1,
               "Clipped imaginary units stay visible and the sole horizontal scrollbar sits below Ans") && ok;
    ok = check(wheel_scroll(root, shared),
               "Shift-wheel is captured across the display, scrolls horizontally, clamps and leaves plain wheel alone") && ok;
    gtk_adjustment_set_value(shared, 50);
    settle();
    ok = check(fabs(gtk_adjustment_get_value(stack) - 50) < 1 &&
               fabs(gtk_adjustment_get_value(answer) - 50) < 1,
               "One horizontal scrollbar moves both native value panes together") && ok;
    gtk_adjustment_set_value(shared, gtk_adjustment_get_upper(shared) - gtk_adjustment_get_page_size(shared));
    settle();
    if (gtk_widget_get_opacity(unit) || gtk_widget_get_opacity(answer_unit(editor)))
        g_print("Unit visibility at horizontal end: stack=%g; answer=%g; shared=%g/%g; stack=%g/%g; answer=%g/%g\n",
                 gtk_widget_get_opacity(unit), gtk_widget_get_opacity(answer_unit(editor)),
                 gtk_adjustment_get_value(shared), gtk_adjustment_get_upper(shared),
                 gtk_adjustment_get_value(stack), gtk_adjustment_get_upper(stack),
                 gtk_adjustment_get_value(answer), gtk_adjustment_get_upper(answer));
    ok = check(gtk_widget_get_opacity(unit) == 0 && gtk_widget_get_opacity(answer_unit(editor)) == 0,
               "Revealing inline i hides each right-hand fallback marker") && ok;
    for (unsigned i = 0; i < 7; ++i)
        ok = calc_enter(calculator, long_value) && ok;
    ok = calc_display_show_stack(display, calculator) && ok;
    settle();
    grid = calc_display_stack_grid(display);
    GtkAdjustment *vertical = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(
        gtk_widget_get_ancestor(grid, GTK_TYPE_SCROLLED_WINDOW)));
    gtk_adjustment_set_value(vertical, 0);
    gtk_adjustment_set_value(shared, 50);
    settle();
    ok = check(gtk_adjustment_get_upper(vertical) > gtk_adjustment_get_page_size(vertical) &&
               gtk_adjustment_get_value(vertical) == 0 && gtk_widget_get_height(root) == height,
               "Horizontal browsing preserves the chosen older registers and fixed display height") && ok;
    ok = show_value(display, calculator,
        "0.123456789012345678901234567890123456789012345678901234567890123456789012345678+2i") && ok;
    grid = calc_display_stack_grid(display);
    unit = gtk_grid_get_child_at(calc_stack_grid_column(grid, CALC_STACK_UNITS), 0, 3);
    ok = check(gtk_widget_get_visible(bar) && gtk_widget_get_opacity(unit) == 0 &&
               gtk_widget_get_opacity(answer_unit(editor)) == 0 && gtk_widget_get_height(root) == height,
               "A long real part never moves a short imaginary part's i to the right gutter") && ok;
    char *stack_text = buffer_text(editor);
    calc_display_hide_stack(display);
    settle();
    text = buffer_text(editor);
    GtkWidget *editor_scroll = gtk_widget_get_ancestor(editor, GTK_TYPE_SCROLLED_WINDOW);
    GtkWidget *header = gtk_grid_get_child_at(GTK_GRID(gtk_widget_get_parent(editor_scroll)), 0, 2);
    ok = check(!strcmp(text, stack_text) && !gtk_widget_get_visible(header) &&
               gtk_text_view_get_wrap_mode(GTK_TEXT_VIEW(editor)) == GTK_WRAP_NONE &&
               gtk_widget_has_css_class(editor, "stack-answer") && gtk_widget_get_visible(bar) &&
               wheel_scroll(root, shared),
               "Standalone output shares Ans font, two component lines and Shift-wheel without a header column") && ok;
    g_free(text);
    g_free(stack_text);
    calc_display_set_infix(display, true);
    settle();
    int standalone_height = gtk_widget_get_height(root);
    graphene_rect_t standalone_bounds;
    bool standalone_visible = gtk_widget_compute_bounds(root, body, &standalone_bounds);
    ok = check(!gtk_widget_get_visible(header) && !calc_display_showing_stack(display) &&
               standalone_visible && standalone_bounds.size.height >= 120 && wheel_scroll(root, shared),
               "Infix has room for editing above the shared scrollbar, without a register-label column") && ok;
    ok = calc_display_set_input(display, "sin(pi/2)") && ok;
    settle();
    ok = check(!strcmp(calc_display_input(display), "sin(pi/2)") &&
               !gtk_widget_has_css_class(editor, "stack-answer") && gtk_widget_get_height(root) == standalone_height,
               "Standalone input remains editable with ordinary weight") && ok;
    calc_display_set_infix(display, false);
    ok = calc_display_show_stack(display, calculator) && ok;
    settle();
    ok = check(answer_presentations(display, calculator) && gtk_widget_get_height(root) == height,
               "DMS, percentage and decimal toggles change only Ans, including after reopening Stack") && ok;
    ok = show_value(display, calculator, "sin(pi)") && ok;
    grid = calc_display_stack_grid(display);
    GtkWidget *zero = gtk_grid_get_child_at(calc_stack_grid_column(grid, CALC_STACK_VALUES), 0, 3);
    text = buffer_text(editor);
    number_t value = calc_result(calculator);
    ok = check(!strcmp(text, "0.0") && !strcmp(gtk_label_get_text(GTK_LABEL(zero)), "0.0") &&
               num_is_zero(value) && num_is_exact(value),
               "Exact sin(pi) is shown as 0.0 in both X and Ans without changing its native exact value") && ok;
    num_destroy(&value);
    g_free(text);
    gtk_window_destroy(GTK_WINDOW(window));
    calc_display_free(display);
    calc_free(calculator);
    calc_skins_free(skins);
    g_object_unref(picture);
    gtk_style_context_remove_provider_for_display(screen, GTK_STYLE_PROVIDER(style));
    gtk_style_context_remove_provider_for_display(screen, GTK_STYLE_PROVIDER(palette));
    g_object_unref(style);
    g_object_unref(palette);
    g_object_unref(window);
    return ok ? 0 : 1;
}
