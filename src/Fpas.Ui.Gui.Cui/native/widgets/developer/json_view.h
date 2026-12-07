// [Documentation](../../../../../docs/ui/gui/code/json-viewer.md)
#ifndef FPAS_CUI_JSON_VIEW_H
#define FPAS_CUI_JSON_VIEW_H

/** Draws the JSON viewer with native folding and optional scrolling.
 * @param ui Current CUI context.
 * @param id Stable widget identity.
 * @param json UTF-8 JSON text.
 * @param depth Initial expansion depth, or zero for the native default.
 * @param height Maximum viewport height, or zero for no widget limit.
 * @param max_nodes Most values before the document shows as too large, or zero for the native default.
 * @param enabled Whether the viewer accepts pointer and wheel input.
 * @param plain Whether to omit the native background, border and rounded corners.
 * @param path Receives the selected value's path, or NULL before a selection. Frame-owned.
 * @param value Receives the selected value's text, or NULL before a selection. Frame-owned.
 * @param changed Receives whether the selection differs from the previous call.
 * @return Whether the native viewer parsed the document. */
CUI_API int fpas_cui_json_view(cui_ctx *ui, const char *id, const char *json, int depth, float height,
    int max_nodes, int enabled, int plain, const char **path, const char **value, int *changed);

#endif
