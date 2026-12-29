// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

#ifndef FPAS_WEB_DESKTOP_H
#define FPAS_WEB_DESKTOP_H

_Static_assert(sizeof(cui_timeline_track) == 40 && sizeof(cui_timeline_clip) == 20, "timeline layout");
_Static_assert(offsetof(cui_timeline_editor_opts, current_track) == 32, "timeline selection");
_Static_assert(sizeof(cui_curve_key) == 28 && offsetof(cui_curve_opts, selected) == 48, "curve layout");
_Static_assert(sizeof(cui_gradient_stop) == 8 && offsetof(cui_gradient_opts, selected) == 16, "gradient layout");
_Static_assert(sizeof(cui_flame_span) == 32 && sizeof(cui_trace_span) == 40, "span layout");
_Static_assert(sizeof(cui_doc_tab) == 16 && sizeof(cui_doc_tabs_result) == 16, "document layout");

// Select index in row of tracks. The kind is a key (0), clip (1) or
// insertion at time (2). Use CUI's frame snapping and selection rules.
void web_timeline_pick(cui_timeline_track *tracks, int count, int row, int kind, int index, float time,
                       const cui_timeline_editor_opts *opts, cui_timeline_editor_result *result) {
    if (!tracks || row < 0 || row >= count || (size_t)count > SIZE_MAX / sizeof(*tracks) ||
        !opts || !opts->current_track || !opts->current_key || !result) return;
    cui_timeline_track *track = &tracks[row];
    if (track->locked || kind < 0 || kind > 2) return;
    if (kind == 2) {
        if (!(opts->fps > 0) || !isfinite(time) || !track->keys || track->key_capacity <= 0 ||
            (size_t)track->key_capacity > SIZE_MAX / sizeof(*track->keys)) return;
        if (!opts->free_drag) time = cui__tl_snap(time, opts->fps);
        bool existed = false;
        index = cui__tl_add(track, cui__clampf(time, opts->start, opts->end), &existed);
        if (index >= 0 && !existed) {
            result->added_track = row;
            result->added_key = index;
            result->changed = true;
        }
    }
    int size = kind == 1 ? cui__tl_clips_n(track) : cui__tl_keys_n(track);
    if (index < 0 || index >= size) return;
    cui__tl_clear(tracks, count);
    if (kind == 1) track->clips[index].selected = true;
    else if (track->key_selected) track->key_selected[index] = true;
    result->current_track = *opts->current_track = row;
    result->current_key = *opts->current_key = kind == 1 ? -1 : index;
    result->selection_changed = true;
}

// Insert a key at x in the given sorted array, sampling the same curve as
// the canvas. Return its index, or -1 if the storage or point is invalid.
int web_curve_insert(cui_curve_key *keys, int count, int capacity, float x, const cui_curve_opts *opts) {
    if (!keys || !opts || count < 0 || count >= capacity || (size_t)capacity > SIZE_MAX / sizeof(*keys) ||
        !(opts->x_min <= x && x <= opts->x_max)) return -1;
    float y = count ? cui_curve_eval(keys, count, x) : opts->y_min;
    if (!isfinite(y)) return -1;
    int i = 0;
    while (i < count && keys[i].x <= x) i++;
    cui_curve_key key = { .x = x, .y = cui__clampf(y, opts->y_min, opts->y_max),
        .mode = i && !cui__cv_bezier_mode(keys[i-1].mode) ? keys[i-1].mode : CUI_CURVE_SMOOTH };
    if (i < count) memmove(keys+i+1, keys+i, (size_t)(count-i) * sizeof(*keys));
    keys[i] = key;
    return i;
}

// Insert a gradient stop at x in a sorted array without changing the
// sampled color. Return its index or -1 if the insertion is invalid.
int web_gradient_insert(cui_gradient_stop *stops, int count, int capacity, float x) {
    if (!stops || count < 2 || count >= capacity || (size_t)capacity > SIZE_MAX / sizeof(*stops) ||
        !(x >= 0 && x <= 1)) return -1;
    cui_gradient_stop stop = { .pos = x, .color = cui_gradient_eval(stops, count, x) };
    int i = 0;
    while (i < count && stops[i].pos <= x) i++;
    if (i < count) memmove(stops+i+1, stops+i, (size_t)(count-i) * sizeof(*stops));
    stops[i] = stop;
    return i;
}

// Open the last enabled menu in the current bar of ui with keyboard focus.
void web_open_menu(cui_ctx *ui) {
    cui__menubar_state *st = cui__slots(ui)->bar;
    if (!st || st->build <= 0 || st->build > CUI__BAR_MAX) return;
    int k = st->build - 1;
    if (st->dis[k] || cui_is_disabled(ui) || cui__keys_covered(ui)) return;
    cui__bar_take_keys(ui, st);
    cui__bar_open(ui, st, k, true);
    ui->animating = true;
}

// Select the submitted panel with title in the current dock of ui. The next
// layout renders its body. Do not change the split or reopen a hidden panel.
void web_select_panel(cui_ctx *ui, const char *title) {
    cui__dk_build *b = cui__dk_cur(ui);
    if (!b || !title || cui_is_disabled(ui) || cui__keys_covered(ui)) return;
    char name[CUI__DK_NAME];
    cui__dk_name_of(title, name);
    int index = cui__dk_find(b->st, name);
    if (index < 0) return;
    const cui__dk_panel *p = &b->st->panels[index];
    if (p->open && p->seen == ui->frame && p->leaf >= 0 && p->leaf < CUI__DK_NODES) {
        b->st->nodes[p->leaf].sel = index;
        ui->animating = true;
    }
}

// Read the number of filtered log lines for id in ui, or toolbar toggle i.
int web_log_state(cui_ctx *ui, cui_id id, int i) {
    const cui__logv_state *s = cui_state(ui, id ^ 0x106Bu, sizeof(*s));
    if (!s) return 0;
    if (i < 0) return s->nrows;
    return i < CUI_LOG_LEVEL_COUNT ? s->levels[i] : s->follow;
}

// Borrow visible line i of the submitted log buffer b for id in ui.
const char *web_log_text(cui_ctx *ui, cui_id id, const cui_log_buffer *b, int i) {
    const cui__logv_state *s = cui_state(ui, id ^ 0x106Bu, sizeof(*s));
    if (!s || !b || !b->text || !s->rows || i < 0 || i >= s->nrows) return NULL;
    const cui_log_line *line = cui__log_at(b, s->rows[i]);
    if (!line || line->offset >= b->text_cap || line->len >= b->text_cap - line->offset) return NULL;
    return b->text + line->offset;
}

#endif
