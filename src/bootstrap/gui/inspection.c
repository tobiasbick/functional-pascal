// [Documentation](../../../docs/pascal/std/ui/gui/testing.md#inspect-a-frame)

#include <limits.h>

// Copy the node layout before the next frame invalidates its storage.

typedef struct {
    cui_rect area;
    cui_rect clip;
    float scroll_x, scroll_y;
    cui_id id, anchor;
    int parent, layer;
    int interactive, focusable, scrolling;
    const char *text;
    int length;
    int icon, surface;
    float fraction;
} fpas_cui_node;

enum { FPAS_CONTENT, FPAS_FLOATING, FPAS_POPUP, FPAS_TOOLTIP, FPAS_TOAST, FPAS_CLOSING };

static int observation_layer(cui_ctx *ui, const cui_node *n, cui_id *anchor) {
    if (n->flags & CUI_NF_FLOATING) {
        const cui_popup *popup = cui__popup_get(ui, n->id, false);
        if (popup) {
            *anchor = popup->anchor;
            return popup->open ? FPAS_POPUP : FPAS_CLOSING;
        }
        // The tooltip and the stack have dedicated paint orders in this pin.
        if (n->z == 0x7FFFFFF0) return FPAS_TOOLTIP;
        if (n->z == 0x7FFFFF00) return FPAS_CONTENT;
        return FPAS_FLOATING;
    }
    if (n->parent >= 0 && (n->flags & CUI_NF_ABSOLUTE)) {
        const cui_node *parent = &ui->nodes[n->parent];
        if ((parent->flags & CUI_NF_FLOATING) && parent->z == 0x7FFFFF00) {
            // The stack submits one card per toast in queue order.
            int index = 0;
            for (int i = parent->abs_first; i >= 0; i = ui->nodes[i].next, index++) {
                if (&ui->nodes[i] == n && index < ui->toast_count)
                    return ui->toasts[index].dismissed ? FPAS_CLOSING : FPAS_TOAST;
            }
        }
    }
    return FPAS_CONTENT;
}

// Identify the rows a widget adds, including passive widgets with no CUI ID.
CUI_API int fpas_cui_position(cui_ctx *ui) {
    if (!ui) return 0;
    return ui->node_count;
}

// Compare draw geometry within one session without exposing renderer buffers.
CUI_API uint32_t fpas_cui_geometry(cui_ctx *ui) {
    if (!ui) return 0;
    const cui_draw_data *d = cui_get_draw_data(ui);
    if (!d) return 0;
    uint32_t h = 0;
    if (d->vertex_count > 0) h = cui__hash(d->vertices, (size_t)d->vertex_count * sizeof *d->vertices, h);
    if (d->index_count > 0) h = cui__hash(d->indices, (size_t)d->index_count * sizeof *d->indices, h);
    return h;
}

// Read one row of the finished layout. Text belongs to the frame arena.
// Only read paint payloads identified by their exact painter. Never read editor buffers.
CUI_API bool fpas_cui_observe(cui_ctx *ui, int index, fpas_cui_node *out) {
    if (!ui || ui->in_frame || !out || index < 0 || index >= ui->node_count) return false;
    const cui_node *n = &ui->nodes[index];
    memset(out, 0, sizeof *out);
    out->area = n->rect;
    out->clip = cui__rect_intersect(n->rect, (cui_rect){0, 0, ui->vw, ui->vh});
    out->id = n->id;
    out->anchor = n->anchor;
    out->layer = observation_layer(ui, n, &out->anchor);
    out->parent = (n->flags & CUI_NF_FLOATING) ? -1 : n->parent;
    for (int i = out->parent; i >= 0; i = ui->nodes[i].parent) {
        const cui_node *p = &ui->nodes[i];
        if (p->flags & (CUI_NF_CLIP | CUI_NF_SCROLL_X | CUI_NF_SCROLL_Y))
            out->clip = cui__rect_intersect(out->clip, p->rect);
        if (p->flags & CUI_NF_FLOATING) break;
    }
    out->scrolling = (n->flags & CUI_NF_SCROLL_Y) != 0;
    out->scroll_x = n->scroll_x;
    out->scroll_y = n->scroll_y;
    out->fraction = -1;
    if (n->paint == cui__paint_sv) out->surface = 1;
    if (n->paint == cui__paint_hue) out->surface = 2;
    if (n->paint == cui__paint_progress && n->paint_data) {
        const cui__progress_paint *bar = n->paint_data;
        if (!bar->indeterminate) out->fraction = bar->value;
    }
    if (n->paint == cui__paint_ring && n->paint_data) {
        const cui__ring_paint *ring = n->paint_data;
        out->fraction = ring->value;
        if (ring->label) {
            size_t len = strlen(ring->label);
            out->text = ring->label;
            out->length = len > (size_t)INT_MAX ? INT_MAX : (int)len;
        }
    }
    if (!out->text && (n->flags & CUI_NF_TEXT) && n->text_len > 0) {
        out->icon = n->font == CUI_FONT_ICONS;
        out->text = n->text;
        out->length = n->text_len;
    }
    if (n->id && (n->flags & CUI_NF_INTERACTIVE)) {
        for (int i = 0; i < ui->hit_count; i++) {
            if (ui->hits[i].id == n->id) {
                out->interactive = 1;
                out->clip = ui->hits[i].rect;
                break;
            }
        }
        for (int i = 0; i < ui->focus_count; i++) {
            const cui__focus_entry *entry = &ui->focus_order[i];
            if (entry->id == n->id && !entry->scope.inactive) {
                out->focusable = 1;
                break;
            }
        }
    }
    return true;
}

typedef struct {
    cui_rect rect;
    cui_id id;
    cui_id layer;
    int interactive;
    int blocker;
    int opaque;
    int in_modal;
} fpas_cui_hit;

typedef struct {
    cui_rect bars[4];
    int count;
    cui_rect maximize;
    int has_maximize;
    int dragging;
} fpas_cui_caption;

// Return the number of hit regions recorded for the completed frame.
CUI_API int fpas_cui_hit_count(const cui_ctx *ui) {
    return (!ui || ui->in_frame) ? 0 : ui->hit_count;
}

// Copy one hit region and its modal visibility for the completed frame.
CUI_API bool fpas_cui_hit_at(const cui_ctx *ui, int index, fpas_cui_hit *out) {
    if (!ui || ui->in_frame || !out || index < 0 || index >= ui->hit_count) return false;
    const cui_hit *h = &ui->hits[index];
    memset(out, 0, sizeof *out);
    out->rect = h->rect;
    out->id = h->id;
    out->layer = h->layer;
    out->interactive = (h->flags & CUI_NF_INTERACTIVE) != 0 ? 1 : 0;
    out->blocker = (h->flags & CUI_NF_BLOCKER) != 0 ? 1 : 0;
    out->opaque = (h->flags & CUI_NF_HIT_OPAQUE) != 0 ? 1 : 0;
    out->in_modal = (!ui->modal.id || cui__layer_in_modal((cui_ctx *)ui, h->layer, ui->modal.id, false)) ? 1 : 0;
    return true;
}

// Return the active modal layer identifier for the completed frame, or zero if none.
CUI_API cui_id fpas_cui_modal_id(const cui_ctx *ui) {
    return (!ui || ui->in_frame) ? 0 : ui->modal.id;
}

// Copy the title-bar caption regions, maximize button bounds, and active drag state
// for the completed frame. Return true when the completed frame submitted a title bar.
CUI_API bool fpas_cui_caption_snapshot(const cui_ctx *ui, fpas_cui_caption *out) {
    if (!ui || ui->in_frame || !out) return false;
    memset(out, 0, sizeof *out);
    const cui__title_bar_list *bar = ui->title_bar.now.frame == ui->frame ? &ui->title_bar.now
                                   : ui->title_bar.before.frame == ui->frame ? &ui->title_bar.before
                                   : NULL;
    if (!bar) return false;
    int limit = bar->count < 0 ? 0 : (bar->count < 4 ? bar->count : 4);
    for (int i = 0; i < limit; i++) {
        cui_rect rect = cui__prev_rect((cui_ctx *)ui, bar->bars[i]);
        if (rect.w > 0.0f && rect.h > 0.0f) {
            out->bars[out->count++] = rect;
        }
    }
    if (bar->maximize != 0) {
        for (int i = ui->hit_count - 1; i >= 0; i--) {
            const cui_hit *h = &ui->hits[i];
            if (h->id == bar->maximize && h->rect.w > 0.0f && h->rect.h > 0.0f) {
                out->maximize = h->rect;
                out->has_maximize = 1;
                break;
            }
        }
        if (!out->has_maximize) {
            cui_rect rect = cui__prev_rect((cui_ctx *)ui, bar->maximize);
            if (rect.w > 0.0f && rect.h > 0.0f) {
                out->maximize = rect;
                out->has_maximize = 1;
            }
        }
    }
    out->dragging = ui->active != 0 ? 1 : 0;
    return true;
}
