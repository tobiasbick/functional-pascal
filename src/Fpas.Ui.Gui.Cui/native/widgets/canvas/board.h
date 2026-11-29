// [Documentation](../../../../../docs/ui/gui/canvas-and-bars/board.md)
#ifndef FPAS_CUI_BOARD_H
#define FPAS_CUI_BOARD_H

/* Item presentation; colors use the chart palette encoding (0 unset, -1 RGBA, < -1 a theme token). */
typedef struct {
    int tone, fill_palette, border_palette;
    uint32_t fill_rgba, border_rgba;
    float border_width, radius, pad, min_width, min_height;
    int flags;                 /* 1 fixed size, 2 locked */
} fpas_board_item;

/* Line presentation. label is shown read-only unless editable is nonzero. */
typedef struct {
    int path, dash, start_cap, end_cap, tone, color_palette, editable;
    uint32_t color_rgba;
    float width;
    int max_label_utf8_bytes;
    const char *label;
} fpas_board_link;

/** Begins a board with a copy of view. flags: 1 enabled, 2 hide grid, 4 minimap, 8 dragging selects,
 * 16 read-only, 32 no connection handles. *handle receives the view for the matching end.
 * Returns nonzero when the board was built; then read the events and pair with fpas_cui_board_end. */
CUI_API int fpas_cui_board_begin(cui_ctx *ui, const char *id, cui_node_view view,
    int width_kind, float width, int height_kind, float height, float min_zoom, float max_zoom,
    float snap, int flags, void **handle);
/** Ends the board and copies its view to *result. */
CUI_API void fpas_cui_board_end(cui_ctx *ui, void *handle, cui_node_view *result);
/** Reads one event right after begin. kind: 0 item deleted, 1 line removed, 2 label kept, 3 line
 * created, 4 line dropped on the canvas, 5 activated. first and second receive the item or line ids,
 * x and y canvas points. For a kept label, *text receives the label (frame-owned). */
CUI_API int fpas_cui_board_event(cui_ctx *ui, int kind, int *first, int *second, float *x, float *y,
    const char **text);
/** Begins an item at rect (x, y, width, height), moved and resized in place. Returns nonzero when
 * the item is in view: build its content then and call fpas_cui_board_item_end. */
CUI_API int fpas_cui_board_item_begin(cui_ctx *ui, int item, float *rect, const fpas_board_item *options);
CUI_API void fpas_cui_board_item_end(cui_ctx *ui);
/** Inside a board: whether the item is selected. */
CUI_API int fpas_cui_board_selected(cui_ctx *ui, int item);
/** Draws a line between two items. Returns nonzero while it is selected. An editable label keeps
 * the user's edit until the model's label changes. */
CUI_API int fpas_cui_board_link(cui_ctx *ui, int link, int from, int to, const fpas_board_link *options);
/** Asks for board id's context menu after its end. Returns nonzero while it is open, with what it
 * is for in item, line, x and y; popup and anchor receive the menu's popup ID and the board root. */
CUI_API int fpas_cui_board_menu_begin(cui_ctx *ui, const char *id, int enabled, int *item, int *line,
    float *x, float *y, unsigned int *popup, int *anchor);
/** Draws the open menu's rows and ends it, as fpas_cui_tree_table_menu_end does. */
CUI_API int fpas_cui_board_menu_end(cui_ctx *ui, unsigned int popup, int anchor, int visible,
    const char *const *keys, const char *const *labels, const char *const *icons,
    const char *const *shortcuts, const fpas_cui_menu_row *rows, int count, int *nodes,
    int *open, int *highlighted, unsigned int *owner);

#endif
