/**
 * @file test_lab_browser.c
 * @brief Real-browser checks of the native Lab and its extracted browser scripts.
 *
 * Starts an ephemeral loopback server and headless Firefox with a private profile.
 * Browser assertions are injected into a disposable template, never the installed
 * page. Results return through the private fixture's state endpoint. No public
 * service or running user Lab is accessed. The bounded fixture removes its files.
 */
#include <errno.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "file-t.h"
#include "lab_server.h"
#include "lab_state.h"
#include "test_harness.h"
#include "test_lab_support.h"
#include "test_lab_browser_fixtures.h"

extern char **environ;
static const char *lab_browser_executable;
TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static file_t *lab_browser_file(const char *directory, const char *name)
{
    string_t *path = string_sprintf("%s/%s", directory, name);
    file_t *file = path ? file_new(path) : NULL;
    string_free(path);
    return file;
}

/* Listener creation must not open astronomy storage before it can serve the shell. */
static bool lab_browser_listener_only(const char *directory)
{
    file_t *file = lab_browser_file(directory, "startup-catalogue.db");
    string_t *empty = string_new();
    const char *previous = getenv("MARS_ALMANAC_DB_PATH");
    string_t *saved = previous ? string_new_with(previous) : NULL;
    const char *previous_key = getenv("MARS_ALMANAC_DB_KEY");
    string_t *saved_key = previous_key ? string_new_with(previous_key) : NULL;
    bool ready = (!previous || saved) && (!previous_key || saved_key) && file && empty &&
                 file_write_all_text(file, empty);
    int monitor = ready ? inotify_init1(IN_NONBLOCK | IN_CLOEXEC) : -1;
    int watch = monitor >= 0 ? inotify_add_watch(monitor, file_path(file), IN_OPEN) : -1;
    ready = watch >= 0 && !setenv("MARS_ALMANAC_DB_PATH", file_path(file), 1) &&
            !setenv("MARS_ALMANAC_DB_KEY", "startup-fixture-key", 1);
    lab_server_t *server = ready ? lab_svr_new(NULL, 0, 100) : NULL;
    char events[4096];
    errno = 0;
    ssize_t bytes = monitor >= 0 ? read(monitor, events, sizeof events) : 0;
    bool ok = server && bytes < 0 && errno == EAGAIN;
    lab_svr_free(server);
    if (monitor >= 0) close(monitor);
    bool restored = saved ? !setenv("MARS_ALMANAC_DB_PATH", string_c_str(saved), 1) :
                            !unsetenv("MARS_ALMANAC_DB_PATH");
    bool key_restored = saved_key ? !setenv("MARS_ALMANAC_DB_KEY", string_c_str(saved_key), 1) :
                                   !unsetenv("MARS_ALMANAC_DB_KEY");
    string_free(saved_key);
    string_free(saved);
    string_free(empty);
    file_free(file);
    return ok && restored && key_restored;
}

static bool lab_browser_prepare(const char *directory)
{
    file_t *source = file_new_cstr("tools/mars_lab/assets/index.html");
    file_t *checks = file_new_cstr("tools/mars_lab/build/typescript_checks/tests/browser/checks.js");
    file_t *page = lab_browser_file(directory, "index.html");
    string_t *html = source ? file_read_all_text(source) : NULL;
    string_t *script = checks ? file_read_all_text(checks) : NULL;
    static const char *const modules[] = {"test_support.js",          "native_adapters.js",
                                          "profile_checks.js",        "workspace_checks.js",
                                          "request_checks.js",        "forms_checks.js",
                                          "layout_checks.js",         "syntax_checks.js",
                                          "calendar_checks.js",       "persist_checks.js",
                                          "widgets_checks.js",        "evaluation_checks.js",
                                          "select_checks.js",         "projection_checks.js",
                                          "workspace_dom_checks.js",  "location_dom_checks.js", "place_search_checks.js",
                                          "result_dom_checks.js",     "binding_dom_checks.js",
                                          "payload_checks.js",        "picker_dom_checks.js",
                                          "storage_checks.js",        "evaluation_cards_checks.js",
                                          "event_checks.js",          "widget_event_checks.js",
                                          "select_event_checks.js",   "almanac_event_checks.js",
                                          "binding_sync_checks.js",   "evaluation_install_checks.js",
                                          "goal_checks.js",           "evaluation_setup_checks.js",
                                          "weather_checks.js",        "binding_commit_checks.js",
                                          "function_checks.js",       "result_flow_checks.js",
                                          "binding_flow_checks.js",   "location_flow_checks.js",
                                          "request_flow_checks.js",   "state_flow_checks.js",
                                          "transport_flow_checks.js", "editor_checks.js",
                                          "worker_checks.js",         "mobile_layout_checks.js",
                                          "surface_hover_checks.js",   "surface_mesh_checks.js",
                                          "surface_export_checks.js",  "globe_http_checks.js", "globe_gpu_checks.js",
                                          "globe_flight_checks.js", "globe_photo_checks.js", "globe_surface_checks.js",
                                          "image_checks.js", "globe_atlas_checks.js",
                                          "surface_math_checks.js", "history_checks.js",
                                          "memory_checks.js", "protobuf_wire_checks.js", "appearance_checks.js",
                                          "plot_palette_checks.js", "plot_wheel_checks.js", "resource_recovery_checks.js"};
    for (size_t i = 0; script && i < sizeof modules / sizeof *modules; ++i) {
        file_t *module = lab_browser_file("tools/mars_lab/build/typescript_checks/tests/browser", modules[i]);
        string_t *text = module ? file_read_all_text(module) : NULL;
        bool ok = text && !string_append_char(script, '\n') && !string_append_cstr(script, string_c_str(text));
        string_free(text);
        file_free(module);
        if (!ok) {
            string_free(script);
            script = NULL;
        }
    }
    string_t *injection = script && lab_browser_almanac_fixture(script)
                              ? string_sprintf("<script>\n%s\n</script>\n</head>", string_c_str(script))
                              : NULL;
    bool replaced = html && injection && string_find(html, "</head>") >= 0 &&
                    string_replace(html, "</head>", string_c_str(injection)) == 0;
    bool written = replaced && page && file_write_all_text(page, html);
    bool configured = written && !setenv("MARS_LAB_ASSET_FILE", file_path(page), 1);
    /* Restoring default bounds must not factor a difficult retained expression before revealing Almanac. */
    bool startup_check = getenv("MARS_LAB_STARTUP_CHECKS") && !strcmp(getenv("MARS_LAB_STARTUP_CHECKS"), "1");
    json_t *initial = test_lab_json(startup_check
        ? "{\"expression\":\"factors(1000000016000000063)\",\"expression_updated_at\":1,\"lab_mode\":\"expression\"}"
        : "{\"expression\":\"2+3\",\"expression_updated_at\":1,\"lab_mode\":\"expression\"}");
    bool saved = configured && initial && lab_state_save(initial);
    bool ok = configured && saved;
    if (!ok)
        string_fprintf(stderr, "Browser fixture: replaced=%d written=%d configured=%d saved=%d errno=%d\n", replaced,
                       written, configured, saved, errno);
    json_free(initial);
    string_free(injection);
    string_free(script);
    string_free(html);
    file_free(page);
    file_free(checks);
    file_free(source);
    return ok;
}

static bool lab_browser_run(const char *directory)
{
    bool startup_check = getenv("MARS_LAB_STARTUP_CHECKS") && !strcmp(getenv("MARS_LAB_STARTUP_CHECKS"), "1");
    if (!test_lab_catalogue_database(directory) || !test_lab_texture_database(directory) || !lab_browser_prepare(directory))
        return false;
    if (startup_check) {
        if (!lab_browser_listener_only(directory)) return false;
        json_t *state = test_lab_json("{\"lab_mode\":\"almanac\"}");
        bool saved = state && lab_state_save(state);
        json_free(state);
        if (!saved) return false;
    }
    file_t *profile = lab_browser_file(directory, "profile");
    bool profile_ready = profile && file_create_directory(profile, 0700, false);
    file_t *preferences = profile_ready ? lab_browser_file(file_path(profile), "user.js") : NULL;
    string_t *settings = string_new_with("user_pref(\"dom.ipc.processCount\", 1);\n"
                                         "user_pref(\"browser.dom.window.dump.enabled\", true);\n"
                                         "user_pref(\"fission.autostart\", false);\n"
                                         "user_pref(\"browser.startup.page\", 0);\n"
                                         "user_pref(\"browser.shell.checkDefaultBrowser\", false);\n"
                                         "user_pref(\"browser.startup.homepage_override.mstone\", \"ignore\");\n"
                                         "user_pref(\"datareporting.policy.dataSubmissionEnabled\", false);\n"
                                         "user_pref(\"toolkit.telemetry.enabled\", false);\n");
    profile_ready = preferences && settings && file_write_all_text(preferences, settings);
    if (getenv("MARS_LAB_REDUCED_MOTION"))
        profile_ready = profile_ready && !string_append_cstr(settings, "user_pref(\"ui.prefersReducedMotion\", 1);\n") &&
                        file_write_all_text(preferences, settings);
    string_free(settings);
    file_free(preferences);
    lab_server_t *server = profile_ready ? lab_svr_new(NULL, 0, 30000) : NULL;
    bool profiling = getenv("MARS_LAB_PROFILE") && !strcmp(getenv("MARS_LAB_PROFILE"), "1");
    bool catalogue_check = getenv("MARS_LAB_CATALOGUE_CHECKS") && !strcmp(getenv("MARS_LAB_CATALOGUE_CHECKS"), "1");
    bool globe_check = getenv("MARS_LAB_GLOBE_CHECKS") && !strcmp(getenv("MARS_LAB_GLOBE_CHECKS"), "1");
    bool surface_check = getenv("MARS_LAB_SURFACE_CHECKS") && !strcmp(getenv("MARS_LAB_SURFACE_CHECKS"), "1");
    bool atlas_check = getenv("MARS_LAB_ATLAS_CHECKS") && !strcmp(getenv("MARS_LAB_ATLAS_CHECKS"), "1");
    bool flight_check = getenv("MARS_LAB_FLIGHT_CHECKS") && !strcmp(getenv("MARS_LAB_FLIGHT_CHECKS"), "1");
    bool select_check = getenv("MARS_LAB_SELECT_CHECKS") && !strcmp(getenv("MARS_LAB_SELECT_CHECKS"), "1");
    bool country_check = getenv("MARS_LAB_COUNTRY_CHECKS") && !strcmp(getenv("MARS_LAB_COUNTRY_CHECKS"), "1");
    bool history_check = getenv("MARS_LAB_HISTORY_CHECKS") && !strcmp(getenv("MARS_LAB_HISTORY_CHECKS"), "1");
    bool evaluation_check = getenv("MARS_LAB_EVALUATION_CHECKS") && !strcmp(getenv("MARS_LAB_EVALUATION_CHECKS"), "1");
    bool calculus_check = getenv("MARS_LAB_CALCULUS_CHECKS") && !strcmp(getenv("MARS_LAB_CALCULUS_CHECKS"), "1");
    bool ode_check = getenv("MARS_LAB_ODE_CHECKS") && !strcmp(getenv("MARS_LAB_ODE_CHECKS"), "1");
    bool appearance_check = getenv("MARS_LAB_APPEARANCE_CHECKS") && !strcmp(getenv("MARS_LAB_APPEARANCE_CHECKS"), "1");
    bool syntax_check = getenv("MARS_LAB_SYNTAX_CHECKS") && !strcmp(getenv("MARS_LAB_SYNTAX_CHECKS"), "1");
    string_t *url =
        server ? string_sprintf("http://127.0.0.1:%u/%s", lab_svr_port(server),
                                startup_check ? "?startup-check=1" : syntax_check ? "?syntax-check=1" :
                                appearance_check ? "?appearance-check=1" :
                                ode_check ? "?ode-check=1" :
                                calculus_check ? "?calculus-check=1" :
                                evaluation_check ? "?evaluation-check=1" :
                                history_check ? "?history-check=1" :
                                country_check ? "?country-check=1" : select_check ? "?select-check=1" :
                                flight_check ? "?flight-check=1" : atlas_check ? "?atlas-check=1" :
                                surface_check ? "?surface-check=1" :
                                globe_check ? "?globe-check=1" :
                                catalogue_check ? "?catalogue-check=success" :
                                profiling ? "?profile=1" : "") : NULL;
    pid_t workers[4] = {-1, -1, -1, -1};
    bool workers_ready = server != NULL;
    for (size_t i = 0; workers_ready && i < sizeof workers / sizeof *workers; ++i) {
        workers[i] = fork();
        if (!workers[i]) {
            for (;;) {
                if (lab_svr_serve_once(server, 1000) < 0 && errno == EBADF)
                    _exit(1);
            }
        }
        workers_ready = workers[i] > 0;
    }
    workers_ready = workers_ready && lab_browser_texture_probe(lab_svr_port(server));
    pid_t child = -1;
    posix_spawnattr_t attr;
    bool attr_ready = !posix_spawnattr_init(&attr);
    bool ready = workers_ready && url && attr_ready && !posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETPGROUP) &&
                 !posix_spawnattr_setpgroup(&attr, 0);
    if (ready) {
        char *const args[] = {
            (char *)lab_browser_executable, "--headless", "--no-remote", "--profile", (char *)file_path(profile),
            (char *)string_c_str(url),      NULL};
        ready = !posix_spawnp(&child, lab_browser_executable, NULL, &attr, args, environ);
    }
    if (attr_ready)
        posix_spawnattr_destroy(&attr);
    bool passed = false, reaped = false;
    struct timespec start, now;
    clock_gettime(CLOCK_MONOTONIC, &start);
    while (ready) {
        json_t *state = lab_state_load();
        const char *result = test_lab_text(state, "expression");
        bool finished = !strncmp(result, "BROWSER ", 8);
        if (finished) {
            passed = !strncmp(result, "BROWSER PASS:", 13);
            string_fprintf(stderr, "%s\n", result);
        }
        json_free(state);
        if (finished)
            break;
        int status;
        if (waitpid(child, &status, WNOHANG) == child) {
            string_fprintf(stderr, "Browser exited before reporting: wait status=%d\n", status);
            reaped = true;
            break;
        }
        clock_gettime(CLOCK_MONOTONIC, &now);
        if (now.tv_sec - start.tv_sec > 1800)
            break;
        struct timespec pause = {.tv_nsec = 100000000};
        nanosleep(&pause, NULL);
    }
    for (size_t i = 0; i < sizeof workers / sizeof *workers; ++i) {
        if (workers[i] > 0) {
            kill(workers[i], SIGTERM);
            while (waitpid(workers[i], NULL, 0) < 0 && errno == EINTR) {
            }
        }
    }
    if (child > 0) {
        kill(-child, SIGTERM);
        struct timespec pause = {.tv_nsec = 20000000};
        for (unsigned attempt = 0; attempt < 100; ++attempt) {
            if (!reaped) reaped = waitpid(child, NULL, WNOHANG) == child;
            /* Firefox's parent can exit while its content processes still flush IndexedDB. */
            if (reaped && kill(-child, 0) < 0 && errno == ESRCH) break;
            nanosleep(&pause, NULL);
        }
        kill(-child, SIGKILL);
        if (!reaped) {
            while (waitpid(child, NULL, 0) < 0 && errno == EINTR) {
            }
        }
    }
    string_free(url);
    lab_svr_free(server);
    file_free(profile);
    if (!passed)
        string_fprintf(stderr, "Browser suite failed or timed out; check the browser output above.\n");
    return passed;
}

static void test_lab_browser(void)
{
    lab_browser_executable = getenv("MARS_LAB_BROWSER");
    if (!lab_browser_executable || !*lab_browser_executable)
        lab_browser_executable = "firefox";
    TEST_ASSERT_TRUE(test_lab_isolated(lab_browser_run), "real browser loads assets and exercises the native Lab");
}

static void test_lab_browser_mode(const void *data)
{
    if (!*(const bool *)data)
        TEST_SKIP("This browser mode was not requested");
    test_lab_browser();
}

/* Run only when the browser-test target explicitly requests this optional dependency. */
int tests_main(void)
{
    static const struct { const char *environment; const char *name; } modes[] = {
        {NULL,                       "test_lab_browser"},
        {"MARS_LAB_STARTUP_CHECKS",    "test_lab_browser_startup"},
        {"MARS_LAB_SYNTAX_CHECKS",     "test_lab_browser_syntax"},
        {"MARS_LAB_APPEARANCE_CHECKS", "test_lab_browser_appearance"},
        {"MARS_LAB_ODE_CHECKS",        "test_lab_browser_ode"},
        {"MARS_LAB_CALCULUS_CHECKS",   "test_lab_browser_calculus"},
        {"MARS_LAB_EVALUATION_CHECKS", "test_lab_browser_evaluation"},
        {"MARS_LAB_HISTORY_CHECKS",    "test_lab_browser_history"},
        {"MARS_LAB_COUNTRY_CHECKS",    "test_lab_browser_country"},
        {"MARS_LAB_SELECT_CHECKS",     "test_lab_browser_select"},
        {"MARS_LAB_FLIGHT_CHECKS",     "test_lab_browser_flight"},
        {"MARS_LAB_ATLAS_CHECKS",      "test_lab_browser_atlas"},
        {"MARS_LAB_SURFACE_CHECKS",    "test_lab_browser_surface"},
        {"MARS_LAB_GLOBE_CHECKS",      "test_lab_browser_globe"},
        {"MARS_LAB_CATALOGUE_CHECKS",  "test_lab_browser_catalogue"},
        {"MARS_LAB_PROFILE",           "test_lab_browser_profile"}
    };
    size_t selected = 0u;
    /* These 15 fixed environment selectors follow URL priority; each subset needs its own timing identity. */
    for (size_t i = 1u; i < sizeof modes / sizeof *modes; ++i) {
        const char *enabled = getenv(modes[i].environment);
        if (enabled && !strcmp(enabled, "1")) {
            selected = i;
            break;
        }
    }
    /* Register every identity in every mode so discovery retains saved selections for the other modes. */
    for (size_t i = 0u; i < sizeof modes / sizeof *modes; ++i) {
        bool active = i == selected;
        test_run_data_case(__FILE__, __LINE__, modes[i].name, "tests", NULL, &active, test_lab_browser_mode);
    }
    return 0;
}
