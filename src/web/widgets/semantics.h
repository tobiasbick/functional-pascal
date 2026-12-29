// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

#ifndef FPAS_WEB_SEMANTICS_H
#define FPAS_WEB_SEMANTICS_H

// A borrowed description of one layout node, valid only during submission.
// Never export the painter, editor contents, clipboard or other private state.
typedef struct {
    int32_t parent;
    cui_id id;
    uint32_t flags;
    const char *caption;
    cui_id popup;
    int32_t length;
} web_part;

enum {
    WEB_FOCUS = 1, WEB_ACTION = 2, WEB_DISABLED = 4,
    WEB_INPUT = 8, WEB_MULTILINE = 16, WEB_SKIP = 32
};

_Static_assert(sizeof(web_part) == 24, "widget part layout");
_Static_assert(sizeof(cui_grid_column) == 24 && offsetof(cui_grid_column, sortable) == 12, "grid column layout");
_Static_assert(sizeof(cui_filter_field) == 16 && offsetof(cui_filter_field, options) == 8, "filter layout");
_Static_assert(offsetof(cui_tree_table_opts, sort) == 28, "tree sorting");
_Static_assert(sizeof(cui_kv_pair) == 322 && offsetof(cui_kv_editor_opts, read_only) == 14, "pair editor");
_Static_assert(sizeof(cui_query_node) == 80 && offsetof(cui_query_opts, read_only) == 16, "query editor");
_Static_assert(sizeof(cui_feature_flag) == 48 && offsetof(cui_feature_flag, on) == 8, "feature flags");

// Each module instance has one session. Arm an existing control for one
// compound call only. A removed row, closed popup or disabled control cannot
// receive a late click. Do not synthesize mouse movement or keyboard input.
static cui_id web_target, web_layer;
static int web_clicks, web_saved_clicks;

// Arm target in ui on layer for one or two clicks. Zero restores the pointer
// click count after the call, including when a target disappeared.
void web_activate(cui_ctx *ui, cui_id target, cui_id layer, int clicks) {
    if (!target && web_clicks) ui->click_count = web_saved_clicks;
    web_target = target;
    web_layer = layer;
    web_clicks = !target ? 0 : clicks == 2 ? 2 : 1;
    if (target) web_saved_clicks = ui->click_count;
}

// Apply normal pointer, keyboard and focus handling first. Only the exact
// target on the topmost active layer receives an additional activation.
cui_interact cui__interact(cui_ctx *ui, cui_id id, int flags) {
    cui_interact r = web_interact(ui, id, flags);
    if (web_target && id == web_target && ui->current_layer == web_layer) {
        web_target = 0;
        if (!cui_is_disabled(ui) && !cui__keys_covered(ui)) {
            ui->click_count = web_clicks;
            r.clicked = true;
            r.double_clicked = web_clicks == 2;
            r.keyboard_activate = true;
        }
    }
    return r;
}

// Return the enclosing dialog or popup of the current submission.
cui_id web_layer_id(cui_ctx *ui) { return ui->current_layer; }

// Return the next node index before or after a compound widget in ui.
int web_node_count(cui_ctx *ui) { return ui->node_count; }

// Focusable layout nodes can belong to a disabled control omitted from Tab order.
static bool web_focusable(const cui_ctx *ui, cui_id id) {
    for (int i = ui->focus_count; i > 0; --i)
        if (ui->focus_order[i-1].id == id) return true;
    return false;
}

// Return a frame-local array describing nodes from first up to the current
// count in ui. Include the optional extra floating layer of this widget.
// Children refer only to earlier entries in the same array.
const web_part *web_parts(cui_ctx *ui, int first, cui_id extra) {
    if (first < 0 || first >= ui->node_count) return NULL;
    int count = ui->node_count - first;
    if ((size_t)count > SIZE_MAX / sizeof(web_part)) return NULL;
    web_part *parts = cui__frame_alloc(ui, (size_t)count * sizeof(*parts));
    if (!parts) return NULL;
    for (int i = 0; i < count; ++i) {
        const cui_node *n = &ui->nodes[first+i];
        int parent = n->parent >= first && n->parent < first+i ? n->parent - first : -1;
        web_part *p = &parts[i];
        *p = (web_part){ .parent = parent, .id = n->id };
        if ((n->flags & CUI_NF_SCROLLBAR) ||
            (parent >= 0 && (parts[parent].flags & WEB_SKIP))) {
            p->flags = WEB_SKIP;
            continue;
        }
        if ((n->flags & CUI_NF_FLOATING) && ui->modal.id && n->id == (ui->modal.id ^ 0x5C819u)) {
            p->popup = ui->modal.id;
            continue; // Ignore the scrim itself, retain the controls on its layer.
        } else if ((n->flags & CUI_NF_FLOATING) && extra && n->id == extra) {
            p->popup = n->id;
            continue;
        } else if (n->flags & CUI_NF_FLOATING) {
            cui_popup *popup = cui__popup_get(ui, n->id, false);
            if (!popup || !popup->open) {
                p->flags = WEB_SKIP;
                continue;
            }
            p->popup = n->id;
        } else if (parent >= 0) p->popup = parts[parent].popup;
        if (n->id && (n->flags & CUI_NF_FOCUSABLE)) {
            p->flags = WEB_FOCUS;
            if (!web_focusable(ui, n->id)) p->flags |= WEB_DISABLED;
        } else if (n->id && (n->flags & CUI_NF_INTERACTIVE)) p->flags = WEB_ACTION;
        if ((n->flags & CUI_NF_TEXT) && n->font != CUI_FONT_ICONS && n->text_len > 0) {
            p->caption = n->text;
            p->length = n->text_len;
        }
        if (n->paint == cui__paint_edit || n->paint == cui__paint_scrollable_edit) {
            const cui__edit_paint *edit = n->paint_data;
            for (int k = parent; k >= 0 && edit; k = parts[k].parent) {
                if (!(parts[k].flags & WEB_FOCUS)) continue;
                parts[k].flags |= WEB_INPUT | (edit->multiline ? WEB_MULTILINE : 0);
                parts[k].caption = edit->placeholder;
                parts[k].length = 0;
                break;
            }
        }
    }
    return parts;
}

// Read only the disclosure bit for the submitted tool call with id in ui.
bool web_tool_open(cui_ctx *ui, cui_id id) {
    const cui__tc_state *st = cui_state(ui, id, sizeof(*st));
    return st && st->open;
}

// Report whether the send button of composer id in ui is enabled. Inspect
// CUI's button state so the adapter never has to read the conversation draft.
bool web_composer_ready(cui_ctx *ui, cui_id id) {
    cui_id send = id ^ 0x5E7Du;
    for (int i = ui->node_count; i > 0; --i) {
        const cui_node *n = &ui->nodes[i-1];
        // The focus ring replaces the sheen painter. Only a live send
        // button has the raised surface, regardless of keyboard focus.
        if (n->id == send) return n->elevation == CUI_ELEVATION_RESTING && n->elevation_alpha > 0;
    }
    return false;
}

// Return the pointer activation of the swatch in a host without a DOM.
// The browser adapter can also activate it by scoped key and caption.
bool cui_web_swatch(cui_ctx *ui, const char *key, const char *caption, bool selected, bool clicked) {
    (void)ui; (void)key; (void)caption; (void)selected;
    return clicked;
}

// A host without a DOM leaves image coordinates and pointer actions intact.
// Browser hosts may return a keyboard gesture and fill its normalized point.
int cui_web_image_input(cui_ctx *ui, const char *key, bool area, bool active, cui_vec2 *point) {
    (void)ui; (void)key; (void)area; (void)active; (void)point;
    return 0;
}

_Static_assert(sizeof(cui_tour_step) == 16 && offsetof(cui_dock_item_opts, badge) == 12, "tour and dock");
_Static_assert(offsetof(cui_terminal_buffer, count) == 20, "terminal ring");
_Static_assert(sizeof(cui_ticker_item) == 16 && sizeof(cui_presence_user) == 16, "social lists");
_Static_assert(offsetof(cui_comment_opts, liked) == 16, "comment fields");
_Static_assert(offsetof(cui_cropper_opts, min_size) == 28, "crop options");

#endif
