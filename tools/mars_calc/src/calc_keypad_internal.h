/**
 * @file calc_keypad_internal.h
 * @brief Private shared keypad descriptions, trig modifier states and reachable function identities.
 *
 * The window builds keys from this catalogue; the chooser derives its exclusions from those same operations,
 * including every Inv/Hyp combination. Tables live only in calc_keypad.c. Numerical identity comes from the
 * core's immutable catalogue, keeping GTK and keypad policy outside the numerical engine.
 */
#if !defined(MARS_CALC_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_CALC_INTERNAL_ACCESS immediately before including calc_keypad_internal.h"
#endif
#ifndef MARS_CALC_KEYPAD_INTERNAL_H
#define MARS_CALC_KEYPAD_INTERNAL_H

#include <stdbool.h>
#include <stddef.h>

/** @brief Stable button operation kinds, matching the window's insertion, numeric, control and Enter routes. */
typedef enum {
    CALC_KEY_INPUT, /**< Insert numeric text or parentheses. */
    CALC_KEY_OPERATION, /**< Apply or insert a numerical operation. */
    CALC_KEY_CONTROL, /**< Perform a reversible calculator control action. */
    CALC_KEY_ENTER, /**< Evaluate Infix input or enter an RPN operand. */
    CALC_KEY_CONSTANT, /**< Insert a numerical constant or ans reference in Infix; push its value immediately in RPN. */
    CALC_KEY_FRACTION, /**< Enter a fraction while typing, or toggle fraction display for an answer. */
    CALC_KEY_PERCENT, /**< Toggle percentage/decimal presentation without scaling a stored operand. */
    CALC_KEY_EXPONENT /**< Start the decimal exponent of the number being entered. */
} calc_key_kind_t;

/** @brief Process-lifetime descriptor for one mathematical or numerical-entry key. */
typedef struct {
    const char *label; /**< Visible UTF-8 caption. */
    const char *operation; /**< Controller operation or insertion text; never freed. */
    calc_key_kind_t kind; /**< Window dispatch route. */
} calc_key_t;

/** @brief One of the circular/hyperbolic trig keys at a particular modifier state. */
typedef struct {
    const char *label; /**< Visible UTF-8 caption. */
    const char *operation; /**< Numerical catalogue name. */
} calc_trig_key_t;

/** @brief Number of trig keys shared by every modifier state. */
enum { CALC_TRIG_KEYS = 3 };

/** @brief Optional function count and the mode-sensitive root position. */
enum {
    CALC_SHORTCUT_KEYS = 20, /**< Optional function buttons, with four constants after the first twelve. */
    CALC_SHORTCUT_ROOT = 2 /**< Position whose root label follows the Infix or RPN operand names. */
};

/** @brief Inverse modifier bit; combine with CALC_TRIG_HYPERBOLIC for inverse hyperbolic functions. */
enum { CALC_TRIG_INVERSE = 1 };

/** @brief Hyperbolic modifier bit; circular functions are selected when absent. */
enum { CALC_TRIG_HYPERBOLIC = 2 };

/**
 * @brief Borrow the ordered keypad descriptions, beginning with the three trig keys.
 * @param count Optional output receiving the number of entries.
 * @return Immutable process-lifetime array; no allocation occurs and nothing is released by the caller.
 */
const calc_key_t *calc_keypad_keys(size_t *count);

/**
 * @brief Borrow a key description for the selected entry mode.
 * @param index Zero-based position in calc_keypad_keys().
 * @param rpn True for RPN stack controls and y-to-x power; false for Infix parentheses and x-to-y power.
 * @return Immutable process-lifetime description, or NULL for an invalid index. No allocation occurs.
 */
const calc_key_t *calc_keypad_key(size_t index, bool rpn);

/**
 * @brief Borrow the mode-specific answer or stack duplication key.
 * @param rpn True for Dup; false for ans.
 * @return Immutable process-lifetime descriptor; no allocation occurs and nothing is released by the caller.
 */
const calc_key_t *calc_keypad_answer(bool rpn);

/**
 * @brief Borrow a trig key for the selected modifier combination.
 * @param mode Bitwise combination of CALC_TRIG_INVERSE and CALC_TRIG_HYPERBOLIC, from zero to three.
 * @param index Zero-based sine/cosine/tangent position.
 * @return Immutable process-lifetime description, or NULL outside the permitted mode/index range.
 */
const calc_trig_key_t *calc_keypad_trig(unsigned mode, unsigned index);

/**
 * @brief Test whether an operation or alias is reachable through the keypad, including Inv and Hyp.
 * @param name Borrowed exact catalogue name; NULL is accepted.
 * @return True for a keypad operation or its aliases; false for unknown names. The static perfect-hash index
 * selects a generated membership bit without allocating memory or scanning keys.
 * @note Angle display conversion and control actions are not scalar-function aliases and are excluded.
 */
bool calc_keypad_has_function(const char *name);

/**
 * @brief Borrow one optional shortcut description in fixed priority order.
 * @param index Zero-based position, from zero to CALC_SHORTCUT_KEYS minus one.
 * @return Immutable process-lifetime description, or NULL outside the range. No ownership transfers.
 */
const calc_key_t *calc_keypad_shortcut(size_t index);

/**
 * @brief Find a function's button priority through the shared perfect-hash index, including aliases.
 * @param name Borrowed exact catalogue name; NULL is accepted.
 * @return One to 24 for a shortcut, or zero for an unknown or non-shortcut function. Ranks 13 to 16 are constants.
 * No allocation occurs.
 */
unsigned calc_keypad_shortcut_rank(const char *name);

#endif
