// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

#ifndef FPAS_WEB_EMOJI_H
#define FPAS_WEB_EMOJI_H

// A bounded window on the current CUI picker, including the keyboard cursor
// while scrolling to its new row. All strings and records belong to the frame.
typedef struct {
    int index;
    const char *text, *name;
} web_emoji_item;
typedef struct {
    int count, total, cursor, section;
    web_emoji_item items[128];
} web_emoji_list;

_Static_assert(sizeof(web_emoji_item) == 12 && offsetof(web_emoji_list, items) == 16, "emoji list");

static const cui__em_paint *web_emoji_grid(cui_ctx *ui, cui_id grid) {
    int n = cui__find_node(ui, grid);
    if (n < 0 || ui->nodes[n].paint != cui__paint_emoji_grid) return NULL;
    return ui->nodes[n].paint_data;
}

// Describe the visible part of grid in ui for a viewport of height points.
const web_emoji_list *web_emojis(cui_ctx *ui, cui_id grid, float height) {
    const cui__em_paint *p = web_emoji_grid(ui, grid);
    if (!p || p->none || !p->e || !p->st || p->g.cols <= 0) return NULL;
    web_emoji_list *list = cui__frame_alloc(ui, sizeof(*list));
    if (!list) return NULL;
    *list = (web_emoji_list){.total = p->st->nitems, .cursor = p->cur, .section = -1};
    if (!(height > 0)) height = 280;
    float end = 0;
    for (int i = 0; i < p->g.nsec; ++i) {
        end += cui__em_sec_h(&p->g, p->g.sec+i);
        if (p->top+1 < end) { list->section = p->g.sec[i].kind; break; }
    }
    for (int i = 0; i < list->total && list->count < 128; ++i) {
        float x, y;
        if (cui__em_item_pos(&p->g, i, &x, &y) < 0) continue;
        if (i != p->cur) {
            if (y+p->g.cell <= p->top || list->count >= 127) continue;
            if (y >= p->top+height) {
                if (p->cur <= i) break;
                i = p->cur-1;
                continue;
            }
        }
        int v = p->items[i];
        if (v < -CUI__EM_RECENT_MAX || v >= p->e->nrec) continue;
        cui__em_str glyph = cui__em_item_text(p->e, p->st, p->recent, v, p->tone);
        const char *name;
        int n = cui__em_item_name(p->e, v, glyph, &name);
        const char *label = cui__frame_strdup(ui, name, n);
        const char *text = cui__frame_strdup(ui, glyph.s, glyph.len);
        if (!text || !label) return NULL;
        list->items[list->count++] = (web_emoji_item){i, text, label};
    }
    return list;
}

// Choose index in grid and update the same history buffer used by CUI.
// Return the picked UTF-8 string for this frame, or NULL if the row vanished.
const char *web_emoji_pick(cui_ctx *ui, cui_id grid, int index, const cui_emoji_picker_opts *opts) {
    const cui__em_paint *p = web_emoji_grid(ui, grid);
    if (!p || p->none || !p->st || !p->e || p->st->tone_open ||
        index < 0 || index >= p->st->nitems || cui_is_disabled(ui) || cui__keys_covered(ui)) return NULL;
    int v = p->items[index];
    if (v < -CUI__EM_RECENT_MAX || v >= p->e->nrec) return NULL;
    cui__em_str glyph = cui__em_item_text(p->e, p->st, p->recent, v, p->tone);
    const char *result = cui__frame_strdup(ui, glyph.s, glyph.len);
    if (!result) return NULL;
    if (opts && opts->recent && opts->recent_cap)
        cui__em_push_recent(opts->recent, opts->recent_cap, result);
    else cui__em_push_recent(p->st->own_recent, sizeof p->st->own_recent, result);
    p->st->cur = index;
    return result;
}

// Return the public caption of the category with this index, if present.
const char *web_emoji_category(int index) {
    return index >= 0 && index <= CUI__EM_GROUPS ? cui__em_group_names[index] : NULL;
}

#endif
