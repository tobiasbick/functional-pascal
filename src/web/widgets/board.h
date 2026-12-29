// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

#ifndef FPAS_WEB_BOARD_H
#define FPAS_WEB_BOARD_H

// Return the selection of the graph node whose children are being drawn.
bool web_node_selected(cui_ctx *ui) {
    const cui__ne_build *b = cui__ne_cur(ui);
    return b && b->node_selected;
}

static cui__bd_build *web_board(cui_ctx *ui) {
    cui__bd_build *b = cui__bd_cur(ui);
    return b && !b->disabled && !b->read_only && !cui__keys_covered(ui) ? b : NULL;
}

// Request deletion of the submitted item or line with id. CUI resolves this
// against the whole board, including locks and attached lines, at board_end.
void web_board_delete(cui_ctx *ui, int id, bool line) {
    cui__bd_build *b = web_board(ui);
    if (!b) return;
    cui__bd_state *s = b->st;
    const cui__bd_set *cur = &s->set[s->cur];
    if (line) {
        bool found = false;
        for (int i = 0; i < cur->link_n; ++i) if (cur->links[i].id == id) found = true;
        if (!found) return;
        s->sel.n = 0;
        s->link_selected = true;
        s->sel_link = id;
    } else {
        if (!cui__bd_find(cur->items, cur->item_n, id) || cui__nc_has(&cur->locked, id)) return;
        cui__bd_select_only(ui, s, id);
    }
    s->del_request = true;
    cui_request_redraw(ui);
}

// Add a link proposal only if both endpoints still belong to the current
// board in ui. The regular event reader returns the proposal to the app.
void web_board_connect(cui_ctx *ui, int from, int to) {
    cui__bd_build *b = web_board(ui);
    if (!b || !b->connect || from == to) return;
    cui__bd_state *s = b->st;
    const cui__bd_set *cur = &s->set[s->cur];
    if (!cui__bd_find(cur->items, cur->item_n, from) ||
        !cui__bd_find(cur->items, cur->item_n, to)) return;
    cui__nc_push(ui, &s->ev_new, from);
    cui__nc_push(ui, &s->ev_new, to);
}

// Propose a new card in the center of the visible board in ui.
void web_board_create(cui_ctx *ui) {
    cui__bd_build *b = web_board(ui);
    if (!b || !b->v.has_rect || !(b->v.z > 0)) return;
    float x = (b->v.r.x + b->v.r.w * 0.5f - b->v.ox) / b->v.z;
    float y = (b->v.r.y + b->v.r.h * 0.5f - b->v.oy) / b->v.z;
    cui__bd_push_spot(ui, &b->st->ev_act, -1, x, y);
}

_Static_assert(offsetof(cui_canvas_controls_opts, toggles) == 28, "canvas controls");
_Static_assert(offsetof(cui_text_format, align) == 16, "text format");
_Static_assert(offsetof(cui_board_link_opts, label_edit) == 24, "board link");

#endif
