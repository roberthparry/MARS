/**
 * @file test_calc_preferences.c
 * @brief Isolated preference parsing, persistence and bounded-file regressions.
 *
 * SQL stores valid and malformed preference records with their expected defaults. Stateful C fixtures check
 * absent files, repeated atomic replacement, independent reloads, staging cleanup and desktop path conventions.
 * Every read and write targets a disposable directory; host preferences and encrypted MARS settings are untouched.
 */
#include <stdlib.h>
#include <string.h>

#include "array-t.h"
#include "file-t.h"
#include "format-t.h"
#include "calc_preferences.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_calc_preferences.h"

static file_t *test_preferences_root(void)
{
    const char *temporary = getenv("TMPDIR");
    string_t *parent = string_new_with(temporary && *temporary ? temporary : "/tmp");
    file_t *root = parent ? file_create_temp_directory(parent) : NULL;
    string_free(parent);
    return root;
}

static void test_preferences_case(const void *data)
{
    const test_database_case_t *row = data;
    file_t *root = test_preferences_root();
    string_t *path = root ? fmt_string("{root}/preferences.conf", FMT(root, file_path(root))) : NULL;
    file_t *file = path ? file_new(path) : NULL;
    bool ok = file && file_write_all_text(file, row->input);
    calc_preferences_t preferences;
    ok = calc_preferences_load(path, &preferences) && ok;
    unsigned mode = 0, precision = 0, skin = 0;
    unsigned angles = 0, width = CALC_WINDOW_DEFAULT_WIDTH, height = CALC_WINDOW_DEFAULT_HEIGHT, sound = 0;
    bool parsed = fmt_scan(row->expected, "{mode} {precision} {skin} {angles} {width} {height} {sound}",
                              SCAN(mode), SCAN(precision), SCAN(skin), SCAN(angles), SCAN(width), SCAN(height), SCAN(sound)) ||
                  fmt_scan(row->expected, "{mode} {precision} {skin} {angles} {width} {height}",
                              SCAN(mode), SCAN(precision), SCAN(skin), SCAN(angles), SCAN(width), SCAN(height)) ||
                  fmt_scan(row->expected, "{mode} {precision} {skin} {angles}",
                              SCAN(mode), SCAN(precision), SCAN(skin), SCAN(angles)) ||
                  fmt_scan(row->expected, "{mode} {precision} {skin}", SCAN(mode), SCAN(precision), SCAN(skin));
    ok = parsed && ok;
    test_detail_output("mode=%u; precision=%u; skin=%u; angles=%u; width=%u; height=%u; sound=%u", (unsigned)preferences.mode,
                        preferences.precision, preferences.skin, (unsigned)preferences.angles,
                        preferences.width, preferences.height, preferences.sound);
    ok = (unsigned)preferences.mode == mode && preferences.precision == precision && preferences.skin == skin &&
         (unsigned)preferences.angles == angles && preferences.width == width && preferences.height == height &&
         preferences.sound == (bool)sound && ok;
    if (file)
        ok = file_delete(file) && ok;
    if (root)
        ok = file_remove_directory(root) && ok;
    TEST_ASSERT_TRUE(ok, "preferences match the SQL record and invalid fields preserve safe defaults");
    file_free(file);
    string_free(path);
    file_free(root);
}

static void test_calculator_preference_records(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.preferences", "tests.run_calc_preferences_tests",
                            test_preferences_case);
}

static void test_calculator_preference_persistence(void)
{
    file_t *root = test_preferences_root();
    string_t *directory_path = root ? fmt_string("{root}/nested", FMT(root, file_path(root))) : NULL;
    string_t *path = directory_path ? fmt_string("{directory}/preferences.conf", FMT(directory, directory_path)) : NULL;
    file_t *directory = directory_path ? file_new(directory_path) : NULL, *file = path ? file_new(path) : NULL;
    calc_preferences_t loaded, expected = {.mode = CALC_RPN, .precision = 1000, .skin = 5};
    bool ok = path && calc_preferences_load(path, &loaded) && loaded.mode == CALC_RPN && loaded.precision == 320 &&
              loaded.skin == 5 && loaded.width == 830 && loaded.height == 942 && !loaded.sound && !file_exists(directory);
    for (unsigned i = 0; i < 8 && ok; ++i) {
        expected = (calc_preferences_t){.mode = i % 2 ? CALC_RPN : CALC_INFIX, .precision = 1000 + i, .skin = i,
                                        .angles = i % 2 ? CALC_DEGREES : CALC_RADIANS,
                                        .width = 700 + i * 13, .height = 800 + i * 17, .sound = i % 2};
        ok = calc_preferences_save(path, &expected) && calc_preferences_load(path, &loaded) &&
             loaded.mode == expected.mode && loaded.precision == expected.precision && loaded.skin == expected.skin &&
             loaded.angles == expected.angles && loaded.width == expected.width && loaded.height == expected.height &&
             loaded.sound == expected.sound;
    }
    calc_preferences_t invalid = expected;
    invalid.precision = 52;
    ok = !calc_preferences_save(path, &invalid) && calc_preferences_load(path, &loaded) &&
         loaded.mode == expected.mode && loaded.precision == expected.precision && loaded.skin == expected.skin && ok;
    invalid = expected;
    invalid.width = CALC_WINDOW_SIZE_LIMIT + 1;
    ok = !calc_preferences_save(path, &invalid) && calc_preferences_load(path, &loaded) &&
         loaded.width == expected.width && loaded.height == expected.height && ok;
    invalid = expected;
    invalid.height = CALC_WINDOW_SIZE_LIMIT + 1;
    ok = !calc_preferences_save(path, &invalid) && calc_preferences_load(path, &loaded) &&
         loaded.width == expected.width && loaded.height == expected.height && ok;
    array_t *entries = directory ? file_list_directory(directory) : NULL;
    string_t *record = file ? file_read_all_text(file) : NULL;
    ok = entries && array_size(entries) == 1 && record && string_byte_length(record) < 128 &&
         !strstr(string_c_str(record), "display=") && !strstr(string_c_str(record), "dms") && ok;
    array_destroy(entries);
    string_free(record);
    if (file)
        ok = file_delete(file) && ok;
    if (directory)
        ok = file_remove_directory(directory) && ok;
    if (root)
        ok = file_remove_directory(root) && ok;
    TEST_ASSERT_TRUE(ok, "independent launches reload exact preferences and repeated saves keep one bounded file");
    file_free(file);
    file_free(directory);
    string_free(path);
    string_free(directory_path);
    file_free(root);
}

static void test_calculator_preference_bounds(void)
{
    file_t *root = test_preferences_root();
    string_t *path = root ? fmt_string("{root}/preferences.conf", FMT(root, file_path(root))) : NULL;
    file_t *file = path ? file_new(path) : NULL;
    string_t *oversized = string_new();
    for (unsigned i = 0; i < 4097; ++i)
        string_append_char(oversized, 'x');
    calc_preferences_t preferences;
    bool ok = file && file_write_all_text(file, oversized) && !calc_preferences_load(path, &preferences) &&
              preferences.mode == CALC_RPN && preferences.precision == 320 && preferences.skin == 5;
    string_t *nul = string_new();
    string_append_bytes(nul, "mode=rpn\n\0precision=512\n", sizeof("mode=rpn\n\0precision=512\n") - 1);
    ok = file_write_all_text(file, nul) && !calc_preferences_load(path, &preferences) &&
         preferences.mode == CALC_RPN && preferences.precision == 320 && ok;
    if (file)
        ok = file_delete(file) && ok;
    if (root)
        ok = file_remove_directory(root) && ok;
    TEST_ASSERT_TRUE(ok, "oversized or NUL-containing preference files cannot partially replace defaults");
    string_free(nul);
    string_free(oversized);
    file_free(file);
    string_free(path);
    file_free(root);
}

static void test_preferences_restore_env(const char *name, const string_t *value)
{
    if (value)
        setenv(name, string_c_str(value), 1);
    else
        unsetenv(name);
}

static void test_calculator_preference_paths(void)
{
    const char *override = getenv("MARS_CALCULATOR_CONFIG"), *config = getenv("XDG_CONFIG_HOME");
    string_t *saved_override = override ? string_new_with(override) : NULL;
    string_t *saved_config = config ? string_new_with(config) : NULL;
    unsetenv("MARS_CALCULATOR_CONFIG");
    setenv("XDG_CONFIG_HOME", "/tmp/marscalc-test-config", 1);
    string_t *path = calc_preferences_path();
    bool ok = path && !strcmp(string_c_str(path), "/tmp/marscalc-test-config/marscalc/preferences.conf");
    string_free(path);
    setenv("MARS_CALCULATOR_CONFIG", "/tmp/marscalc-test-override/preferences.conf", 1);
    path = calc_preferences_path();
    ok = path && !strcmp(string_c_str(path), "/tmp/marscalc-test-override/preferences.conf") && ok;
    string_free(path);
    setenv("MARS_CALCULATOR_CONFIG", "relative.conf", 1);
    path = calc_preferences_path();
    ok = !path && ok;
    string_free(path);
    test_preferences_restore_env("MARS_CALCULATOR_CONFIG", saved_override);
    test_preferences_restore_env("XDG_CONFIG_HOME", saved_config);
    string_free(saved_override);
    string_free(saved_config);
    TEST_ASSERT_TRUE(ok, "desktop configuration roots and explicit overrides resolve without touching host settings");
}

/* Register preference cases on the ordinary lane, before the calculator's README example. */
void run_calc_preferences_tests(void)
{
    TEST_RUN_IN_GROUP(test_calculator_preference_records, tests, "calculator,preferences");
    TEST_RUN_IN_GROUP(test_calculator_preference_persistence, tests, "calculator,preferences");
    TEST_RUN_IN_GROUP(test_calculator_preference_bounds, tests, "calculator,preferences");
    TEST_RUN_IN_GROUP(test_calculator_preference_paths, tests, "calculator,preferences");
}
