/**
 * @file format_bridge.h
 * @brief Controlled formatting and precision isolation for the optional archived numerical oracle.
 *
 * The archived implementation passes exact rational words to the active mask renderer. Its arithmetic
 * precision remains independent of the renderer's native Number policy. Only the reference bridge
 * implements these namespaced functions; installed libraries never include or link this interface.
 */
#ifndef MARS_NUMBER_REFERENCE_FORMAT_BRIDGE_H
#define MARS_NUMBER_REFERENCE_FORMAT_BRIDGE_H
#if !defined(MARS_NUMBER_REFERENCE_FORMAT_INTERNAL_ACCESS)
#error "Define MARS_NUMBER_REFERENCE_FORMAT_INTERNAL_ACCESS immediately before this header"
#endif

#include <gmp.h>
#include <stddef.h>

#include "format-t.h"

/**
 * @brief Render an archived exact ratio through the active native mask adapter.
 * @param options Borrowed validated mask options, unchanged and never retained.
 * @param value Borrowed initialised canonical ratio, unchanged and never retained.
 * @param[out] error Optional failure description, assigned by the renderer when output fails.
 * @return Independently owned string, released with string_free(), or NULL on allocation or mask
 * failure. Temporary reference-word buffers are released on every return. Sources, arithmetic
 * defaults and renderer precision are unchanged; independent immutable calls are reentrant.
 */
string_t *legacy_fmt_mask_rational(const fmt_options_t *options, mpq_srcptr value, fmt_error_t *error);

/**
 * @brief Isolate an archived arithmetic-precision notification from the native renderer.
 * @param bits Archived significant-bit budget; accepted by value without retaining storage.
 * @return No value. This notification deliberately leaves native precision unchanged. The archived
 * arithmetic setter maintains its own budget before calling it. Allocates nothing, cannot fail,
 * changes no state and permits concurrent calls.
 */
void legacy_fmt_precision_set_bits(size_t bits);

#endif
