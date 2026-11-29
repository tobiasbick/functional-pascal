// [Documentation](../../../../../docs/ui/gui/app-chrome/title-bar.md)
#ifndef FPAS_CUI_TITLE_BAR_H
#define FPAS_CUI_TITLE_BAR_H

/** Begins CUI's title bar; pair with fpas_cui_title_bar_end in the same frame.
 * icon and title are optional and copied for the frame. flags: 1 omits the hairline under the
 * bar, 2 leaves out the window buttons for a segment over a sidebar. The window buttons appear
 * only in a window created with a custom title bar on Windows. Returns the bar's frame-local root node. */
CUI_API int fpas_cui_title_bar_begin(cui_ctx *ui, const char *id, const char *icon, const char *title, int flags);
/** Closes the matching title bar and makes its root node the last layout target. */
CUI_API void fpas_cui_title_bar_end(cui_ctx *ui, int node);

#endif
