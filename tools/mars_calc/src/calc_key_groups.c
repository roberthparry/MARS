/**
 * @file calc_key_groups.c
 * @brief Connected calculator key families within the native responsive grid.
 *
 * RPN stack controls use one fixed six-key row. Exponential and root families use a bounded set of connected
 * two/three-cell patterns, selecting the nearest placement to the permanent function. The square-root key
 * touches both root shortcuts; the exponential touches its base-ten counterpart. Placement visits at most
 * 108 cells and eight patterns on a layout transition, without heap allocation or function-name searches.
 */
#include <limits.h>
#include <stdint.h>

#define MARS_CALC_INTERNAL_ACCESS
#include "calc_key_groups_internal.h"

typedef struct {
    unsigned column, row;
} calc_group_cell_t;

static void calc_group_position(GtkGrid *grid, GtkWidget *button, unsigned column, unsigned row)
{
    GtkLayoutManager *layout = gtk_widget_get_layout_manager(GTK_WIDGET(grid));
    GtkGridLayoutChild *cell = GTK_GRID_LAYOUT_CHILD(gtk_layout_manager_get_layout_child(layout, button));
    gtk_grid_layout_child_set_column(cell, (int)column);
    gtk_grid_layout_child_set_row(cell, (int)row);
}

/* Capture each role directly from the original grid, independently of mode-specific labels. */
void calc_key_groups_init(GtkGrid *grid, GtkWidget *stack_inspect, calc_key_groups_t *groups)
{
    static const struct { int column, row; } stack_cells[] = {
        [0] = {0, 0},
        [1] = {1, 0},
        [2] = {3, 2},
        [3] = {4, 2},
        [4] = {4, 1},
        [5] = {5, 1},
    };
    for (unsigned i = 0; i < G_N_ELEMENTS(stack_cells); ++i)
        groups->stack[i] = gtk_grid_get_child_at(grid, stack_cells[i].column, stack_cells[i].row);
    groups->stack[4] = stack_inspect;
    groups->memory[0] = gtk_grid_get_child_at(grid, 2, 0);
    groups->memory[1] = gtk_grid_get_child_at(grid, 3, 0);
    groups->clear = gtk_grid_get_child_at(grid, 4, 0);
    groups->copy = gtk_grid_get_child_at(grid, 5, 0);
    groups->square_root = gtk_grid_get_child_at(grid, 5, 3);
    groups->exponential = gtk_grid_get_child_at(grid, 0, 5);
}

/* Keep RPN's stack operations contiguous without changing their callbacks or the numeric keypad. */
void calc_key_groups_stack(GtkGrid *grid, const calc_key_groups_t *groups, calc_keypad_plan_t plan, bool rpn)
{
    if (!rpn)
        return;
    for (unsigned i = 0; i < G_N_ELEMENTS(groups->stack); ++i)
        calc_group_position(grid, groups->stack[i], plan.left_columns + i, 0);
    for (unsigned i = 0; i < G_N_ELEMENTS(groups->memory); ++i)
        calc_group_position(grid, groups->memory[i], plan.left_columns + 4 + i, plan.top_rows + 1);
    calc_group_position(grid, groups->clear, plan.left_columns + 3, plan.top_rows + 2);
    calc_group_position(grid, groups->copy, plan.left_columns + 4, plan.top_rows + 2);
}

static unsigned calc_group_distance(unsigned column, unsigned row, int anchor_column, int anchor_row)
{
    return (unsigned)ABS((int)column - anchor_column) * CALC_KEYPAD_COMFORT_WIDTH +
           (unsigned)ABS((int)row - anchor_row) * CALC_KEYPAD_COMFORT_HEIGHT;
}

static bool calc_group_find(const bool available[CALC_KEYPAD_ROWS + 4][CALC_KEYPAD_COLUMNS + 3],
                            const bool occupied[CALC_KEYPAD_ROWS + 4][CALC_KEYPAD_COLUMNS + 3],
                            unsigned columns, unsigned rows, unsigned count, int anchor_column, int anchor_row,
                            calc_group_cell_t result[3])
{
    static const struct { unsigned count; uint8_t column[3], row[3]; } patterns[] = {
        [0] = {2, {0, 1, 0}, {0, 0, 0}},
        [1] = {2, {0, 0, 0}, {0, 1, 0}},
        [2] = {3, {0, 1, 2}, {0, 0, 0}},
        [3] = {3, {0, 0, 0}, {0, 1, 2}},
        [4] = {3, {0, 1, 0}, {0, 0, 1}},
        [5] = {3, {0, 1, 1}, {0, 0, 1}},
        [6] = {3, {0, 0, 1}, {0, 1, 1}},
        [7] = {3, {1, 0, 1}, {0, 1, 1}},
    };
    unsigned best = UINT_MAX;
    for (unsigned row = 0; row < rows; ++row) {
        for (unsigned column = 0; column < columns; ++column) {
            for (unsigned p = 0; p < G_N_ELEMENTS(patterns); ++p) {
                if (patterns[p].count != count)
                    continue;
                calc_group_cell_t cells[3];
                unsigned total = 0;
                bool fits = true;
                for (unsigned i = 0; i < count; ++i) {
                    unsigned x = column + patterns[p].column[i], y = row + patterns[p].row[i];
                    if (x >= columns || y >= rows || !available[y][x] || occupied[y][x]) {
                        fits = false;
                        break;
                    }
                    cells[i] = (calc_group_cell_t){x, y};
                    total += calc_group_distance(x, y, anchor_column, anchor_row);
                }
                if (!fits)
                    continue;
                for (unsigned anchor = 0; anchor < count; ++anchor) {
                    bool adjacent = true;
                    for (unsigned i = 0; i < count; ++i)
                        if (i != anchor)
                            adjacent = adjacent && ABS((int)cells[i].column - (int)cells[anchor].column) +
                                                   ABS((int)cells[i].row - (int)cells[anchor].row) == 1;
                    unsigned score = calc_group_distance(cells[anchor].column, cells[anchor].row,
                                                         anchor_column, anchor_row) * 100 + total;
                    if (!adjacent || score >= best)
                        continue;
                    best = score;
                    result[0] = cells[anchor];
                    unsigned at = 1;
                    for (unsigned i = 0; i < count; ++i)
                        if (i != anchor)
                            result[at++] = cells[i];
                }
            }
        }
    }
    return best != UINT_MAX;
}

static void calc_group_apply(GtkGrid *grid, GtkWidget *const buttons[], unsigned count,
                             const calc_group_cell_t cells[3],
                             bool occupied[CALC_KEYPAD_ROWS + 4][CALC_KEYPAD_COLUMNS + 3])
{
    for (unsigned i = 0; i < count; ++i) {
        calc_group_position(grid, buttons[i], cells[i].column, cells[i].row);
        occupied[cells[i].row][cells[i].column] = true;
    }
}

/* Preserve the original anchors where adjacency permits, otherwise move the family together. */
void calc_key_groups_functions(GtkGrid *grid, const calc_key_groups_t *groups, GtkWidget *const shortcuts[],
                               const bool available[CALC_KEYPAD_ROWS + 4][CALC_KEYPAD_COLUMNS + 3],
                               bool occupied[CALC_KEYPAD_ROWS + 4][CALC_KEYPAD_COLUMNS + 3],
                               unsigned columns, unsigned rows)
{
    calc_group_cell_t cells[3];
    int column, row;
    gtk_grid_query_child(grid, groups->exponential, &column, &row, NULL, NULL);
    bool found = calc_group_find(available, occupied, columns, rows, 2, column, row, cells);
    g_assert(found);
    GtkWidget *exponentials[] = {groups->exponential, shortcuts[0]};
    calc_group_apply(grid, exponentials, G_N_ELEMENTS(exponentials), cells, occupied);
    gtk_grid_query_child(grid, groups->square_root, &column, &row, NULL, NULL);
    found = calc_group_find(available, occupied, columns, rows, 3, column, row, cells);
    g_assert(found);
    GtkWidget *roots[] = {groups->square_root, shortcuts[1], shortcuts[2]};
    calc_group_apply(grid, roots, G_N_ELEMENTS(roots), cells, occupied);
}
