/**
 * @file lab_evaluation_dom.c
 * @brief Projection of native solver renderings into the WASM worksheet.
 *
 * Chooses supplied TeX/SVG representations and diagnostic fallbacks for equation,
 * differential-equation and integrator cards. No mathematical text is parsed or
 * rewritten. C owns dataset/visibility policy; the browser supplies opaque native
 * records, DOM operations and asynchronous rendering when a representation is absent.
 */
#include "lab_mode.h"
#include "lab_dom.h"
#include "lab_view.h"
#include "lab_layout.h"
#include "lab_result.h"
#include "lab_evaluation_dom.h"

static jsref lab_evaluation_field(jsref data, const char *key, jsref fallback)
{
    int value = lab_dom_get(data, key);
    return lab_dom_truth(value) ? value : fallback;
}

static void lab_evaluation_data(node_jsref node, const char *key, jsref value)
{
    lab_dom_write(node, LAB_DOM_DATASET, key, value);
}

/* Install only native-provided renderings, retaining exact copies for digit toggles. */
void lab_evaluation_render(lab_mode_t mode, jsref data, bool expandable)
{
    if (mode != LAB_MODE_EQUATION && mode != LAB_MODE_DIFFERENTIAL_EQUATION && mode != LAB_MODE_INTEGRATOR) {
        lab_dom_return(0);
        return;
    }
    int rendered = lab_dom_query(0, "#rendered"), empty = lab_dom_string("");
    /* A same-mode evaluation must not inherit the previous Plot heading. */
    lab_dom_write(lab_dom_query(0, "#renderedTitle"), LAB_DOM_TEXT, "", lab_dom_string(lab_view_text(mode, LAB_VIEW_RENDERED)));
    lab_dom_write(lab_dom_query(0, "#valueTitle"), LAB_DOM_TEXT, "", lab_dom_string(lab_view_text(mode, LAB_VIEW_VALUE)));
    lab_result_render_invalidate();
    lab_evaluation_data(rendered, "responsiveFit",
                        lab_dom_string(mode == LAB_MODE_DIFFERENTIAL_EQUATION ? "true" : "false"));
    lab_dom_class(rendered, "vertically-wrapped-tex", 0);
    int base = lab_evaluation_field(data, "tex", empty);
    int shown = mode == LAB_MODE_EQUATION ? lab_evaluation_field(data, "display_TeX", base) : base;
    int full = lab_evaluation_field(data, mode == LAB_MODE_EQUATION ? "full_display_TeX" : "full_TeX", base);
    int last = mode == LAB_MODE_INTEGRATOR ? full : base;
    int svg = lab_evaluation_field(data, "svg", empty);
    int error = lab_evaluation_field(data, "render_error", empty);
    int fallback = lab_dom_truth(base) ? base : lab_dom_string("No rendered TeX available");
    if (mode == LAB_MODE_DIFFERENTIAL_EQUATION) {
        last = lab_evaluation_field(
            data, "display_TeX",
            lab_evaluation_field(data, "solutions_TeX", lab_evaluation_field(data, "problem_TeX", empty)));
        shown = full = last;
        int status = lab_dom_get(data, "status");
        const char *title = lab_dom_equal(status, lab_dom_string("series"))    ? "Equation and local series"
                            : lab_dom_equal(status, lab_dom_string("quadrature")) ? "Equation and quadratures"
                            : lab_dom_equal(status, lab_dom_string("solved")) ? "Equation and solutions"
                                                                             : "Reduction";
        lab_dom_write(lab_dom_query(0, "#renderedTitle"), LAB_DOM_TEXT, "", lab_dom_string(title));
        if (lab_dom_equal(status, lab_dom_string("quadrature")))
            lab_dom_write(lab_dom_query(0, "#valueTitle"), LAB_DOM_TEXT, "",
                          lab_dom_string("Parametric family and exceptional branches"));
        fallback = lab_dom_truth(last)
                       ? last
                       : lab_evaluation_field(data, "diagnostic", lab_dom_string("No symbolic solution available"));
        lab_evaluation_data(rendered, "compactTex", last);
        lab_evaluation_data(rendered, "wrappedTex", lab_evaluation_field(data, "display_wrapped_TeX", last));
        lab_evaluation_data(rendered, "compactSvg", svg);
        lab_evaluation_data(rendered, "wrappedSvg", lab_evaluation_field(data, "wrapped_svg", empty));
        lab_evaluation_data(rendered, "responsiveFallback", lab_dom_truth(error) ? error : fallback);
        lab_dom_remove(rendered, "data-responsive-variant");
    }
    lab_evaluation_data(rendered, "displayTex", shown);
    lab_evaluation_data(rendered, "fullTex", full);
    lab_evaluation_data(rendered, "displaySvg", svg);
    lab_evaluation_data(rendered, "fullSvg", empty);
    lab_evaluation_data(rendered, "renderError", error);
    lab_layout_content(svg, lab_dom_truth(error) ? error : fallback);
    int can_expand = mode == LAB_MODE_EQUATION
                         ? expandable
                         : mode == LAB_MODE_INTEGRATOR && lab_dom_truth(shown) && lab_dom_truth(full) &&
                               !lab_dom_equal(shown, full);
    lab_layout_more(lab_dom_query(0, "#renderedMore"), can_expand);
    if (mode == LAB_MODE_EQUATION && lab_dom_equal(lab_dom_get(data, "solution_page"), lab_dom_string("yes"))) {
        lab_solution_pages_install(data);
        last = lab_dom_get(data, "solution_copy_TeX");
    }
    lab_dom_return(last);
}

/* Display native expression notes and return its explicit differentiability decision. */
bool lab_evaluation_notes(jsref data)
{
    int note = lab_evaluation_field(data, "value_note", lab_dom_string(""));
    lab_dom_write(lab_dom_query(0, "#valueNote"), LAB_DOM_TEXT, "", note);
    lab_dom_class(lab_dom_query(0, "#valueNoteCard"), "hidden", !lab_dom_length(lab_dom_clean(note, LAB_DOM_CLEAN_TRIM)));
    int title = lab_evaluation_field(data, "value_title", lab_dom_string(""));
    lab_dom_write(lab_dom_query(0, "#valueTitle"), LAB_DOM_TEXT, "", lab_dom_truth(title) ? title :
                  lab_dom_string(lab_dom_truth(lab_dom_get(data, "root_value")) ? "Values" : "Value"));
    int differentiable = lab_evaluation_field(data, "differentiable", lab_dom_string("yes"));
    return !lab_dom_equal(lab_dom_clean(differentiable, LAB_DOM_CLEAN_LOWER), lab_dom_string("no"));
}

/* Retain the solver SVG and its request owner only after the host verifies freshness. */
void lab_evaluation_solver(jsref data, jsref source, jsref details, jsref svg, double token)
{
    int node = lab_dom_query(0, "#functionStyle"), empty = lab_dom_string("");
    lab_dom_class(node, "equation-function", 1);
    lab_evaluation_data(node, "solverCompactTex", source);
    lab_evaluation_data(node, "solverWrappedTex", lab_evaluation_field(data, "steps_wrapped_TeX", source));
    lab_evaluation_data(node, "solverCompactSvg", svg);
    lab_evaluation_data(node, "solverParentToken", lab_dom_format(token, "", ""));
    lab_evaluation_data(node, "solverWrappedSvg", empty);
    lab_dom_remove(node, "data-solver-variant");
    lab_layout_solver_install(svg, lab_dom_string("compact"));
    lab_evaluation_data(node, "fullText", details);
    lab_evaluation_data(node, "displayText", details);
}
