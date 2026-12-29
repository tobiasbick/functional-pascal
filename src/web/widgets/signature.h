// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

#ifndef FPAS_WEB_SIGNATURE_H
#define FPAS_WEB_SIGNATURE_H

// This state holds only the keyboard cursor. The CUI pad owns all ink and
// releases its point, width and stroke arrays through its regular destructor.
typedef struct {
    uint64_t frame;
    int x, y;
    bool down, initialized;
} web_pen;

static cui_vec2 web_pen_point(const web_pen *pen, cui_rect pad) {
    float x = CUI_MIN(4.0f, pad.w * 0.5f), y = CUI_MIN(4.0f, pad.h * 0.5f);
    return (cui_vec2){ x + (pad.w - 2*x) * pen->x / 100, y + (pad.h - 2*y) * pen->y / 100 };
}

static void web_paint_pen(cui_ctx *ui, cui_node *n, void *data) {
    const web_pen *pen = data;
    cui_vec2 p = web_pen_point(pen, n->rect);
    p.x += n->rect.x;
    p.y += n->rect.y;
    cui__draw_focus_ring(ui, n->rect, n->radius, 1);
    cui_push_clip(ui, n->rect);
    cui_draw_circle(ui, p, 4, CUI_C(ui, FOREGROUND));
    cui_draw_circle(ui, p, 3, CUI_C(ui, SURFACE));
    if (pen->down) cui_draw_circle(ui, p, 2, CUI_C(ui, FOREGROUND));
    cui_pop_clip(ui);
}

// Add exactly the point supplied by the user. Match CUI's reference width
// and baseline so mouse and keyboard strokes share a resized pad.
static bool web_pen_mark(cui_ctx *ui, cui_id id, const web_pen *pen, cui_rect pad, bool start) {
    cui__sig_state *s = cui_state(ui, id, sizeof *s);
    if (!s || s->drawing || pad.w <= 0 || pad.h <= 0 || s->npts >= 65536) return false;
    if (!s->npts) s->ref_w = pad.w;
    if (start && s->npts) {
        // cui_signature_points can return at most 4096 stroke ends.
        if (s->nends >= 4095) return false;
        if (s->nends >= s->ecap) {
            int cap = s->ecap ? s->ecap * 2 : 32;
            int *ends = cui__realloc(ui, s->ends, sizeof *ends * (size_t)cap);
            if (!ends) return false;
            s->ends = ends;
            s->ecap = cap;
        }
        s->ends[s->nends++] = s->npts;
    }
    cui_vec2 point = web_pen_point(pen, pad);
    if (s->ref_w > pad.w) {
        float scale = s->ref_w / pad.w, baseline = pad.h * 0.72f;
        point.x *= scale;
        point.y = baseline + (point.y - baseline) * scale;
    }
    cui__sig_push(ui, s, point, 2.6f);
    return true;
}

// Submit key with opts in ui. Return the change bit, pen state in bit one,
// and keyboard X and Y percentages in bytes one and two. Pointer positions
// never enter the accessibility tree.
int web_signature_pad(cui_ctx *ui, const char *key, const cui_signature_opts *opts) {
    cui_id id = cui_make_id(ui, key);
    web_pen *pen = cui_state(ui, id ^ 0x50454eu, sizeof *pen);
    if (!pen) return cui_signature_pad_ex(ui, key, opts);
    if (!pen->initialized) {
        pen->initialized = true;
        pen->x = 20;
        pen->y = 70;
    }
    cui_interact r = cui__interact(ui, id, CUI_IF_FOCUSABLE);
    bool focus = r.keyboard_focused && !ui->mpressed[0] && !ui->mdown[0];
    if (!focus || pen->frame + 1 != ui->frame) pen->down = false;
    pen->frame = ui->frame;
    bool changed = false;
    if (focus) {
        int step = ui->mods & CUI_MOD_SHIFT ? 10 : 1;
        int dx = (int)cui_key_pressed(ui, CUI_KEY_RIGHT) - (int)cui_key_pressed(ui, CUI_KEY_LEFT);
        int dy = (int)cui_key_pressed(ui, CUI_KEY_DOWN) - (int)cui_key_pressed(ui, CUI_KEY_UP);
        int x = CUI_CLAMP(pen->x + step*dx, 0, 100);
        int y = CUI_CLAMP(pen->y + step*dy, 0, 100);
        bool moved = x != pen->x || y != pen->y;
        pen->x = x;
        pen->y = y;
        bool start = !pen->down && r.keyboard_activate;
        if (pen->down && cui_key_pressed(ui, CUI_KEY_ESCAPE)) {
            ui->kpressed[CUI_KEY_ESCAPE] = false;
            pen->down = false;
        } else if (r.keyboard_activate) pen->down = start;
        if (pen->down && (moved || start)) {
            changed = web_pen_mark(ui, id, pen, cui__prev_rect(ui, id ^ 0x5161u), start);
            if (!changed) pen->down = false;
        }
    }

    int box = ui->node_count;
    bool pointer = cui_signature_pad_ex(ui, key, opts);
    if (pointer) pen->down = false;
    if (focus && ui->focus == id && box < ui->node_count && ui->nodes[box].id == id) {
        cui_node *n = &ui->nodes[box];
        n->paint = web_paint_pen;
        n->paint_data = pen;
        n->flags |= CUI_NF_PAINT_AFTER;
    }
    return (changed || pointer) | (pen->down << 1) | (pen->x << 8) | (pen->y << 16);
}

#endif
