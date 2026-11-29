// [Documentation](../../../../../docs/ui/gui/app-chrome/title-bar.md)
#include "../../fpas_cui.h"

int fpas_cui_title_bar_begin(cui_ctx *ui, const char *id, const char *icon, const char *title, int flags) {
    const int node = ui->node_count;
    const cui_title_bar_opts options = {
        .icon = icon ? cui__frame_strdup(ui, icon, -1) : NULL,
        .title = title ? cui__frame_strdup(ui, title, -1) : NULL,
        .no_border = (flags & 1) != 0, .no_window_buttons = (flags & 2) != 0
    };
    cui_title_bar_begin(ui, id, &options);
    return node;
}

void fpas_cui_title_bar_end(cui_ctx *ui, int node) {
    cui_title_bar_end(ui);
    ui->last_node = node;
    ui->last_id = ui->nodes[node].id;
}
