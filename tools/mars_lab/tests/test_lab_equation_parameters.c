/**
 * @file test_lab_equation_parameters.c
 * @brief Database-backed equation parameter and dependent-coordinate regressions.
 *
 * Exercises native plot-local constant choices, supplied values, coordinate limits, specialised captions and
 * the default result orientation through real Lab endpoints. Exact caption values and binding roles are checked
 * together. Independent curve points and poles check graph geometry; surface coordinates also check native
 * triangle interiors and clipping limits.
 * Inputs and expected metadata live in tests/mars_lab/test_mars_lab.sql.
 * These checks do not reinterpret equations or change saved worksheets.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "json-t.h"
#define MARS_SHARED_LAB_EVALUATE_INTERNAL_ACCESS
#include "internal/lab_evaluate_internal.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_lab_support.h"

static bool svg_number(const char *svg, const char *name, double *value)
{
    char key[64];
    snprintf(key, sizeof key, "%s=\"", name);
    const char *field = strstr(svg, key);
    if (!field) return false;
    char *end = NULL;
    *value = strtod(field + strlen(key), &end);
    return end && *end == '"' && isfinite(*value);
}

/* Compare authored reference points with rendered segments, including intentional gaps at poles. */
static bool curve_geometry(const char *svg, const json_t *expected)
{
    const json_t *points = lab_eval_get(expected, "curve_points"), *limits = lab_eval_get(expected, "curve_bounds");
    const json_t *poles = lab_eval_get(expected, "curve_poles");
    size_t count = json_array_size(points), pole_count = json_array_size(poles);
    if (!count && !limits && !pole_count) return true;
    if (count > 16 || pole_count > 16) return false;
    double frame[8], wanted[16][2], distance[16], gaps[16];
    static const char *const names[] = {"data-plot-left", "data-plot-top", "data-plot-width", "data-plot-height",
                                        "data-x-min", "data-x-max", "data-y-min", "data-y-max"};
    for (unsigned i = 0; i < 8; ++i)
        if (!svg_number(svg, names[i], &frame[i])) return false;
    if (!(frame[2] > 0 && frame[3] > 0 && frame[5] > frame[4] && frame[7] > frame[6])) return false;
    if (limits) {
        if (json_array_size(limits) != 4) return false;
        for (unsigned i = 0; i < 4; ++i) {
            const string_t *value = json_number_text(json_array_get(limits, i));
            if (!value || fabs(frame[i + 4] - strtod(string_c_str(value), NULL)) > 1e-9) return false;
        }
    }
    for (size_t i = 0; i < count; ++i) {
        const json_t *point = json_array_get(points, i);
        const string_t *x = json_number_text(json_array_get(point, 0)), *y = json_number_text(json_array_get(point, 1));
        if (!x || !y) return false;
        wanted[i][0] = frame[0] + (strtod(string_c_str(x), NULL) - frame[4]) * frame[2] / (frame[5] - frame[4]);
        wanted[i][1] = frame[1] + (frame[7] - strtod(string_c_str(y), NULL)) * frame[3] / (frame[7] - frame[6]);
        distance[i] = INFINITY;
    }
    for (size_t i = 0; i < pole_count; ++i) {
        const string_t *value = json_number_text(json_array_get(poles, i));
        if (!value) return false;
        gaps[i] = frame[0] + (strtod(string_c_str(value), NULL) - frame[4]) * frame[2] / (frame[5] - frame[4]);
    }
    const char *series = strstr(svg, "data-series=\"0\""), *end = series ? strstr(series, "</g>") : NULL;
    if (!end) return false;
    size_t segments = 0;
    for (const char *path = strstr(series, "<path d=\"M "); path && path < end;
         path = strstr(path + 1, "<path d=\"M ")) {
        double x1, y1, x2, y2;
        if (sscanf(path, "<path d=\"M %lf %lf L %lf %lf", &x1, &y1, &x2, &y2) != 4) return false;
        ++segments;
        for (size_t i = 0; i < pole_count; ++i)
            if (fmin(x1, x2) < gaps[i] - 0.05 && fmax(x1, x2) > gaps[i] + 0.05) return false;
        double dx = x2 - x1, dy = y2 - y1, length2 = dx * dx + dy * dy;
        for (size_t i = 0; i < count; ++i) {
            double along = length2 ? ((wanted[i][0] - x1) * dx + (wanted[i][1] - y1) * dy) / length2 : 0;
            along = fmax(0, fmin(1, along));
            distance[i] = fmin(distance[i], hypot(wanted[i][0] - x1 - along * dx, wanted[i][1] - y1 - along * dy));
        }
    }
    for (size_t i = 0; i < count; ++i)
        if (distance[i] > 1.5) return false;
    return segments > 0;
}

static bool contour_radii(const char *svg, const json_t *expected)
{
    const json_t *radii = lab_eval_get(expected, "contour_radii");
    size_t count = json_array_size(radii);
    if (!count) return true;
    if (count > 16) return false;
    double frame[8], centre[2] = {0, 0}, wanted[16];
    static const char *const names[] = {"data-plot-left", "data-plot-top", "data-plot-width", "data-plot-height",
                                        "data-x-min", "data-x-max", "data-y-min", "data-y-max"};
    for (unsigned i = 0; i < 8; ++i)
        if (!svg_number(svg, names[i], &frame[i])) return false;
    for (size_t i = 0; i < count; ++i) {
        const string_t *value = json_number_text(json_array_get(radii, i));
        if (!value) return false;
        wanted[i] = strtod(string_c_str(value), NULL);
    }
    for (unsigned i = 0; i < 2; ++i) {
        const string_t *value = json_number_text(json_array_get(lab_eval_get(expected, "contour_centre"), i));
        if (value) centre[i] = strtod(string_c_str(value), NULL);
    }
    const char *series = strstr(svg, "data-series=\"0\""), *end = series ? strstr(series, "</g>") : NULL;
    if (!end || !(frame[2] > 0) || !(frame[3] > 0)) return false;
    unsigned found = 0, points = 0;
    for (const char *path = strstr(series, "<path d=\"M "); path && path < end;
         path = strstr(path + 1, "<path d=\"M ")) {
        double xy[4];
        if (sscanf(path, "<path d=\"M %lf %lf L %lf %lf", xy, xy + 1, xy + 2, xy + 3) != 4) return false;
        for (unsigned vertex = 0; vertex < 2; ++vertex) {
            double x = frame[4] + (xy[vertex * 2] - frame[0]) / frame[2] * (frame[5] - frame[4]);
            double y = frame[7] - (xy[vertex * 2 + 1] - frame[1]) / frame[3] * (frame[7] - frame[6]);
            double radius = hypot(x - centre[0], y - centre[1]);
            bool matches = false;
            /* At most sixteen expected components; every native sampled endpoint must belong to one. */
            for (size_t i = 0; i < count; ++i)
                if (fabs(radius - wanted[i]) < wanted[i] * 0.001 + 0.001) {
                    found |= 1u << i;
                    matches = true;
                }
            if (!matches) return false;
            ++points;
        }
    }
    return points > 20 && found == (1u << count) - 1;
}

/* Check independently supplied surface points against the native triangle interiors and viewport. */
static bool surface_geometry(const char *svg, const json_t *expected)
{
    const json_t *points = lab_eval_get(expected, "surface_points");
    const json_t *limits = lab_eval_get(expected, "surface_bounds");
    size_t count = json_array_size(points);
    if (!count && !limits) return true;
    double bounds[6];
    static const char *const names[] = {"data-x-min", "data-x-max", "data-y-min", "data-y-max",
                                        "data-z-min", "data-z-max"};
    for (unsigned i = 0; i < 6; ++i) {
        if (!svg_number(svg, names[i], &bounds[i])) return false;
        if (limits) {
            const string_t *number = json_number_text(json_array_get(limits, i));
            if (!number || fabs(bounds[i] - strtod(string_c_str(number), NULL)) > 1e-9) return false;
        }
    }
    for (size_t i = 0; i < count; ++i) {
        double wanted[3], distance = INFINITY;
        for (unsigned axis = 0; axis < 3; ++axis) {
            const string_t *number = json_number_text(json_array_get(json_array_get(points, i), axis));
            if (!number) return false;
            wanted[axis] = strtod(string_c_str(number), NULL);
        }
        for (const char *path = strstr(svg, "data-vertices=\""); path;
             path = strstr(path + 1, "data-vertices=\"")) {
            double vertices[3][3];
            const char *cursor = path + strlen("data-vertices=\"");
            for (unsigned vertex = 0; vertex < 3; ++vertex)
                for (unsigned axis = 0; axis < 3; ++axis) {
                    char *end;
                    double value = strtod(cursor, &end);
                    if (end == cursor || !isfinite(value)) return false;
                    vertices[vertex][axis] = bounds[2 * axis] + value * (bounds[2 * axis + 1] - bounds[2 * axis]);
                    cursor = end;
                }
            double ax = vertices[1][0] - vertices[0][0], ay = vertices[1][1] - vertices[0][1];
            double bx = vertices[2][0] - vertices[0][0], by = vertices[2][1] - vertices[0][1];
            double x = wanted[0] - vertices[0][0], y = wanted[1] - vertices[0][1];
            double determinant = ax * by - ay * bx;
            if (fabs(determinant) < 1e-14) continue;
            double u = (x * by - y * bx) / determinant, v = (ax * y - ay * x) / determinant;
            if (u < -1e-6 || v < -1e-6 || u + v > 1 + 1e-6) continue;
            double height = vertices[0][2] + u * (vertices[1][2] - vertices[0][2]) +
                            v * (vertices[2][2] - vertices[0][2]);
            distance = fmin(distance, fabs(height - wanted[2]));
        }
        if (!(distance < 0.03)) {
            printf("Surface point %.9g, %.9g, %.9g: error %.9g; bounds %.9g..%.9g, %.9g..%.9g, %.9g..%.9g\n",
                   wanted[0], wanted[1], wanted[2], distance, bounds[0], bounds[1], bounds[2], bounds[3],
                   bounds[4], bounds[5]);
            return false;
        }
    }
    return true;
}

static void equation_parameter_row(const void *data)
{
    const test_database_case_t *row = data;
    json_t *payload = json_from_text(row->input), *expected = json_from_text(row->expected);
    const char *route_name = lab_eval_text(expected, "route");
    string_t *route = string_new_with(*route_name ? route_name : "/eval");
    unsigned status = 0;
    json_t *response = lab_eval_request(route, payload, &status), *choices = json_new_object();
    bool ok = response && status == strtoul(lab_eval_text(expected, "status"), NULL, 10) &&
              test_lab_ok(response, status == 200);
    string_t *records = string_new_with(lab_eval_text(response, "plot_slices"));
    size_t count = 0;
    string_t **lines = records && string_length(records) ? string_split(records, "\n", &count) : NULL;
    /* A response has at most eight parameter rows, each containing exactly five protocol fields. */
    for (size_t i = 0; i < count; ++i) {
        size_t fields_count = 0;
        string_t **fields = string_split(lines[i], "\t", &fields_count);
        ok = ok && fields_count == 5;
        if (fields_count == 5)
            lab_eval_set(choices, string_c_str(fields[0]), string_c_str(fields[3]));
        string_split_free(fields, fields_count);
    }
    const json_t *parameters = lab_eval_get(expected, "parameters");
    ok = ok && count == json_object_size(parameters);
    for (size_t i = 0; i < json_object_size(parameters); ++i) {
        const string_t *name = json_object_key_at(parameters, i);
        const string_t *value = name ? json_string_value(json_object_get(parameters, name)) : NULL;
        ok = ok && name && value && !strcmp(lab_eval_text(choices, string_c_str(name)), string_c_str(value));
    }
    static const struct { const char *expected, *response; bool excluded; } fields[] = {
        {"plot_marker", "plot_svg", false},
        {"plot_unavailable", "plot_available", false},
        {"error_contains", "error", false},
        {"display_contains", "display_TeX", false},
        {"display_excludes", "display_TeX", true},
        {"solutions_contains", "solutions", false},
        {"title_contains", "plot_title", false},
        {"title_excludes", "plot_title", true},
        {"title_TeX_contains", "plot_title_TeX", false},
        {"title_TeX_excludes", "plot_title_TeX", true}
    };
    for (size_t i = 0; i < sizeof fields / sizeof *fields; ++i) {
        const char *fragment = lab_eval_text(expected, fields[i].expected);
        if (*fragment)
            ok = ok && (strstr(lab_eval_text(response, fields[i].response), fragment) != NULL) != fields[i].excluded;
    }
    const json_t *fragments = lab_eval_get(expected, "display_fragments");
    for (size_t i = 0; i < json_array_size(fragments); ++i) {
        const string_t *fragment = json_string_value(json_array_get(fragments, i));
        ok = ok && fragment && strstr(lab_eval_text(response, "display_TeX"), string_c_str(fragment));
    }
    const json_t *solution_fragments = lab_eval_get(expected, "solutions_fragments");
    for (size_t i = 0; i < json_array_size(solution_fragments); ++i) {
        const string_t *fragment = json_string_value(json_array_get(solution_fragments, i));
        ok = ok && fragment && strstr(lab_eval_text(response, "solutions"), string_c_str(fragment));
    }
    const char *condition_count = lab_eval_text(expected, "display_min_condition_rows");
    if (*condition_count) {
        const char *display = lab_eval_text(response, "display_TeX"), *cursor = display;
        size_t rows = 0u;
        while ((cursor = strstr(cursor, "\\\\\n&\\quad "))) {
            ++rows;
            cursor += strlen("\\\\\n&\\quad ");
        }
        const char *conditions = strstr(display, "\\\\\n&\\text{provided that}");
        const char *formula = strstr(display, " &=");
        ok = ok && conditions && formula && formula < conditions &&
             rows >= strtoul(condition_count, NULL, 10);
    }
    const char *excluded = lab_eval_text(expected, "plot_excludes"), *svg = lab_eval_text(response, "plot_svg");
    if (*excluded) ok = ok && !strstr(svg, excluded);
    if (*lab_eval_text(expected, "plot_unavailable"))
        ok = ok && !*svg;
    ok = ok && curve_geometry(svg, expected) && contour_radii(svg, expected) && surface_geometry(svg, expected);
    const json_t *axes = lab_eval_get(expected, "axes"), *actual_axes = lab_eval_get(response, "plot_axis_names");
    if (axes) {
        ok = ok && json_array_size(axes) == json_array_size(actual_axes);
        for (size_t i = 0; ok && i < json_array_size(axes); ++i) {
            const string_t *wanted = json_string_value(json_array_get(axes, i));
            const string_t *actual = json_string_value(json_array_get(actual_axes, i));
            ok = wanted && actual && !strcmp(string_c_str(wanted), string_c_str(actual));
            string_t *label = wanted ? string_sprintf(">%s</text>", string_c_str(wanted)) : NULL;
            ok = ok && label && strstr(svg, string_c_str(label));
            string_free(label);
        }
    }
    const char *horizontal = lab_eval_text(expected, "horizontal");
    if (*horizontal)
        ok = ok && !strcmp(lab_eval_text(json_array_get(lab_eval_get(response, "binding_values"), 0), "name"), horizontal);
    const json_t *roles = lab_eval_get(expected, "bindings"), *bindings = lab_eval_get(response, "binding_values");
    const json_t *bound_values = lab_eval_get(expected, "values");
    size_t found = 0, values_found = 0;
    for (size_t i = 0; (roles || bound_values) && i < json_array_size(bindings); ++i) {
        const json_t *binding = json_array_get(bindings, i);
        const char *name = lab_eval_text(binding, "name"), *kind = lab_eval_text(roles, name);
        if (*kind) {
            ++found;
            ok = ok && !strcmp(lab_eval_text(binding, "kind"), kind);
        }
        const char *value = lab_eval_text(bound_values, name);
        if (*value) {
            ++values_found;
            ok = ok && !strcmp(lab_eval_text(binding, "value"), value);
        }
    }
    ok = ok && (!roles || found == json_object_size(roles));
    ok = ok && (!bound_values || values_found == json_object_size(bound_values));
    if (!ok) {
        printf("%s: HTTP %u; parameters %s; error %s; display %s; title %s; title TeX %s\n", string_c_str(row->name), status,
               lab_eval_text(response, "plot_slices"), lab_eval_text(response, "error"),
               lab_eval_text(response, "display_TeX"), lab_eval_text(response, "plot_title"),
               lab_eval_text(response, "plot_title_TeX"));
        printf("Bindings: %s\n", lab_eval_text(response, "bindings"));
    }
    string_split_free(lines, count);
    string_free(records);
    json_free(choices);
    json_free(response);
    string_free(route);
    json_free(expected);
    json_free(payload);
    TEST_ASSERT_TRUE(ok, "equation constants remain parameters and native results prefer the dependent coordinate");
}

static void test_lab_equation_parameters(void)
{
    test_run_database_cases(__FILE__, __LINE__, "mars_lab.equation_parameters", NULL, equation_parameter_row);
}

/* Register the native endpoint cases before the suite's final README examples. */
void test_lab_equation_parameter_cases(void)
{
    TEST_RUN_IN_GROUP(test_lab_equation_parameters, tests, "equation,plot,parameters");
}
