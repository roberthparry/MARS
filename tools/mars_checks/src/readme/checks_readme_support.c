/**
 * @file checks_readme_support.c
 * @brief Build and describe headless application dependencies for standalone README programmes.
 *
 * Calculator examples include their application's public headers and obtain object files, its support archive
 * and backend flags from the calculator Make target. Ordinary library examples retain their original link route.
 * A fixed manifest and build log are replaced each run. No GUI, test suite or installed application is launched.
 */
#include "checks_process.h"
#define MARS_CHECKS_README_INTERNAL_ACCESS
#include "checks_readme_internal.h"

/* Let application build metadata own its dependencies rather than duplicating source lists in the checker. */
checks_strings_t *checks_readme_application_inputs(const string_t *root, const string_t *code,
                                                   const string_t *archive, const string_t *output,
                                                   checks_readme_progress_t *progress, bool build, bool *handled)
{
    *handled = checks_match(code,
        "^[[:space:]]*#[[:space:]]*include[[:space:]]+\"calc_(engine|functions|preferences)\\.h\"", 0, NULL);
    if (!*handled)
        return NULL;
    string_t *manifest = checks_path(output, "calculator-link-inputs.txt");
    bool ok = manifest != NULL;
    if (build && ok) {
        checks_strings_t *command = checks_strings_new();
        checks_strings_add(command, checks_text("make"));
        checks_strings_add(command, checks_text("--no-print-directory"));
        checks_strings_add(command, checks_text("-j1"));
        checks_strings_add(command, checks_text("calculator-readme-inputs"));
        checks_strings_add(command, string_sprintf("DEBUG=%d", string_find(archive, "/debug/") >= 0));
        checks_strings_add(command, string_sprintf("CALC_README_INPUTS=%s", string_c_str(manifest)));
        string_t *out = NULL, *errors = NULL;
        int status = -1;
        ok = checks_process_run_observed(command, root, 0, &out, &errors, &status,
                                         checks_readme_progress_observe, progress) && status == 0;
        checks_strings_free(command);
        if (out && errors)
            checks_append(out, errors);
        string_t *log = checks_path(output, "calculator-build.log");
        ok = log && out && checks_write(log, out) && ok;
        string_free(log);
        string_free(errors);
        string_free(out);
    }
    string_t *text = ok ? checks_read(manifest) : NULL;
    checks_strings_t *inputs = text ? checks_strings_new() : NULL;
    if (inputs) {
        checks_strings_add(inputs, string_sprintf("-I%s/tools/mars_calc/include", string_c_str(root)));
        ok = checks_shell_words(text, inputs) && checks_strings_count(inputs) > 1;
    } else
        ok = false;
    string_free(text);
    string_free(manifest);
    if (!ok) {
        checks_strings_free(inputs);
        return NULL;
    }
    return inputs;
}
