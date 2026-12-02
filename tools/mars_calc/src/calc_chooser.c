/**
 * @file calc_chooser.c
 * @brief Native searchable function menu with argument-order guidance for both calculator modes.
 *
 * Rows come from the same catalogue as parser and RPN dispatch. Filtering visits the bounded visible
 * catalogue only when the user changes search text; numerical execution never scans these widgets.
 */
#include <string.h>

#define MARS_CALC_INTERNAL_ACCESS
#include "calc_chooser_internal.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_keypad_internal.h"

typedef struct {
    GtkWidget *button, *popover, *search, *list, *arguments, *apply, *signature;
    calc_function_selected_fn selected;
    void *context;
    const calc_function_t *function;
    char *query;
    GtkListBoxRow **rows;
} calc_chooser_t;

static void calc_chooser_free(gpointer data)
{
    calc_chooser_t *chooser = data;
    g_free(chooser->query);
    g_free(chooser->rows);
    g_free(chooser);
}

static gboolean calc_chooser_filter(GtkListBoxRow *row, gpointer data)
{
    calc_chooser_t *chooser = data;
    const calc_function_t *function = g_object_get_data(G_OBJECT(row), "calc-function");
    if (!chooser->query || !*chooser->query)
        return true;
    char *family = g_utf8_casefold(function->category, -1);
    bool match = strstr(function->name, chooser->query) || strstr(family, chooser->query);
    g_free(family);
    return match;
}

static void calc_chooser_search(GtkSearchEntry *entry, gpointer data)
{
    calc_chooser_t *chooser = data;
    g_free(chooser->query);
    chooser->query = g_utf8_casefold(gtk_editable_get_text(GTK_EDITABLE(entry)), -1);
    gtk_list_box_invalidate_filter(GTK_LIST_BOX(chooser->list));
}

static void calc_chooser_stop_search(GtkSearchEntry *entry, gpointer data)
{
    (void)entry;
    calc_chooser_t *chooser = data;
    gtk_menu_button_popdown(GTK_MENU_BUTTON(chooser->button));
}

static void calc_chooser_stage(calc_chooser_t *chooser, const calc_function_t *function, unsigned count)
{
    chooser->function = function;
    gtk_label_set_text(GTK_LABEL(chooser->signature), function->signature);
    gtk_spin_button_set_range(GTK_SPIN_BUTTON(chooser->arguments), function->minimum_arity, function->maximum_arity);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(chooser->arguments), count);
    gtk_widget_set_sensitive(chooser->arguments, function->minimum_arity != function->maximum_arity);
    gtk_widget_set_sensitive(chooser->apply, true);
}

static void calc_chooser_row(GtkListBox *list, GtkListBoxRow *row, gpointer data)
{
    (void)list;
    if (!row)
        return;
    const calc_function_t *function = g_object_get_data(G_OBJECT(row), "calc-function");
    calc_chooser_stage(data, function, function->minimum_arity);
}

static void calc_chooser_apply(GtkButton *button, gpointer data)
{
    (void)button;
    calc_chooser_t *chooser = data;
    if (!chooser->function)
        return;
    unsigned count = (unsigned)gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(chooser->arguments));
    gtk_popover_popdown(GTK_POPOVER(chooser->popover));
    chooser->selected(chooser->context, chooser->function, count);
}

/* Parent one bounded menu and attach its state to the owning button. */
GtkWidget *calc_chooser_new(calc_function_selected_fn selected, void *context)
{
    g_return_val_if_fail(selected, NULL);
    calc_chooser_t *chooser = g_new0(calc_chooser_t, 1);
    chooser->selected = selected;
    chooser->context = context;
    chooser->rows = g_new0(GtkListBoxRow *, calc_function_count());
    chooser->button = gtk_menu_button_new();
    gtk_menu_button_set_label(GTK_MENU_BUTTON(chooser->button), "ƒ(x)");
    gtk_widget_set_tooltip_text(chooser->button, "More functions");
    chooser->popover = gtk_popover_new();
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_start(box, 12);
    gtk_widget_set_margin_end(box, 12);
    gtk_widget_set_margin_top(box, 12);
    gtk_widget_set_margin_bottom(box, 12);
    chooser->search = gtk_search_entry_new();
    g_object_set(chooser->search, "placeholder-text", "Search functions or mathematical families", NULL);
    gtk_box_append(GTK_BOX(box), chooser->search);
    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_widget_set_size_request(scroll, 430, 280);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    chooser->list = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(chooser->list), GTK_SELECTION_SINGLE);
    for (size_t i = 0; i < calc_function_count(); ++i) {
        const calc_function_t *function = calc_function_at(i);
        if (calc_keypad_has_function(function->name))
            continue;
        GtkWidget *row = gtk_list_box_row_new(), *labels = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
        GtkWidget *name = gtk_label_new(function->signature), *family = gtk_label_new(function->category);
        gtk_label_set_xalign(GTK_LABEL(name), 0);
        gtk_label_set_xalign(GTK_LABEL(family), 0);
        gtk_label_set_wrap(GTK_LABEL(name), true);
        gtk_widget_add_css_class(family, "caption");
        gtk_box_append(GTK_BOX(labels), name);
        gtk_box_append(GTK_BOX(labels), family);
        gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), labels);
        g_object_set_data(G_OBJECT(row), "calc-function", (gpointer)function);
        chooser->rows[i] = GTK_LIST_BOX_ROW(row);
        gtk_list_box_append(GTK_LIST_BOX(chooser->list), row);
    }
    gtk_list_box_set_filter_func(GTK_LIST_BOX(chooser->list), calc_chooser_filter, chooser, NULL);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), chooser->list);
    gtk_box_append(GTK_BOX(box), scroll);
    chooser->signature = gtk_label_new("Choose a function; RPN consumes arguments in the shown order.");
    gtk_label_set_wrap(GTK_LABEL(chooser->signature), true);
    gtk_label_set_max_width_chars(GTK_LABEL(chooser->signature), 48);
    gtk_box_append(GTK_BOX(box), chooser->signature);
    GtkWidget *actions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_append(GTK_BOX(actions), gtk_label_new("Arguments"));
    chooser->arguments = gtk_spin_button_new_with_range(0, 64, 1);
    gtk_widget_set_sensitive(chooser->arguments, false);
    gtk_box_append(GTK_BOX(actions), chooser->arguments);
    chooser->apply = gtk_button_new_with_label("Use function");
    gtk_widget_set_sensitive(chooser->apply, false);
    gtk_box_append(GTK_BOX(actions), chooser->apply);
    gtk_box_append(GTK_BOX(box), actions);
    gtk_popover_set_child(GTK_POPOVER(chooser->popover), box);
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(chooser->button), chooser->popover);
    g_signal_connect(chooser->search, "search-changed", G_CALLBACK(calc_chooser_search), chooser);
    g_signal_connect(chooser->search, "stop-search", G_CALLBACK(calc_chooser_stop_search), chooser);
    g_signal_connect(chooser->list, "row-selected", G_CALLBACK(calc_chooser_row), chooser);
    g_signal_connect(chooser->apply, "clicked", G_CALLBACK(calc_chooser_apply), chooser);
    g_object_set_data_full(G_OBJECT(chooser->button), "calc-chooser", chooser, calc_chooser_free);
    return chooser->button;
}

/* Query available rows by exact catalogue identity without scanning or changing the selection. */
bool calc_chooser_contains(GtkWidget *widget, const char *name)
{
    calc_chooser_t *chooser = widget ? g_object_get_data(G_OBJECT(widget), "calc-chooser") : NULL;
    size_t index = calc_function_index(name);
    return chooser && index != SIZE_MAX && chooser->rows[index];
}

/* Stage and activate through the same callback as a user-selected catalogue row. */
bool calc_chooser_select(GtkWidget *widget, const char *name, unsigned argument_count)
{
    calc_chooser_t *chooser = widget ? g_object_get_data(G_OBJECT(widget), "calc-chooser") : NULL;
    size_t index = calc_function_index(name);
    const calc_function_t *function = calc_function_at(index);
    if (!chooser || !function || argument_count < function->minimum_arity || argument_count > function->maximum_arity)
        return false;
    GtkListBoxRow *row = chooser->rows[index];
    if (!row)
        return false;
    gtk_editable_set_text(GTK_EDITABLE(chooser->search), function->name);
    calc_chooser_search(GTK_SEARCH_ENTRY(chooser->search), chooser);
    gtk_list_box_select_row(GTK_LIST_BOX(chooser->list), row);
    calc_chooser_stage(chooser, function, argument_count);
    g_signal_emit_by_name(chooser->apply, "clicked");
    return true;
}
