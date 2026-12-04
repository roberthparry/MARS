/**
 * @file calc_stack_grid_internal.h
 * @brief Private native register-grid rendering for the calculator display.
 *
 * The display requests a replacement grid from a committed controller snapshot. Row headers identify
 * registers and native formatting supplies separate complex component lines. This helper never evaluates
 * entries or changes the numerical stack; callers normally use the owning display interface.
 */
#if !defined(MARS_CALC_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_CALC_INTERNAL_ACCESS immediately before including calc_stack_grid_internal.h"
#endif
#ifndef MARS_CALC_STACK_GRID_INTERNAL_H
#define MARS_CALC_STACK_GRID_INTERNAL_H

#include <gtk/gtk.h>

#include "calc_engine.h"

/**
 * @brief Build the committed register grid, with X last and older registers above it.
 * @param calculator Borrowed controller, accessed exclusively on the GTK main thread while formatting.
 * @param presentation Fraction presentation may apply to X; percentage and DMS affect only the separate Ans row.
 * All registers retain their decimal components for percentage and DMS presentations.
 * @return Floating GtkGrid widget to parent, or NULL for invalid input or formatting/allocation failure.
 * Always contains at least T, Z, Y and X, with blank values for unused registers. Complex values occupy two
 * lines; real values occupy one. An italic i follows each imaginary component. A fixed right-hand marker
 * appears only while that inline unit is beyond the viewport. The display's shared bottom scrollbar moves
 * values and its answer together, leaving register headers fixed. No operands change.
 */
GtkWidget *calc_stack_grid_new(const calc_t *calculator, calc_presentation_t presentation);

/** @brief Direct indices of the register grid's three synchronised columns. */
typedef enum {
    CALC_STACK_HEADERS, /**< Register names, centred alongside their component lines. */
    CALC_STACK_VALUES, /**< Native value text, with two lines for a complex value. */
    CALC_STACK_UNITS /**< Imaginary-unit markers aligned with the second component line. */
} calc_stack_column_t;

/**
 * @brief Borrow one column for owning-display integration and authorised GUI checks.
 * @param grid Borrowed widget returned by calc_stack_grid_new(); NULL is accepted.
 * @param column One of the three declared column indices.
 * @return Borrowed GtkGrid, or NULL for an invalid argument; valid until the snapshot is replaced or destroyed.
 * Each visual register occupies the same row index in all three columns. No ownership is transferred.
 */
GtkGrid *calc_stack_grid_column(GtkWidget *grid, calc_stack_column_t column);

/**
 * @brief Borrow the shared value-column horizontal adjustment for the display's single scrollbar.
 * @param grid Borrowed register snapshot; NULL is accepted.
 * @return Borrowed adjustment, or NULL for an invalid grid; valid while the grid exists. Do not unref it.
 * Call only on the GTK main thread; a scrollbar takes its own reference when this adjustment is installed.
 */
GtkAdjustment *calc_stack_grid_horizontal(GtkWidget *grid);

#endif
