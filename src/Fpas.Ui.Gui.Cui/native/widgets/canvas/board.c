// [Documentation](../../../../../docs/ui/gui/canvas-and-bars/board.md)
#include "../../fpas_cui.h"

/* A palette-encoded color: 0 unset, -1 straight RGBA, below -1 a theme token. */
static cui_color fpas_board_color(int palette, uint32_t rgba) {
    if (palette == -1) return (cui_color){ (uint8_t)rgba, (uint8_t)(rgba >> 8), (uint8_t)(rgba >> 16), (uint8_t)(rgba >> 24) };
    if (palette < -1) return CUI_TOKEN_COLOR(-palette - 1);
    return (cui_color){0};
}

/* An editable label keeps the user's text between frames; the model's text replaces it when it changes. */
typedef struct { uint32_t model; char text[256]; } fpas_board_label;

static fpas_board_label *fpas_board_label_state(cui_ctx *ui, int link) {
    return cui_state(ui, cui__hash(&link, sizeof link, cui_make_id(ui, "#fpas-board-label")), sizeof(fpas_board_label));
}

int fpas_cui_board_begin(cui_ctx *ui, const char *id, cui_node_view view,
    int width_kind, float width, int height_kind, float height, float min_zoom, float max_zoom,
    float snap, int flags, void **handle) {
    cui_node_view *current = cui__frame_alloc(ui, sizeof *current);
    *current = view;
    *handle = current;
    const cui_board_opts options = {
        .width = fpas_extent(width_kind, width), .height = fpas_extent(height_kind, height),
        .min_zoom = min_zoom, .max_zoom = max_zoom, .snap = snap,
        .no_grid = (flags & 2) != 0, .minimap = (flags & 4) != 0, .drag_selects = (flags & 8) != 0,
        .read_only = (flags & 16) != 0, .no_connect = (flags & 32) != 0
    };
    cui_push_disabled(ui, !(flags & 1));
    if (cui_board_begin_ex(ui, id, current, &options)) return 1;
    cui_pop_disabled(ui);
    return 0;
}

void fpas_cui_board_end(cui_ctx *ui, void *handle, cui_node_view *result) {
    cui_board_end(ui);
    cui_pop_disabled(ui);
    *result = *(const cui_node_view *)handle;
}

int fpas_cui_board_event(cui_ctx *ui, int kind, int *first, int *second, float *x, float *y,
    const char **text) {
    *first = *second = -1;
    *x = *y = 0;
    *text = NULL;
    switch (kind) {
    case 0: return cui_board_item_deleted(ui, first);
    case 1: return cui_board_link_removed(ui, first);
    case 2:
        if (!cui_board_label_changed(ui, first)) return 0;
        *text = fpas_board_label_state(ui, *first)->text;
        return 1;
    case 3: return cui_board_link_created(ui, first, second);
    case 4: return cui_board_link_dropped(ui, first, x, y);
    case 5: return cui_board_activated(ui, first, x, y);
    default: return 0;
    }
}

int fpas_cui_board_item_begin(cui_ctx *ui, int item, float *rect, const fpas_board_item *o) {
    cui_rect r = { rect[0], rect[1], rect[2], rect[3] };
    const cui_board_item_opts options = {
        .fill = fpas_board_color(o->fill_palette, o->fill_rgba), .tone = (cui_tone)o->tone,
        .border = fpas_board_color(o->border_palette, o->border_rgba), .border_width = o->border_width,
        .radius = o->radius, .pad = o->pad, .min_width = o->min_width, .min_height = o->min_height,
        .fixed_size = (o->flags & 1) != 0, .locked = (o->flags & 2) != 0
    };
    const bool visible = cui_board_item_begin_ex(ui, item, &r, &options);
    rect[0] = r.x; rect[1] = r.y; rect[2] = r.w; rect[3] = r.h;
    return visible;
}

void fpas_cui_board_item_end(cui_ctx *ui) { cui_board_item_end(ui); }

int fpas_cui_board_selected(cui_ctx *ui, int item) { return cui_board_selected(ui, item); }

int fpas_cui_board_link(cui_ctx *ui, int link, int from, int to, const fpas_board_link *o) {
    cui_board_link_opts options = {
        .path = (cui_board_path)o->path, .dash = (cui_board_dash)o->dash,
        .start_cap = (cui_board_cap)o->start_cap, .end_cap = (cui_board_cap)o->end_cap,
        .width = o->width, .color = fpas_board_color(o->color_palette, o->color_rgba), .tone = (cui_tone)o->tone
    };
    const char *label = o->label ? o->label : "";
    if (o->editable) {
        fpas_board_label *state = fpas_board_label_state(ui, link);
        const uint32_t model = cui__hash_str(label, 0xB0A2Du ^ (uint32_t)o->max_label_utf8_bytes) | 1u;
        if (state->model != model) {
            snprintf(state->text, sizeof state->text, "%s", label);
            state->model = model;
        }
        options.label_edit = state->text;
        options.label_cap = (size_t)o->max_label_utf8_bytes + 1;
    } else if (*label) {
        options.label = cui__frame_strdup(ui, label, -1);
    }
    return cui_board_link_ex(ui, link, from, to, &options);
}

int fpas_cui_board_menu_begin(cui_ctx *ui, const char *id, int enabled, int *item, int *line,
    float *x, float *y, unsigned int *popup, int *anchor) {
    *item = *line = -1;
    *x = *y = 0;
    /* The open popup pushes its own ID scope and layout node, so record both first. */
    *popup = cui__bd_menu_id(cui_make_id(ui, id));
    *anchor = ui->last_node;
    if (!enabled || cui_is_disabled(ui)) {
        cui_popup *menu = cui__popup_get(ui, *popup, false);
        if (menu) menu->open = false;
        return 0;
    }
    cui_board_target target;
    if (!cui_board_menu_begin(ui, id, &target)) return 0;
    *item = target.item; *line = target.link; *x = target.x; *y = target.y;
    return 1;
}

int fpas_cui_board_menu_end(cui_ctx *ui, unsigned int popup, int anchor, int visible,
    const char *const *keys, const char *const *labels, const char *const *icons,
    const char *const *shortcuts, const fpas_cui_menu_row *rows, int count, int *nodes,
    int *open, int *highlighted, unsigned int *owner) {
    const cui_id pid = popup;
    const int chosen = fpas_menu_rows(ui, pid, visible != 0, keys, labels, icons, shortcuts,
        rows, count, nodes, highlighted);
    if (visible) cui_board_menu_end(ui);
    const cui_popup *state = cui__popup_get(ui, pid, false);
    *open = visible && state && state->open;
    if (!*open) {
        *highlighted = -1;
        for (int i = 1; i <= count; ++i) nodes[i] = -1;
    }
    nodes[0] = anchor;
    ui->last_node = anchor;
    ui->last_id = anchor >= 0 ? ui->nodes[anchor].id : 0;
    *owner = pid;
    fpas_own(ui, pid, pid ^ 0x4E4156u, 0, pid);
    return visible ? chosen : -1;
}
