/**
 * @file test_calc_storage.c
 * @brief Deterministic staged-save I/O failures, durability ordering and interrupted-process recovery.
 *
 * Linker wrappers are inactive outside these sequential fixtures. Disposable children stop before and after
 * write, permission, file-sync, close, rename and directory-sync boundaries. Restart must see a checksummed,
 * complete old or new session, including its numerical replay state. This tests process interruption and
 * injected errors, not a physical disk power cut or a storage device that misreports completed flushes.
 */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "file-t.h"
#include "format-t.h"
#include "calc_session.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_storage_internal.h"
#include "test_harness.h"
#include "test_calc_storage.h"

typedef enum {
    SAVE_PARENT_SYNC, SAVE_PERMISSIONS, SAVE_WRITE, SAVE_FILE_SYNC, SAVE_CLOSE, SAVE_RENAME, SAVE_DIRECTORY_SYNC
} save_event_t;

typedef enum { SAVE_FAIL, SAVE_STOP_BEFORE, SAVE_STOP_AFTER } save_fault_t;

typedef struct {
    save_event_t event;
    save_fault_t fault;
    bool armed, hit, file_synced, renamed, directory_synced, order;
    bool first, clear;
    unsigned parents_synced;
} save_fixture_t;

static save_fixture_t save_fixture;
static bool readonly_root, readonly_root_synced;

extern int __real_fsync(int descriptor);
extern int __real_rename(const char *source, const char *destination);
extern size_t __real_fwrite(const void *data, size_t size, size_t count, FILE *stream);
extern int __real_fclose(FILE *stream);
extern int __real_fchmodat(int descriptor, const char *path, mode_t mode, int flags);

static bool save_fault(save_event_t event, bool after)
{
    if (!save_fixture.armed || save_fixture.event != event)
        return false;
    if ((!after && save_fixture.fault == SAVE_STOP_BEFORE) || (after && save_fixture.fault == SAVE_STOP_AFTER)) {
        /* A real process interruption cannot unwind a partially written record or run process cleanup. */
        raise(SIGKILL);
        _exit(78);
    }
    if (!after && save_fixture.fault == SAVE_FAIL) {
        save_fixture.hit = true;
        errno = EIO;
        return true;
    }
    return false;
}

/* Observe only calls made while one private native storage fixture is armed. */
int __wrap_fsync(int descriptor)
{
    struct stat info;
    bool directory = fstat(descriptor, &info) == 0 && S_ISDIR(info.st_mode);
    if (readonly_root && directory) {
        struct stat root;
        readonly_root_synced |= !stat("/", &root) && info.st_dev == root.st_dev && info.st_ino == root.st_ino;
        if (readonly_root_synced) {
            errno = EINVAL;
            return -1;
        }
    }
    save_event_t event = directory ? (save_fixture.renamed ? SAVE_DIRECTORY_SYNC : SAVE_PARENT_SYNC) : SAVE_FILE_SYNC;
    if (save_fault(event, false))
        return -1;
    int result = __real_fsync(descriptor);
    if (save_fixture.armed && !result) {
        if (directory) {
            if (save_fixture.renamed)
                save_fixture.directory_synced = true;
            else
                ++save_fixture.parents_synced;
        } else {
            save_fixture.file_synced = true;
            save_fixture.order = save_fixture.order && (info.st_mode & 0777) == 0600;
        }
    }
    save_fault(event, true);
    return result;
}

/* The replacement name must not become visible before the private file has been synced. */
int __wrap_rename(const char *source, const char *destination)
{
    if (save_fault(SAVE_RENAME, false))
        return -1;
    if (save_fixture.armed)
        save_fixture.order = save_fixture.order && save_fixture.file_synced && save_fixture.parents_synced;
    int result = __real_rename(source, destination);
    if (save_fixture.armed && !result)
        save_fixture.renamed = true;
    save_fault(SAVE_RENAME, true);
    return result;
}

/* Force a genuine short staged write without touching the existing session pathname. */
size_t __wrap_fwrite(const void *data, size_t size, size_t count, FILE *stream)
{
    if (save_fault(SAVE_WRITE, false)) {
        size_t result = __real_fwrite(data, size, count / 2, stream);
        errno = EIO;
        return result;
    }
    size_t result = __real_fwrite(data, size, count, stream);
    save_fault(SAVE_WRITE, true);
    return result;
}

/* A failed close must prevent publication even after the preceding file sync succeeded. */
int __wrap_fclose(FILE *stream)
{
    bool failed = save_fault(SAVE_CLOSE, false);
    int result = __real_fclose(stream);
    save_fault(SAVE_CLOSE, true);
    if (failed)
        errno = EIO;
    return failed ? EOF : result;
}

/* Permissions belong to the same durable private record as its numerical contents. */
int __wrap_fchmodat(int descriptor, const char *path, mode_t mode, int flags)
{
    if (save_fault(SAVE_PERMISSIONS, false))
        return -1;
    int result = __real_fchmodat(descriptor, path, mode, flags);
    save_fault(SAVE_PERMISSIONS, true);
    return result;
}

static bool save_remove_tree(file_t *directory)
{
    bool ok = file_open_directory(directory), opened = ok;
    while (ok) {
        file_info_t *info = NULL;
        ok = file_read_directory(directory, &info);
        if (!ok || !info)
            break;
        string_t *path = fmt_string("{parent}/{name}", FMT(parent, file_path(directory)), FMT(name, file_info_name(info)));
        file_t *child = path ? file_new(path) : NULL;
        ok = child && (file_info_type(info) == FILE_TYPE_DIRECTORY ? save_remove_tree(child) : file_delete(child)) && ok;
        file_free(child);
        string_free(path);
        file_info_free(info);
    }
    if (opened)
        ok = file_close(directory) && ok;
    return file_remove_directory(directory) && ok;
}

static void test_storage_interruption(const void *data)
{
    const save_fixture_t *scenario = data;
    NUM_SCOPE(scope);
    string_t *temporary = string_new_with("/tmp");
    file_t *root = file_create_temp_directory(temporary);
    string_t *path = root ? fmt_string("{root}/session", FMT(root, file_path(root))) : NULL;
    calc_t *old = calc_new(), *next = calc_new(), *loaded = calc_new();
    calc_session_view_t view = {.input = string_new_with("9+")}, restored = {0};
    calc_session_view_t next_view = {.input = string_new_with(scenario->clear ? "" : "9+")};
    bool found = false;
    bool ok = root && path && old && next && loaded && next_view.input && calc_enter(old, "sqrt(2)") &&
              calc_action(old, "ms") && calc_enter(old, "3") && calc_action(old, "undo") &&
              calc_enter(next, "π") && calc_action(next, "ms") &&
              calc_enter(next, "5") && calc_action(next, "undo") &&
              (!scenario->clear || calc_action(next, "clear")) &&
              (scenario->first || calc_session_save(path, old, &view));
    pid_t child = ok ? fork() : -1;
    if (!child) {
        save_fixture = *scenario;
        save_fixture.armed = save_fixture.order = true;
        bool saved = calc_session_save(path, next, &next_view);
        save_fixture.armed = false;
        bool expected = scenario->fault == SAVE_FAIL ? !saved && save_fixture.hit : saved;
        _exit(expected && save_fixture.order ? 0 : 78);
    }
    int status = 0;
    bool joined = child > 0 && waitpid(child, &status, 0) == child;
    bool interrupted = scenario->fault != SAVE_FAIL;
    bool stopped = joined && (interrupted ? WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL :
                                           WIFEXITED(status) && WEXITSTATUS(status) == 0);
    bool published = scenario->event == SAVE_DIRECTORY_SYNC ||
                     (scenario->event == SAVE_RENAME && scenario->fault == SAVE_STOP_AFTER);
    bool exists = !scenario->first || published, cleared = published && scenario->clear;
    ok = stopped &&
         calc_session_load(path, &loaded, &restored, &found) && found == exists && ok;
    number_t value = calc_result(loaded), before = calc_result(old), after = calc_result(next);
    if (exists && !cleared)
        ok = num_eq(value, published ? after : before) && ok;
    else
        ok = !num_is_finite(value) && !calc_depth(loaded) && ok;
    bool redo = calc_action(loaded, "redo");
    number_t redone = calc_result(loaded), expected_redo = num_create_from_long(published ? 5 : 3);
    ok = redo == (exists && !cleared) && ok;
    if (redo)
        ok = num_eq(redone, expected_redo) && calc_action(loaded, "undo") && ok;
    num_destroy(&expected_redo);
    num_destroy(&redone);
    ok = (!exists || (restored.input && !strcmp(string_c_str(restored.input), cleared ? "" : "9+"))) &&
         calc_set_precision(loaded, 1024) && ok;
    number_t replayed = calc_result(loaded);
    ok = (exists && !cleared ? num_get_prec_bits(replayed) == 1056 : !num_is_finite(replayed)) && ok;
    bool memory = calc_action(loaded, "mr");
    ok = memory == (exists && !cleared) && ok;
    if (!exists || cleared)
        ok = !calc_action(loaded, "undo") && ok;
    test_detail_output("boundary = %u; fault = %u; restored = %s; precision replay = 1024 bits",
                        scenario->event, scenario->fault, !exists ? "no previous session" :
                        cleared ? "complete AC state" : published ? "complete new session" : "complete old session");
    calc_session_view_clear(&restored);
    calc_session_view_clear(&view);
    calc_session_view_clear(&next_view);
    calc_free(loaded);
    calc_free(next);
    calc_free(old);
    ok = root && save_remove_tree(root) && ok;
    file_free(root);
    string_free(path);
    string_free(temporary);
    TEST_ASSERT_TRUE(ok, "interrupted or failed saves restore one complete session and its original numerical sources");
}

static void test_storage_durability(void)
{
    string_t *temporary = string_new_with("/tmp");
    file_t *root = file_create_temp_directory(temporary);
    string_t *path = root ? fmt_string("{root}/Ελλάδα/é/calculation", FMT(root, file_path(root))) : NULL;
    string_t *text = string_new_with("one complete record"), *restored = NULL;
    save_fixture = (save_fixture_t){.event = SAVE_WRITE, .fault = SAVE_STOP_AFTER, .order = true};
    /* A non-matching event enables ordering observation without injecting a fault. */
    save_fixture.event = (save_event_t)99;
    save_fixture.armed = true;
    bool saved = path && text && calc_storage_write(path, text);
    save_fixture.armed = false;
    bool ok = saved && save_fixture.file_synced && save_fixture.renamed && save_fixture.directory_synced &&
              save_fixture.order && save_fixture.parents_synced >= 3 &&
              calc_storage_read(path, 4096, &restored) && restored && !string_compare(text, restored);
    ok = root && save_remove_tree(root) && ok;
    file_free(root);
    string_free(restored);
    string_free(text);
    string_free(path);
    string_free(temporary);
    TEST_ASSERT_TRUE(ok, "successful saves sync 0600 file data before rename, then directory metadata, including Unicode paths");
}

static void test_storage_readonly_ancestor(void)
{
    string_t *temporary = string_new_with("/tmp");
    file_t *root = file_create_temp_directory(temporary);
    string_t *path = root ? fmt_string("{root}/nested/session", FMT(root, file_path(root))) : NULL;
    string_t *text = string_new_with("complete saved calculation"), *restored = NULL;
    save_fixture = (save_fixture_t){.event = (save_event_t)99, .armed = true, .order = true};
    readonly_root = true;
    readonly_root_synced = false;
    bool saved = path && text && calc_storage_write(path, text);
    readonly_root = save_fixture.armed = false;
    bool ok = saved && !readonly_root_synced && save_fixture.parents_synced == 2 && save_fixture.file_synced &&
              save_fixture.directory_synced && save_fixture.order &&
              calc_storage_read(path, 4096, &restored) && restored && !string_compare(text, restored);
    string_free(restored);
    restored = NULL;
    save_fixture = (save_fixture_t){.event = (save_event_t)99, .armed = true, .order = true};
    readonly_root = true;
    saved = path && text && calc_storage_write(path, text);
    readonly_root = save_fixture.armed = false;
    ok = saved && !readonly_root_synced && save_fixture.parents_synced == 1 &&
         save_fixture.file_synced && save_fixture.directory_synced && save_fixture.order &&
         calc_storage_read(path, 4096, &restored) && restored && !string_compare(text, restored) && ok;
    ok = root && save_remove_tree(root) && ok;
    file_free(root);
    string_free(restored);
    string_free(text);
    string_free(path);
    string_free(temporary);
    TEST_ASSERT_TRUE(ok, "new and replacement saves sync only changed parents and their existing anchor");
}

static void test_storage_private_boundary(void)
{
    string_t *temporary = string_new_with("/tmp");
    file_t *root = file_create_temp_directory(temporary);
    string_t *base = root ? fmt_string("{root}/private", FMT(root, file_path(root))) : NULL;
    file_t *private = base ? file_new(base) : NULL;
    string_t *path = base ? fmt_string("{base}/.config/marscalc/session", FMT(base)) : NULL;
    string_t *text = string_new_with("saved inside the permitted private directory");
    bool ok = root && private && path && text && file_create_directory(private, 0700, false) && file_chmod(root, 0100);
    bool denied = root && !file_open_directory(root) && file_last_error(root) == EACCES;
    if (root && file_is_open(root))
        file_close(root);
    ok = denied && ok;
    for (unsigned i = 0; i < 2 && ok; ++i) {
        string_t *restored = NULL;
        save_fixture = (save_fixture_t){.event = (save_event_t)99, .armed = true, .order = true};
        bool saved = calc_storage_write(path, text);
        save_fixture.armed = false;
        ok = saved && save_fixture.parents_synced == (i ? 1u : 3u) && save_fixture.file_synced &&
             save_fixture.directory_synced && save_fixture.order && calc_storage_read(path, 4096, &restored) &&
             restored && !string_compare(text, restored);
        string_free(restored);
    }
    bool restored_permissions = root && file_chmod(root, 0700);
    ok = restored_permissions && save_remove_tree(root) && ok;
    file_free(private);
    file_free(root);
    string_free(text);
    string_free(path);
    string_free(base);
    string_free(temporary);
    TEST_ASSERT_TRUE(ok, "first and replacement saves succeed without reading a protected ancestor directory");
}

/* Exercise each save boundary with an I/O error and process exit on either side of the native operation. */
void run_calc_storage_tests(void)
{
    static const char *const events[] = {"parent_sync", "permissions", "write", "file_sync", "close", "rename", "directory_sync"};
    static const char *const faults[] = {"failure", "stop_before", "stop_after"};
    static const char *const kinds[] = {"replace", "first", "clear"};
    for (unsigned kind = 0; kind < sizeof kinds / sizeof *kinds; ++kind) {
        for (unsigned event = 0; event < sizeof events / sizeof *events; ++event) {
            for (unsigned fault = 0; fault < sizeof faults / sizeof *faults; ++fault) {
                save_fixture_t scenario = {.event = event, .fault = fault, .first = kind == 1, .clear = kind == 2};
                string_t *name = fmt_string("{kind}_{event}_{fault}", FMT(kind, kinds[kind]), FMT(event, events[event]),
                                            FMT(fault, faults[fault]));
                test_run_data_case(__FILE__, __LINE__, string_c_str(name), "tests.run_calc_storage_tests",
                                    "calculator,session,storage,interruption", &scenario, test_storage_interruption);
                string_free(name);
            }
        }
    }
    TEST_RUN_SUBTEST(test_storage_durability, "calculator,session,storage,durability");
    TEST_RUN_SUBTEST(test_storage_readonly_ancestor, "calculator,session,storage,readonly");
    TEST_RUN_SUBTEST(test_storage_private_boundary, "calculator,session,storage,confinement");
}
