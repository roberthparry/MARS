/**
 * @file test_calc_settings_input.c
 * @brief Real-input regression checks for calculator settings and nested-selector dismissal.
 *
 * Runs against one disposable calculator on an isolated Xvfb display at scale one. Pointer and keyboard
 * events exercise the cog after actual selector activation, rather than calling close callbacks directly.
 * A resize, normal close and independent relaunch verify that window dimensions survive between launches.
 * Skin changes must notify desktop caches while preserving the launcher's icon identity and running-state association.
 * A separate private D-Bus session verifies that repeat launches share one desktop process and window.
 * The Make target owns temporary preferences; this fixture owns its calculator child processes. No user
 * settings or test database are read or written. XTEST is loaded dynamically so ordinary calculator builds and
 * controller tests need neither the XTEST library nor its development headers.
 */
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <dlfcn.h>
#include <gio/gdesktopappinfo.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "file-t.h"
#include "format-t.h"
#include "calc_preferences.h"
#include "calc_session.h"

static Bool (*fake_key)(Display *, unsigned int, Bool, unsigned long);
static Bool (*fake_button)(Display *, unsigned int, Bool, unsigned long);
static Bool (*fake_motion)(Display *, int, int, int, unsigned long);
static unsigned desktop_changes;
static GIcon *desktop_icon_identity;
static bool desktop_identity_stable = true;

static void desktop_changed(GAppInfoMonitor *monitor, gpointer data)
{
    (void)monitor;
    (void)data;
    ++desktop_changes;
    if (desktop_icon_identity) {
        GDesktopAppInfo *current = g_desktop_app_info_new("org.mars.marscalc.desktop");
        desktop_identity_stable = current &&
            g_icon_equal(desktop_icon_identity, g_app_info_get_icon(G_APP_INFO(current))) && desktop_identity_stable;
        g_clear_object(&current);
    }
    /* Querying the catalogue rearms GIO's coalesced desktop-change notification. */
    GList *applications = g_app_info_get_all();
    g_list_free_full(applications, g_object_unref);
}

static void observe_desktop(void)
{
    while (g_main_context_iteration(NULL, false))
        ;
}

static unsigned popup_count(Display *display, XWindowAttributes *first)
{
    Window root, parent, *children = NULL;
    unsigned count = 0, popups = 0;
    XQueryTree(display, DefaultRootWindow(display), &root, &parent, &children, &count);
    for (unsigned i = 0; i < count; ++i) {
        XWindowAttributes attributes;
        if (XGetWindowAttributes(display, children[i], &attributes) && attributes.override_redirect &&
            attributes.map_state == IsViewable) {
            if (!popups && first)
                *first = attributes;
            ++popups;
        }
    }
    if (children)
        XFree(children);
    return popups;
}

static bool expect(Display *display, const char *step, unsigned count)
{
    unsigned actual = popup_count(display, NULL);
    /* Mapping follows GTK's frame clock. Wait for the original input to settle without replaying it. */
    gint64 deadline = g_get_monotonic_time() + 2 * G_TIME_SPAN_SECOND;
    while (actual != count && g_get_monotonic_time() < deadline) {
        usleep(20000);
        observe_desktop();
        actual = popup_count(display, NULL);
    }
    printf("%s: %u popup(s), expected %u\n", step, actual, count);
    fflush(stdout);
    return actual == count;
}

static void click(Display *display, int x, int y)
{
    fake_motion(display, DefaultScreen(display), x, y, 0);
    fake_button(display, 1, True, 0);
    fake_button(display, 1, False, 0);
    XFlush(display);
    usleep(200000);
    observe_desktop();
}

static void click_settings(Display *display, Window window)
{
    XWindowAttributes geometry = {0};
    if (XGetWindowAttributes(display, window, &geometry))
        click(display, geometry.x + geometry.width - 170, geometry.y + 27);
}

static void escape(Display *display)
{
    unsigned code = XKeysymToKeycode(display, XK_Escape);
    fake_key(display, code, True, 0);
    fake_key(display, code, False, 0);
    XFlush(display);
    usleep(200000);
    observe_desktop();
}

static void key(Display *display, KeySym symbol)
{
    unsigned code = XKeysymToKeycode(display, symbol);
    fake_key(display, code, True, 0);
    fake_key(display, code, False, 0);
    XFlush(display);
    usleep(200000);
    observe_desktop();
}

static Window wait_window(Display *display, XWindowAttributes *main)
{
    Window found = 0;
    for (unsigned attempt = 0; attempt < 500 && !found; ++attempt) {
        Window root, parent, *children = NULL;
        unsigned count = 0;
        XQueryTree(display, DefaultRootWindow(display), &root, &parent, &children, &count);
        for (unsigned i = 0; i < count && !found; ++i) {
            char *name = NULL;
            if (XFetchName(display, children[i], &name) && name &&
                !strcmp(name, "Mars Desktop Calculator") && XGetWindowAttributes(display, children[i], main) &&
                main->map_state == IsViewable)
                found = children[i];
            if (name)
                XFree(name);
        }
        if (children)
            XFree(children);
        if (!found)
            usleep(10000);
    }
    return found;
}

static void request_close(Display *display, Window window)
{
    if (window) {
        XEvent event = {0};
        event.xclient.type = ClientMessage;
        event.xclient.window = window;
        event.xclient.message_type = XInternAtom(display, "WM_PROTOCOLS", False);
        event.xclient.format = 32;
        event.xclient.data.l[0] = (long)XInternAtom(display, "WM_DELETE_WINDOW", False);
        XSendEvent(display, window, False, NoEventMask, &event);
        XFlush(display);
    }
}

static bool close_calculator(Display *display, Window window, pid_t child)
{
    request_close(display, window);
    int status = 0;
    for (unsigned attempt = 0; attempt < 200; ++attempt) {
        pid_t result = waitpid(child, &status, WNOHANG);
        if (result == child)
            return WIFEXITED(status) && !WEXITSTATUS(status);
        if (result < 0)
            return false;
        usleep(10000);
    }
    kill(child, SIGTERM);
    waitpid(child, &status, 0);
    return false;
}

static bool restore_size(Display *display, const char *executable, unsigned width, unsigned height)
{
    pid_t child = fork();
    if (!child) {
        execl(executable, executable, (char *)NULL);
        _exit(127);
    }
    if (child < 0)
        return false;
    XWindowAttributes main = {0};
    Window window = wait_window(display, &main);
    bool ok = window && main.width == (int)width && main.height == (int)height;
    printf("Window size after reopening: %d x %d; expected %u x %u: %s\n", main.width, main.height,
            width, height, ok ? "passed" : "failed");
    return close_calculator(display, window, child) && ok;
}

static bool session_same(calc_t *first, calc_t *second)
{
    bool ok = calc_mode(first) == calc_mode(second) && calc_precision(first) == calc_precision(second) &&
              calc_angle_mode(first) == calc_angle_mode(second) && calc_depth(first) == calc_depth(second);
    number_t a = calc_result(first), b = calc_result(second);
    ok = num_eq(a, b) && num_get_prec_bits(a) == num_get_prec_bits(b) && ok;
    num_destroy(&b);
    num_destroy(&a);
    for (size_t i = 0; ok && i < calc_depth(first); ++i) {
        a = calc_stack_value(first, i);
        b = calc_stack_value(second, i);
        ok = num_eq(a, b) && num_get_prec_bits(a) == num_get_prec_bits(b);
        num_destroy(&b);
        num_destroy(&a);
    }
    return ok;
}

static bool session_window(Display *display, const char *executable, unsigned action,
                            const string_t *path, calc_t **calculator, calc_session_view_t *view)
{
    pid_t child = fork();
    if (!child) {
        execl(executable, executable, (char *)NULL);
        _exit(127);
    }
    if (child < 0)
        return false;
    XWindowAttributes geometry = {0};
    Window window = wait_window(display, &geometry);
    if (window && action)
        click(display, geometry.x + 30, geometry.y + 95);
    if (window && action == 1)
        key(display, XK_Return);
    if (window && action == 2) {
        fake_key(display, XKeysymToKeycode(display, XK_Control_L), True, 0);
        key(display, XK_z);
        fake_key(display, XKeysymToKeycode(display, XK_Control_L), False, 0);
        XFlush(display);
    }
    bool protected = true;
    if (window && action == 3) {
        string_t *backup_path = fmt_string("{path}.guard", FMT(path));
        string_t *block_path = fmt_string("{path}/block", FMT(path));
        string_t *text = string_new_with("block replacement while closing");
        file_t *session = file_new(path), *backup = backup_path ? file_new(backup_path) : NULL;
        file_t *block = block_path ? file_new(block_path) : NULL;
        bool moved = session && backup && file_move(session, backup, false);
        bool directory = moved && file_create_directory(session, 0700, false);
        bool ready = directory && block && text && file_write_all_text(block, text);
        if (ready) {
            request_close(display, window);
            usleep(400000);
        }
        int status = 0;
        bool alive = waitpid(child, &status, WNOHANG) == 0;
        XWindowAttributes actual = {0};
        protected = ready && alive && XGetWindowAttributes(display, window, &actual) && actual.map_state == IsViewable;
        if (block && file_exists(block))
            protected = file_delete(block) && protected;
        if (directory)
            protected = file_remove_directory(session) && protected;
        if (moved)
            protected = file_move(backup, session, false) && protected;
        file_free(block);
        file_free(backup);
        file_free(session);
        string_free(text);
        string_free(block_path);
        string_free(backup_path);
        if (!alive)
            return false;
    }
    usleep(200000);
    bool closed = close_calculator(display, window, child), found = false;
    return window && protected && closed && calc_session_load(path, calculator, view, &found) && found;
}

static bool session_reopen(Display *display, const char *executable)
{
    string_t *preferences = calc_preferences_path(), *path = calc_session_path(preferences);
    calc_t *source = calc_new(), *restored = calc_new();
    calc_session_view_t view = {.input = string_new_with("12"),
        .drafts = {string_new_with("1e-"), string_new_with("12")}, .editing = true,
        .stack = true, .expanded = true, .inverse = true, .hyperbolic = true, .cursor = 1, .anchor = 0};
    calc_session_view_t loaded = {0};
    bool ok = path && source && restored && calc_set_mode(source, CALC_RPN) && calc_set_precision(source, 777) &&
              calc_enter(source, "rand()") && calc_action(source, "ms") && calc_enter(source, "1/3") &&
              calc_session_save(path, source, &view);
    ok = ok && session_window(display, executable, 0, path, &restored, &loaded) && session_same(source, restored) &&
         loaded.stack && loaded.expanded && loaded.editing && loaded.inverse && loaded.hyperbolic &&
         loaded.cursor == 1 && loaded.anchor == 0 && !string_compare(view.input, loaded.input) &&
         !string_compare(view.drafts[0], loaded.drafts[0]);
    printf("Calculation after reopening: %s (random sample, exact fraction, pending entry, drafts, stack, Inv/Hyp and expansion)\n",
           ok ? "passed" : "failed");
    ok = ok && session_window(display, executable, 1, path, &restored, &loaded) && calc_enter(source, "12") &&
         session_same(source, restored) && !loaded.editing && !loaded.stack;
    printf("Enter after reopening: %s (pending operand committed once)\n", ok ? "passed" : "failed");
    ok = ok && session_window(display, executable, 2, path, &restored, &loaded) && calc_action(source, "undo") &&
         session_same(source, restored);
    printf("Undo after reopening: %s\n", ok ? "passed" : "failed");
    calc_session_view_clear(&view);
    view.input = string_new();
    const calc_presentation_t presentations[] = {CALC_FRACTION, CALC_PERCENT, CALC_DMS};
    ok = calc_set_mode(source, CALC_INFIX) && calc_enter(source, "1/2") && ok;
    for (unsigned i = 0; ok && i < sizeof presentations / sizeof *presentations; ++i) {
        view.presentation = presentations[i];
        ok = calc_session_save(path, source, &view) && session_window(display, executable, 0, path, &restored, &loaded) &&
             session_same(source, restored) && !loaded.editing && loaded.presentation == presentations[i];
    }
    printf("Answer presentations after reopening: %s (fraction, percent and DMS)\n", ok ? "passed" : "failed");
    ok = ok && session_window(display, executable, 3, path, &restored, &loaded) && session_same(source, restored) &&
         loaded.presentation == CALC_DMS;
    printf("Failed session save: %s (window stays open; retry retains the calculation)\n", ok ? "passed" : "failed");
    calc_session_view_clear(&loaded);
    calc_session_view_clear(&view);
    calc_free(restored);
    calc_free(source);
    string_free(path);
    string_free(preferences);
    return ok;
}

static bool single_instance(Display *display, const char *executable)
{
    pid_t primary = fork();
    if (!primary) {
        execl(executable, executable, (char *)NULL);
        _exit(127);
    }
    if (primary < 0)
        return false;
    XWindowAttributes geometry = {0};
    Window window = wait_window(display, &geometry);
    bool ok = window != 0;
    pid_t remote = ok ? fork() : -1;
    if (!remote) {
        execl(executable, executable, (char *)NULL);
        _exit(127);
    }
    bool exited = false;
    int status = 0;
    for (unsigned attempt = 0; remote > 0 && attempt < 500; ++attempt) {
        if (waitpid(remote, &status, WNOHANG) == remote) {
            exited = true;
            break;
        }
        usleep(10000);
    }
    if (remote > 0 && !exited) {
        kill(remote, SIGTERM);
        waitpid(remote, &status, 0);
    }
    ok = exited && WIFEXITED(status) && !WEXITSTATUS(status) && waitpid(primary, NULL, WNOHANG) == 0 && ok;
    Window root, parent, *children = NULL;
    unsigned count = 0, calculators = 0;
    XQueryTree(display, DefaultRootWindow(display), &root, &parent, &children, &count);
    for (unsigned i = 0; i < count; ++i) {
        char *name = NULL;
        if (XFetchName(display, children[i], &name) && name && !strcmp(name, "Mars Desktop Calculator"))
            ++calculators;
        if (name)
            XFree(name);
    }
    if (children)
        XFree(children);
    ok = calculators == 1 && ok;
    printf("Repeated desktop launch: %s (remote exits; one calculator window remains)\n", ok ? "passed" : "failed");
    return close_calculator(display, window, primary) && ok;
}

/* Check actual popup mapping and resize persistence, closing only the fixture's own calculator windows. */
int main(int argc, char **argv)
{
    bool single = argc == 3 && !strcmp(argv[2], "--single-instance");
    if (argc != 2 && !single)
        return 2;
    void *xtest = dlopen("libXtst.so.6", RTLD_NOW | RTLD_LOCAL);
    if (!xtest) {
        fputs("GUI input tests require the XTEST runtime library (libxtst6).\n", stderr);
        return 1;
    }
    fake_key = dlsym(xtest, "XTestFakeKeyEvent");
    fake_button = dlsym(xtest, "XTestFakeButtonEvent");
    fake_motion = dlsym(xtest, "XTestFakeMotionEvent");
    if (!fake_key || !fake_button || !fake_motion) {
        dlclose(xtest);
        return 1;
    }
    Display *display = XOpenDisplay(NULL);
    if (!display) {
        dlclose(xtest);
        return 1;
    }
    if (single) {
        bool ok = single_instance(display, argv[1]);
        XCloseDisplay(display);
        dlclose(xtest);
        return !ok;
    }
    GAppInfoMonitor *monitor = g_app_info_monitor_get();
    g_signal_connect(monitor, "changed", G_CALLBACK(desktop_changed), NULL);
    GList *applications = g_app_info_get_all();
    g_list_free_full(applications, g_object_unref);
    pid_t child = fork();
    if (!child) {
        execl(argv[1], argv[1], (char *)NULL);
        _exit(127);
    }
    if (child < 0) {
        XCloseDisplay(display);
        g_object_unref(monitor);
        dlclose(xtest);
        return 1;
    }
    XWindowAttributes main = {0};
    Window found = wait_window(display, &main);
    if (!found) {
        kill(child, SIGTERM);
        waitpid(child, NULL, 0);
        XCloseDisplay(display);
        g_object_unref(monitor);
        dlclose(xtest);
        return 1;
    }
    usleep(200000);
    GDesktopAppInfo *registered = g_desktop_app_info_new("org.mars.marscalc.desktop");
    if (registered) {
        GIcon *icon = g_app_info_get_icon(G_APP_INFO(registered));
        if (icon)
            desktop_icon_identity = g_object_ref(icon);
        g_object_unref(registered);
    }
    bool ok = expect(display, "Initially closed", 0);
    click_settings(display, found);
    ok = expect(display, "Cog opens", 1) && ok;
    escape(display);
    ok = expect(display, "Escape closes", 0) && ok;
    click_settings(display, found);
    ok = expect(display, "Cog reopens", 1) && ok;
    click_settings(display, found);
    ok = expect(display, "Second cog click closes", 0) && ok;
    click_settings(display, found);
    ok = expect(display, "Cog opens before outside click", 1) && ok;
    click(display, main.x + 30, main.y + 180);
    ok = expect(display, "Outside click closes", 0) && ok;
    if (popup_count(display, NULL))
        escape(display);
    click_settings(display, found);
    XWindowAttributes popup = {0};
    ok = popup_count(display, &popup) == 1 && ok;
    click(display, popup.x + popup.width - 35, popup.y + 45);
    ok = expect(display, "Close button closes", 0) && ok;
    click_settings(display, found);
    ok = popup_count(display, &popup) == 1 && ok;
    click(display, popup.x + 75, popup.y + popup.height - 35);
    escape(display);
    ok = expect(display, "Escape from custom precision closes", 0) && ok;
    click_settings(display, found);
    ok = popup_count(display, &popup) == 1 && ok;
    click(display, popup.x + popup.width - 100, popup.y + 160);
    ok = expect(display, "Nested angle selector opens", 2) && ok;
    escape(display);
    ok = expect(display, "Escape closes nested selector", 1) && ok;
    escape(display);
    ok = expect(display, "Next Escape closes settings", 0) && ok;
    /* The four fixed selector rows and precision controls have deterministic geometry at scale one. */
    const int selector_rows[] = {110, 170, 230, 385};
    const char *selector_names[] = {"Entry mode", "Angles", "Skin", "Precision units"};
    unsigned before_skin = 0;
    for (unsigned setting = 0; setting < sizeof selector_rows / sizeof *selector_rows; ++setting) {
        if (setting == 2)
            before_skin = desktop_changes;
        for (unsigned selection = 0; selection < 2; ++selection) {
            click_settings(display, found);
            ok = expect(display, "Settings opens before selection", 1) && ok;
            popup_count(display, &popup);
            int control_x = setting == 3 ? popup.x + 235 : popup.x + popup.width - 100;
            click(display, control_x, popup.y + selector_rows[setting]);
            ok = expect(display, selector_names[setting], 2) && ok;
            key(display, selection ? XK_Up : XK_Down);
            key(display, XK_Return);
            ok = expect(display, "Selection closes its selector", 1) && ok;
            click_settings(display, found);
            ok = expect(display, "Cog closes Settings after selection", 0) && ok;
            if (popup_count(display, NULL))
                escape(display);
        }
    }
    bool refreshed = desktop_changes > before_skin;
    printf("Desktop launcher icon change notifications: %s\n", refreshed ? "passed" : "failed");
    printf("Dock icon identity across skin changes: %s\n",
           desktop_icon_identity && desktop_identity_stable ? "passed" : "failed");
    ok = refreshed && desktop_icon_identity && desktop_identity_stable && ok;
    for (unsigned custom = 0; custom < 2; ++custom) {
        click_settings(display, found);
        popup_count(display, &popup);
        if (custom) {
            click(display, popup.x + 170, popup.y + 385);
            click(display, popup.x + 310, popup.y + 385);
        } else
            click(display, popup.x + 230, popup.y + 330);
        click_settings(display, found);
        ok = expect(display, "Cog closes Settings after changing precision", 0) && ok;
    }
    XGetWindowAttributes(display, found, &main);
    click(display, main.x + 14 + (main.width - 28) * 7 / 12, main.y + 290);
    ok = expect(display, "Functions opens", 1) && ok;
    escape(display);
    ok = expect(display, "Escape closes Functions", 0) && ok;
    unsigned width = 820, height = 930;
    XResizeWindow(display, found, width, height);
    XFlush(display);
    usleep(300000);
    bool resized = XGetWindowAttributes(display, found, &main) && main.width == (int)width && main.height == (int)height;
    ok = resized && ok;
    bool closed = close_calculator(display, found, child);
    if (closed && resized)
        ok = restore_size(display, argv[1], width, height) && ok;
    if (closed && resized)
        ok = session_reopen(display, argv[1]) && ok;
    XCloseDisplay(display);
    g_object_unref(monitor);
    g_clear_object(&desktop_icon_identity);
    dlclose(xtest);
    return !(ok && closed);
}
