/**
 * @file calc_chooser_internal.h
 * @brief Private GTK function chooser driven by the numerical catalogue.
 *
 * The desktop window receives a selected function and argument count, then inserts a native call or
 * submits an RPN transaction. The chooser contains discovery widgets only; it never evaluates mathematics.
 * Call on the GTK main thread and keep the callback context alive until the owning window is released.
 */
#if !defined(MARS_CALC_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_CALC_INTERNAL_ACCESS immediately before including calc_chooser_internal.h"
#endif
#ifndef MARS_CALC_CHOOSER_INTERNAL_H
#define MARS_CALC_CHOOSER_INTERNAL_H

#include <gtk/gtk.h>

#include "calc_functions.h"

/**
 * @brief Receive an explicit chooser action on the GTK main thread.
 * @param context Borrowed application context. @param function Immutable process-lifetime function description.
 * @param argument_count Selected count within the function's permitted range.
 * @note The callback owns nothing and must copy any state required by asynchronous work.
 */
typedef void (*calc_function_selected_fn)(void *context, const calc_function_t *function, unsigned argument_count);

/**
 * @brief Create a searchable menu of functions unavailable on the keypad, with signatures and argument counts.
 * @param selected Required selection callback. @param context Borrowed callback context, never released here.
 * @return Floating GTK menu button for parenting; its owned chooser state is freed with the widget.
 */
GtkWidget *calc_chooser_new(calc_function_selected_fn selected, void *context);

/**
 * @brief Check whether a catalogue name belongs to this chooser after keypad exclusions.
 * @param widget Borrowed menu button created by calc_chooser_new(). @param name Borrowed exact function name.
 * @return True for an available menu entry; false for invalid, unknown or keypad-accessible names. No state changes occur.
 */
bool calc_chooser_contains(GtkWidget *widget, const char *name);

/**
 * @brief Select and activate a catalogue entry through the chooser's normal Apply button.
 * @param widget Borrowed menu button created by calc_chooser_new(). @param name Borrowed exact function name.
 * @param argument_count Requested count; invalid names/counts leave the selection unchanged.
 * @return True after emitting the selection callback; false on invalid arguments or a function already on the keypad.
 * @note Used by native widget verification and keyboard integrations; no mathematical evaluation occurs here.
 */
bool calc_chooser_select(GtkWidget *widget, const char *name, unsigned argument_count);

#endif
