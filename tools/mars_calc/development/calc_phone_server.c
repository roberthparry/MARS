/**
 * @file calc_phone_server.c
 * @brief Loopback HTTP viewer, Home Screen artwork and native GTK layout bridge for local phone access.
 *
 * Uses the MARS webserver module for bounded HTTP framing and exact routing. Layout, palette, Copy and geometry
 * diagnostic requests cannot execute commands or evaluate mathematics. Tailscale supplies
 * HTTPS separately. Assets are cached from the persistent user installation, never a temporary build tree.
 */
#include <errno.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <gio/gio.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file-t.h"
#include "format-t.h"
#include "json-t.h"
#include "string-t.h"
#include "webserver-t.h"
#define MARS_CALC_PHONE_INTERNAL_ACCESS
#include "calc_phone_internal.h"

typedef struct {
    string_t *bytes;
    const char *type;
} phone_asset_t;

typedef struct {
    GDBusConnection *bus;
    const char *application;
    char *object;
    unsigned revision;
    string_t *diagnostics;
} phone_bridge_t;

static volatile sig_atomic_t stopping;

static void phone_stop(int signal_number)
{
    (void)signal_number;
    stopping = 1;
}

static bool header(websrv_response_t *response, const char *name, const char *value)
{
    string_t *key = string_new_with(name), *text = string_new_with(value);
    bool ok = key && text && websrv_response_header(response, key, text);
    string_free(key);
    string_free(text);
    return ok;
}

static bool text_reply(websrv_response_t *response, unsigned status, const char *text)
{
    string_t *body = string_new_with(text);
    bool ok = body && websrv_response_status(response, status) && header(response, "Content-Type", "application/json") &&
              header(response, "Cache-Control", "no-store") && websrv_response_text(response, body);
    string_free(body);
    return ok;
}

static bool json_request(const websrv_request_t *request)
{
    string_t *key = string_new_with("Content-Type");
    const string_t *type = key ? websrv_request_header(request, key) : NULL;
    bool ok = type && !g_ascii_strncasecmp(string_c_str(type), "application/json", 16) &&
              (!string_c_str(type)[16] || string_c_str(type)[16] == ';');
    string_free(key);
    return ok;
}

static bool asset_reply(const websrv_request_t *request, websrv_response_t *response, void *data)
{
    (void)request;
    const phone_asset_t *asset = data;
    return header(response, "Content-Type", asset->type) && header(response, "Cache-Control", "no-store") &&
           header(response, "X-Content-Type-Options", "nosniff") &&
           websrv_response_body(response, string_c_str(asset->bytes), string_byte_length(asset->bytes));
}

static bool version_reply(const websrv_request_t *request, websrv_response_t *response, void *data)
{
    (void)request;
    const phone_bridge_t *bridge = data;
    string_t *body = string_sprintf("{\"revision\":%u}", bridge->revision);
    bool ok = body && text_reply(response, 200, string_c_str(body));
    string_free(body);
    return ok;
}

static bool dimension(const json_t *object, const char *name, unsigned minimum, unsigned *value)
{
    string_t *key = string_new_with(name);
    const json_t *member = key ? json_object_get(object, key) : NULL;
    const string_t *text = member ? json_number_text(member) : NULL;
    char *end = NULL;
    errno = 0;
    unsigned long parsed = text ? strtoul(string_c_str(text), &end, 10) : 0;
    bool ok = text && end && !*end && !errno && parsed >= minimum && parsed <= 4096;
    if (ok) *value = (unsigned)parsed;
    string_free(key);
    return ok;
}

static bool diagnostic_read(const websrv_request_t *request, websrv_response_t *response, void *data)
{
    (void)request;
    const phone_bridge_t *bridge = data;
    return text_reply(response, 200, bridge->diagnostics ? string_c_str(bridge->diagnostics) : "{}");
}

static bool diagnostic_write(const websrv_request_t *request, websrv_response_t *response, void *data)
{
    phone_bridge_t *bridge = data;
    if (!json_request(request)) return text_reply(response, 415, "{}");
    if (websrv_request_body_size(request) > 8192) return text_reply(response, 413, "{}");
    json_t *document = websrv_request_json(request);
    string_t *text = document && json_type(document) == JSON_OBJECT ? json_to_string(document) : NULL;
    json_free(document);
    if (!text) return text_reply(response, 400, "{}");
    string_free(bridge->diagnostics);
    bridge->diagnostics = text;
    return websrv_response_status(response, 204);
}

static GVariant *action_state(phone_bridge_t *bridge, const char *action, GVariant *parameter)
{
    GVariantBuilder parameters, platform;
    g_variant_builder_init(&parameters, G_VARIANT_TYPE("av"));
    g_variant_builder_add(&parameters, "v", parameter);
    g_variant_builder_init(&platform, G_VARIANT_TYPE("a{sv}"));
    GError *error = NULL;
    GVariant *reply = g_dbus_connection_call_sync(bridge->bus, bridge->application, bridge->object,
        "org.gtk.Actions", "Activate", g_variant_new("(s@av@a{sv})", action,
            g_variant_builder_end(&parameters), g_variant_builder_end(&platform)), NULL,
        G_DBUS_CALL_FLAGS_NO_AUTO_START, 2000, NULL, &error);
    if (reply) g_variant_unref(reply);
    if (error) { g_clear_error(&error); return NULL; }
    reply = g_dbus_connection_call_sync(bridge->bus, bridge->application, bridge->object,
        "org.gtk.Actions", "Describe", g_variant_new("(s)", action), G_VARIANT_TYPE("((bgav))"),
        G_DBUS_CALL_FLAGS_NO_AUTO_START, 2000, NULL, &error);
    g_clear_error(&error);
    if (!reply) return NULL;
    GVariant *description = g_variant_get_child_value(reply, 0);
    GVariant *states = g_variant_get_child_value(description, 2);
    GVariant *wrapped = g_variant_n_children(states) ? g_variant_get_child_value(states, 0) : NULL;
    GVariant *state = wrapped ? g_variant_get_variant(wrapped) : NULL;
    if (wrapped) g_variant_unref(wrapped);
    g_variant_unref(states);
    g_variant_unref(description);
    g_variant_unref(reply);
    return state;
}

static bool theme_reply(const websrv_request_t *request, websrv_response_t *response, void *data)
{
    (void)request;
    GVariant *state = action_state(data, "phone-theme", g_variant_new_boolean(false));
    if (!state) return text_reply(response, 503, "{\"error\":\"Calculator is not ready\"}");
    const char *css = g_variant_is_of_type(state, G_VARIANT_TYPE_STRING) ? g_variant_get_string(state, NULL) : NULL;
    bool ok = css && *css ? header(response, "Content-Type", "text/css; charset=utf-8") &&
        header(response, "Cache-Control", "no-store") && header(response, "X-Content-Type-Options", "nosniff") &&
        websrv_response_body(response, css, strlen(css)) : text_reply(response, 503, "{\"error\":\"Theme is not ready\"}");
    g_variant_unref(state);
    return ok;
}

static bool copied_reply(const websrv_request_t *request, websrv_response_t *response, void *data)
{
    if (!json_request(request)) return text_reply(response, 415, "{\"error\":\"Use application/json\"}");
    if (websrv_request_body_size(request) > 1024) return text_reply(response, 413, "{}");
    GVariant *state = action_state(data, "phone-copied", g_variant_new_boolean(true));
    bool copied = state && g_variant_is_of_type(state, G_VARIANT_TYPE_BOOLEAN) && g_variant_get_boolean(state);
    if (state) g_variant_unref(state);
    return text_reply(response, copied ? 200 : 503, copied ? "{\"copied\":true}" : "{\"copied\":false}");
}

static bool clipboard_reply(const websrv_request_t *request, websrv_response_t *response, void *data)
{
    bool copy = !strcmp(string_c_str(websrv_request_path(request)), "/clipboard");
    if (copy && !json_request(request)) return text_reply(response, 415, "{\"error\":\"Use application/json\"}");
    if (websrv_request_body_size(request) > 1024) return text_reply(response, 413, "{}");
    GVariant *state = action_state(data, "phone-copy", g_variant_new_boolean(copy));
    if (!state) return text_reply(response, 503, "{\"error\":\"Calculator is not ready\"}");
    gboolean expanded = false;
    GVariant *areas = NULL;
    const char *text = NULL;
    bool valid = g_variant_is_of_type(state, G_VARIANT_TYPE("(ba(iiii)s)"));
    if (valid) g_variant_get(state, "(b@a(iiii)&s)", &expanded, &areas, &text);
    string_t *geometry = NULL;
    if (valid && !copy && g_variant_n_children(areas)) {
        int x, y, width, height;
        g_variant_get_child(areas, 0, "(iiii)", &x, &y, &width, &height);
        geometry = string_sprintf("{\"expanded\":%s,\"x\":%d,\"y\":%d,\"width\":%d,\"height\":%d,\"exclusions\":[",
                                  expanded ? "true" : "false", x, y, width, height);
        for (size_t i = 1; geometry && i < g_variant_n_children(areas); ++i) {
            g_variant_get_child(areas, i, "(iiii)", &x, &y, &width, &height);
            if (string_append_format(geometry, "%s{\"x\":%d,\"y\":%d,\"width\":%d,\"height\":%d}",
                                     i == 1 ? "" : ",", x, y, width, height) < 0) {
                string_free(geometry);
                geometry = NULL;
            }
        }
        if (geometry && string_append_cstr(geometry, "]}") < 0) { string_free(geometry); geometry = NULL; }
    }
    bool ok = false;
    if (copy && valid)
        ok = header(response, "Content-Type", "text/plain; charset=utf-8") &&
             header(response, "Cache-Control", "no-store") && header(response, "X-Content-Type-Options", "nosniff") &&
             websrv_response_body(response, text, strlen(text));
    else ok = geometry ? text_reply(response, 200, string_c_str(geometry)) :
                        text_reply(response, 503, "{\"error\":\"Copy is not ready\"}");
    string_free(geometry);
    if (areas) g_variant_unref(areas);
    g_variant_unref(state);
    return ok;
}

static bool size_reply(const websrv_request_t *request, websrv_response_t *response, void *data)
{
    phone_bridge_t *bridge = data;
    const char *path = string_c_str(websrv_request_path(request));
    bool panels = !strcmp(path, "/panels-size");
    if (!json_request(request)) return text_reply(response, 415, "{\"error\":\"Use application/json\"}");
    if (websrv_request_body_size(request) > 1024) return text_reply(response, 413, "{\"error\":\"Request too large\"}");
    json_t *body = websrv_request_json(request);
    unsigned width = 0, height = 0;
    bool valid = body && json_type(body) == JSON_OBJECT && dimension(body, "width", 320, &width) &&
                 dimension(body, "height", panels ? 96 : 240, &height);
    json_free(body);
    if (!valid) return text_reply(response, 400, "{\"error\":\"Invalid viewport dimensions\"}");
    GVariant *state = action_state(bridge, panels ? "phone-panels-size" : "phone-size",
                                  g_variant_new("(uu)", width, height));
    if (!state) return text_reply(response, 503, "{\"error\":\"Calculator is not ready\"}");
    unsigned accepted_width = 0, accepted_height = 0, columns = 0;
    valid = state && g_variant_is_of_type(state, G_VARIANT_TYPE("(uuu)"));
    if (valid) g_variant_get(state, "(uuu)", &accepted_width, &accepted_height, &columns);
    string_t *result = valid ? string_sprintf("{\"width\":%u,\"height\":%u,\"columns\":%u}",
        accepted_width, accepted_height, columns) : NULL;
    bool ok = result ? text_reply(response, 200, string_c_str(result)) :
                      text_reply(response, 503, "{\"error\":\"Layout is not ready\"}");
    string_free(result);
    if (state) g_variant_unref(state);
    return ok;
}

static string_t *read_asset(const char *directory, const char *name)
{
    string_t *path = fmt_string("{directory}/{name}", FMT(directory), FMT(name));
    file_t *file = path ? file_new(path) : NULL;
    string_t *text = file ? file_read_all_text(file) : NULL;
    file_free(file);
    string_free(path);
    return text;
}

static string_t *png_icon(const char *directory, int size)
{
    char *path = g_build_filename(directory, "icon.svg", NULL);
    GError *error = NULL;
    GdkPixbuf *icon = gdk_pixbuf_new_from_file_at_scale(path, size, size, true, &error);
    char *bytes = NULL;
    gsize length = 0;
    bool rendered = icon && gdk_pixbuf_save_to_buffer(icon, &bytes, &length, "png", &error, NULL);
    string_t *result = rendered ? string_new() : NULL;
    if (result && string_append_bytes(result, bytes, length) < 0) { string_free(result); result = NULL; }
    g_clear_object(&icon);
    g_clear_error(&error);
    g_free(bytes);
    g_free(path);
    return result;
}

static bool route(websrv_t *server, webmethod_t method, const char *path, websrv_handler_fn handler, void *data)
{
    string_t *text = string_new_with(path);
    bool ok = text && websrv_route(server, method, text, handler, data);
    string_free(text);
    return ok;
}

/* Own the viewer bridge until SIGINT or SIGTERM; all routes use the native HTTP implementation. */
int calc_phone_serve(const char *directory, const char *application, uint16_t port)
{
    if (!directory || !g_path_is_absolute(directory) || !application || !g_application_id_is_valid(application)) return 2;
    phone_asset_t assets[] = {
        {read_asset(directory, "calc_remote.html"), "text/html; charset=utf-8"},
        {read_asset(directory, "icon.svg"), "image/svg+xml"},
        {png_icon(directory, 180), "image/png"},
        {png_icon(directory, 192), "image/png"},
        {string_new_with("{\"name\":\"Marscalc\",\"short_name\":\"Marscalc\",\"id\":\"/\",\"start_url\":\"/\","
            "\"scope\":\"/\",\"display\":\"standalone\",\"orientation\":\"any\",\"theme_color\":\"#191d22\","
            "\"background_color\":\"#191d22\",\"icons\":[{\"src\":\"/icon-192.png\",\"sizes\":\"192x192\","
            "\"type\":\"image/png\"}]}"), "application/manifest+json"}
    };
    bool ok = true;
    for (size_t i = 0; i < sizeof assets / sizeof *assets; ++i) ok = assets[i].bytes && ok;
    const char *revision = ok ? strstr(string_c_str(assets[0].bytes), "const viewerRevision = ") : NULL;
    phone_bridge_t bridge = {.application = application};
    if (revision) bridge.revision = (unsigned)strtoul(revision + strlen("const viewerRevision = "), NULL, 10);
    ok = ok && bridge.revision > 0;
    bridge.object = g_strconcat("/", application, NULL);
    for (char *p = bridge.object; p && *p; ++p) if (*p == '.') *p = '/'; else if (*p == '-') *p = '_';
    GError *error = NULL;
    bridge.bus = ok ? g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &error) : NULL;
    if (error) fprintf(stderr, "%s\n", error->message);
    g_clear_error(&error);
    websrv_limits_t limits = {.max_header_bytes = 8192, .max_body_bytes = 1048576, .timeout_ms = 2500};
    websrv_t *server = bridge.bus ? websrv_new(NULL, port, &limits) : NULL;
    static const struct { const char *path; unsigned asset; } paths[] = {
        {"/", 0}, {"/index.html", 0}, {"/icon.svg", 1}, {"/marscalc-icon-r3.png", 2},
        {"/apple-touch-icon.png", 2}, {"/icon-192.png", 3}, {"/favicon.ico", 2},
        {"/manifest-r3.webmanifest", 4}, {"/manifest.webmanifest", 4}
    };
    ok = server != NULL;
    for (size_t i = 0; ok && i < sizeof paths / sizeof *paths; ++i)
        ok = route(server, HTTP_GET, paths[i].path, asset_reply, &assets[paths[i].asset]) &&
             route(server, HTTP_HEAD, paths[i].path, asset_reply, &assets[paths[i].asset]);
    ok = ok && route(server, HTTP_GET, "/viewer-version", version_reply, &bridge) &&
         route(server, HTTP_GET, "/theme", theme_reply, &bridge) &&
         route(server, HTTP_GET, "/copy-control", clipboard_reply, &bridge) &&
         route(server, HTTP_POST, "/copied", copied_reply, &bridge) &&
         route(server, HTTP_POST, "/clipboard", clipboard_reply, &bridge) &&
         route(server, HTTP_GET, "/viewer-state", diagnostic_read, &bridge) &&
         route(server, HTTP_POST, "/viewer-state", diagnostic_write, &bridge) &&
         route(server, HTTP_POST, "/size", size_reply, &bridge) &&
         route(server, HTTP_POST, "/panels-size", size_reply, &bridge);
    struct sigaction action = {.sa_handler = phone_stop};
    sigemptyset(&action.sa_mask);
    ok = ok && !sigaction(SIGTERM, &action, NULL) && !sigaction(SIGINT, &action, NULL);
    if (ok) { printf("Marscalc phone viewer listening on 127.0.0.1:%u\n", websrv_port(server)); fflush(stdout); }
    else fprintf(stderr, "Cannot start the installed phone viewer: %s\n", strerror(errno));
    stopping = 0;
    while (ok && !stopping) {
        if (websrv_serve_once(server, 250) < 0 && !stopping && errno != EINTR) g_usleep(50000);
    }
    websrv_free(server);
    g_clear_object(&bridge.bus);
    g_free(bridge.object);
    string_free(bridge.diagnostics);
    for (size_t i = 0; i < sizeof assets / sizeof *assets; ++i) string_free(assets[i].bytes);
    return ok ? 0 : 1;
}
