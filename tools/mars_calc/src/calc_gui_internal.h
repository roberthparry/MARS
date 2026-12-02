/**
 * @file calc_gui_internal.h
 * @brief Private GTK application and shared-skin adaptation interface.
 *
 * Consumed only by calculator GUI implementation files. Numeric controller clients use calc_engine.h and
 * need no GTK headers. Skin data is read from the maintained Lab assets through the public MARS file API.
 */
#if !defined(MARS_CALC_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_CALC_INTERNAL_ACCESS immediately before including calc_gui_internal.h"
#endif
#ifndef MARS_CALC_GUI_INTERNAL_H
#define MARS_CALC_GUI_INTERNAL_H

#include <gtk/gtk.h>

#include "calc_engine.h"

/** @brief Owned palette catalogue; release with calc_skins_free(). */
typedef struct _calc_skins_t calc_skins_t;

/**
 * @brief Load the shared Lab palette catalogue from one asset directory.
 * @param directory Borrowed directory containing css/theme.css, css/skins.css and skins/ artwork.
 * @return Owned catalogue released with calc_skins_free(), or NULL on missing/malformed assets or allocation failure.
 */
calc_skins_t *calc_skins_new(const char *directory);

/** @brief Release loaded palette text; accepts NULL. @param skins Owned catalogue. */
void calc_skins_free(calc_skins_t *skins);

/** @brief Count available palettes. @param skins Borrowed catalogue. @return Count, or zero for NULL. */
unsigned calc_skins_count(const calc_skins_t *skins);

/**
 * @brief Borrow one skin name for a native selector.
 * @param skins Borrowed catalogue. @param index Zero-based catalogue index.
 * @return Borrowed UTF-8 name valid until catalogue destruction, or NULL for an invalid index.
 */
const char *calc_skin_name(const calc_skins_t *skins, unsigned index);

/**
 * @brief Apply a palette and its shared artwork to native GTK widgets.
 * @param skins Borrowed catalogue. @param index Valid palette index.
 * @param provider Borrowed CSS provider already installed on the display. @param picture Borrowed background widget.
 * @return True after applying a valid palette with no GTK CSS parsing errors; false otherwise.
 */
bool calc_skin_apply(const calc_skins_t *skins, unsigned index, GtkCssProvider *provider, GtkPicture *picture);

/**
 * @brief Recolour the shared calculator SVG using the selected skin's existing palette.
 * @param skins Borrowed skin catalogue. @param index Zero-based skin index.
 * @return Owned complete SVG released with string_free(), or NULL on invalid arguments, malformed assets or allocation failure.
 * @note Geometry comes from the bundled SVG; colours are read from the same palette as native controls.
 */
string_t *calc_skin_icon_svg(const calc_skins_t *skins, unsigned index);

/**
 * @brief Rasterise the calculator SVG for a native window icon or an exported preview.
 * @param svg Borrowed complete SVG. @param size Square output size, from 16 to 1024 pixels.
 * @return Owned texture released with g_object_unref(), or NULL for invalid input or decoding/allocation failure.
 * @note Call on the GTK main thread. No file or persistent cache is created.
 */
GdkTexture *calc_icon_texture(const string_t *svg, unsigned size);

/**
 * @brief Update the header icon and, where supported, the desktop window icon from a skin-coloured SVG.
 * @param window Borrowed calculator window. @param image Borrowed header image.
 * @param svg Borrowed complete SVG; never retained.
 * @return True after updating both representations; false on invalid input or decoding failure, preserving the old icon.
 * @note Call on the GTK main thread. GTK owns retained image/texture references and releases them with the widgets.
 * calc_desktop_icon_publish() updates the separate launcher icon used by Ubuntu's dock.
 */
bool calc_icon_apply(GtkWindow *window, GtkImage *image, const string_t *svg);

/**
 * @brief Publish the selected skin's SVG through this user's existing calculator desktop launcher.
 * @param svg Borrowed complete SVG, limited to 64 KiB; never retained.
 * @param data_root Optional borrowed absolute desktop data root; NULL honours XDG_DATA_HOME, then HOME/.local/share.
 * @param launcher_template Optional borrowed launcher path for isolated fixtures; NULL discovers the registered launcher.
 * @return True after publication, when already current, or when no launcher is installed; false on invalid input or I/O failure.
 * @note Call on the GUI thread. Atomically replaces the per-user themed icon while retaining its stable Icon name;
 * a revision marker refreshes desktop caches without changing the running application identity. Serialises overlapping
 * instances and removes a previous generated SVG during migration. Explicit fixture roots never modify host launchers.
 */
bool calc_desktop_icon_publish(const string_t *svg, const string_t *data_root, const string_t *launcher_template);

/**
 * @brief Find the configured development or installed calculator assets.
 * @return Owned directory released with string_free(), or NULL if the maintained palette files cannot be found.
 * @note MARS_CALCULATOR_ASSETS overrides both compiled locations. No directory or database is created.
 */
string_t *calc_assets_directory(void);

/**
 * @brief Run the native desktop window, optionally executing a disposable GUI smoke test.
 * @param argc Argument count for GTK. @param argv Borrowed argument vector.
 * @param smoke_path Optional PNG output path; when supplied, exercise widgets, capture the window and exit.
 * @return Process status, non-zero on application/asset/smoke-test failure. GTK and window resources are released.
 */
int calc_gui_run(int argc, char **argv, const char *smoke_path);

/**
 * @brief Select Cairo for the standalone calculator unless GSK_RENDERER explicitly selects another backend.
 * @note Call on the main thread before GTK initialisation. Cairo disables unnecessary GL/Vulkan initialisation
 * while preserving other GDK_DISABLE flags. Environment strings are copied by GLib; no ownership is transferred.
 * Allocation exhaustion follows GLib's process-fatal allocation policy. No machine-wide settings are changed.
 */
void calc_gui_prepare_runtime(void);

/**
 * @brief Close the standalone process's display connection and release its main-thread default Pango font map.
 * @note Call on the GTK main thread only after the final calculator window, worker and application are released.
 * NULL/already closed displays are accepted. No numerical values, system font configuration or machine-wide
 * settings are changed, and no ownership is transferred. GTK callbacks must not be started after this boundary.
 */
void calc_gui_release_runtime(void);

#endif
