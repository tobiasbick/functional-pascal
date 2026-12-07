// [Documentation](../../../../../docs/ui/gui/code/json-viewer.md)
#include "../../fpas_cui.h"

/** Draws the native document and applies the host's input permission to its internal viewport. */
int fpas_cui_json_view(cui_ctx *ui, const char *id, const char *json, int depth, float height,
    int max_nodes, int enabled, int plain, const char **path, const char **value, int *changed) {
    const int node = ui->node_count;
    const cui_id key = cui_make_id(ui, id);
    const cui_id scroll = key ^ 0x15011u;
    const bool allowed = enabled && !cui_is_disabled(ui);
    fpas_document_scroll_input(ui, scroll, allowed);
    const cui_id seen = key ^ 0x5E1Eu;
    const cui_json_opts options = { .expand_depth = depth, .max_height = height, .max_nodes = max_nodes, .plain = plain != 0 };
    cui_push_disabled(ui, !enabled);
    const bool valid = cui_json_view_ex(ui, id, json, &options);
    cui_pop_disabled(ui);
    /* Read in the viewer's id scope: these answer this frame's selection. */
    *path = cui_json_view_selected_path(ui, id);
    *value = cui_json_view_selected_value(ui, id);
    uint32_t *last = cui_state(ui, seen, sizeof *last);
    const uint32_t now = *path ? cui__hash_str(*value ? *value : "", cui__hash_str(*path, 0x5E1Eu)) | 1u : 0u;
    *changed = now != *last;
    *last = now;
    const int viewport = ui->nodes[node].first;
    if (viewport >= 0 && ui->nodes[viewport].id == scroll)
        ui->nodes[viewport].paint = allowed ? fpas_document_scroll_layout : fpas_disabled_document_scroll_layout;
    fpas_own(ui, key, scroll, scroll ^ 0x5C5C5C5Cu, 0);   /* CUI collects the unused selection hash */
    ui->last_node = node;
    ui->last_id = key;
    return valid;
}
