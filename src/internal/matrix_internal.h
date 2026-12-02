/**
 * @file matrix_internal.h
 * @brief Controlled cross-module matrix input adapter.
 *
 * Native mathematical input dispatch and result presentation use these declarations to render matrix literals
 * and preserve structural constant/variable binding annotations.
 * Matrix retains dimensions, storage, binding and element interpretation;
 * TeX supplies typesetting. Define MARS_SHARED_MATRIX_INTERNAL_ACCESS immediately before including this header.
 * Applications use matrix-t.h and request MAT_STRING_LATEX without managing a rendering context.
 */
#ifndef MARS_SHARED_MATRIX_INTERNAL_H
#define MARS_SHARED_MATRIX_INTERNAL_H
#if !defined(MARS_SHARED_MATRIX_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_SHARED_MATRIX_INTERNAL_ACCESS."
#endif

#include "string-t.h"
#include "TeX-t.h"
#include "matrix-t.h"

/** @brief Borrowed binding prefixes defined by the shared expression presentation interface. */
typedef struct _expr_text_colours_t expr_text_colours_t;

/**
 * @brief Render a matrix with native semantic binding prefixes for Expression and Function presentations.
 * @param matrix Borrowed matrix; its algebra, bindings and stored values are not changed.
 * @param style Native matrix presentation; other styles ignore binding prefixes.
 * @param colours Borrowed optional constant, variable and restore prefixes; retained only during this call.
 * @return Owned text released with string_free(), or NULL on allocation failure. A NULL matrix renders as (null).
 * Uses the same threading and lifetime rules as mat_to_text(); NULL prefixes retain ordinary output.
 */
string_t *mat_to_text_coloured(const matrix_t *matrix, mat_string_style_t style, const expr_text_colours_t *colours);

/**
 * @brief Recognise native matrix input and render its unevaluated mathematical structure.
 * @param text Borrowed input containing a literal, optional power or supported scalar product.
 * @param bindings Borrowed outer binding declarations, or NULL when absent.
 * @param recognised Required caller-owned flag, initialised to false before the call.
 * It becomes true when this adapter claims the input, including recognised input which fails to render.
 * @return Owned notation released with TeX_free, or NULL for unrecognised input, invalid input or failure.
 * @note A false recognised flag permits another native parser to try the input. No input is modified or retained.
 */
TeX_t *mat_notation_input(const string_t *text, const string_t *bindings, bool *recognised);

#endif
