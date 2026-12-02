/**
 * @file calc_display_internal.h
 * @brief Private single-surface GTK entry, result, diagnostic and stack-inspection display.
 *
 * Calculator window code uses this widget without treating rendered numbers as arithmetic input. Results
 * are replaced by fresh entry, or by ans-based continuation in Infix mode. Stack inspection temporarily
 * reuses the same text view and preserves the previous entry/result. Diagnostics also retain that view for
 * Escape recovery without becoming numerical input. Its corner toggle expands the same surface; stack mode
 * applies compact type and an always-visible vertical scrollbar. Calls belong to the GTK main thread.
 */
#if !defined(MARS_CALC_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_CALC_INTERNAL_ACCESS immediately before including calc_display_internal.h"
#endif
#ifndef MARS_CALC_DISPLAY_INTERNAL_H
#define MARS_CALC_DISPLAY_INTERNAL_H

#include <gtk/gtk.h>

#include "string-t.h"
#include "calc_engine.h"
#include "calc_session.h"

/** @brief Owned single display; release with calc_display_free(). */
typedef struct _calc_display_t calc_display_t;

/**
 * @brief Capture the underlying entry or answer view without serialising an error or stack transcript as input.
 * @param display Borrowed display, accessed on the GTK main thread.
 * @param view Required zero-initialised output; receives an owned input string released by calc_session_view_clear().
 * @return True on success; false for invalid input or allocation failure. Numerical controller values are untouched.
 * Only display-related fields are populated; the caller may then add mode drafts and keypad modifiers.
 */
bool calc_display_capture_session(calc_display_t *display, calc_session_view_t *view);

/**
 * @brief Restore editable text or an answer presentation from a validated session.
 * @param display Borrowed display on the GTK main thread. @param calculator Borrowed restored controller.
 * @param view Borrowed session view; never consumed or evaluated as mathematics.
 * @return True on success; false on invalid input or unavailable presentation. No numerical values change.
 * The window restores stack inspection separately after this underlying view has been restored.
 */
bool calc_display_restore_session(calc_display_t *display, const calc_t *calculator, const calc_session_view_t *view);

/** @brief Create a display initially showing zero. @return Owned state, or NULL on allocation failure. */
calc_display_t *calc_display_new(void);

/** @brief Release the display and its retained widget reference. @param display Owned state; NULL is accepted. */
void calc_display_free(calc_display_t *display);

/** @brief Borrow the display container for parenting. @param display Borrowed state. @return Widget, or NULL. */
GtkWidget *calc_display_widget(const calc_display_t *display);

/**
 * @brief Borrow the corner expansion toggle for window layout integration.
 * @param display Borrowed display; NULL is accepted.
 * @return Borrowed GtkToggleButton widget, or NULL. It remains valid until calc_display_free(); do not unref it.
 * @note Connect to toggled to adjust the surrounding keypad's layout. The toggle already adjusts display expansion
 * and its accessible label. Call only on the GTK main thread; changing it never alters stored values or entry text.
 */
GtkWidget *calc_display_expander(const calc_display_t *display);

/** @brief Borrow the sole editable text view. @param display Borrowed state. @return Text view, or NULL. */
GtkWidget *calc_display_editor(const calc_display_t *display);

/**
 * @brief Borrow actual pending input, excluding rendered results, stack text and diagnostics.
 * @param display Borrowed state.
 * @return Borrowed UTF-8 input valid until the next display mutation, or an empty string without a pending entry.
 * Stack inspection and diagnostics retain the original pending entry without parsing their displayed text.
 */
const char *calc_display_input(calc_display_t *display);

/**
 * @brief Copy pending evaluation source, preserving explicitly inserted constant identities.
 * @param display Borrowed main-thread display.
 * @return Owned text released with string_free(), or NULL on allocation failure. No entry yields empty text.
 */
string_t *calc_display_source(calc_display_t *display);

/**
 * @brief Copy constant annotations for the underlying editable entry.
 * @param display Borrowed main-thread display.
 * @return Owned metadata released with string_free(), or NULL on allocation failure; no entry yields empty text.
 */
string_t *calc_display_annotations(calc_display_t *display);

/**
 * @brief Restore constant annotations over an editable entry without altering its text.
 * @param display Borrowed main-thread display. @param annotations Borrowed metadata, or NULL for none.
 * @return True on success; false for malformed ranges, unknown identities or allocation failure.
 */
bool calc_display_annotate(calc_display_t *display, const string_t *annotations);

/**
 * @brief Insert numerical digits carrying the identity of an explicitly selected constant.
 * @param display Borrowed main-thread display. @param text Borrowed numerical digits. @param name Constant identity.
 * @return True on insertion and annotation; false on invalid input or allocation failure. No mathematics is evaluated.
 */
bool calc_display_insert_constant(calc_display_t *display, const char *text, const char *name);

/**
 * @brief Borrow the complete visible text for inspection and GUI verification.
 * @param display Borrowed state.
 * @return Borrowed UTF-8 text valid until mutation; an empty string for NULL/allocation failure.
 */
const char *calc_display_text(calc_display_t *display);

/**
 * @brief Replace the display with an editable entry, leaving any inspection view.
 * @param display Borrowed state. @param input Borrowed UTF-8 text, never retained; at most CALC_INPUT_LIMIT bytes.
 * @return True on success; false for invalid/oversized input, leaving the current view intact.
 */
bool calc_display_set_input(calc_display_t *display, const char *input);

/**
 * @brief Show a complete result without making its presentation an arithmetic operand.
 * @param display Borrowed state. @param text Borrowed result text; NULL shows the initial zero placeholder.
 * @note The next entry replaces the result. Infix operator continuation uses ans, preserving the native value.
 */
void calc_display_show_result(calc_display_t *display, const char *text);

/**
 * @brief Show a diagnostic in the single display while retaining its previous input or answer view.
 * @param display Borrowed display, used on the GTK main thread.
 * @param message Borrowed UTF-8 diagnostic copied immediately; NULL or empty text is ignored.
 * @note Repeated errors retain the original view. New typing replaces the diagnostic; it never becomes an operand.
 * No calculator values change and no ownership passes to the caller.
 */
void calc_display_show_error(calc_display_t *display, const char *message);

/**
 * @brief Restore the entry or answer view retained beneath a diagnostic.
 * @param display Borrowed display, used on the GTK main thread; NULL is accepted.
 * @return True when a diagnostic was dismissed; false otherwise. The retained input is restored without arithmetic.
 */
bool calc_display_dismiss_error(calc_display_t *display);

/**
 * @brief Inspect whether the single display currently shows a diagnostic.
 * @param display Borrowed display; NULL is accepted.
 * @return True for a visible diagnostic; false for input, answers, stack inspection or NULL.
 */
bool calc_display_showing_error(const calc_display_t *display);

/**
 * @brief Display an answer using a temporary presentation, without changing the controller's native value.
 * @param display Borrowed display. @param text Borrowed UTF-8 answer, copied immediately; NULL shows decimal zero.
 * @param presentation Valid decimal, fraction, percentage or DMS presentation.
 * @note Editing starts a decimal entry; stack inspection retains the presentation until dismissed.
 */
void calc_display_show_presentation(calc_display_t *display, const char *text, calc_presentation_t presentation);

/**
 * @brief Inspect the active presentation, including the view retained beneath stack inspection.
 * @param display Borrowed display.
 * @return Current presentation, or CALC_DECIMAL for an entry or NULL.
 */
calc_presentation_t calc_display_presentation(const calc_display_t *display);

/**
 * @brief Inspect whether the display contains an editable entry, including one retained beneath stack inspection.
 * @param display Borrowed display.
 * @return True for an entry; false for an answer, diagnostic, initial zero or NULL.
 */
bool calc_display_editing(const calc_display_t *display);

/**
 * @brief Display a DMS rendering while retaining the underlying answer in the numerical controller.
 * @param display Borrowed display. @param text Borrowed DMS text, copied immediately; NULL is ignored.
 * @note Editing starts a fresh entry. Stack inspection preserves this presentation until it is dismissed.
 */
void calc_display_show_dms(calc_display_t *display, const char *text);

/**
 * @brief Insert keypad text at the user's cursor/selection, replacing a displayed answer when appropriate.
 * @param display Borrowed state. @param text Borrowed UTF-8 insertion, never retained.
 * @return True on insertion; false on invalid input or a CALC_INPUT_LIMIT entry limit violation.
 */
bool calc_display_insert(calc_display_t *display, const char *text);

/**
 * @brief Insert a numerical literal at the cursor or selection, adding multiplication beside adjacent operands.
 * @param display Borrowed Infix display. @param text Borrowed numerical literal, never retained.
 * @return True on insertion; false for invalid input, allocation failure or exceeding CALC_INPUT_LIMIT bytes.
 * @note Replaces a displayed result or selected text. Adjacent digits are kept as separate operands rather than joined.
 */
bool calc_display_insert_number(calc_display_t *display, const char *text);

/**
 * @brief Start a scientific-notation exponent at the cursor without evaluating the pending number.
 * @param display Borrowed display, used only on the GTK main thread.
 * @return True after inserting e following a decimal mantissa, or 1e for an empty entry or answer view.
 * False for NULL, a selection, an unsuitable token, an existing exponent or exceeding CALC_INPUT_LIMIT;
 * rejected edits preserve the pending text and stored calculator operands. No allocation is returned.
 */
bool calc_display_insert_exponent(calc_display_t *display);

/**
 * @brief Toggle the sign of the scientific exponent containing the entry cursor.
 * @param display Borrowed display, used only on the GTK main thread.
 * @return True when the cursor is in an exponent and the key is handled, including a size-limit rejection
 * signalled with the widget's error bell. False for NULL, a selection, an answer view or a cursor outside
 * an exponent, allowing the caller to perform ordinary numerical negation. Stored operands are never changed.
 */
bool calc_display_toggle_exponent_sign(calc_display_t *display);

/** @brief Select Infix continuation semantics. @param display Borrowed state. @param infix True for Infix entry. */
void calc_display_set_infix(calc_display_t *display, bool infix);

/** @brief Inspect whether an answer/zero placeholder is shown. @param display Borrowed state. @return True for a result view. */
bool calc_display_showing_result(const calc_display_t *display);

/**
 * @brief Inspect whether DMS is displayed or temporarily retained beneath stack inspection.
 * @param display Borrowed display.
 * @return True for an active DMS presentation; false for ordinary results, input or NULL.
 */
bool calc_display_showing_dms(const calc_display_t *display);

/**
 * @brief Temporarily inspect the stack in the same display, preserving its previous entry/result.
 * @param display Borrowed state. @param text Borrowed stack presentation, never retained.
 */
void calc_display_show_stack(calc_display_t *display, const char *text);

/** @brief Return from stack inspection to the previous view. @param display Borrowed state. */
void calc_display_hide_stack(calc_display_t *display);

/** @brief Inspect whether stack text is shown. @param display Borrowed state. @return True during stack inspection. */
bool calc_display_showing_stack(const calc_display_t *display);

#endif
