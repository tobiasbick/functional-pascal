// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

#ifndef FPAS_WEB_DETAILS_H
#define FPAS_WEB_DETAILS_H

_Static_assert(sizeof(cui_toc_item) == 12 && offsetof(cui_toc_item, level) == 8, "toc entry");
_Static_assert(sizeof(cui_check_step) == 16 && offsetof(cui_check_step, done) == 12, "checklist row");
_Static_assert(offsetof(cui_split_opts, vertical) == 4, "split orientation");

// Return the CUI ID of the selected JSON row for the document id, or zero.
cui_id web_json_selected(cui_ctx *ui, cui_id id) {
    cui__json_sel *sel = cui_state(ui, id ^ CUI__JSON_SEL, sizeof *sel);
    if (!sel || !sel->has || sel->node <= 0) return 0;
    int index = sel->node - 1;
    return cui__hash(&index, sizeof index, id);
}

// Read the indent, disclosure and expansion of a row built by cui__json_rows.
// Match the actual chevron, independent of punctuation inside a JSON string.
int web_json_row(cui_ctx *ui, int index, cui_id id) {
    if (index < 0 || index >= ui->node_count) return 0;
    const cui_node *n = &ui->nodes[index];
    if (!id || id != n->id || n->first < 0 || n->first >= ui->node_count) return 0;
    const cui_node *first = &ui->nodes[n->first];
    int flags = 0;
    if (first->paint == cui__paint_rot_icon && first->paint_data) {
        const cui__rot_icon *icon = first->paint_data;
        flags = icon->angle == 0 ? 3 : 1;
    }
    int depth = (int)cui__clampf((n->pad[3] - 8) / 16, 0, 4096);
    return 4 * (depth + 1) + flags;
}

// Return the minimum or maximum accessible ratio while the split is open.
// Use the same one-point handle and scaled pane minima as cui_split_begin.
float web_split_limit(cui_ctx *ui, const cui_split_opts *opts, int upper) {
    struct cui_split_build *b = ui->building.split;
    if (!b || !opts) return upper ? 1 : 0;
    cui_rect rect = cui__prev_rect(ui, b->id);
    cui_size extent = b->vertical ? opts->height : opts->width;
    float total = extent.kind == CUI_SIZE_FIXED ? extent.value : b->vertical ? rect.h : rect.w;
    if (total <= 1) return upper ? 1 : 0;
    return cui__clampf(upper ? 1 - b->min2 / (total - 1) : b->min1 / (total - 1), 0.02f, 0.98f);
}

// A keyboard-opened hover card stays open while the reader moves into it.
// CUI continues to handle Escape, outside clicks and ordinary mouse hover.
static cui_id web_pinned_card;

// Toggle a submitted hover popup id from its accessible control in ui.
void web_toggle_card(cui_ctx *ui, cui_id id) {
    cui_popup *p = cui__popup_get(ui, id, true);
    if (!p || cui_is_disabled(ui)) return;
    if (p->open) {
        cui__popup_set(ui, id, false);
        web_pinned_card = 0;
    } else if (!cui__keys_covered(ui)) {
        cui__popup_set(ui, id, true);
        p->at_mouse = false;
        web_pinned_card = id;
    }
    cui_request_redraw(ui);
}

// Before submission of key, let F1 toggle the card of the focused anchor.
// Refresh only the pointer-leave grace period of an explicitly opened card.
void web_prepare_card(cui_ctx *ui, const char *key) {
    cui_id id = cui_make_id(ui, key) ^ 0x4C4Du;
    if (ui->last_id && ui->focus == ui->last_id && !cui_is_disabled(ui) &&
        cui_key_pressed(ui, CUI_KEY_F1) && (web_pinned_card == id || !cui__keys_covered(ui))) {
        ui->kpressed[CUI_KEY_F1] = 0;
        web_toggle_card(ui, id);
    }
    if (web_pinned_card != id) return;
    cui_popup *p = cui__popup_get(ui, id, false);
    if (p && p->open) {
        cui__hc_state *st = cui_state(ui, id ^ 1u, sizeof *st);
        if (st) st->since = ui->time;
    } else web_pinned_card = 0;
}

#endif
