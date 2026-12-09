// [Documentation](../../../../../docs/ui/gui/data-display/table.md)
#ifndef FPAS_CUI_TABLE_H
#define FPAS_CUI_TABLE_H

/* sortable holds 1 for a sortable column and 2 for one whose first click sorts high to low.
 * reveal_row is the identity passed to fpas_cui_table_row for a row to bring into view, or NULL. */
CUI_API int fpas_cui_table_begin(cui_ctx *ui, const char *id, const char *const *titles,
    const int *kinds, const float *widths, const int *alignments, const int *sortable, int count,
    int height_kind, float height, int striped, int compact, int plain, int selectable, int enabled,
    int *sort, int *descending, int focus_header, int *headers, const char *reveal_row);
CUI_API int fpas_cui_table_row(cui_ctx *ui, const char *id, int selected, int enabled, int focus, int *node);
/* Opens a group header row and returns the open state it proposes. End it like a data row. */
CUI_API int fpas_cui_table_group_row(cui_ctx *ui, const char *id, int open, int enabled, int focus, int *node);
CUI_API void fpas_cui_table_row_end(cui_ctx *ui);
CUI_API void fpas_cui_table_cell(cui_ctx *ui, const char *text);
CUI_API void fpas_cui_table_end(cui_ctx *ui, int node);

#endif
