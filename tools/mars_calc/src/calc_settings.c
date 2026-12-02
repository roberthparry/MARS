/**
 * @file calc_settings.c
 * @brief Compact native gear menu for entry mode, angles, appearance and precision.
 *
 * All persistent controls are available in one labelled popover; compact header shortcuts also switch entry
 * mode and angle units. The window retains callback ownership, applies settings through the existing controller and
 * saves preferences; this file constructs widgets only and shares the Lab's precision-step policy.
 */
#include "mars_precision.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_settings_internal.h"

static void calc_settings_row(GtkGrid *grid, int row, const char *name, GtkWidget *control)
{
    GtkWidget *label = gtk_label_new(name);
    gtk_label_set_xalign(GTK_LABEL(label), 0);
    gtk_label_set_mnemonic_widget(GTK_LABEL(label), control);
    gtk_widget_set_hexpand(control, true);
    gtk_grid_attach(grid, label, 0, row, 1, 1);
    gtk_grid_attach(grid, control, 1, row, 1, 1);
}

static void calc_settings_close(GtkButton *button, gpointer data)
{
    (void)button;
    gtk_menu_button_popdown(GTK_MENU_BUTTON(data));
}

/* The gear owns the complete settings subtree; the window receives only borrowed control bindings. */
calc_settings_widgets_t calc_settings_new(const calc_preferences_t *preferences, const char *const *skins)
{
    calc_settings_widgets_t widgets = {0};
    if (!preferences || !skins)
        return widgets;
    widgets.button = gtk_menu_button_new();
    gtk_menu_button_set_icon_name(GTK_MENU_BUTTON(widgets.button), "emblem-system-symbolic");
    gtk_widget_set_tooltip_text(widgets.button, "Calculator settings");
    widgets.popover = gtk_popover_new();
    gtk_popover_set_position(GTK_POPOVER(widgets.popover), GTK_POS_BOTTOM);
    /* Nested selectors must release their own grab without preventing the cog from receiving the next click. */
    gtk_popover_set_autohide(GTK_POPOVER(widgets.popover), false);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_size_request(box, 320, -1);
    gtk_widget_set_margin_start(box, 14);
    gtk_widget_set_margin_end(box, 14);
    gtk_widget_set_margin_top(box, 14);
    gtk_widget_set_margin_bottom(box, 14);
    GtkWidget *heading_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *heading = gtk_label_new("Settings");
    gtk_label_set_xalign(GTK_LABEL(heading), 0);
    gtk_widget_set_hexpand(heading, true);
    gtk_widget_add_css_class(heading, "settings-heading");
    gtk_box_append(GTK_BOX(heading_row), heading);
    widgets.close_button = gtk_button_new_from_icon_name("window-close-symbolic");
    gtk_widget_add_css_class(widgets.close_button, "settings-close");
    gtk_widget_set_tooltip_text(widgets.close_button, "Close settings");
    g_signal_connect(widgets.close_button, "clicked", G_CALLBACK(calc_settings_close), widgets.button);
    gtk_box_append(GTK_BOX(heading_row), widgets.close_button);
    gtk_box_append(GTK_BOX(box), heading_row);
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 16);
    const char *modes[] = {"Infix", "RPN", NULL}, *angles[] = {"Radians", "Degrees", NULL};
    widgets.mode = gtk_drop_down_new_from_strings(modes);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(widgets.mode), preferences->mode);
    calc_settings_row(GTK_GRID(grid), 0, "Entry mode", widgets.mode);
    widgets.angles = gtk_drop_down_new_from_strings(angles);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(widgets.angles), preferences->angles);
    calc_settings_row(GTK_GRID(grid), 1, "Angles", widgets.angles);
    widgets.skin = gtk_drop_down_new_from_strings(skins);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(widgets.skin), preferences->skin);
    calc_settings_row(GTK_GRID(grid), 2, "Skin", widgets.skin);
    gtk_box_append(GTK_BOX(box), grid);
    gtk_box_append(GTK_BOX(box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    GtkWidget *precision = gtk_label_new("Working precision");
    gtk_label_set_xalign(GTK_LABEL(precision), 0);
    gtk_box_append(GTK_BOX(box), precision);
    widgets.precision = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 103, 1);
    gtk_scale_set_draw_value(GTK_SCALE(widgets.precision), false);
    gtk_range_set_value(GTK_RANGE(widgets.precision), mars_precision_slider_position(preferences->precision));
    gtk_widget_set_tooltip_text(widgets.precision, "Set working precision; lowering it also rounds the current answer");
    gtk_box_append(GTK_BOX(box), widgets.precision);
    GtkWidget *custom = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    widgets.custom = gtk_spin_button_new_with_range(17, 262144, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(widgets.custom), preferences->precision);
    gtk_widget_set_hexpand(widgets.custom, true);
    gtk_box_append(GTK_BOX(custom), widgets.custom);
    const char *units[] = {"bits", "digits", NULL};
    widgets.custom_units = gtk_drop_down_new_from_strings(units);
    gtk_box_append(GTK_BOX(custom), widgets.custom_units);
    widgets.custom_apply = gtk_button_new_with_label("Apply");
    gtk_box_append(GTK_BOX(custom), widgets.custom_apply);
    gtk_box_append(GTK_BOX(box), custom);
    gtk_popover_set_child(GTK_POPOVER(widgets.popover), box);
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(widgets.button), widgets.popover);
    return widgets;
}
