/**
 * @file calc_phone_control.c
 * @brief Install and control persistent, user-owned Marscalc phone access.
 *
 * The controller installs its viewer and executable outside build/, starts three transient user services,
 * and keeps the independent phone calculation under the user's state directory. Stopping is idempotent;
 * it never stops the desktop calculator or other Tailscale ports. No service is enabled at login.
 */
#include <errno.h>
#include <fcntl.h>
#include <gio/gio.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include "file-t.h"
#include "format-t.h"
#include "string-t.h"
#define MARS_CALC_PHONE_INTERNAL_ACCESS
#include "calc_phone_internal.h"

static const char *const units[] = {
    "marscalc-iphone-page.service", "marscalc-iphone-calculator.service", "marscalc-iphone-display.service"
};

typedef struct {
    char *web, *state, *runtime, *executable, *launcher, *application_file;
} phone_paths_t;

static bool command(const char *const arguments[], bool quiet)
{
    GError *error = NULL;
    GSubprocess *process = g_subprocess_newv(arguments,
        G_SUBPROCESS_FLAGS_STDOUT_SILENCE | (quiet ? G_SUBPROCESS_FLAGS_STDERR_SILENCE : G_SUBPROCESS_FLAGS_STDERR_PIPE),
        &error);
    char *diagnostic = NULL;
    bool completed = process && (quiet ? g_subprocess_wait(process, NULL, &error) :
                                g_subprocess_communicate_utf8(process, NULL, NULL, NULL, &diagnostic, &error));
    bool ok = completed && g_subprocess_get_successful(process);
    if (!ok && !quiet) fprintf(stderr, "%s\n", error ? error->message :
                              diagnostic && *diagnostic ? diagnostic : "Phone-server command failed.");
    g_free(diagnostic);
    g_clear_error(&error);
    g_clear_object(&process);
    return ok;
}

static bool unit_active(const char *unit)
{
    const char *arguments[] = {"systemctl", "--user", "is-active", "--quiet", unit, NULL};
    return command(arguments, true);
}

static bool running(void)
{
    /* These three owned services form one fixed profile, rather than a general service catalogue. */
    for (size_t i = 0; i < sizeof units / sizeof *units; ++i) if (!unit_active(units[i])) return false;
    return true;
}

static bool unit_loaded(const char *unit)
{
    const char *arguments[] = {"systemctl", "--user", "show", "--property=LoadState", "--value", unit, NULL};
    GSubprocess *process = g_subprocess_newv(arguments,
        G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE, NULL);
    char *output = NULL;
    bool ok = process && g_subprocess_communicate_utf8(process, NULL, NULL, &output, NULL, NULL) &&
              g_subprocess_get_successful(process) && output && !strcmp(g_strstrip(output), "loaded");
    g_free(output);
    g_clear_object(&process);
    return ok;
}

static bool stop_services(void)
{
    bool ok = true;
    for (size_t i = 0; i < sizeof units / sizeof *units; ++i) {
        if (!unit_loaded(units[i])) continue;
        const char *arguments[] = {"systemctl", "--user", "stop", units[i], NULL};
        ok = command(arguments, false) && ok;
    }
    return ok;
}

static bool directory(const char *path)
{
    file_t *file = file_new_cstr(path);
    bool ok = file && file_create_directory(file, 0700, true);
    file_free(file);
    return ok;
}

static bool copy_file(const char *source, const char *destination, unsigned mode)
{
    file_t *from = file_new_cstr(source), *to = file_new_cstr(destination);
    bool ok = from && to && file_copy(from, to, true) && file_chmod(to, mode);
    file_free(from);
    file_free(to);
    return ok;
}

static bool write_file(const char *path, const char *contents, unsigned mode)
{
    file_t *file = file_new_cstr(path);
    string_t *text = string_new_with(contents);
    bool ok = file && text && file_write_all_text(file, text) && file_chmod(file, mode);
    string_free(text);
    file_free(file);
    return ok;
}

static char *read_application(const phone_paths_t *paths)
{
    file_t *file = file_new_cstr(paths->application_file);
    string_t *text = file ? file_read_all_text(file) : NULL;
    if (text) string_trim(text);
    char *application = text ? g_strdup(string_c_str(text)) : NULL;
    string_free(text);
    file_free(file);
    if (application && g_path_is_absolute(application) && !access(application, X_OK)) return application;
    g_free(application);
    fputs("Phone access needs its installed native calculator. Run make -j1 setup-marscalc-phone.\n", stderr);
    return NULL;
}

static bool install_profile(phone_paths_t *paths, const char *viewer, const char *icon, const char *application)
{
    if (!g_path_is_absolute(viewer) || !g_path_is_absolute(icon) || !g_path_is_absolute(application) ||
        access(application, X_OK)) return false;
    char *bin_directory = g_path_get_dirname(paths->executable), *config_directory = g_path_get_dirname(paths->launcher);
    char *source = g_file_read_link("/proc/self/exe", NULL);
    char *page = g_build_filename(paths->web, "calc_remote.html", NULL);
    char *picture = g_build_filename(paths->web, "icon.svg", NULL);
    char *backup = g_strconcat(paths->launcher, ".previous", NULL);
    char *quoted = g_shell_quote(paths->executable);
    char *script = g_strdup_printf("#!/bin/sh\nexec %s \"${1:-start}\"\n", quoted);
    bool ok = source && directory(bin_directory) && directory(config_directory) && directory(paths->web) &&
              directory(paths->state) && copy_file(source, paths->executable, 0700) &&
              copy_file(viewer, page, 0600) && copy_file(icon, picture, 0600) &&
              write_file(paths->application_file, application, 0600);
    if (ok && g_file_test(paths->launcher, G_FILE_TEST_EXISTS) && !g_file_test(backup, G_FILE_TEST_EXISTS))
        ok = copy_file(paths->launcher, backup, 0700);
    ok = ok && write_file(paths->launcher, script, 0700);
    if (ok) printf("Phone controller installed: %s\nPhone calculation state: %s\n", paths->launcher, paths->state);
    g_free(script); g_free(quoted); g_free(backup); g_free(picture); g_free(page);
    g_free(source); g_free(config_directory); g_free(bin_directory);
    return ok;
}

static bool port_ready(unsigned port)
{
    GSocketClient *client = g_socket_client_new();
    g_socket_client_set_timeout(client, 1);
    GSocketConnection *connection = g_socket_client_connect_to_host(client, "127.0.0.1", port, NULL, NULL);
    bool ok = connection != NULL;
    g_clear_object(&connection);
    g_object_unref(client);
    return ok;
}

static bool wait_port(unsigned port)
{
    gint64 deadline = g_get_monotonic_time() + 5 * G_TIME_SPAN_SECOND;
    do {
        if (port_ready(port)) return true;
        g_usleep(50000);
    } while (g_get_monotonic_time() < deadline);
    return false;
}

static bool wait_application(void)
{
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (!bus) return false;
    gboolean ready = false;
    gint64 deadline = g_get_monotonic_time() + 5 * G_TIME_SPAN_SECOND;
    do {
        GVariant *reply = g_dbus_connection_call_sync(bus, "org.freedesktop.DBus", "/org/freedesktop/DBus",
            "org.freedesktop.DBus", "NameHasOwner", g_variant_new("(s)", "org.mars.marscalc.Phone"),
            G_VARIANT_TYPE("(b)"), G_DBUS_CALL_FLAGS_NONE, 1000, NULL, NULL);
        if (reply) { g_variant_get(reply, "(b)", &ready); g_variant_unref(reply); }
        if (!ready) g_usleep(50000);
    } while (!ready && g_get_monotonic_time() < deadline);
    g_object_unref(bus);
    return ready;
}

static bool start_services(const phone_paths_t *paths)
{
    if (running()) return true;
    if (!stop_services() || !directory(paths->state) || !directory(paths->runtime)) return false;
    char *application = read_application(paths);
    if (!application) return false;
    char *parent = g_path_get_dirname(application), *prefix = g_path_get_dirname(parent);
    char *assets = g_build_filename(prefix, "share", "mars", "calculator", NULL);
    char *working = g_strdup_printf("--property=WorkingDirectory=%s", paths->state);
    char *runtime = g_strdup_printf("XDG_RUNTIME_DIR=%s", paths->runtime);
    char *bus = g_strdup_printf("DBUS_SESSION_BUS_ADDRESS=%s", g_getenv("DBUS_SESSION_BUS_ADDRESS"));
    char *preferences = g_strdup_printf("MARS_CALCULATOR_CONFIG=%s/preferences.conf", paths->state);
    char *art = g_strdup_printf("MARS_CALCULATOR_ASSETS=%s", assets);
    const char *clear = "--property=UnsetEnvironment=LOCPATH GIO_MODULE_DIR GIO_EXTRA_MODULES GTK_PATH "
                        "GTK_EXE_PREFIX GTK_DATA_PREFIX GDK_PIXBUF_MODULE_FILE GDK_PIXBUF_MODULEDIR LD_PRELOAD";
    /* Collected transient units disappear after stopping; allow the manager to finish that bounded cleanup. */
    for (unsigned attempt = 0; attempt < 40 &&
         (unit_loaded(units[0]) || unit_loaded(units[1]) || unit_loaded(units[2])); ++attempt) g_usleep(50000);
    const char *display[] = {"systemd-run", "--user", "--collect", "--unit=marscalc-iphone-display", working, clear,
        "/usr/bin/env", runtime, "/usr/bin/gtk4-broadwayd", "--address=127.0.0.1", "--port=18089", ":89", NULL};
    const char *calculator[] = {"systemd-run", "--user", "--collect", "--unit=marscalc-iphone-calculator", working, clear,
        "/usr/bin/env", "-u", "DISPLAY", "-u", "WAYLAND_DISPLAY", runtime, bus, preferences, art,
        "GDK_BACKEND=broadway", "BROADWAY_DISPLAY=:89", "GSK_RENDERER=broadway", "GTK_A11Y=none", "GIO_USE_VFS=local",
        "MARS_CALCULATOR_LAYOUT=phone", "MARS_CALCULATOR_PHONE_ID=org.mars.marscalc.Phone", application, NULL};
    const char *page[] = {"systemd-run", "--user", "--collect", "--unit=marscalc-iphone-page", working, clear,
        "/usr/bin/env", bus, paths->executable, "serve", NULL};
    const char *desktop_route[] = {"tailscale", "serve", "--bg", "--https=8443", "--set-path=/desktop/",
                                  "http://127.0.0.1:18089", NULL};
    const char *page_route[] = {"tailscale", "serve", "--bg", "--https=8443", "http://127.0.0.1:18088", NULL};
    bool ok = command(display, false) && wait_port(18089) && command(calculator, false) && wait_application() &&
              command(page, false) && wait_port(18088) && command(desktop_route, false) && command(page_route, false) &&
              running();
    if (!ok) {
        fputs("Phone access did not become ready. Inspect journalctl --user -u 'marscalc-iphone-*'.\n", stderr);
        (void)stop_services();
    }
    g_free(art); g_free(preferences); g_free(bus); g_free(runtime); g_free(working);
    g_free(assets); g_free(prefix); g_free(parent); g_free(application);
    return ok;
}

/* Install once, then service commands operate only on the persistent user profile. */
int main(int argc, char **argv)
{
    phone_paths_t paths = {
        .web = g_build_filename(g_get_user_data_dir(), "marscalc", "phone", NULL),
        .state = g_build_filename(g_get_user_state_dir(), "marscalc", "phone", NULL),
        .runtime = g_build_filename(g_get_user_runtime_dir(), "marscalc-phone", NULL),
        .executable = g_build_filename(g_get_home_dir(), ".local", "libexec", "marscalc-phone-server", NULL),
        .launcher = g_build_filename(g_get_user_config_dir(), "marscalc", "phone-server-start", NULL)
    };
    paths.application_file = g_build_filename(paths.web, "application.path", NULL);
    const char *operation = argc > 1 ? argv[1] : "start";
    char *bus = g_strdup_printf("unix:path=%s/bus", g_get_user_runtime_dir());
    g_setenv("DBUS_SESSION_BUS_ADDRESS", bus, true);
    g_free(bus);
    bool ok = false;
    int result = 1, lock = -1;
    if (!strcmp(operation, "install") && argc == 5) {
        ok = install_profile(&paths, argv[2], argv[3], argv[4]);
    } else if (!strcmp(operation, "serve") && argc == 2) {
        result = calc_phone_serve(paths.web, "org.mars.marscalc.Phone", 18088);
        goto finish;
    } else if (!strcmp(operation, "status") && argc <= 2) {
        puts(running() ? "running" : "stopped");
        ok = true;
    } else if (argc <= 2 && (!strcmp(operation, "start") || !strcmp(operation, "stop") ||
                             !strcmp(operation, "restart") || !strcmp(operation, "toggle"))) {
        char *path = g_build_filename(g_get_user_runtime_dir(), "marscalc-phone-control.lock", NULL);
        lock = open(path, O_WRONLY | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
        g_free(path);
        struct stat metadata;
        if (lock < 0 || fstat(lock, &metadata) || !S_ISREG(metadata.st_mode) || metadata.st_uid != getuid() ||
            flock(lock, LOCK_EX)) goto finish;
        bool stop = !strcmp(operation, "stop") || (!strcmp(operation, "toggle") && running());
        ok = !strcmp(operation, "restart") ? stop_services() : true;
        ok = ok && (stop ? stop_services() : start_services(&paths));
        if (ok) puts(stop ? "stopped" : "running");
    } else fputs("Usage: marscalc-phone-server [start|stop|restart|status|toggle|serve]\n", stderr);
    result = ok ? 0 : 1;
finish:
    if (lock >= 0) close(lock);
    g_free(paths.application_file); g_free(paths.launcher); g_free(paths.executable);
    g_free(paths.runtime); g_free(paths.state); g_free(paths.web);
    return result;
}
