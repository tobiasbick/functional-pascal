// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

#ifndef FPAS_WEB_GRID_H
#define FPAS_WEB_GRID_H

// Return the hidden column mask in the current grid of ui.
uint32_t web_grid_hidden(cui_ctx *ui) {
    const struct cui_grid_build *b = ui->building.grid;
    uint32_t mask = 0;
    if (b) for (int i = 0; i < b->ncols && i < 32; ++i)
        if (b->hidden[i]) mask |= 1u << i;
    return mask;
}

// Return the number of logical rows, including collapsed-tree filtering, in ui.
int web_grid_count(cui_ctx *ui) {
    const struct cui_grid_build *b = ui->building.grid;
    return b ? b->nrows : 0;
}

// Return the submitted row index in ui, or -1 outside a row.
int web_grid_row(cui_ctx *ui) {
    const struct cui_grid_build *b = ui->building.grid;
    return b && b->in_row ? b->row : -1;
}

// Return the row with the keyboard cursor in ui, or -1 if there is none.
int web_grid_cursor(cui_ctx *ui) {
    const struct cui_grid_build *b = ui->building.grid;
    return b ? b->st->cursor : -1;
}

// Match the focus ID used by cui_data_grid_edit for the current edit.
static cui_id web_editor_id(const struct cui_grid_build *b) {
    uint32_t key[] = { (uint32_t)b->st->edit_row, (uint32_t)b->st->edit_col, 0xED17u };
    return cui__hash(key, sizeof key, b->id) ^ 0xF1Du;
}

// Return the input ID if the cell in ui is being edited, or zero otherwise.
cui_id web_grid_editor(cui_ctx *ui) {
    const struct cui_grid_build *b = ui->building.grid;
    if (!b || !b->in_row || b->col <= 0 ||
        b->st->edit_row != b->row || b->st->edit_col != b->col - 1) return 0;
    return web_editor_id(b);
}

// Retire an editor whose cell left the submitted rows or changed identity in ui.
// No draft pointer survives a call. FPAS owns and sweeps the row buffers.
void web_grid_cancel(cui_ctx *ui) {
    struct cui_grid_build *b = ui->building.grid;
    if (!b || b->st->edit_row < 0) return;
    cui_id id = web_editor_id(b);
    if (ui->focus == id) ui->focus = b->id;
    if (ui->tf_select_all == id) ui->tf_select_all = 0;
    b->st->edit_row = b->st->edit_col = -1;
}

// Submit buf of cap bytes for path in ui. Only the matching live editor keeps
// its draft. Use the model value after reordering, clipping or recycling a row.
// Return the normal CUI commit flag.
bool cui_web_grid_edit(cui_ctx *ui, char *buf, size_t cap, const char *path, const char *value) {
    const struct cui_grid_build *b = ui->building.grid;
    if (!b || !b->in_row || b->col <= 0 || b->col > b->ncols || !path ||
        !buf || !value || !cap || cap > sizeof b->st->backup) return false;
    bool hidden = b->hidden[b->col - 1];
    if (web_grid_editor(ui) && (hidden || cui_is_disabled(ui))) web_grid_cancel(ui);
    if (!web_grid_editor(ui)) {
        size_t length = strlen(value);
        if (length >= cap) return false;
        memcpy(buf, value, length + 1);
    }
    if (hidden) return false;
    return cui_data_grid_edit(ui, buf, cap);
}

// Reveal the keyboard cursor below the sticky header. The virtual layout
// submits extra rows on each side so Tab can reach the next viewport.
void web_grid_reveal(cui_ctx *ui, int col) {
    const struct cui_grid_build *b = ui->building.grid;
    if (!b || col < 0 || col >= b->ncols || b->hidden[col] ||
        b->st->cursor < b->first || b->st->cursor >= b->last) return;
    cui_scroll_state *ss = cui_state(ui, b->sid, sizeof *ss);
    if (!ss || ss->view_h <= CUI__GRID_HEAD || ss->view_w <= 0) return;
    float top = b->st->cursor * b->row_h;
    float left = b->checks ? CUI__GRID_CHECK : 0;
    for (int k = 0; k < col; ++k)
        if (!b->hidden[k]) left += b->st->widths[k];
    float right = left + b->st->widths[col];
    float bottom = top + b->row_h + CUI__GRID_HEAD;
    float x = CUI_MAX(0, CUI_MIN(left, CUI_MAX(ss->tx, right - ss->view_w)));
    float y = CUI_MAX(0, CUI_MIN(top, CUI_MAX(ss->ty, bottom - ss->view_h)));
    if (ss->ty != y || ss->tx != x) {
        ss->ty = y;
        ss->tx = x;
        cui_request_redraw(ui);
    }
}

// Give this cell the same Enter action as a physical key in the focused grid.
// Pass the current buf, cap, path and value through to the CUI editor in ui.
// Return its commit flag. Never leave a synthetic key for another control.
bool web_grid_open(cui_ctx *ui, char *buf, size_t cap, const char *path, const char *value) {
    struct cui_grid_build *b = ui->building.grid;
    if (!b || !b->in_row || b->col <= 0 || b->col > b->ncols || b->hidden[b->col - 1] ||
        b->st->edit_row >= 0 || cui_is_disabled(ui) || cui__keys_covered(ui))
        return cui_web_grid_edit(ui, buf, cap, path, value);
    ui->focus = b->id;
    b->focused = true;
    b->st->cursor = b->row;
    web_grid_reveal(ui, b->col - 1);
    bool previous = ui->kpressed[CUI_KEY_ENTER];
    ui->kpressed[CUI_KEY_ENTER] = true;
    bool result = cui_web_grid_edit(ui, buf, cap, path, value);
    ui->kpressed[CUI_KEY_ENTER] = previous;
    return result;
}

// Return the filter search field ID in the scope of key in ui.
cui_id web_filter_search(cui_ctx *ui, const char *key) {
    cui_push_id(ui, key);
    cui_id id = cui_make_id(ui, "#search");
    cui_pop_id(ui);
    return id;
}

// Report selection, child and expansion bits for the submitted tree row in ui.
// Action 1 toggles the branch. Action 2 activates the node through the CUI event.
int web_tree_row(cui_ctx *ui, int action) {
    cui__tt_build *b = cui__tt_current(ui);
    if (!b || b->cur < 0 || b->cur >= b->nrows) return 0;
    int n = b->rows[b->cur].node;
    if (!cui__tt_ok(b, n)) return 0;
    bool branch = cui__tt_has_kids(b, n);
    if (action && !cui_is_disabled(ui) && !cui__keys_covered(ui)) {
        ui->focus = b->id;
        b->st->cursor = n;
        b->vcursor = b->cur;
        if (action == 1 && branch) {
            if (b->nodes[n].flags & CUI_TREE_OPEN) cui__tt_collapse(ui, b, n);
            else cui__tt_expand(ui, b, n);
        } else if (action == 2) b->ev.activated = n;
    }
    return (b->sel[b->cur] ? 1 : 0) | (branch ? 2 : 0) |
           ((b->nodes[n].flags & CUI_TREE_OPEN) ? 4 : 0) | (b->cur == b->vcursor ? 8 : 0);
}

#endif
