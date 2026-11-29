/**
 * @file lab_syntax_internal.h
 * @brief Private Function-card and matrix-heading metadata for native Lab presentation.
 *
 * Used only by the evaluation presentation adapter and its lexical implementation.
 * Input remains borrowed and unchanged; returned JSON owns exact text spans, not
 * browser offsets, and escaped HTML for direct display. Native binding-role
 * records are validated and merged without recognising mathematical syntax. Numeric display tokens
 * use powers of ten without changing source spans. Matrix headings additionally carry native display labels.
 * This is highlighting, not programme validation or execution.
 * External callers use lab_presentation_adapt from lab_presentation.h.
 */
#ifndef LAB_SYNTAX_INTERNAL_H
#define LAB_SYNTAX_INTERNAL_H

#if !defined(MARS_LAB_SYNTAX_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_LAB_SYNTAX_INTERNAL_ACCESS."
#endif

#include "json-t.h"

/**
 * @brief Escape native lexical spans and optional structural binding roles into display markup.
 * @param result Borrowed metadata object receiving its HTML by copy.
 * @param spans Borrowed bounded native spans with exact text, lexical kinds and optional binding roles.
 * @return True on success, false on allocation failure. No input source is evaluated or retained.
 */
bool lab_pres_syntax_html(json_t *result, const json_t *spans);

/**
 * @brief Index bounded worker binding-style records by their exact native source.
 * @param fields Borrowed decoded worker response containing optional binding_styles JSON lines.
 * @return Owned keyed JSON object released with json_free(), or NULL on allocation failure.
 * Malformed, oversized and non-lossless records are ignored; no mathematics is parsed.
 */
json_t *lab_pres_binding_styles(const json_t *fields);

/**
 * @brief Overlay native structural binding roles on exact lexical display spans.
 * @param entry Borrowed mutable source/spans metadata; receives split spans and escaped HTML.
 * @param styles Borrowed exact-source index from lab_pres_binding_styles().
 * @return True on success or absent metadata; false on allocation failure.
 * A bounded linear merge retains original text and lexical kinds. No algebra is interpreted.
 */
bool lab_pres_binding_markup(json_t *entry, const json_t *styles);

/**
 * @brief Format one unsigned numeric token for display without changing its digits.
 * @param source Borrowed complete numeric token; other text is returned unchanged.
 * @return Owned Unicode decimal or power-of-ten text, or NULL on allocation failure.
 */
string_t *lab_pres_number_literal(const string_t *source);

/**
 * @brief Format numeric tokens in display text, retaining identifiers, comments and quoted strings.
 * @param source Borrowed exact text; never modified or evaluated.
 * @return Owned display text, or NULL on allocation failure or excessive expansion.
 */
string_t *lab_pres_display_numbers(const string_t *source);

/**
 * @brief Classify bounded Function source into exact lexical text spans.
 * @param source Borrowed source, including incomplete or malformed programmes.
 * @return Owned metadata released with json_free, or NULL on invalid input/allocation failure.
 * @details Sources over 64 KiB or 1024 lexical spans are returned unhighlighted
 * with their exact source and empty spans, without HTML. Embedded NUL is invalid. No algebra is changed.
 */
json_t *lab_pres_function_syntax(const string_t *source);

/**
 * @brief Recognise standalone matrix section headings in native result text.
 * @param source Borrowed exact result text, unchanged by classification.
 * @return Owned source/spans metadata, or NULL on invalid input/allocation failure.
 * @details Heading spans retain original text and carry lowercase display text.
 * Sources exceeding 64 KiB or 1024 spans fall back to an empty span array.
 */
json_t *lab_pres_matrix_headings(const string_t *source);

#endif
