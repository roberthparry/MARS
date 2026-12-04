/**
 * @file calc_header.c
 * @brief Common GTK constructors for the calculator's title-bar controls and faithful Help illustrations.
 *
 * Mode and angle indicators share a compact text style; precision steps add a small border. Icon menus
 * use the same native button, icon-theme resource and outline wherever they are illustrated. Appearance
 * remains in calculator.css and follows the selected palette without separate artwork or copied geometry.
 */
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_header_internal.h"

/* Construct the same small native indicator for the title bar and the illustrated guide. */
GtkWidget *calc_header_indicator_new(const char *caption, bool precision_step)
{
    GtkWidget *button = gtk_button_new_with_label(caption ? caption : "");
    gtk_widget_add_css_class(button, "titlebar-control");
    gtk_widget_add_css_class(button, "setting-indicator");
    if (precision_step) gtk_widget_add_css_class(button, "precision-step");
    gtk_widget_set_focus_on_click(button, false);
    gtk_widget_set_cursor_from_name(button, "pointer");
    return button;
}

/* Keep the icon-menu widget and style identical in the application and its Help illustrations. */
GtkWidget *calc_header_menu_new(const char *icon_name, const char *description)
{
    GtkWidget *button = gtk_menu_button_new();
    gtk_widget_add_css_class(button, "titlebar-menu");
    gtk_menu_button_set_icon_name(GTK_MENU_BUTTON(button), icon_name);
    gtk_widget_set_tooltip_text(button, description);
    return button;
}
