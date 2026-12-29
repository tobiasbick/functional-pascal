// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

#ifndef FPAS_WEB_ACTIONS_H
#define FPAS_WEB_ACTIONS_H

_Static_assert(sizeof(cui_reaction) == 12 && offsetof(cui_reaction, active) == 8, "reaction layout");
_Static_assert(sizeof(cui_swipe_action) == 12 && offsetof(cui_swipe_action, label) == 4, "swipe layout");
_Static_assert(sizeof(cui_speed_action) == 8 && offsetof(cui_speed_dial_opts, tooltip) == 12, "speed dial");
_Static_assert(offsetof(cui_popup, open) == 32, "popup state");

// Read the armed state for the just-submitted confirmation button.
int web_confirm_armed(cui_ctx *ui, cui_id id) {
    cui__confirm_state *s = cui_state(ui, id ^ 0xC0F1u, sizeof *s);
    return s && s->armed;
}

// Return just the number of submitted strokes. Keep all coordinates in CUI.
int web_strokes(cui_ctx *ui, const char *key) {
    int count = 0;
    cui_signature_points(ui, key, NULL, NULL, &count);
    return count;
}

// Move the same two adjacent items seen by the reader. A pointer drag or
// a simultaneous change of order takes precedence over a stale request.
void web_reorder(cui_ctx *ui, cui_id id, int from, int to, int item, int neighbor) {
    struct cui_reorder_build *b = ui->building.reorder;
    if (!b || b->id != id || !b->order || b->changed || b->st->pending || b->st->from >= 0 ||
        from < 0 || from >= b->count || to < 0 || to >= b->count || (from-to != 1 && to-from != 1) ||
        b->order[from] != item || b->order[to] != neighbor || cui_is_disabled(ui) || cui__keys_covered(ui)) return;
    b->order[from] = neighbor;
    b->order[to] = item;
    b->changed = true;
}

#endif
