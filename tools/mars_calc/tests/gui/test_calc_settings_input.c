/**
 * @file test_calc_settings_input.c
 * @brief Real-input regression checks for calculator settings and nested-selector dismissal.
 *
 * Runs against one disposable calculator on an isolated Xvfb display at scale one. Pointer and keyboard
 * events exercise the cog after actual selector activation, rather than calling close callbacks directly.
 * The Make target owns temporary preferences; this fixture owns its calculator child process. No user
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

static Bool (*fake_key)(Display *, unsigned int, Bool, unsigned long);
static Bool (*fake_button)(Display *, unsigned int, Bool, unsigned long);
static Bool (*fake_motion)(Display *, int, int, int, unsigned long);
static unsigned desktop_changes;

static void desktop_changed(GAppInfoMonitor *monitor, gpointer data)
{
    (void)monitor;
    (void)data;
    ++desktop_changes;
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

/* Check actual popup mapping after input and close only the fixture's own calculator window. */
int main(int argc, char **argv)
{
    if (argc != 2)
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
    Window found = 0;
    XWindowAttributes main = {0};
    for (unsigned attempt = 0; attempt < 500 && !found; ++attempt) {
        Window root, parent, *children = NULL;
        unsigned count = 0;
        XQueryTree(display, DefaultRootWindow(display), &root, &parent, &children, &count);
        for (unsigned i = 0; i < count && !found; ++i) {
            char *name = NULL;
            if (XFetchName(display, children[i], &name) && name &&
                !strcmp(name, "Mars Desktop Calculator") && XGetWindowAttributes(display, children[i], &main) &&
                main.map_state == IsViewable)
                found = children[i];
            if (name)
                XFree(name);
        }
        if (children)
            XFree(children);
        if (!found)
            usleep(10000);
    }
    if (!found) {
        kill(child, SIGTERM);
        waitpid(child, NULL, 0);
        XCloseDisplay(display);
        g_object_unref(monitor);
        dlclose(xtest);
        return 1;
    }
    usleep(200000);
    int gear_x = main.x + main.width - 170, gear_y = main.y + 27;
    bool ok = expect(display, "Initially closed", 0);
    click(display, gear_x, gear_y);
    ok = expect(display, "Cog opens", 1) && ok;
    escape(display);
    ok = expect(display, "Escape closes", 0) && ok;
    click(display, gear_x, gear_y);
    ok = expect(display, "Cog reopens", 1) && ok;
    click(display, gear_x, gear_y);
    ok = expect(display, "Second cog click closes", 0) && ok;
    click(display, gear_x, gear_y);
    ok = expect(display, "Cog opens before outside click", 1) && ok;
    click(display, main.x + 30, main.y + 180);
    ok = expect(display, "Outside click closes", 0) && ok;
    if (popup_count(display, NULL))
        escape(display);
    click(display, gear_x, gear_y);
    XWindowAttributes popup = {0};
    ok = popup_count(display, &popup) == 1 && ok;
    click(display, popup.x + popup.width - 35, popup.y + 45);
    ok = expect(display, "Close button closes", 0) && ok;
    click(display, gear_x, gear_y);
    ok = popup_count(display, &popup) == 1 && ok;
    click(display, popup.x + 75, popup.y + popup.height - 35);
    escape(display);
    ok = expect(display, "Escape from custom precision closes", 0) && ok;
    click(display, gear_x, gear_y);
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
            click(display, gear_x, gear_y);
            ok = expect(display, "Settings opens before selection", 1) && ok;
            popup_count(display, &popup);
            int control_x = setting == 3 ? popup.x + 235 : popup.x + popup.width - 100;
            click(display, control_x, popup.y + selector_rows[setting]);
            ok = expect(display, selector_names[setting], 2) && ok;
            key(display, selection ? XK_Up : XK_Down);
            key(display, XK_Return);
            ok = expect(display, "Selection closes its selector", 1) && ok;
            click(display, gear_x, gear_y);
            ok = expect(display, "Cog closes Settings after selection", 0) && ok;
            if (popup_count(display, NULL))
                escape(display);
        }
    }
    bool refreshed = desktop_changes > before_skin;
    printf("Desktop launcher icon change notifications: %s\n", refreshed ? "passed" : "failed");
    ok = refreshed && ok;
    for (unsigned custom = 0; custom < 2; ++custom) {
        click(display, gear_x, gear_y);
        popup_count(display, &popup);
        if (custom) {
            click(display, popup.x + 170, popup.y + 385);
            click(display, popup.x + 310, popup.y + 385);
        } else
            click(display, popup.x + 230, popup.y + 330);
        click(display, gear_x, gear_y);
        ok = expect(display, "Cog closes Settings after changing precision", 0) && ok;
    }
    click(display, main.x + 365, main.y + 293);
    ok = expect(display, "Functions opens", 1) && ok;
    escape(display);
    ok = expect(display, "Escape closes Functions", 0) && ok;
    XEvent event = {0};
    event.xclient.type = ClientMessage;
    event.xclient.window = found;
    event.xclient.message_type = XInternAtom(display, "WM_PROTOCOLS", False);
    event.xclient.format = 32;
    event.xclient.data.l[0] = (long)XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSendEvent(display, found, False, NoEventMask, &event);
    XFlush(display);
    XCloseDisplay(display);
    g_object_unref(monitor);
    dlclose(xtest);
    int status = 0;
    for (unsigned attempt = 0; attempt < 200; ++attempt) {
        pid_t result = waitpid(child, &status, WNOHANG);
        if (result == child)
            return !(ok && WIFEXITED(status) && !WEXITSTATUS(status));
        if (result < 0)
            return 1;
        usleep(10000);
    }
    kill(child, SIGTERM);
    waitpid(child, &status, 0);
    return 1;
}
