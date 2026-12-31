/**
 * @file calc_remote_internal.h
 * @brief Desktop application-icon control for a configured private iPhone calculator server.
 *
 * Window construction uses this declaration-only interface to make the existing calculator icon interactive.
 * The control owns its asynchronous requests and status tooltip; it never changes the calculator's numerical state.
 * This is an application-owned interface, not part of the numerical library API. All calls require the GTK main thread.
 */
#if !defined(MARS_SHARED_CALC_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_SHARED_CALC_INTERNAL_ACCESS immediately before including calc_remote_internal.h"
#endif
#ifndef MARS_CALC_REMOTE_INTERNAL_H
#define MARS_CALC_REMOTE_INTERNAL_H

#include <stdbool.h>
#include <gtk/gtk.h>

/**
 * @brief Check whether this machine has a configured readable phone-server launcher.
 * @return True for a readable regular file with an absolute filename selected by MARS_CALCULATOR_PHONE_START,
 * or marscalc/phone-server-start under the user's configuration directory; false otherwise. No controller is run
 * and no server state changes. The result describes the current filesystem, not a retained guarantee.
 * Allocation exhaustion follows GLib's fatal policy. Call on the GTK main thread.
 */
bool calc_remote_available(void);

/**
 * @brief Wrap the existing calculator image in a button which starts or stops private iPhone access.
 * @param icon Required unparented image; GTK takes ownership when it becomes the button's child.
 * @return Floating GTK button for parenting. The application icon remains visible without a configured readable
 * launcher, has no phone-access tooltip and starts no request. A configured control's initial asynchronous status
 * request does not change the server.
 * Clicks pass toggle to the absolute script selected by MARS_CALCULATOR_PHONE_START, or marscalc/phone-server-start
 * under the user's configuration directory, through /bin/sh without shell interpolation. The script must print
 * running or stopped for successful status and toggle requests. The tooltip and active outline show the result;
 * errors remain in the tooltip. Pending requests are not duplicated. Completion is safe after the parent closes.
 * GTK allocation exhaustion is process-fatal. Call on the GTK main thread.
 */
GtkWidget *calc_remote_button_new(GtkWidget *icon);

#endif
